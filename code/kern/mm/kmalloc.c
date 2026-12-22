#include <defs.h>
#include <list.h>
#include <memlayout.h>
#include <assert.h>
#include <kmalloc.h>
#include <sync.h>
#include <pmm.h>
#include <stdio.h>

/*
 * SLOB Allocator: Simple List Of Blocks
 *
 * Matt Mackall <mpm@selenic.com> 12/30/03
 *
 * How SLOB works:
 *
 * The core of SLOB is a traditional K&R style heap allocator, with
 * support for returning aligned objects. The granularity of this
 * allocator is 8 bytes on x86, though it's perhaps possible to reduce
 * this to 4 if it's deemed worth the effort. The slob heap is a
 * singly-linked list of pages from __get_free_page, grown on demand
 * and allocation from the heap is currently first-fit.
 *
 * Above this is an implementation of kmalloc/kfree. Blocks returned
 * from kmalloc are 8-byte aligned and prepended with a 8-byte header.
 * If kmalloc is asked for objects of PAGE_SIZE or larger, it calls
 * __get_free_pages directly so that it can return page-aligned blocks
 * and keeps a linked list of such pages and their orders. These
 * objects are detected in kfree() by their page alignment.
 *
 * SLAB is emulated on top of SLOB by simply calling constructors and
 * destructors for every SLAB allocation. Objects are returned with
 * the 8-byte alignment unless the SLAB_MUST_HWCACHE_ALIGN flag is
 * set, in which case the low-level allocator will fragment blocks to
 * create the proper alignment. Again, objects of page-size or greater
 * are allocated by calling __get_free_pages. As SLAB objects know
 * their size, no separate size bookkeeping is necessary and there is
 * essentially no allocation space overhead.
 */

// some helper
#define spin_lock_irqsave(l, f) local_intr_save(f)
#define spin_unlock_irqrestore(l, f) local_intr_restore(f)
typedef unsigned int gfp_t;
#ifndef PAGE_SIZE
#define PAGE_SIZE PGSIZE
#endif

#ifndef L1_CACHE_BYTES
#define L1_CACHE_BYTES 64
#endif

#ifndef ALIGN
#define ALIGN(addr, size) (((addr) + (size) - 1) & (~((size) - 1)))
#endif

struct slob_block
{
	int units;
	struct slob_block *next;
};
typedef struct slob_block slob_t;

#define SLOB_UNIT sizeof(slob_t)
#define SLOB_UNITS(size) (((size) + SLOB_UNIT - 1) / SLOB_UNIT)
#define SLOB_ALIGN L1_CACHE_BYTES
#define SLOB_PAGE_UNITS (PAGE_SIZE / SLOB_UNIT)
#define SLOB_MAX_BLOCK_SIZE ((size_t)PAGE_SIZE - 1)
#define SLOB_MAX_OBJECT_SIZE (SLOB_MAX_BLOCK_SIZE - SLOB_UNIT)

struct bigblock
{
	int order;
	void *pages;
	struct bigblock *next;
};
typedef struct bigblock bigblock_t;

static slob_t arena = {.next = &arena, .units = 1};
static slob_t *slobfree = &arena;
static bigblock_t *bigblocks;
/*
 * Capacity reserved by live public allocations:
 * - small allocations use their allocated SLOB units, including the inline
 *   block header and unit-rounding padding;
 * - large allocations use their full physical page allocation;
 * - internal bigblock_t bookkeeping nodes are not counted.
 */
static size_t slob_allocated_bytes;

static void *__slob_get_free_pages(gfp_t gfp, int order)
{
	struct Page *page = alloc_pages(1 << order);
	if (!page)
		return NULL;
	return page2kva(page);
}

#define __slob_get_free_page(gfp) __slob_get_free_pages(gfp, 0)

static inline void __slob_free_pages(void *kva, int order)
{
	free_pages(kva2page(kva), 1 << order);
}

static inline size_t bigblock_capacity(int order)
{
	return (size_t)PAGE_SIZE << order;
}

static inline void slob_account_add(size_t bytes)
{
	assert(bytes > 0);
	assert(slob_allocated_bytes <= (size_t)-1 - bytes);
	slob_allocated_bytes += bytes;
}

