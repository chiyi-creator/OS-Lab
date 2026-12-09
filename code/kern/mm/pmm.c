#include <default_pmm.h>
#include <defs.h>
#include <error.h>
#include <kmalloc.h>
#include <memlayout.h>
#include <mmu.h>
#include <pmm.h>
#include <proc.h>
#include <sbi.h>
#include <dtb.h>
#include <stdio.h>
#include <string.h>
#include <sync.h>
#include <vmm.h>
#include <riscv.h>

// virtual address of physical page array
struct Page *pages;
// amount of physical memory (in pages)
size_t npage = 0;
// The kernel image is mapped at VA=KERNBASE and PA=info.base
uint_t va_pa_offset;
// memory starts at 0x80000000 in RISC-V
const size_t nbase = DRAM_BASE / PGSIZE;

// virtual address of boot-time page directory
pde_t *boot_pgdir_va = NULL;
// physical address of boot-time page directory
uintptr_t boot_pgdir_pa;

// physical memory management
const struct pmm_manager *pmm_manager;

static void check_alloc_page(void);
static void check_pgdir(void);
static void check_boot_pgdir(void);

// init_pmm_manager - initialize a pmm_manager instance
static void init_pmm_manager(void)
{
    pmm_manager = &default_pmm_manager;
    cprintf("memory management: %s\n", pmm_manager->name);
    pmm_manager->init();
}

// init_memmap - call pmm->init_memmap to build Page struct for free memory
static void init_memmap(struct Page *base, size_t n)
{
    pmm_manager->init_memmap(base, n);
}

// alloc_pages - call pmm->alloc_pages to allocate a continuous n*PAGESIZE
// memory
struct Page *alloc_pages(size_t n)
{
    struct Page *page = NULL;
    bool intr_flag;
    local_intr_save(intr_flag);
    {
        page = pmm_manager->alloc_pages(n);
    }
    local_intr_restore(intr_flag);
    return page;
}

// free_pages - call pmm->free_pages to free a continuous n*PAGESIZE memory
void free_pages(struct Page *base, size_t n)
{
    bool intr_flag;
    local_intr_save(intr_flag);
    {
        pmm_manager->free_pages(base, n);
    }
    local_intr_restore(intr_flag);
}

// nr_free_pages - call pmm->nr_free_pages to get the size (nr*PAGESIZE)
// of current free memory
size_t nr_free_pages(void)
{
    size_t ret;
    bool intr_flag;
    local_intr_save(intr_flag);
    {
        ret = pmm_manager->nr_free_pages();
    }
    local_intr_restore(intr_flag);
    return ret;
}

//lab2 function1 2413669

/*
 * Initialize the physical page descriptors and hand the usable physical
 * memory after the kernel and descriptor array to the current PMM.
 */
