#include <vmm.h>
#include <sync.h>
#include <string.h>
#include <assert.h>
#include <stdio.h>
#include <error.h>
#include <pmm.h>
#include <riscv.h>
#include <kmalloc.h>

/*
  vmm design include two parts: mm_struct (mm) & vma_struct (vma)
  mm is the memory manager for the set of continuous virtual memory
  area which have the same PDT. vma is a continuous virtual memory area.
  There a linear link list for vma & a redblack link list for vma in mm.
---------------
  mm related functions:
   golbal functions
     struct mm_struct * mm_create(void)
     void mm_destroy(struct mm_struct *mm)
     int do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr)
--------------
  vma related functions:
   global functions
     struct vma_struct * vma_create (uintptr_t vm_start, uintptr_t vm_end,...)
     void insert_vma_struct(struct mm_struct *mm, struct vma_struct *vma)
     struct vma_struct * find_vma(struct mm_struct *mm, uintptr_t addr)
   local functions
     inline void check_vma_overlap(struct vma_struct *prev, struct vma_struct *next)
---------------
   check correctness functions
     void check_vmm(void);
     void check_vma_struct(void);
     void check_pgfault(void);
*/

static void check_vmm(void);
static void check_vma_struct(void);

// mm_create -  alloc a mm_struct & initialize it.
struct mm_struct *
mm_create(void)
{
    struct mm_struct *mm = kmalloc(sizeof(struct mm_struct));

    if (mm != NULL)
    {
        list_init(&(mm->mmap_list));
        mm->mmap_cache = NULL;
        mm->pgdir = NULL;
        mm->map_count = 0;

        mm->sm_priv = NULL;

        set_mm_count(mm, 0);
        sem_init(&(mm->mm_sem), 1);
    }
    return mm;
}

// vma_create - alloc a vma_struct & initialize it. (addr range: vm_start~vm_end)
struct vma_struct *
vma_create(uintptr_t vm_start, uintptr_t vm_end, uint32_t vm_flags)
{
    struct vma_struct *vma = kmalloc(sizeof(struct vma_struct));

    if (vma != NULL)
    {
        vma->vm_start = vm_start;
        vma->vm_end = vm_end;
        vma->vm_flags = vm_flags;
    }
    return vma;
}

// find_vma - find a vma  (vma->vm_start <= addr <= vma_vm_end)
struct vma_struct *
find_vma(struct mm_struct *mm, uintptr_t addr)
{
    struct vma_struct *vma = NULL;
    if (mm != NULL)
    {
        vma = mm->mmap_cache;
        if (!(vma != NULL && vma->vm_start <= addr && vma->vm_end > addr))
        {
            bool found = 0;
            list_entry_t *list = &(mm->mmap_list), *le = list;
            while ((le = list_next(le)) != list)
            {
                vma = le2vma(le, list_link);
                if (vma->vm_start <= addr && addr < vma->vm_end)
                {
                    found = 1;
                    break;
                }
            }
            if (!found)
            {
                vma = NULL;
            }
        }
        if (vma != NULL)
        {
            mm->mmap_cache = vma;
        }
    }
    return vma;
}

// check_vma_overlap - check if vma1 overlaps vma2 ?
static inline void
check_vma_overlap(struct vma_struct *prev, struct vma_struct *next)
{
    assert(prev->vm_start < prev->vm_end);
    assert(prev->vm_end <= next->vm_start);
    assert(next->vm_start < next->vm_end);
}

// insert_vma_struct -insert vma in mm's list link
void insert_vma_struct(struct mm_struct *mm, struct vma_struct *vma)
{
    assert(vma->vm_start < vma->vm_end);
    list_entry_t *list = &(mm->mmap_list);
    list_entry_t *le_prev = list, *le_next;

    list_entry_t *le = list;
    while ((le = list_next(le)) != list)
    {
        struct vma_struct *mmap_prev = le2vma(le, list_link);
        if (mmap_prev->vm_start > vma->vm_start)
        {
            break;
        }
        le_prev = le;
    }

    le_next = list_next(le_prev);

    /* check overlap */
    if (le_prev != list)
    {
        check_vma_overlap(le2vma(le_prev, list_link), vma);
    }
    if (le_next != list)
    {
        check_vma_overlap(vma, le2vma(le_next, list_link));
    }

    vma->vm_mm = mm;
    list_add_after(le_prev, &(vma->list_link));

    mm->map_count++;
}

// mm_destroy - free mm and mm internal fields
void mm_destroy(struct mm_struct *mm)
{
    assert(mm_count(mm) == 0);

    list_entry_t *list = &(mm->mmap_list), *le;
    while ((le = list_next(list)) != list)
    {
        list_del(le);
        kfree(le2vma(le, list_link)); // kfree vma
    }
    kfree(mm); // kfree mm
    mm = NULL;
}