static inline void slob_account_sub(size_t bytes)
{
	assert(bytes > 0);
	assert(slob_allocated_bytes >= bytes);
	slob_allocated_bytes -= bytes;
}

static void slob_free(void *b, int size, bool account);

static inline bool slob_same_page(slob_t *a, slob_t *b)
{
	const uintptr_t page_mask = ~((uintptr_t)PAGE_SIZE - 1);
	return ((uintptr_t)a & page_mask) == ((uintptr_t)b & page_mask);
}

static void *slob_alloc(size_t size, gfp_t gfp, int align, bool account)
{
	/*
	 * size is the total block size, including the caller-visible slob_t
	 * header. Keep it below PAGE_SIZE so the growth path can insert a fresh
	 * page and retry. Current callers use align = 0.
	 */
	assert(size > 0);
	assert(size <= SLOB_MAX_BLOCK_SIZE);
	assert(SLOB_UNITS(size) <= SLOB_PAGE_UNITS);
	assert(align >= 0);
	if (align > SLOB_UNIT)
	{
		assert(SLOB_UNITS(size) + SLOB_UNITS(align) - 1 <=
		       SLOB_PAGE_UNITS);
	}

	slob_t *prev, *cur, *aligned = 0;
	int delta = 0, units = SLOB_UNITS(size);
	unsigned long flags;

	spin_lock_irqsave(&slob_lock, flags);
	prev = slobfree;
	for (cur = prev->next;; prev = cur, cur = cur->next)
	{
		if (align)
		{
			aligned = (slob_t *)ALIGN((unsigned long)cur, align);
			delta = aligned - cur;
		}
		if (cur->units >= units + delta)
		{ /* room enough? */
			if (delta)
			{ /* need to fragment head to align? */
				aligned->units = cur->units - delta;
				aligned->next = cur->next;
				cur->next = aligned;
				cur->units = delta;
				prev = cur;
				cur = aligned;
			}

			if (cur->units == units)	/* exact fit? */
				prev->next = cur->next; /* unlink */
			else
			{ /* fragment */
				prev->next = cur + units;
				prev->next->units = cur->units - units;
				prev->next->next = cur->next;
				cur->units = units;
			}

			slobfree = prev;
			if (account)
			{
				slob_account_add((size_t)units * SLOB_UNIT);
			}
			spin_unlock_irqrestore(&slob_lock, flags);
			return cur;
		}
		if (cur == slobfree)
		{
			spin_unlock_irqrestore(&slob_lock, flags);

			if (size == PAGE_SIZE) /* trying to shrink arena? */
				return 0;

			cur = (slob_t *)__slob_get_free_page(gfp);
			if (!cur)
				return 0;

			slob_free(cur, PAGE_SIZE, 0);
			spin_lock_irqsave(&slob_lock, flags);
			cur = slobfree;
		}
	}
}

static void slob_free(void *block, int size, bool account)
{
	slob_t *cur, *b = (slob_t *)block;
	unsigned long flags;

	if (!block)
		return;

	if (size)
		b->units = SLOB_UNITS(size);

	/* Find reinsertion point */
	spin_lock_irqsave(&slob_lock, flags);
	assert(b->units > 0);
	if (account)
	{
		slob_account_sub((size_t)b->units * SLOB_UNIT);
	}
	for (cur = slobfree; !(b > cur && b < cur->next); cur = cur->next)
		if (cur >= cur->next && (b > cur || b < cur->next))
			break;

	if (slob_same_page(b, cur->next) &&
	    b + b->units == cur->next)
	{
		b->units += cur->next->units;
		b->next = cur->next->next;
	}
	else
		b->next = cur->next;

	if (slob_same_page(cur, b) &&
	    cur + cur->units == b)
	{
		cur->units += b->units;
		cur->next = b->next;
	}
	else
		cur->next = b;

	slobfree = cur;

	spin_unlock_irqrestore(&slob_lock, flags);
}