static void
page_init(void)
{
    extern char end[];

    va_pa_offset = PHYSICAL_MEMORY_OFFSET;

    uint64_t mem_base = get_memory_base();
    uint64_t mem_size = get_memory_size();
    if (mem_base < DRAM_BASE || mem_size == 0 ||
        mem_base > (uint64_t)-1 - mem_size)
    {
        panic("page_init: invalid physical memory range");
    }

    uint64_t mem_end = mem_base + mem_size;
    uint64_t mem_limit = KERNTOP - PHYSICAL_MEMORY_OFFSET;
    if (mem_end > mem_limit)
    {
        panic("page_init: physical memory exceeds supported range");
    }

    /*
     * Page descriptors cover every physical page number in [nbase, npage).
     * The last partial page, if any, is not represented in this range.
     */
    npage = PPN(mem_end);
    if (npage <= nbase)
    {
        panic("page_init: no manageable physical pages");
    }

    uintptr_t kernel_end_pa = PADDR((uintptr_t)end);
    if (kernel_end_pa < mem_base || kernel_end_pa >= mem_end)
    {
        panic("page_init: kernel end is outside physical memory");
    }

    /*
     * Place the descriptor array after the kernel image. Its first page must
     * be aligned, while the array itself may end in the middle of a page.
     */
    uintptr_t pages_pa = ROUNDUP(kernel_end_pa, PGSIZE);
    size_t descriptor_count = npage - nbase;
    if (descriptor_count > (uint64_t)-1 / sizeof(struct Page))
    {
        panic("page_init: page descriptor array is too large");
    }

    size_t pages_bytes = descriptor_count * sizeof(struct Page);
    if (pages_pa > (uint64_t)-1 - pages_bytes)
    {
        panic("page_init: page descriptor array address overflow");
    }
    uintptr_t pages_end_pa = pages_pa + pages_bytes;
    if (pages_end_pa > mem_end)
    {
        panic("page_init: page descriptor array exceeds physical memory");
    }

    pages = (struct Page *)(pages_pa + va_pa_offset);

    /*
     * Reserved is the safe initial state. init_memmap() clears it only for
     * the pages that are subsequently added to its free list.
     */
    for (size_t i = 0; i < descriptor_count; i++)
    {
        struct Page *page = &pages[i];
        page->ref = 0;
        page->flags = 0;
        page->property = 0;
        list_init(&page->page_link);
        SetPageReserved(page);
    }

    /*
     * Only complete pages in the DTB range are released. Rounding the start
     * up and the end down prevents partial pages from being made allocatable.
     */
    uintptr_t free_start_pa = ROUNDUP(pages_end_pa, PGSIZE);
    uintptr_t dram_start_pa = ROUNDUP(mem_base, PGSIZE);
    if (free_start_pa < dram_start_pa)
    {
        free_start_pa = dram_start_pa;
    }
    uintptr_t free_end_pa = ROUNDDOWN(mem_end, PGSIZE);
    if (free_start_pa >= free_end_pa)
    {
        panic("page_init: no complete physical pages available");
    }

    size_t nr_pages = (free_end_pa - free_start_pa) / PGSIZE;
    struct Page *free_base = pa2page(free_start_pa);
    init_memmap(free_base, nr_pages);

    cprintf("physical memory: [0x%016lx, 0x%016lx), %lu MB\n",
            (unsigned long)mem_base, (unsigned long)mem_end,
            (unsigned long)(mem_size / (1024 * 1024)));
    cprintf("page array: [0x%016lx, 0x%016lx), %lu descriptors\n",
            (unsigned long)pages_pa, (unsigned long)pages_end_pa,
            (unsigned long)descriptor_count);
    cprintf("free memory: [0x%016lx, 0x%016lx), %lu pages\n",
            (unsigned long)free_start_pa, (unsigned long)free_end_pa,
            (unsigned long)nr_pages);
}

// boot_map_segment - setup&enable the paging mechanism
// parameters
//  la:   linear address of this memory need to map (after x86 segment map)
//  size: memory size
//  pa:   physical address of this memory
//  perm: permission of this memory
static void boot_map_segment(pde_t *pgdir, uintptr_t la, size_t size,
                             uintptr_t pa, uint32_t perm)
{
    assert(PGOFF(la) == PGOFF(pa));
    size_t n = ROUNDUP(size + PGOFF(la), PGSIZE) / PGSIZE;
    la = ROUNDDOWN(la, PGSIZE);
    pa = ROUNDDOWN(pa, PGSIZE);
    for (; n > 0; n--, la += PGSIZE, pa += PGSIZE)
    {
        pte_t *ptep = get_pte(pgdir, la, 1);
        assert(ptep != NULL);
        *ptep = pte_create(pa >> PGSHIFT, PTE_V | perm);
    }
}

// boot_alloc_page - allocate one page using pmm->alloc_pages(1)
// return value: the kernel virtual address of this allocated page
// note: this function is used to get the memory for PDT(Page Directory
// Table)&PT(Page Table)
static void *boot_alloc_page(void)
{
    struct Page *p = alloc_page();
    if (p == NULL)
    {
        panic("boot_alloc_page failed.\n");
    }
    return page2kva(p);
}