int mm_map(struct mm_struct *mm, uintptr_t addr, size_t len, uint32_t vm_flags,
           struct vma_struct **vma_store)
{
    uintptr_t start = ROUNDDOWN(addr, PGSIZE), end = ROUNDUP(addr + len, PGSIZE);
    if (!USER_ACCESS(start, end))
    {
        return -E_INVAL;
    }

    assert(mm != NULL);

    int ret = -E_INVAL;

    struct vma_struct *vma;
    if ((vma = find_vma(mm, start)) != NULL && end > vma->vm_start)
    {
        goto out;
    }
    ret = -E_NO_MEM;

    if ((vma = vma_create(start, end, vm_flags)) == NULL)
    {
        goto out;
    }
    insert_vma_struct(mm, vma);
    if (vma_store != NULL)
    {
        *vma_store = vma;
    }
    ret = 0;

out:
    return ret;
}

int dup_mmap(struct mm_struct *to, struct mm_struct *from)
{
    assert(to != NULL && from != NULL && to != from);
    assert(to->pgdir != NULL && from->pgdir != NULL);

    int ret = 0;
    lock_mm(from);
    list_entry_t *list = &from->mmap_list;
    for (list_entry_t *le = list_prev(list); le != list; le = list_prev(le))
    {
        struct vma_struct *src = le2vma(le, list_link);
        struct vma_struct *vma =
            vma_create(src->vm_start, src->vm_end, src->vm_flags);
        if (vma == NULL)
        {
            ret = -E_NO_MEM;
            break;
        }

        // Make partial mappings visible to exit_mmap on failure.
        insert_vma_struct(to, vma);
        ret = copy_range(to->pgdir, from->pgdir, vma->vm_start,
                         vma->vm_end, 1);
        if (ret != 0)
        {
            break;
        }
    }
    unlock_mm(from);
    return ret;
}

void exit_mmap(struct mm_struct *mm)
{
    assert(mm != NULL && mm_count(mm) == 0);
    pde_t *pgdir = mm->pgdir;
    list_entry_t *list = &(mm->mmap_list), *le = list;
    while ((le = list_next(le)) != list)
    {
        struct vma_struct *vma = le2vma(le, list_link);
        unmap_range(pgdir, vma->vm_start, vma->vm_end);
    }
    while ((le = list_next(le)) != list)
    {
        struct vma_struct *vma = le2vma(le, list_link);
        exit_range(pgdir, vma->vm_start, vma->vm_end);
    }
}

static bool
valid_nonleaf_pte(pde_t entry)
{
    uintptr_t ppn = entry >> PTE_PPN_SHIFT;
    return PTE_TABLE(entry) && ppn >= nbase && ppn < npage;
}

int
do_pgfault(struct mm_struct *mm, uint_t error_code, uintptr_t addr)
{
    if (mm == NULL || mm->pgdir == NULL ||
        error_code != CAUSE_STORE_PAGE_FAULT)
    {
        return -E_INVAL;
    }

    int ret = -E_FAULT;
    bool intr_flag;
    local_intr_save(intr_flag);

    if (!user_mem_check(mm, addr, 1, 1))
    {
        goto out;
    }
    uintptr_t va = ROUNDDOWN(addr, PGSIZE);
    pde_t upper = mm->pgdir[PDX1(va)];
    if (!valid_nonleaf_pte(upper))
    {
        goto out;
    }
    pde_t *middle = KADDR(PDE_ADDR(upper));
    if (!valid_nonleaf_pte(middle[PDX0(va)]))
    {
        goto out;
    }

    pte_t *ptep = get_pte(mm->pgdir, va, 0);
    if (ptep == NULL)
    {
        goto out;
    }
    pte_t old_pte = *ptep;
    const pte_t required = PTE_V | PTE_U | PTE_R | PTE_COW;
    uintptr_t ppn = old_pte >> PTE_PPN_SHIFT;
    if ((old_pte & required) != required || (old_pte & PTE_W) ||
        ppn < nbase || ppn >= npage)
    {
        goto out;
    }

    struct Page *old_page = pte2page(old_pte);
    int refs = page_ref(old_page);
    if (refs <= 0)
    {
        ret = -E_INVAL;
        goto out;
    }

    uint32_t perm = old_pte & ((1UL << PTE_PPN_SHIFT) - 1);
    perm = (perm | PTE_W) & ~PTE_COW;
    if (refs == 1)
    {
        ret = page_insert(mm->pgdir, old_page, va, perm);
        goto out;
    }

    struct Page *new_page = alloc_page();
    if (new_page == NULL)
    {
        ret = -E_NO_MEM;
        goto out;
    }
    memcpy(page2kva(new_page), page2kva(old_page), PGSIZE);
    ret = page_insert(mm->pgdir, new_page, va, perm);
    if (ret != 0)
    {
        free_page(new_page);
    }
    else if (perm & PTE_X)
    {
        // fence.i instruction encoding for toolchains without zifencei enabled.
        asm volatile(".word 0x0000100f" ::: "memory");
    }

out:
    local_intr_restore(intr_flag);
    return ret;
}