static void slob_release_empty_pages(void)
{
	const int page_units = PAGE_SIZE / SLOB_UNIT;

	for (;;)
	{
		slob_t *prev;
		slob_t *cur;
		slob_t *victim = NULL;
		unsigned long flags;

		spin_lock_irqsave(&slob_lock, flags);
		prev = &arena;
		cur = arena.next;
		while (cur != &arena)
		{
			if (cur->units == page_units &&
			    !((uintptr_t)cur & (PAGE_SIZE - 1)))
			{
				prev->next = cur->next;
				if (slobfree == cur)
				{
					slobfree = prev;
				}
				victim = cur;
				break;
			}
			prev = cur;
			cur = cur->next;
		}
		spin_unlock_irqrestore(&slob_lock, flags);

		if (victim == NULL)
		{
			break;
		}
		__slob_free_pages(victim, 0);
	}
}

void slob_init(void)
{
	cprintf("use SLOB allocator\n");
}

inline void
kmalloc_init(void)
{
	slob_init();
	cprintf("kmalloc_init() succeeded!\n");
}

size_t
slob_allocated(void)
{
	size_t bytes;
	bool intr_flag;
	local_intr_save(intr_flag);
	bytes = slob_allocated_bytes;
	local_intr_restore(intr_flag);
	return bytes;
}

size_t
kallocated(void)
{
	return slob_allocated();
}

static int find_order(size_t size)
{
	int order = 0;
	size_t capacity = PAGE_SIZE;
	while (capacity < size)
	{
		if (order >= KMALLOC_MAX_ORDER)
		{
			return -1;
		}
		capacity <<= 1;
		order++;
	}
	return order;
}

static void *__kmalloc(size_t size, gfp_t gfp)
{
	slob_t *m;
	bigblock_t *bb;
	unsigned long flags;

	/* Zero-sized objects have no payload and use the NULL allocation. */
	if (size == 0)
	{
		return NULL;
	}

	if (size <= SLOB_MAX_OBJECT_SIZE)
	{
		m = slob_alloc(size + SLOB_UNIT, gfp, 0, 1);
		return m ? (void *)(m + 1) : 0;
	}

	bb = slob_alloc(sizeof(bigblock_t), gfp, 0, 0);
	if (!bb)
		return 0;

	bb->order = find_order(size);
	if (bb->order < 0)
	{
		slob_free(bb, sizeof(bigblock_t), 0);
		slob_release_empty_pages();
		return 0;
	}
	bb->pages = (void *)__slob_get_free_pages(gfp, bb->order);

	if (bb->pages)
	{
		spin_lock_irqsave(&block_lock, flags);
		slob_account_add(bigblock_capacity(bb->order));
		bb->next = bigblocks;
		bigblocks = bb;
		spin_unlock_irqrestore(&block_lock, flags);
		return bb->pages;
	}

	slob_free(bb, sizeof(bigblock_t), 0);
	slob_release_empty_pages();
	return 0;
}

void *
kmalloc(size_t size)
{
	return __kmalloc(size, 0);
}

void kfree(void *block)
{
	bigblock_t *bb, **last = &bigblocks;
	unsigned long flags;

	if (!block)
		return;

	if (!((unsigned long)block & (PAGE_SIZE - 1)))
	{
		/* might be on the big block list */
		spin_lock_irqsave(&block_lock, flags);
		for (bb = bigblocks; bb; last = &bb->next, bb = bb->next)
		{
			if (bb->pages == block)
			{
				slob_account_sub(bigblock_capacity(bb->order));
				*last = bb->next;
				spin_unlock_irqrestore(&block_lock, flags);
				__slob_free_pages(block, bb->order);
				slob_free(bb, sizeof(bigblock_t), 0);
				slob_release_empty_pages();
				return;
			}
		}
		spin_unlock_irqrestore(&block_lock, flags);
	}

	slob_free((slob_t *)block - 1, 0, 1);
	slob_release_empty_pages();
	return;
}

unsigned int ksize(const void *block)
{
	bigblock_t *bb;
	unsigned long flags;

	if (!block)
		return 0;

	if (!((unsigned long)block & (PAGE_SIZE - 1)))
	{
		spin_lock_irqsave(&block_lock, flags);
		for (bb = bigblocks; bb; bb = bb->next)
			if (bb->pages == block)
			{
					spin_unlock_irqrestore(&block_lock, flags);
				return bigblock_capacity(bb->order);
			}
		spin_unlock_irqrestore(&block_lock, flags);
	}

	return ((slob_t *)block - 1)->units * SLOB_UNIT;
}