// pmm_init - setup a pmm to manage physical memory, build PDT&PT to setup
// paging mechanism
//         - check the correctness of pmm & paging mechanism, print PDT&PT
void pmm_init(void)
{
    // We need to alloc/free the physical memory (granularity is 4KB or other
    // size).
    // So a framework of physical memory manager (struct pmm_manager)is defined
    // in pmm.h
    // First we should init a physical memory manager(pmm) based on the
    // framework.
    // Then pmm can alloc/free the physical memory.
    // Now the first_fit/best_fit/worst_fit/buddy_system pmm are available.
    init_pmm_manager();

    // detect physical memory space, reserve already used memory,
    // then use pmm->init_memmap to create free page list
    page_init();

    // use pmm->check to verify the correctness of the alloc/free function in a
    // pmm
    check_alloc_page();

    // create boot_pgdir, an initial page directory(Page Directory Table, PDT)
    extern char boot_page_table_sv39[];
    boot_pgdir_va = (pte_t *)boot_page_table_sv39;
    boot_pgdir_pa = PADDR(boot_pgdir_va);

    check_pgdir();

    static_assert(KERNBASE % PTSIZE == 0 && KERNTOP % PTSIZE == 0);

    // now the basic virtual memory map(see memalyout.h) is established.
    // check the correctness of the basic virtual memory map.
    check_boot_pgdir();

    kmalloc_init();
}

// get_pte - get pte and return the kernel virtual address of this pte for la
//        - if the PT contians this pte didn't exist, alloc a page for PT
// parameter:
//  pgdir:  the kernel virtual base address of PDT
//  la:     the linear address need to map
//  create: a logical value to decide if alloc a page for PT
// return vaule: the kernel virtual address of this pte
pte_t *get_pte(pde_t *pgdir, uintptr_t la, bool create)
{
    pde_t *pdep1 = &pgdir[PDX1(la)];
    if (!(*pdep1 & PTE_V))
    {
        struct Page *page;
        if (!create || (page = alloc_page()) == NULL)
        {
            return NULL;
        }
        set_page_ref(page, 1);
        uintptr_t pa = page2pa(page);
        memset(KADDR(pa), 0, PGSIZE);
        *pdep1 = pte_create(page2ppn(page), PTE_U | PTE_V);
    }

    pde_t *pdep0 = &((pde_t *)KADDR(PDE_ADDR(*pdep1)))[PDX0(la)];
    if (!(*pdep0 & PTE_V))
    {
        struct Page *page;
        if (!create || (page = alloc_page()) == NULL)
        {
            return NULL;
        }
        set_page_ref(page, 1);
        uintptr_t pa = page2pa(page);
        memset(KADDR(pa), 0, PGSIZE);
        *pdep0 = pte_create(page2ppn(page), PTE_U | PTE_V);
    }
    return &((pte_t *)KADDR(PDE_ADDR(*pdep0)))[PTX(la)];
}

// get_page - get related Page struct for linear address la using PDT pgdir
struct Page *get_page(pde_t *pgdir, uintptr_t la, pte_t **ptep_store)
{
    pte_t *ptep = get_pte(pgdir, la, 0);
    if (ptep_store != NULL)
    {
        *ptep_store = ptep;
    }
    if (ptep != NULL && *ptep & PTE_V)
    {
        return pte2page(*ptep);
    }
    return NULL;
}

// page_remove_pte - free an Page sturct which is related linear address la
//                - and clean(invalidate) pte which is related linear address la
// note: PT is changed, so the TLB need to be invalidate
static inline void page_remove_pte(pde_t *pgdir, uintptr_t la, pte_t *ptep)
{
    if (*ptep & PTE_V)
    { //(1) check if this page table entry is
        struct Page *page =
            pte2page(*ptep); //(2) find corresponding page to pte
        page_ref_dec(page);  //(3) decrease page reference
        if (page_ref(page) ==
            0)
        { //(4) and free this page when page reference reachs 0
            free_page(page);
        }
        *ptep = 0;                 //(5) clear second page table entry
        tlb_invalidate(pgdir, la); //(6) flush tlb
    }
}