static bool
user_copy_context_valid(struct mm_struct *mm)
{
    if (current == NULL || mm == NULL || current->mm != mm ||
        mm->pgdir == NULL)
    {
        return 0;
    }

    uintptr_t root_va = (uintptr_t)mm->pgdir;
    if (root_va < KERNBASE || root_va >= KERNTOP || PGOFF(root_va) != 0)
    {
        return 0;
    }

    uintptr_t root_pa = PADDR(mm->pgdir);
    ppn_t root_ppn = PPN(root_pa);
    uintptr_t satp_value = read_csr(satp);
    return current->pgdir == root_pa &&
           root_ppn >= nbase && root_ppn < npage &&
           (satp_value & SATP64_MODE) ==
               ((uintptr_t)SATP_MODE_SV39 << 60) &&
           (satp_value & SATP64_PPN) == root_ppn &&
           (read_csr(sstatus) & SSTATUS_SUM) != 0;
}

static bool
user_pages_ready(struct mm_struct *mm, uintptr_t start, size_t len,
                 bool resolve_write, bool *touches_exec)
{
    const pte_t user_read = PTE_V | PTE_U | PTE_R;
    const pte_t access_mask =
        user_read | (resolve_write ? (PTE_W | PTE_COW) : 0);
    const pte_t required = user_read | (resolve_write ? PTE_W : 0);
    uintptr_t end = start + len;

    if (touches_exec != NULL)
    {
        *touches_exec = 0;
    }

    for (uintptr_t addr = start; addr < end;)
    {
        uintptr_t page_va = ROUNDDOWN(addr, PGSIZE);
        pde_t upper_entry = mm->pgdir[PDX1(page_va)];
        if (!valid_nonleaf_pte(upper_entry))
        {
            return 0;
        }
        pde_t *middle = KADDR(PDE_ADDR(upper_entry));
        if (!valid_nonleaf_pte(middle[PDX0(page_va)]))
        {
            return 0;
        }
        pte_t *ptep = get_pte(mm->pgdir, page_va, 0);
        if (ptep == NULL)
        {
            return 0;
        }

        pte_t leaf = *ptep;
        ppn_t ppn = leaf >> PTE_PPN_SHIFT;
        if (resolve_write && (leaf & PTE_COW))
        {
            if ((leaf & access_mask) != (user_read | PTE_COW) ||
                ppn < nbase || ppn >= npage)
            {
                return 0;
            }
            if (do_pgfault(mm, CAUSE_STORE_PAGE_FAULT, addr) != 0)
            {
                return 0;
            }
            leaf = *ptep;
            ppn = leaf >> PTE_PPN_SHIFT;
        }

        if ((leaf & access_mask) != required ||
            ppn < nbase || ppn >= npage)
        {
            return 0;
        }
        if (touches_exec != NULL && (leaf & PTE_X))
        {
            *touches_exec = 1;
        }
        addr = page_va + PGSIZE;
    }
    return 1;
}

bool copy_from_user(struct mm_struct *mm, void *dst, const void *src, size_t len, bool writable)
{
    uintptr_t start = (uintptr_t)src;
    uintptr_t lower = mm == NULL ? KERNBASE : USERBASE;
    uintptr_t upper = mm == NULL ? KERNTOP : USERTOP;
    if (dst == NULL || src == NULL || len == 0 ||
        start < lower || start >= upper || len > upper - start)
    {
        return 0;
    }

    if (mm == NULL)
    {
        if (!user_mem_check(NULL, start, len, writable))
        {
            return 0;
        }
        memcpy(dst, src, len);
        return 1;
    }

    bool intr_flag, success = 0;
    local_intr_save(intr_flag);
    if (!user_copy_context_valid(mm) ||
        !user_mem_check(mm, start, len, writable) ||
        !user_pages_ready(mm, start, len, 0, NULL))
    {
        goto out;
    }
    memcpy(dst, src, len);
    success = 1;

out:
    local_intr_restore(intr_flag);
    return success;
}