void unmap_range(pde_t *pgdir, uintptr_t start, uintptr_t end)
{
    assert(start % PGSIZE == 0 && end % PGSIZE == 0);
    assert(USER_ACCESS(start, end));

    do
    {
        pte_t *ptep = get_pte(pgdir, start, 0);
        if (ptep == NULL)
        {
            start = ROUNDDOWN(start + PTSIZE, PTSIZE);
            continue;
        }
        if (*ptep != 0)
        {
            page_remove_pte(pgdir, start, ptep);
        }
        start += PGSIZE;
    } while (start != 0 && start < end);
}

void exit_range(pde_t *pgdir, uintptr_t start, uintptr_t end)
{
    assert(start % PGSIZE == 0 && end % PGSIZE == 0);
    assert(USER_ACCESS(start, end));

    uintptr_t d1start, d0start;
    int free_pt, free_pd0;
    pde_t *pd0, *pt, pde1, pde0;
    d1start = ROUNDDOWN(start, PDSIZE);
    d0start = ROUNDDOWN(start, PTSIZE);
    do
    {
        // level 1 page directory entry
        pde1 = pgdir[PDX1(d1start)];
        // if there is a valid entry, get into level 0
        // and try to free all page tables pointed to by
        // all valid entries in level 0 page directory,
        // then try to free this level 0 page directory
        // and update level 1 entry
        if (pde1 & PTE_V)
        {
            pd0 = page2kva(pde2page(pde1));
            // try to free all page tables
            free_pd0 = 1;
            do
            {
                pde0 = pd0[PDX0(d0start)];
                if (pde0 & PTE_V)
                {
                    pt = page2kva(pde2page(pde0));
                    // try to free page table
                    free_pt = 1;
                    for (int i = 0; i < NPTEENTRY; i++)
                        if (pt[i] & PTE_V)
                        {
                            free_pt = 0;
                            break;
                        }
                    // free it only when all entry are already invalid
                    if (free_pt)
                    {
                        free_page(pde2page(pde0));
                        pd0[PDX0(d0start)] = 0;
                    }
                }
                else
                    free_pd0 = 0;
                d0start += PTSIZE;
            } while (d0start != 0 && d0start < d1start + PDSIZE && d0start < end);
            // free level 0 page directory only when all pde0s in it are already invalid
            if (free_pd0)
            {
                free_page(pde2page(pde1));
                pgdir[PDX1(d1start)] = 0;
            }
        }
        d1start += PDSIZE;
        d0start = d1start;
    } while (d1start != 0 && d1start < end);
}

//lab4 function1 2413669

void page_remove(pde_t *pgdir, uintptr_t la)
{
    pte_t *ptep = get_pte(pgdir, la, 0);
    if (ptep != NULL)
    {
        page_remove_pte(pgdir, la, ptep);
    }
}

int page_insert(pde_t *pgdir, struct Page *page, uintptr_t la, uint32_t perm)
{
    pte_t *ptep = get_pte(pgdir, la, 1);
    if (ptep == NULL)
    {
        return -E_NO_MEM;
    }

    if (*ptep & PTE_V)
    {
        if (pte2page(*ptep) == page)
        {
            *ptep = pte_create(page2ppn(page), perm);
            tlb_invalidate(pgdir, la);
            return 0;
        }
        page_remove(pgdir, la);
    }

    page_ref_inc(page);
    *ptep = pte_create(page2ppn(page), perm);
    tlb_invalidate(pgdir, la);
    return 0;
}

//lab5 请补充你在lab5中的代码

int copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end,
               bool share)
{
    assert(start % PGSIZE == 0 && end % PGSIZE == 0);
    assert(USER_ACCESS(start, end));

    for (uintptr_t va = start; va < end; va += PGSIZE)
    {
        pte_t *ptep = get_pte(from, va, 0);
        if (ptep == NULL)
        {
            continue;
        }

        pte_t pte = *ptep;
        if ((pte & (PTE_V | PTE_U)) != (PTE_V | PTE_U) ||
            !(pte & (PTE_R | PTE_X)) ||
            (pte & (PTE_R | PTE_W)) == PTE_W)
        {
            continue;
        }

        uint32_t perm = pte & ((1UL << PTE_PPN_SHIFT) - 1);
        struct Page *source = pte2page(pte);
        struct Page *page = source;
        bool protect_parent = share && (perm & PTE_W);
        if (protect_parent)
        {
            perm = (perm & ~PTE_W) | PTE_COW;
        }
        if (!share)
        {
            if (perm & PTE_COW)
            {
                perm = (perm & ~PTE_COW) | PTE_W;
            }
            page = alloc_page();
            if (page == NULL)
            {
                return -E_NO_MEM;
            }
            memcpy(page2kva(page), page2kva(source), PGSIZE);
        }

        int ret = page_insert(to, page, va, perm);
        if (ret != 0)
        {
            if (!share)
            {
                free_page(page);
            }
            return ret;
        }
        if (protect_parent)
        {
            *ptep = (*ptep & ~(pte_t)PTE_W) | PTE_COW;
            tlb_invalidate(from, va);
        }
    }
    return 0;
}


// invalidate a TLB entry, but only if the page tables being
// edited are the ones currently in use by the processor.
void tlb_invalidate(pde_t *pgdir, uintptr_t la)
{
    asm volatile("sfence.vma %0" : : "r"(la));
}

// pgdir_alloc_page - call alloc_page & page_insert functions to
//                  - allocate a page size memory & setup an addr map
//                  - pa<->la with linear address la and the PDT pgdir
struct Page *pgdir_alloc_page(pde_t *pgdir, uintptr_t la, uint32_t perm)
{
    struct Page *page = alloc_page();
    if (page != NULL)
    {
        if (page_insert(pgdir, page, la, perm) != 0)
        {
            free_page(page);
            return NULL;
        }
        // swap_map_swappable(check_mm_struct, la, page, 0);
        page->pra_vaddr = la;
        assert(page_ref(page) == 1);
        // cprintf("get No. %d  page: pra_vaddr %x, pra_link.prev %x,
        // pra_link_next %x in pgdir_alloc_page\n", (page-pages),
        // page->pra_vaddr,page->pra_page_link.prev,
        // page->pra_page_link.next);
    }

    return page;
}

static void check_alloc_page(void)
{
    pmm_manager->check();
    cprintf("check_alloc_page() succeeded!\n");
}

static void check_pgdir(void)
{
    // assert(npage <= KMEMSIZE / PGSIZE);
    // The memory starts at 2GB in RISC-V
    // so npage is always larger than KMEMSIZE / PGSIZE
    size_t nr_free_store;

    nr_free_store = nr_free_pages();

    assert(npage <= KERNTOP / PGSIZE);
    assert(boot_pgdir_va != NULL && (uint32_t)PGOFF(boot_pgdir_va) == 0);
    assert(get_page(boot_pgdir_va, 0x0, NULL) == NULL);

    struct Page *p1, *p2;
    p1 = alloc_page();
    assert(page_insert(boot_pgdir_va, p1, 0x0, 0) == 0);

    pte_t *ptep;
    assert((ptep = get_pte(boot_pgdir_va, 0x0, 0)) != NULL);
    assert(pte2page(*ptep) == p1);
    assert(page_ref(p1) == 1);

    ptep = (pte_t *)KADDR(PDE_ADDR(boot_pgdir_va[0]));
    ptep = (pte_t *)KADDR(PDE_ADDR(ptep[0])) + 1;
    assert(get_pte(boot_pgdir_va, PGSIZE, 0) == ptep);

    p2 = alloc_page();
    assert(page_insert(boot_pgdir_va, p2, PGSIZE, PTE_U | PTE_W) == 0);
    assert((ptep = get_pte(boot_pgdir_va, PGSIZE, 0)) != NULL);
    assert(*ptep & PTE_U);
    assert(*ptep & PTE_W);
    assert(boot_pgdir_va[0] & PTE_U);
    assert(page_ref(p2) == 1);

    assert(page_insert(boot_pgdir_va, p1, PGSIZE, 0) == 0);
    assert(page_ref(p1) == 2);
    assert(page_ref(p2) == 0);
    assert((ptep = get_pte(boot_pgdir_va, PGSIZE, 0)) != NULL);
    assert(pte2page(*ptep) == p1);
    assert((*ptep & PTE_U) == 0);

    page_remove(boot_pgdir_va, 0x0);
    assert(page_ref(p1) == 1);
    assert(page_ref(p2) == 0);

    page_remove(boot_pgdir_va, PGSIZE);
    assert(page_ref(p1) == 0);
    assert(page_ref(p2) == 0);

    assert(page_ref(pde2page(boot_pgdir_va[0])) == 1);

    pde_t *pd1 = boot_pgdir_va, *pd0 = page2kva(pde2page(boot_pgdir_va[0]));
    free_page(pde2page(pd0[0]));
    free_page(pde2page(pd1[0]));
    boot_pgdir_va[0] = 0;
    flush_tlb();

    assert(nr_free_store == nr_free_pages());

    cprintf("check_pgdir() succeeded!\n");
}