bool copy_to_user(struct mm_struct *mm, void *dst, const void *src, size_t len)
{
    uintptr_t start = (uintptr_t)dst;
    uintptr_t lower = mm == NULL ? KERNBASE : USERBASE;
    uintptr_t upper = mm == NULL ? KERNTOP : USERTOP;
    if (dst == NULL || src == NULL || len == 0 ||
        start < lower || start >= upper || len > upper - start)
    {
        return 0;
    }

    if (mm == NULL)
    {
        if (!user_mem_check(NULL, start, len, 1))
        {
            return 0;
        }
        memcpy(dst, src, len);
        return 1;
    }

    bool intr_flag, touches_exec = 0, success = 0;
    local_intr_save(intr_flag);
    if (!user_copy_context_valid(mm) ||
        !user_mem_check(mm, start, len, 1) ||
        !user_pages_ready(mm, start, len, 1, &touches_exec))
    {
        goto out;
    }

    memcpy(dst, src, len);
    if (touches_exec)
    {
        // fence.i instruction encoding for toolchains without zifencei enabled.
        asm volatile(".word 0x0000100f" ::: "memory");
    }
    success = 1;

out:
    local_intr_restore(intr_flag);
    return success;
}

// vmm_init - initialize virtual memory management
//          - now just call check_vmm to check correctness of vmm
void vmm_init(void)
{
    check_vmm();
}

// check_vmm - check correctness of vmm
static void
check_vmm(void)
{
    // size_t nr_free_pages_store = nr_free_pages();

    check_vma_struct();
    // check_pgfault();

    cprintf("check_vmm() succeeded.\n");
}

static void
check_vma_struct(void)
{
    // size_t nr_free_pages_store = nr_free_pages();

    struct mm_struct *mm = mm_create();
    assert(mm != NULL);

    int step1 = 10, step2 = step1 * 10;

    int i;
    for (i = step1; i >= 1; i--)
    {
        struct vma_struct *vma = vma_create(i * 5, i * 5 + 2, 0);
        assert(vma != NULL);
        insert_vma_struct(mm, vma);
    }

    for (i = step1 + 1; i <= step2; i++)
    {
        struct vma_struct *vma = vma_create(i * 5, i * 5 + 2, 0);
        assert(vma != NULL);
        insert_vma_struct(mm, vma);
    }

    list_entry_t *le = list_next(&(mm->mmap_list));

    for (i = 1; i <= step2; i++)
    {
        assert(le != &(mm->mmap_list));
        struct vma_struct *mmap = le2vma(le, list_link);
        assert(mmap->vm_start == i * 5 && mmap->vm_end == i * 5 + 2);
        le = list_next(le);
    }

    for (i = 5; i <= 5 * step2; i += 5)
    {
        struct vma_struct *vma1 = find_vma(mm, i);
        assert(vma1 != NULL);
        struct vma_struct *vma2 = find_vma(mm, i + 1);
        assert(vma2 != NULL);
        struct vma_struct *vma3 = find_vma(mm, i + 2);
        assert(vma3 == NULL);
        struct vma_struct *vma4 = find_vma(mm, i + 3);
        assert(vma4 == NULL);
        struct vma_struct *vma5 = find_vma(mm, i + 4);
        assert(vma5 == NULL);

        assert(vma1->vm_start == i && vma1->vm_end == i + 2);
        assert(vma2->vm_start == i && vma2->vm_end == i + 2);
    }

    for (i = 4; i >= 0; i--)
    {
        struct vma_struct *vma_below_5 = find_vma(mm, i);
        if (vma_below_5 != NULL)
        {
            cprintf("vma_below_5: i %x, start %x, end %x\n", i, vma_below_5->vm_start, vma_below_5->vm_end);
        }
        assert(vma_below_5 == NULL);
    }

    mm_destroy(mm);

    cprintf("check_vma_struct() succeeded!\n");
}
bool user_mem_check(struct mm_struct *mm, uintptr_t addr, size_t len, bool write)
{
    if (mm != NULL)
    {
        if (!USER_ACCESS(addr, addr + len))
        {
            return 0;
        }
        struct vma_struct *vma;
        uintptr_t start = addr, end = addr + len;
        while (start < end)
        {
            if ((vma = find_vma(mm, start)) == NULL || start < vma->vm_start)
            {
                return 0;
            }
            if (!(vma->vm_flags & ((write) ? VM_WRITE : VM_READ)))
            {
                return 0;
            }
            if (write && (vma->vm_flags & VM_STACK))
            {
                if (start < vma->vm_start + PGSIZE)
                { // check stack start & size
                    return 0;
                }
            }
            start = vma->vm_end;
        }
        return 1;
    }
    return KERN_ACCESS(addr, addr + len);
}