static void check_boot_pgdir(void)
{
    size_t nr_free_store;
    pte_t *ptep;
    int i;

    nr_free_store = nr_free_pages();

    for (i = ROUNDDOWN(KERNBASE, PGSIZE); i < npage * PGSIZE; i += PGSIZE)
    {
        assert((ptep = get_pte(boot_pgdir_va, (uintptr_t)KADDR(i), 0)) != NULL);
        assert(PTE_ADDR(*ptep) == i);
    }

    assert(boot_pgdir_va[0] == 0);

    struct Page *p;
    p = alloc_page();
    assert(page_insert(boot_pgdir_va, p, 0x100, PTE_W | PTE_R) == 0);
    assert(page_ref(p) == 1);
    assert(page_insert(boot_pgdir_va, p, 0x100 + PGSIZE, PTE_W | PTE_R) == 0);
    assert(page_ref(p) == 2);

    const char *str = "ucore: Hello world!!";
    strcpy((void *)0x100, str);
    assert(strcmp((void *)0x100, (void *)(0x100 + PGSIZE)) == 0);

    *(char *)(page2kva(p) + 0x100) = '\0';
    assert(strlen((const char *)0x100) == 0);

    pde_t *pd1 = boot_pgdir_va, *pd0 = page2kva(pde2page(boot_pgdir_va[0]));
    free_page(p);
    free_page(pde2page(pd0[0]));
    free_page(pde2page(pd1[0]));
    boot_pgdir_va[0] = 0;
    flush_tlb();

    assert(nr_free_store == nr_free_pages());

    cprintf("check_boot_pgdir() succeeded!\n");
}

// perm2str - use string 'u,r,w,x,-' to present the permission
static const char *perm2str(int perm)
{
    static char str[5];
    str[0] = (perm & PTE_U) ? 'u' : '-';
    str[1] = (perm & PTE_R) ? 'r' : '-';
    str[2] = (perm & PTE_W) ? 'w' : '-';
    str[3] = (perm & PTE_X) ? 'x' : '-';
    str[4] = '\0';
    return str;
}

static uintptr_t canonical_sv39(uintptr_t va)
{
    const uintptr_t mask = ((uintptr_t)1 << 39) - 1;
    const uintptr_t sign = (uintptr_t)1 << (39 - 1);

    va &= mask;
    if (va & sign)
    {
        va |= ~mask;
    }
    return va;
}

static bool valid_page_table_pa(uintptr_t pa)
{
    ppn_t ppn = PPN(pa);
    return PGOFF(pa) == 0 && ppn >= nbase && ppn < npage;
}

static const char *pgdir_level_size(int level)
{
    if (level == 2)
    {
        return "1 GiB";
    }
    if (level == 1)
    {
        return "2 MiB";
    }
    return "4 KiB";
}

static void print_pgdir_level(pde_t *table, int level, uintptr_t base)
{
    for (size_t i = 0; i < NPTEENTRY; i++)
    {
        pte_t entry = table[i];
        uintptr_t va = canonical_sv39(
            base | ((uintptr_t)i << (PTXSHIFT + level * 9)));

        if (!(entry & PTE_V))
        {
            continue;
        }

        if (entry & (PTE_R | PTE_W | PTE_X))
        {
            uintptr_t size =
                (uintptr_t)1 << (PTXSHIFT + level * 9);
            uintptr_t end = va + size - 1;
            cprintf("  va [0x%016lx, 0x%016lx] pa 0x%016lx size %s perm %s\n",
                    (unsigned long)va, (unsigned long)end,
                    (unsigned long)PTE_ADDR(entry),
                    pgdir_level_size(level), perm2str(entry));
            continue;
        }

        if (level > 0)
        {
            uintptr_t next_pa = PTE_ADDR(entry);
            if (!valid_page_table_pa(next_pa))
            {
                cprintf("  invalid page table entry at 0x%016lx\n",
                        (unsigned long)va);
                continue;
            }
            print_pgdir_level((pde_t *)KADDR(next_pa),
                              level - 1, va);
        }
    }
}

void print_pgdir(void)
{
    uintptr_t root_pa;
    pde_t *pgdir;

    if (current != NULL)
    {
        root_pa = current->pgdir;
        if (!valid_page_table_pa(root_pa))
        {
            cprintf("print_pgdir: invalid current pgdir 0x%016lx\n",
                    (unsigned long)root_pa);
            return;
        }

        if (current->mm != NULL && current->mm->pgdir != NULL)
        {
            uintptr_t mm_pgdir_va = (uintptr_t)current->mm->pgdir;
            if (mm_pgdir_va < KERNBASE)
            {
                cprintf("print_pgdir: invalid mm pgdir 0x%016lx\n",
                        (unsigned long)mm_pgdir_va);
                return;
            }
            uintptr_t mm_pgdir_pa = PADDR(current->mm->pgdir);
            if (mm_pgdir_pa != root_pa)
            {
                cprintf("print_pgdir: pgdir mismatch satp=0x%016lx mm=0x%016lx\n",
                        (unsigned long)root_pa,
                        (unsigned long)mm_pgdir_pa);
                return;
            }
        }
    }
    else
    {
        root_pa = boot_pgdir_pa;
        if (!valid_page_table_pa(root_pa))
        {
            cprintf("print_pgdir: invalid boot pgdir 0x%016lx\n",
                    (unsigned long)root_pa);
            return;
        }
    }

    pgdir = (pde_t *)KADDR(root_pa);
    cprintf("page directory at %p\n", pgdir);
    print_pgdir_level(pgdir, 2, 0);
}

// get_pgtable_items - In [left, right] range of PDT or PT, find a continuous
// linear addr space
//                  - (left_store*X_SIZE~right_store*X_SIZE) for PDT or PT
//                  - X_SIZE=PTSIZE=4M, if PDT; X_SIZE=PGSIZE=4K, if PT
// paramemters:
//  left:        no use ???
//  right:       the high side of table's range
//  start:       the low side of table's range
//  table:       the beginning addr of table
//  left_store:  the pointer of the high side of table's next range
//  right_store: the pointer of the low side of table's next range
//  return value: 0 - not a invalid item range, perm - a valid item range with
//  perm permission
static int get_pgtable_items(size_t left, size_t right, size_t start,
                             uintptr_t *table, size_t *left_store,
                             size_t *right_store)
{
    if (start >= right)
    {
        return 0;
    }
    while (start < right && !(table[start] & PTE_V))
    {
        start++;
    }
    if (start < right)
    {
        if (left_store != NULL)
        {
            *left_store = start;
        }
        int perm = (table[start++] & PTE_USER);
        while (start < right && (table[start] & PTE_USER) == perm)
        {
            start++;
        }
        if (right_store != NULL)
        {
            *right_store = start;
        }
        return perm;
    }
    return 0;
}
