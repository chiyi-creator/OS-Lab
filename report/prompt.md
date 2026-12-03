# Lab5 Prompt 汇总
## 2413669 张懿鸾 （A）
# 在 Lab5 中恢复 Lab2 物理内存管理

> **本轮修正范围**
>
> 暂不提交
>
> 只修改已经实现的 sys_pgdir / print_pgdir，不扩展其他 Lab5 模块。
>
> 请基于当前工作区的修改进行修正，不要重新实现整个功能。
>
> **1. 修正高半区地址**
>
> - `canonical_sv39()` 当前已经定义，但 `print_pgdir_level()` 没有调用它。
> - 在每一级页表计算虚拟地址后，正确执行规范化。
> - 建议使用位掩码和符号位进行规范化，避免依赖有符号负数右移的实现行为。
> - 确保递归时传递的是规范化后的地址。
> - 检查高半区最高 1 GiB 映射的闭区间结束地址。
>
> **2. 修正物理页表地址检查**
>
> - 对 `next_pa` 检查 `PPN(next_pa) >= nbase && PPN(next_pa) < npage`。
> - 对 `current->pgdir` 使用相同检查。
> - 不要仅依赖 `KADDR()` 自身完成物理地址合法性检查。
> - 不要对非法物理地址执行解引用。
>
> **3. 核实当前页表选择**
>
> - 检查 `proc.h`、`vmm.h` 和 `proc.c`。
> - `proc->pgdir` 是物理地址，`mm->pgdir` 是内核虚拟地址。
> - `proc_run()` 通过 `proc->pgdir` 更新 satp，因此它是实际硬件使用的页表根地址。
> - 优先根据 `current->pgdir` 获取当前页表。
> - 当 `current->mm != NULL` 且 `current->mm->pgdir != NULL` 时，检查 `PADDR(current->mm->pgdir) == current->pgdir`。
> - 如果不一致，不要静默选择另一套页表，应报告页表根不一致。
> - 当前进程存在但页表根无效时，不要静默回退到 `boot_pgdir_va`，避免打印错误的页表。
>
> **4. 其他约束**
>
> - 不修改 `proc.c`、`proc.h`、`vmm.c`。
> - 不修改系统调用 ABI。
> - 不修改用户态接口。
> - 不修改其他已经完成的系统调用。
> - 遵守 `2413669` 注释约定。
> - 不执行完整构建、QEMU 或回归测试，由我自行执行。
> - 完成后检查 Diff 和 `git diff --check`。
>
> **5. 输出**
>
> 说明修改了哪些位置，并特别解释：
>
> - 高半区地址如何规范化。
> - 物理页号如何验证。
> - 为什么 `current->pgdir` 是当前实际页表根地址。
> - 当前 `mm->pgdir` 与 `current->pgdir` 的关系如何验证。

<details><summary>6 previous messages</summary>

> 我会只修正 `print_pgdir()` 的 Sv39 地址规范化、物理页表根校验和当前页表选择。页表仍以 `current->pgdir` 对应的硬件 satp 根为准，并在 `mm->pgdir` 存在时用 `PADDR()` 交叉验证，不做静默回退。
>
> <details><summary>Explored 4 files, ran a command</summary>
>
> - Ran `git status -sb`
>
> <details><summary>Explored 4 files</summary>
>
> - Read `./code/kern/mm/pmm.c`
> - Read `./code/kern/process/proc.h`
> - Read `./code/kern/mm/vmm.h`
> - Read `./code/kern/process/proc.c`
>
> </details>
>
> </details>
>
> 修正方案：使用 Sv39 39 位掩码和 bit 38 符号位扩展，完全消除有符号右移依赖；每一级生成 `va` 后立即规范化。物理页表地址统一要求页对齐且 PPN 位于 `nbase..npage-1`。当前进程存在时只使用其硬件 satp 根，非法或与 `mm->pgdir` 不一致时直接报告并停止。
>
> <details><summary>Edited a file, ran a command</summary>
>
> - Wrote `./code/kern/mm/pmm.c` (+48 -18)
> - Ran `make -C code obj/kern/mm/pmm.o`
>
> </details>
>
> 修正已编译通过。当前页表选择现在严格以 `current->pgdir` 为 satp 根；仅当 `mm->pgdir` 存在时才做 `PADDR()` 一致性校验。不存在“当前进程根无效则改用 boot 页表”的静默回退，只有在 `current == NULL` 的启动阶段才使用 boot 根。
>
> <details><summary>Ran 8 commands</summary>
>
> - Ran `git diff --check`
> - Ran `git diff --stat; git status -sb`
> - Ran `git diff -- code/kern/mm/pmm.c | sed -n '1,300p'`
> - Ran `riscv64-unknown-elf-nm code/obj/kern/mm/pmm.o | rg "print_pgdir$|print_pgdir_level$"`
> - Ran `make -C code clean`
> - Ran `git diff --check`
> - Ran `git status -sb`
> - Ran `test ! -e code/obj && test ! -e code/bin`
>
> </details>
</details>

## 修改位置

本轮只修改了 [pmm.c](./code/kern/mm/pmm.c:628)：

- 重写 `canonical_sv39()` 的规范化方式。
- 在每次计算虚拟地址后调用 `canonical_sv39()`。
- 增加统一的物理页表地址验证函数。
- 修正递归下钻前的 `next_pa` 检查。
- 重写 `print_pgdir()` 的当前页表选择及一致性验证。
- 保持高半区最高 1 GiB 映射的闭区间结束地址计算。

`syscall.c` 中上一轮已实现的 `sys_pgdir()` 本轮未再修改。

## 1. 高半区地址规范化

修改后的实现：

```c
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
```

Sv39 使用低 39 位虚拟地址：

- `mask = 2^39 - 1` 提取有效低 39 位。
- `sign = 2^38` 是 Sv39 的符号位。
- 如果 bit 38 为 1，说明处于高半区，将 bit 39–63 全部置 1。
- 如果 bit 38 为 0，说明处于低半区，将 bit 39–63 保持为 0。

该实现只进行无符号位运算，不依赖有符号负数右移的实现行为。

每一级页表计算索引地址后立即规范化：

```c
uintptr_t va = canonical_sv39(
    base | ((uintptr_t)i << (PTXSHIFT + level * 9)));
```

递归时传入的也是已经规范化的 `va`：

```c
print_pgdir_level((pde_t *)KADDR(next_pa), level - 1, va);
```

最高 1 GiB 内核映射现在会正确输出为：

```text
va [0xffffffc000000000, 0xffffffffffffffff]
```

这里使用闭区间：

```c
uintptr_t end = va + size - 1;
```

避免独占上界 `va + size` 在最高 1 GiB 映射处回绕为 0。

## 2. 物理页表地址验证

新增统一检查：

```c
static bool valid_page_table_pa(uintptr_t pa)
{
    ppn_t ppn = PPN(pa);
    return PGOFF(pa) == 0 && ppn >= nbase && ppn < npage;
}
```

要求：

- 物理地址页对齐。
- `PPN(pa) >= nbase`。
- `PPN(pa) < npage`。

下一层页表项：

```c
uintptr_t next_pa = PTE_ADDR(entry);
if (!valid_page_table_pa(next_pa))
{
    cprintf("  invalid page table entry at 0x%016lx\n",
            (unsigned long)va);
    continue;
}
```

非法地址不会被 `KADDR()` 或解引用。

当前进程页表根和启动页表根也使用相同检查：

- `current->pgdir`
- `boot_pgdir_pa`

不再只依赖 `KADDR()` 内部的 PPN 检查。

## 3. 当前实际页表根

根据当前代码确认：

- `struct proc_struct.pgdir` 是物理地址：

```c
uintptr_t pgdir;
```

- `struct mm_struct.pgdir` 是内核虚拟地址：

```c
pde_t *pgdir;
```

- `setup_pgdir()` 通过 `page2kva()` 将新页表页面转成内核虚拟地址后存入 `mm->pgdir`。
- `proc_run()` 使用 `proc->pgdir` 更新 `satp`：

```c
write_csr(satp, 0x8000000000000000UL |
                     (proc->pgdir >> RISCV_PGSHIFT));
```

因此 `current->pgdir` 才对应硬件 satp 实际使用的页表根地址。

`print_pgdir()` 现在优先且直接使用：

```c
root_pa = current->pgdir;
```

最终遍历：

```c
pgdir = (pde_t *)KADDR(root_pa);
```

不再因为 `boot_pgdir_va` 是全局变量而优先选择它。

## 4. mm->pgdir 与 current->pgdir 的一致性

当下面两个条件同时成立时：

```c
current->mm != NULL && current->mm->pgdir != NULL
```

先确保 `mm->pgdir` 是内核虚拟地址：

```c
uintptr_t mm_pgdir_va = (uintptr_t)current->mm->pgdir;
if (mm_pgdir_va < KERNBASE)
{
    cprintf("print_pgdir: invalid mm pgdir ...");
    return;
}
```

随后转换成物理地址：

```c
uintptr_t mm_pgdir_pa = PADDR(current->mm->pgdir);
```

再与硬件根地址比较：

```c
if (mm_pgdir_pa != root_pa)
{
    cprintf("print_pgdir: pgdir mismatch satp=... mm=...");
    return;
}
```

如果两套页表根不一致，函数直接报告错误并停止，不会静默选择其中一套。

当前进程存在但 `current->pgdir` 无效时，同样直接报告错误，不再回退到 `boot_pgdir_va`。只有在 `current == NULL` 的早期启动阶段，才使用 `boot_pgdir_pa`。

## 5. 静态检查结果

目标文件编译通过：

```text
$ make -C code obj/kern/mm/pmm.o
+ cc kern/mm/pmm.c
```

无本次修改引入的警告。

符号检查：

```text
T print_pgdir
t print_pgdir_level
```

Diff 检查：

```text
$ git diff --check
（无输出）

$ git status -sb
## lab5
 M code/kern/mm/pmm.c
 M code/kern/syscall/syscall.c
```

其中 `syscall.c` 是上一轮 `sys_pgdir` 工作的现有修改，本轮未继续修改。

按照要求，未执行完整构建、QEMU 或回归测试，构建产物已清理。

> # Lab5：实现 do_yield()
>
> ## 一、任务背景
>
> 当前项目为 OS-Lab 仓库的 `lab5` 分支。
>
> 本人的负责范围：
>
> - 模块一：用户态系统调用功能（已经完成）。
> - 模块四：仅负责 `do_yield()`。
> - Challenge：后续负责 COW 缺页异常入口、用户态 COW 测试程序及设计报告。
>
> 本轮只实现 `do_yield()`，不实现 `do_exit()`、`do_kill()` 或其他成员负责的功能。
>
> ## 二、现有代码基础
>
> 已经实现：
>
> - `proc_struct.need_resched`
> - `schedule()`
> - `wakeup_proc()`
> - `proc_run()`
> - `switch_to()`
> - `cpu_idle()`
> - `trap()` 中用户态 Trap 返回前的 `need_resched` 检查
> - 用户态 `sys_yield()` 封装
> - 内核态 `sys_yield()` 适配函数，调用 `do_yield()`
>
> `proc.h` 已经声明：
> ```cpp
> int do_yield(void);
> ```
>
> 需要先检查当前仓库，确认 `do_yield()` 是否已有定义，避免重复实现。
>
> ## 三、实现要求
>
> 在 `kern/process/proc.c` 中实现 `do_yield()`。
>
> 实现前必须阅读：
>
> - `kern/process/proc.c`
> - `kern/process/proc.h`
> - `kern/schedule/sched.c`
> - `kern/trap/trap.c`
> - `kern/syscall/syscall.c`
>
> 重点理解：
>
> 1. `current->need_resched` 的作用。
> 2. `schedule()` 如何清除 `need_resched`。
> 3. `schedule()` 如何选择下一个 PROC_RUNNABLE 进程。
> 4. `trap()` 如何在用户态 Trap 处理结束后检查 `need_resched`。
> 5. `sys_yield()` 到 `do_yield()` 的调用关系。
>
> 实现应遵循以下原则：
>
> 1. 检查 `current` 的有效性，按照项目现有错误处理风格处理异常情况。
> 2. 将当前进程的 `need_resched` 设置为 1。
> 3. 正常情况下返回 0。
> 4. 不直接调用 `schedule()`、`proc_run()` 或 `switch_to()`。
> 5. 不将当前进程设置为 PROC_SLEEPING 或 PROC_ZOMBIE。
> 6. 不修改进程的父子关系、等待状态、退出标志和内存管理结构。
> 7. 不重复实现调度器已经具备的进程选择逻辑。
> 8. 根据实际 Trap 调用上下文判断是否需要临界区保护，不要机械增加不必要的中断开关。
>
> ## 四、代码规范
>
> - 只修改完成本任务必要的文件。
> - 如果修改已有 TODO 注释，将其替换为以 `2413669(Lab5)` 开头的简短注释。
> - 新增代码时添加不超过三行的学号注释。
> - 保持已有函数接口和代码风格。
> - 不修改其他成员负责的函数。
>
> ## 五、检查要求
>
> 不执行：
>
> - 完整 make 构建
> - O0/O1/O2 测试
> - QEMU 测试
> - 完整回归测试
>
> 由我自行完成后续构建和运行测试。
>
> 本轮允许：
>
> - 查看相关源代码。
> - 检查函数调用关系。
> - 检查修改后的 Diff。
> - 执行 `git diff --check`。
> - 检查修改文件清单。
>
> ## 六、完成后报告
>
> 请提供：
>
> 1. 修改文件清单。
> 2. `do_yield()` 完整实现。
> 3. `do_yield()` 为什么只需要设置 `need_resched`。
> 4. 为什么不能在 `do_yield()` 中直接调用 `schedule()`。
> 5. `schedule()` 如何处理该请求。
> 6. 是否需要中断保护，以及依据。
> 7. Diff 和工作区状态。
>
> 不要提交 Git，不要修改其他模块。

<details><summary>4 previous messages</summary>

> 我会先确认 `do_yield()` 是否已有定义，并核对当前 `trap()`、`schedule()` 和 `sys_yield()` 的调用约定。若确认缺失，只会在 `proc.c` 增加该函数，设置 `need_resched` 后返回，不直接参与调度。
>
> <details><summary>Explored 3 files, 2 searches, ran 2 commands</summary>
>
> - Ran `git status -sb`
>
> <details><summary>Explored 3 files, a search</summary>
>
> - Searched for `do_yield|need_resched|schedule\(|sys_yield` in `proc.c`
> - Read `./code/kern/process/proc.c`
> - Read `./code/kern/schedule/sched.c`
> - Read `./code/kern/trap/trap.c`
>
> </details>
>
> - Ran `git log --all --oneline -S'do_yield' -- code/kern/process/proc.c code/kern/process/proc.h | sed -n '1,80p'`
>
> <details><summary>Explored a search</summary>
>
> - Searched for `current == NULL|current != NULL|E_BAD_PROC|E_INVAL` in `process`
>
> </details>
>
> </details>
>
> 确认 `do_yield()` 目前只有声明，没有定义。实现将放在 `cpu_idle()` 之后：仅检查 `current` 并设置其 `need_resched`。该写入发生在系统调用 Trap 上下文、单 CPU 调度请求路径中，不需要额外关中断；实际切换由现有 Trap 返回逻辑执行。
>
> <details><summary>Edited a file, explored a search, ran 3 commands</summary>
>
> - Wrote `./code/kern/process/proc.c` (+12 -0)
>
> - Ran `git diff --check`
>
> - Ran `git diff --stat; git status -sb`
>
> - Ran `git diff -- code/kern/process/proc.c`
>
> <details><summary>Explored a search</summary>
>
> - Searched for `do_yield` in `proc.c`
>
> </details>
>
> </details>
</details>

## 1. 修改文件清单

仅修改：

- [proc.c](./code/kern/process/proc.c:517)

新增 `do_yield()` 实现。

未修改：

- `proc.h`
- `sched.c`
- `trap.c`
- `syscall.c`
- 其他进程管理函数

## 2. do_yield 完整实现

```c
// 2413669(Lab5): defer yielding to the Trap return scheduling path.
int
do_yield(void)
{
    if (current == NULL)
    {
        return -E_BAD_PROC;
    }
    current->need_resched = 1;
    return 0;
}
```

`current == NULL` 表示没有有效当前进程，因此返回现有的 `-E_BAD_PROC`，不进行空指针解引用。

## 3. 为什么只需要设置 need_resched

`do_yield()` 的职责是“请求调度”，而不是“立即执行调度”。

当前调用链为：

```text
用户态 sys_yield
  -> ecall
  -> trap()
  -> exception_handler()
  -> syscall()
  -> sys_yield()
  -> do_yield()
```

`do_yield()` 设置：

```c
current->need_resched = 1;
```

之后正常返回到 `syscall()` 和 `trap()`。`trap()` 在当前是用户态 Trap 时会检查：

```c
if (current->need_resched)
{
    schedule();
}
```

这样调度发生在 Trap 处理完成、上下文和 `current->tf` 状态处理完毕后，符合现有调度设计。

`do_yield()` 不改变进程状态：

- 不设置 `PROC_SLEEPING`
- 不设置 `PROC_ZOMBIE`
- 不修改父子关系
- 不修改 `wait_state`
- 不修改退出标志
- 不修改内存管理结构

当前进程仍然保持 `PROC_RUNNABLE`，只是主动请求重新参与调度。

## 4. 为什么不能在 do_yield 中直接调用 schedule

`do_yield()` 位于系统调用适配层调用的进程函数中。直接调用 `schedule()` 会：

- 绕过 Trap 层统一的调度检查位置。
- 在系统调用适配层内提前发生上下文切换。
- 使 `sys_yield()` 的返回路径与 `need_resched` 设计不一致。
- 重复调度器已经完成的职责。

现有设计明确将“请求调度”和“执行调度”分开：

- `do_yield()`：设置请求。
- Trap 返回路径：检查请求。
- `schedule()`：选择下一个进程。
- `proc_run()` / `switch_to()`：执行切换。

## 5. schedule 如何处理该请求

用户态系统调用返回时，`trap()` 执行：

```c
if (current->need_resched)
{
    schedule();
}
```

`schedule()` 会：

1. 保存中断状态。
2. 清除当前进程的 `need_resched`。
3. 从进程链表中寻找下一个 `PROC_RUNNABLE` 进程。
4. 如果没有可运行进程，选择 `idleproc`。
5. 增加目标进程的 `runs`。
6. 目标进程不同时，调用 `proc_run()`。
7. `proc_run()` 更新页表根并通过 `switch_to()` 切换上下文。

因此 `do_yield()` 只需要设置标志，后续流程完全复用现有调度器。

## 6. 是否需要中断保护

不需要在 `do_yield()` 中额外关闭中断。

依据：

- `do_yield()` 只写一个 `volatile bool`，没有多步共享状态操作。
- 用户态系统调用本身通过 Trap 进入内核，硬件在进入 Supervisor Trap 时会清除 `SIE`。
- 真正的调度由 `schedule()` 在 `local_intr_save()` 保护下执行。
- 当前为单核调度路径，没有需要额外保护的并发链表或复合状态更新。

因此增加中断开关不会提高该标志写入的正确性，反而会扩大与现有 Trap/调度临界区的嵌套。

## 7. Diff 和工作区状态

```text
$ git diff --stat
 code/kern/process/proc.c | 12 ++++++++++++
 1 file changed, 12 insertions(+)

$ git diff --check
（无输出）

$ git status -sb
## lab5
 M code/kern/process/proc.c
```

按照要求，没有执行完整构建、优化级别测试、QEMU 或回归测试，也没有暂存或提交 Git。

> # Lab5 Challenge：接入 COW Store Page Fault 异常处理入口
>
> 请在当前 OS-Lab 仓库的 `lab5` 分支上，完成 COW 写时复制机制的缺页异常入口接入。
>
> ## 一、开发前检查
>
> 首先检查：
>
> - 当前 Git 分支和工作区状态。
> - `code/kern/trap/trap.c`
> - `code/kern/trap/trap.h`
> - `code/kern/trap/trapentry.S`
> - `code/kern/mm/vmm.h`
> - `code/kern/mm/vmm.c`
> - `code/libs/riscv.h`
>
> 以当前仓库代码为准，不要假设其他版本的 uCore 实现与本项目一致。
>
> ## 二、开发目标
>
> 当用户进程写入一个暂时只读的 COW 页面时：
>
> 1. RISC-V 触发 Store/AMO Page Fault。
> 2. `trapentry.S` 保存异常现场。
> 3. `exception_handler()` 识别 `CAUSE_STORE_PAGE_FAULT`。
> 4. 检查当前 Trap 是否来自用户态，且当前进程存在有效的 `mm`。
> 5. 调用：
> ```rust
> do_pgfault(current->mm, tf->cause, tf->tval);
> ```
>
> 6. 缺页处理成功后返回 Trap，恢复上下文并重新执行原来的写指令。
>
> ## 三、具体修改要求
>
> ### 1. 修改 vmm.h
>
> 如果当前不存在 `do_pgfault()` 声明，增加：
> ```cpp
> int do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr);
> ```
>
> 不要重复声明。
>
> ### 2. 修改 trap.c
>
> 在 `exception_handler()` 中增加：
> ```objectivec
> case CAUSE_STORE_PAGE_FAULT:
> ```
>
> 具体要求：
>
> - 使用现有 `CAUSE_STORE_PAGE_FAULT` 常量，不重复定义。
> - 使用 `trap_in_kernel(tf)` 判断异常是否来自内核态。
> - 检查 `current != NULL`。
> - 检查 `current->mm != NULL`。
> - 满足用户态缺页处理条件后，调用 `do_pgfault()`。
> - `do_pgfault()` 返回 0 时，直接返回异常处理函数。
> - 不得修改 `tf->epc`，因为缺页修复后需要重新执行原来的 Store 指令。
> - 如果是内核态缺页、没有有效进程地址空间，或者 `do_pgfault()` 返回错误，应输出必要诊断信息及 TrapFrame，并采用明确的失败处理，不能简单返回后重复触发同一异常。
>
> 当前退出机制尚未完整实现，不要擅自引入新的进程终止流程。
>
> ### 3. 保持现有异常处理逻辑
>
> 不得破坏：
>
> - `CAUSE_USER_ECALL` 的系统调用处理。
> - `CAUSE_ILLEGAL_INSTRUCTION` 的处理。
> - `CAUSE_BREAKPOINT` 的处理。
> - 原有 TrapFrame 保存与恢复机制。
> - `trap()` 中现有调度检查。
>
> 注意：Store Page Fault 成功处理后不能执行通用的指令长度递增逻辑。
>
> ## 四、开发范围限制
>
> 本次只负责异常入口接入。
>
> 不要：
>
> - 实现 `do_pgfault()` 内部算法。
> - 修改 `copy_range()`。
> - 修改 `page_insert()`、`page_remove()`。
> - 修改物理页面引用计数逻辑。
> - 修改 `do_fork()` 或 `copy_mm()`。
> - 修改 `trapentry.S`。
> - 添加临时空函数或伪造 `do_pgfault()` 实现。
> - 修改其他成员负责的代码。
>
> 如果发现 `do_pgfault()` 尚未由其他模块实现，请将其作为待合并依赖明确报告，不要自行补桩。
>
> ## 五、代码注释规范
>
> 新增代码注释遵循：
> ```
> // 2413669(Lab5): ...
> ```
>
> 简短说明代码的功能，不超过三行。
>
> ## 六、完成后的审查
>
> 完成后报告：
>
> 1. 修改文件清单。
> 2. `exception_handler()` 新增分支的执行流程。
> 3. `tf->cause`、`tf->tval`、`tf->epc` 分别如何使用。
> 4. 为什么处理成功后不能增加 `tf->epc`。
> 5. 为什么必须区分用户态和内核态缺页。
> 6. `do_pgfault()` 尚未实现时的链接依赖。
> 7. 完整 Git diff。
> 8. `git diff --check` 结果。
>
> 本次不要求执行完整构建、QEMU、O0/O1/O2 或回归测试，由我后续自行运行。
>
> 不要暂存或提交 Git。

<details><summary>6 previous messages</summary>

> 我会只增加 `do_pgfault()` 声明和 Store Page Fault 异常分支。成功时保持 EPC 不变并直接返回；失败路径先打印 TrapFrame 和原因，再通过 panic 明确停止，避免简单返回后重复触发同一异常，也不引入尚未完成的进程退出流程。
>
> <details><summary>Explored 2 files, a search, ran a command</summary>
>
> - Ran `git status -sb`
>
> <details><summary>Explored 2 files, a search</summary>
>
> - Read `./code/kern/trap/trap.c`
> - Read `./code/kern/mm/vmm.h`
> - Searched for `do_pgfault|STORE_PAGE_FAULT|CAUSE_STORE_PAGE_FAULT|print_trapframe|trap_in_kernel` in `kern`
>
> </details>
>
> </details>
>
> 已确认 `do_pgfault()` 当前只在 VMM 注释中出现，没有声明或实现。将补充唯一声明，并在 Store Page Fault 分支中严格区分用户/内核、验证 `current->mm`，成功不推进 EPC，失败打印现场后 panic，避免重复陷入。
>
> <details><summary>Edited 2 files</summary>
>
> - Wrote `./code/kern/mm/vmm.h` (+2 -0)
> - Wrote `./code/kern/trap/trap.c` (+24 -0)
>
> </details>
>
> Store Page Fault 分支已接入，成功路径直接返回且不改 `sepc`。失败路径会输出原因和 TrapFrame 后 panic，明确避免重复执行同一 Store；没有引入进程退出逻辑。现在只编译 `trap.o` 验证声明与分支，不执行完整链接。
>
> <details><summary>Ran 8 commands</summary>
>
> - Ran `make -C code obj/kern/trap/trap.o`
> - Ran `riscv64-unknown-elf-nm -u code/obj/kern/trap/trap.o`
> - Ran `git diff --check; git diff --stat; git status -sb`
> - Ran `git diff -- code/kern/trap/trap.c code/kern/mm/vmm.h`
> - Ran `make -C code clean`
> - Ran `git diff --check`
> - Ran `git status -sb`
> - Ran `test ! -e code/obj && test ! -e code/bin`
>
> </details>
</details>

## 1. 修改文件清单

1. [vmm.h](./code/kern/mm/vmm.h:51)

   增加 `do_pgfault()` 声明，避免 `trap.c` 隐式调用。当前 VMM 所有者尚未实现该函数。

2. [trap.c](./code/kern/trap/trap.c:186)

   在 `exception_handler()` 中增加 `CAUSE_STORE_PAGE_FAULT` 分支。

没有修改：

- `trapentry.S`
- `trap()` 调度逻辑
- `do_pgfault()` 实现
- `copy_range()`、`page_insert()`、`page_remove()`
- 引用计数、COW 算法、`do_fork()` 或 `copy_mm()`

## 2. Store Page Fault 分支执行流程

```text
Store/AMO Page Fault
  -> stvec
  -> __alltraps / SAVE_ALL
  -> trap()
  -> trap_dispatch()
  -> exception_handler()
  -> CAUSE_STORE_PAGE_FAULT
  -> 检查 trap_in_kernel()
  -> 检查 current / current->mm
  -> do_pgfault(current->mm, tf->cause, tf->tval)
  -> 成功：直接返回 exception_handler()
  -> RESTORE_ALL
  -> sret
  -> 重新执行原来的 Store 指令
```

成功路径：

```c
if (do_pgfault(current->mm, (uint32_t)tf->cause, tf->tval) != 0)
{
    ...
}
return;
```

`do_pgfault()` 返回 0 后立即返回，不进入后续非法指令/断点使用的指令长度递增代码。

失败路径统一执行：

1. `cprintf()` 输出失败原因。
2. `print_trapframe()` 输出完整异常现场。
3. `panic()` 明确停止执行。

没有引入新的进程终止或退出逻辑。

## 3. tf->cause、tf->tval、tf->epc 的作用

- `tf->cause`：保存 `scause`，本分支用于确认当前异常为 `CAUSE_STORE_PAGE_FAULT`，并作为 `error_code` 传给 `do_pgfault()`。
- `tf->tval`：保存触发缺页的故障虚拟地址，作为 `addr` 传给 `do_pgfault()`。
- `tf->epc`：保存触发缺页的 Store/AMO 指令地址，只用于诊断，不修改。

本次没有使用 RISC-V 中不存在的独立 page-fault error-code CSR；当前接口按要求直接接收 `scause`。

## 4. 为什么成功后不能增加 tf->epc

Store Page Fault 发生时，故障 Store 指令尚未完成。

`do_pgfault()` 成功后：

- COW 页面应已建立可写映射。
- 原 Store 指令需要重新执行。
- `sret` 应返回同一个 `sepc`。

如果增加 `tf->epc`，会跳过原 Store 指令，导致用户程序丢失这次写入。因此成功路径保持 `tf->epc` 不变。

系统调用分支则不同：`ecall` 已完成陷入动作，不需要重新执行，所以 `CAUSE_USER_ECALL` 分支增加 4。

## 5. 为什么必须区分用户态和内核态缺页

`trap_in_kernel(tf)` 根据保存的 `sstatus.SPP` 判断异常来源。

用户态 Store Fault：

- 可以通过 `current->mm` 查询 VMA。
- COW 缺页可以由 `do_pgfault()` 修复。

内核态 Store Fault：

- 不应按用户 COW 缺页处理。
- 直接调用用户 VMM 的 `do_pgfault()` 可能错误解释内核地址或非法访问用户 VMA。
- 因此打印内核态缺页现场并 panic。

同样，当前没有 `current` 或 `current->mm` 时，也不能调用 `do_pgfault()`。

## 6. do_pgfault 尚未实现的链接依赖

`do_pgfault()` 当前只有声明，没有实现。

`trap.o` 符号检查显示：

```text
U do_pgfault
```

这是预期待合并依赖。没有添加临时空函数、桩实现或伪造成功返回。完整链接需要 VMM/COW 负责人提供：

```c
int do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr);
```

## 7. 完整 Git Diff

```diff
diff --git a/code/kern/mm/vmm.h b/code/kern/mm/vmm.h
index 85be2cd..2d2286f 100644
--- a/code/kern/mm/vmm.h
+++ b/code/kern/mm/vmm.h
@@ -48,6 +48,8 @@ struct mm_struct *mm_create(void);
 void mm_destroy(struct mm_struct *mm);

 void vmm_init(void);
+// 2413669(Lab5): COW page-fault dependency implemented by the VMM owner.
+int do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr);
 int mm_map(struct mm_struct *mm, uintptr_t addr, size_t len, uint32_t vm_flags,
            struct vma_struct **vma_store);
 int mm_unmap(struct mm_struct *mm, uintptr_t addr, size_t len);
diff --git a/code/kern/trap/trap.c b/code/kern/trap/trap.c
index 4bb6fa2..edd9c91 100644
--- a/code/kern/trap/trap.c
+++ b/code/kern/trap/trap.c
@@ -183,6 +183,30 @@ void exception_handler(struct trapframe *tf)
         syscall();
         return;

+    case CAUSE_STORE_PAGE_FAULT:
+        // 2413669(Lab5): enter COW handling without advancing the faulting EPC.
+        if (trap_in_kernel(tf))
+        {
+            cprintf("Store page fault in kernel mode at 0x%016lx\n",
+                    (unsigned long)tf->epc);
+            print_trapframe(tf);
+            panic("unhandled kernel store page fault");
+        }
+        if (current == NULL || current->mm == NULL)
+        {
+            cprintf("Store page fault without a user address space\n");
+            print_trapframe(tf);
+            panic("unhandled user store page fault");
+        }
+        if (do_pgfault(current->mm, (uint32_t)tf->cause, tf->tval) != 0)
+        {
+            cprintf("do_pgfault failed for address 0x%016lx\n",
+                    (unsigned long)tf->tval);
+            print_trapframe(tf);
+            panic("store page fault handling failed");
+        }
+        return;
+
     default:
         print_trapframe(tf);
         return;
```

## 8. 静态检查结果

`trap.c` 目标文件编译通过：

```text
$ make -C code obj/kern/trap/trap.o
+ cc kern/trap/trap.c
```

无本次修改引入的编译警告。

Diff 检查：

```text
$ git diff --check
（无输出）

$ git status -sb
## lab5
 M code/kern/mm/vmm.h
 M code/kern/trap/trap.c
```

按照要求，没有执行完整构建、QEMU、优化级别测试或回归测试，也没有暂存或提交 Git。

> # Lab5 Challenge：新增用户态 COW 测试程序
>
> 请在当前 OS-Lab 仓库的 lab5 分支上，新增一个用户态测试程序：
>
> `code/user/cowtest.c`
>
> ## 一、测试目标
>
> 验证 fork 创建子进程后，父子进程共享的可写页面能够通过 Copy-on-Write 实现独立修改。
>
> 本测试需要验证：
>
> 1. 全局数据区的 COW。
> 2. 用户栈页面的 COW。
> 3. 子进程修改数据后，父进程的数据保持不变。
>
> ## 二、测试程序设计
>
> 定义一个全局变量：
> ```cpp
> volatile int cow_global = 100;
> ```
>
> 在 main() 中定义一个局部变量：
> ```cpp
> volatile int cow_stack = 200;
> ```
>
> 执行以下流程：
>
> 1. 打印 fork 前两个变量的值。
> 2. 调用 fork() 创建子进程。
> 3. 子进程：
>    - 检查两个变量的初始值。
>    - 将 cow_global 修改为 300。
>    - 将 cow_stack 修改为 400。
>    - 检查修改后的值。
>    - 打印子进程结果。
>    - 调用 exit(0) 退出。
> 4. 父进程：
>    - 检查 fork 返回的 PID。
>    - 调用 wait() 等待子进程退出。
>    - 检查 cow_global 仍然为 100。
>    - 检查 cow_stack 仍然为 200。
>    - 输出测试成功信息。
>
> 建议使用现有 ulib.h 中的 assert、fork、wait 和 exit，不要自行实现系统调用封装。
>
> 注意使用 volatile，确保变量的读写能够实际发生，避免编译器优化影响测试结果。
>
> ## 三、预期输出
> ```
> COW test: before fork, global=100, stack=200
> Child: global=300, stack=400
> Parent: global=100, stack=200
> cowtest pass!
> ```
>
> 具体输出顺序可以根据实际调度情况有所不同。
>
> ## 四、开发范围限制
>
> 本次只新增 `code/user/cowtest.c`。
>
> 不要修改：
>
> - kern/mm/vmm.c
> - kern/mm/pmm.c
> - kern/process/proc.c
> - kern/trap/trap.c
> - 系统调用实现
> - Makefile
>
> 不要实现 COW 核心算法，也不要添加额外的系统调用。
>
> 注意：当前底层 `copy_mm()`、`do_pgfault()` 和进程退出/等待机制仍存在未完成依赖。因此，本次只负责测试程序的编写，不要求立即运行测试。
>
> ## 五、代码注释规范
>
> 新增代码注释遵循：
> ```
> // 2413669(Lab5): ...
> ```
>
> 简短说明代码用途。
>
> ## 六、完成后的检查
>
> 请报告：
>
> 1. 新增文件及完整代码。
> 2. 每个测试步骤验证的功能。
> 3. 为什么选择全局变量和栈变量。
> 4. 当前运行该测试所依赖的底层功能。
> 5. Git diff 和 git diff --check 结果。
>
> 不要求执行 make、QEMU 或回归测试，不要暂存或提交 Git。

<details><summary>6 previous messages</summary>

> 我会先查看现有用户程序包含方式和输出风格，只新增 `code/user/cowtest.c`。测试将使用 `fork/wait/exit/assert`，分别验证全局数据页和栈页的 COW 隔离。
>
> <details><summary>Explored 5 files, ran a command</summary>
>
> - Ran `git status -sb`
>
> <details><summary>Explored 5 files</summary>
>
> - Read `./code/user/hello.c`
> - Read `./code/user/forktree.c`
> - Read `./code/user/testbss.c`
> - Read `./code/user/libs/ulib.h`
> - Read `./code/user/libs/stdio.c`
>
> </details>
>
> </details>
>
> 现有用户程序使用 `stdio.h`、`ulib.h` 和统一 `exit/fork/wait/assert`。我会只新增 `cowtest.c`，分别用全局变量触发数据页 COW、用局部变量触发栈页 COW，并由父进程在 `wait()` 后验证数据未被共享修改。
>
> <details><summary>Created a file</summary>
>
> - Wrote `./code/user/cowtest.c` (+45 -0)
>
> </details>
>
> 测试程序已新增。按要求未修改 Makefile 或其他文件，也未执行构建。由于新文件尚未跟踪，普通 `git diff` 不会显示它，我会额外使用 `--no-index` 检查其 Diff 和空白错误。
>
> <details><summary>Explored a file, ran 3 commands</summary>
>
> - Ran `git diff --check --no-index /dev/null code/user/cowtest.c`
>
> - Ran `git diff --no-index /dev/null code/user/cowtest.c`
>
> - Ran `git status -sb`
>
> <details><summary>Explored a file</summary>
>
> - Read `./code/user/cowtest.c`
>
> </details>
>
> </details>
</details>

## 1. 新增文件及完整代码

新增 [cowtest.c](./code/user/cowtest.c:1)：

```c
#include <stdio.h>
#include <ulib.h>

// 2413669(Lab5): global writable data used to exercise COW.
volatile int cow_global = 100;

int
main(void)
{
    // 2413669(Lab5): stack-local writable page used to exercise COW.
    volatile int cow_stack = 200;
    int pid;

    cprintf("COW test: before fork, global=%d, stack=%d\n",
            cow_global, cow_stack);

    pid = fork();
    if (pid < 0)
    {
        panic("cowtest: fork failed: %d\n", pid);
    }

    if (pid == 0)
    {
        assert(cow_global == 100);
        assert(cow_stack == 200);

        cow_global = 300;
        cow_stack = 400;

        assert(cow_global == 300);
        assert(cow_stack == 400);
        cprintf("Child: global=%d, stack=%d\n", cow_global, cow_stack);
        exit(0);
    }

    assert(pid > 0);
    assert(wait() == 0);
    assert(cow_global == 100);
    assert(cow_stack == 200);

    cprintf("Parent: global=%d, stack=%d\n", cow_global, cow_stack);
    cprintf("cowtest pass!\n");
    return 0;
}
```

没有修改 Makefile、内核、系统调用或其他用户程序。

## 2. 测试步骤与验证功能

### fork 前

父进程打印两个变量的初始值：

```text
global=100
stack=200
```

### fork 后子进程

子进程检查继承来的初始值，然后分别修改：

- `cow_global`：从 100 改为 300。
- `cow_stack`：从 200 改为 400。

修改后再次检查并打印，验证：

- 全局数据页写入触发 COW。
- 栈页写入触发 COW。
- 当前进程能够看到自己的新值。

随后调用 `exit(0)` 退出。

### fork 后的父进程

父进程：

1. 检查 `fork()` 返回 PID 大于 0。
2. 使用 `wait()` 等待子进程结束。
3. 再次检查 `cow_global == 100`。
4. 再次检查 `cow_stack == 200`。

父进程数据保持原值，说明子进程的两次写入没有修改父进程共享的物理页。

最后输出：

```text
cowtest pass!
```

## 3. 为什么选择全局变量和栈变量

- `cow_global` 位于用户程序的可写数据段，通常与代码段和栈位于不同虚拟页，用于验证普通数据页的 COW。
- `cow_stack` 位于 `main()` 的栈帧，用于验证栈所在可写页面的 COW。
- 两者都使用 `volatile`，防止编译器因为本进程内的常量传播或死存储优化而省略实际读写。这样能够确保：

```c
cow_global = 300;
cow_stack = 400;
```

确实产生 Store 指令并触发 COW 写保护异常。

## 4. 当前运行依赖

该测试当前尚不能直接运行，依赖以下尚未完成的底层功能：

- `copy_mm()` 支持复制用户进程地址空间并建立 COW 共享映射。
- `dup_mmap()` 和 `copy_range()` 对用户页进行 COW 处理。
- `do_fork()` 能复制普通用户进程，而不是只支持内核线程。
- `do_pgfault()` 能处理 Store Page Fault 并完成 COW 页复制。
- `do_wait()` 能等待并回收子进程，`wait()` 成功返回 0。
- `do_exit()` 能将当前进程转为僵尸态，而不是当前 Lab4 panic 桩。
- 用户进程加载和用户栈页映射机制。

本次只负责测试程序本身，没有实现上述机制。

## 5. Git Diff 和检查结果

由于文件尚未被 Git 跟踪，使用 `--no-index` 查看完整新增 Diff：

```diff
diff --git a/code/user/cowtest.c b/code/user/cowtest.c
new file mode 100644
index 0000000..7ad38c1
--- /dev/null
+++ b/code/user/cowtest.c
@@ -0,0 +1,45 @@
+#include <stdio.h>
+#include <ulib.h>
+
+// 2413669(Lab5): global writable data used to exercise COW.
+volatile int cow_global = 100;
+
+int
+main(void)
+{
+    // 2413669(Lab5): stack-local writable page used to exercise COW.
+    volatile int cow_stack = 200;
+    int pid;
+
+    cprintf("COW test: before fork, global=%d, stack=%d\n",
+            cow_global, cow_stack);
+
+    pid = fork();
+    if (pid < 0)
+    {
+        panic("cowtest: fork failed: %d\n", pid);
+    }
+
+    if (pid == 0)
+    {
+        assert(cow_global == 100);
+        assert(cow_stack == 200);
+
+        cow_global = 300;
+        cow_stack = 400;
+
+        assert(cow_global == 300);
+        assert(cow_stack == 400);
+        cprintf("Child: global=%d, stack=%d\n", cow_global, cow_stack);
+        exit(0);
+    }
+
+    assert(pid > 0);
+    assert(wait() == 0);
+    assert(cow_global == 100);
+    assert(cow_stack == 200);
+
+    cprintf("Parent: global=%d, stack=%d\n", cow_global, cow_stack);
+    cprintf("cowtest pass!\n");
+    return 0;
+}
```

空白检查：

```text
$ git diff --check --no-index /dev/null code/user/cowtest.c
（无 check 错误输出）
```

该命令返回 1 是因为 `/dev/null` 与新文件确实存在差异，不是空白错误。

工作区状态：

```text
$ git status -sb
## lab5
 M code/kern/mm/vmm.h
 M code/kern/trap/trap.c
?? code/user/cowtest.c
```

前两个修改来自此前 COW Trap 入口任务，本轮只新增了 `code/user/cowtest.c`。未执行 make、QEMU 或回归测试，也未暂存或提交 Git。

> 不修改任何代码。请问此次lab5有make grade吗？测试内容是什么？

<details><summary>2 previous messages</summary>

> 我会只读检查当前 `lab5` 的 Makefile、`tools/grade.sh` 和 `tools/test_lab5.c`，确认 `make grade` 是否可用，以及它实际会构建和检查哪些内容。
>
> <details><summary>Explored 5 files, a search, ran a command</summary>
>
> - Ran `git status -sb`
>
> <details><summary>Explored 6 files, a search</summary>
>
> - Searched for `^grade|grade:|add_files_cc|test_lab5|GRADE` in `Makefile`
> - Read `./code/tools/test_lab5.c`
> - Read `./code/tools/test_lab5.h`
> - Read `./code/Makefile`
> - Read `./code/tools/grade.sh`
> - Read `./code/tools/grade.sh`
> - Read `./code/tools/inject.py`
>
> </details>
>
> </details>
</details>

有。需要在 `code/` 目录执行：

```bash
cd code
make grade
```

或从仓库根目录执行：

```bash
make -C code grade
```

仓库根目录本身没有 Makefile，因此不能在根目录直接运行 `make grade`。

## make grade 的执行方式

[Makefile](./code/Makefile:266) 中的 `grade` 会：

1. 清理当前 `obj/`、`bin/` 等构建产物。
2. 将 `code/` 复制到 `/tmp/lab5_grade`。
3. 使用 [inject.py](./code/tools/inject.py:142) 向临时副本注入隐藏测试。
4. 在临时副本中运行 [grade.sh](./code/tools/grade.sh:1)。
5. 删除临时评分目录。

测试不会把评分代码注入正式工作区。

## 内置固定检查

[test_lab5.c](./code/tools/test_lab5.c:18) 会被注入 `proc_init()` 和 `init_main()`，每次评分启动内核都会检查：

### Process Create

检查：

- `current == idleproc`
- idleproc PID 为 0、状态为 `PROC_RUNNABLE`
- idleproc 的 `mm` 和 `tf` 为 `NULL`
- initproc PID 为 1
- initproc 父进程为 idleproc
- initproc 可运行
- initproc 上下文 `ra/sp` 非零

### Syscall

构造一个用户态 `ecall` TrapFrame，并检查：

- `CAUSE_USER_ECALL` 后 `epc` 从 `0x1000` 增加到 `0x1004`
- `SYS_getpid` 返回当前 PID
- 非法系统调用号 0 返回 `-E_INVAL`

### Process Control

检查：

- `do_yield()` 返回 0，并设置 `need_resched`
- `do_kill(-1)` 返回 `-E_INVAL`
- `do_wait(-1, NULL)` 返回 `-E_BAD_PROC`

同时检查启动阶段的基础输出：

- Best-Fit PMM 初始化
- `check_alloc_page()`
- `check_pgdir()`
- `check_boot_pgdir()`
- `check_vma_struct()`
- `check_vmm()`
- 时钟中断初始化

## 用户程序测试

[grade.sh](./code/tools/grade.sh:340) 会通过 QEMU 实际运行以下用户程序：

| 程序 | 主要测试内容 |
|---|---|
| `badsegment` | 非法内存访问与异常处理 |
| `divzero` | 用户态除零异常 |
| `softint` | 软件中断处理 |
| `faultread` | 非法读页错误 |
| `faultreadkernel` | 用户态读取内核地址 |
| `hello` | 基本用户程序和系统调用 |
| `testbss` | BSS 清零及越界写异常 |
| `pgdir` | `sys_pgdir` 页表输出 |
| `yield` | `do_yield()` 和用户态调度 |
| `badarg` | 非法参数、fork 和 wait |
| `exit` | fork、退出和 waitpid |
| `spin` | fork、kill、wait 和调度 |
| `forktest` | 大量 fork/wait 和进程回收 |

每个程序使用 `default_check`：

- 7 分检查该用户的预期输出。
- 3 分检查内核启动检查和三个注入测试。
- 部分项目还要求输出中不存在 `user panic at ...`。

共 13 个运行项，每项 10 分，脚本满分为 130 分。

## COW 测试程序是否被 grade 覆盖

没有专门的 COW 评分项。

当前新增的 [cowtest.c](./code/user/cowtest.c:1)：

- 会被 Makefile 自动发现并编译进用户程序集合。
- 但 `grade.sh` 没有 `run_test -prog 'cowtest'`。
- 也不检查 Store Page Fault 或 COW 页面隔离输出。

因此即使 `make grade` 全部通过，也不会验证新增的 `cowtest`。

## 当前能否直接通过 make grade

当前代码仍存在以下未完成依赖：

- `do_wait()`
- `do_execve()`
- `do_kill()`
- 完整 `do_exit()`
- 用户进程加载
- COW 的 `copy_mm()` / `do_pgfault()` 完整流程

所以现在执行 `make grade` 很可能在完整构建、链接或注入测试阶段失败。评分脚本本身是完整的，但当前 Lab5 实现尚未达到评分套件要求。


# 操作系统实验五：3号成员-2413788-张旗庭
**成员：** 张旗庭（2413788）

**使用工具：** ChatGPT、Codex（VS Code 扩展）

**涉及任务：** 用户进程复制、进程终止请求处理、COW 页面共享机制、集成测试与 fork 系统调用的双 GDB 调试。

## 一、主要代码实现提示词

本次实验中，以下三份正式代码实现提示词已经在实验报告中完整给出：

| 提示词 | 主要任务 | 报告位置 |
| --- | --- | --- |
| 第三轮 | 实现 do_kill() | 4.4.3 |
| 第四轮 | 实现 copy_mm()、dup_mmap() 和 copy_range() | 4.3.7 |
| 第六轮 | 实现 fork 阶段的 COW 页面共享机制 | 4.5.3 |

在上述代码实现之外，还进行了开发前的源码分析、专项正确性检查以及团队代码整合后的问题排查。

## 二、开发准备与项目源码分析

### 1. 如何在已有团队代码的基础上开展个人开发？

**提问内容（Codex）：**

对当前 Lab5 项目进行全面代码盘点，检查各成员负责的函数是否已经实现，分析当前个人分支与团队基础分支之间的差异，并明确尚未完成的功能和模块依赖关系。本轮只允许读取源码，不允许修改任何文件。

**分析结果：**

通过源码检查，明确了当前项目已经继承部分历史实验代码，不能直接将指导书中要求实现的所有函数都视为尚未完成。同时，需要区分其他成员已经实现的功能与本人负责的开发任务，避免重复实现和代码冲突。

### 2. 如何确定待实现函数的接口及依赖关系？

**提问内容（Codex）：**

完整提取 do_fork()、copy_mm()、dup_mmap()、copy_range() 及相关辅助函数的源码，同时检查 proc_struct、mm_struct、vma_struct、Page 等结构体，以及页表权限、页面引用计数相关宏和接口的定义。

**分析结果：**

明确了用户进程复制的主要调用关系：

```text
do_fork()
    → copy_mm()
        → dup_mmap()
            → copy_range()
```

通过检查发现，do_fork() 已经具有较完整的进程创建框架，而 copy_mm() 尚未支持用户地址空间复制，dup_mmap() 和 copy_range() 也需要进一步实现。因此，后续开发主要集中在上述三个函数，而不是重新编写整个进程创建流程。

### 3. 为什么没有直接修改 do_fork()，却能够完成用户进程复制？

**提问内容（ChatGPT、Codex）：**

指导书要求实现 do_fork()，但实际开发提示词主要涉及 copy_mm()、dup_mmap() 和 copy_range()。是否遗漏了 do_fork() 的实现？如何确认该函数的代码来源？

**分析与验证：**

do_fork() 的主体逻辑继承自 Lab4，其职责是组织进程控制块分配、内核栈建立、地址空间复制、执行上下文复制以及进程登记等操作。

通过 Git 比较开发前后的代码，并由 Codex 检查提交历史，确认本人没有修改 do_fork() 的函数体，而是通过完善其下层函数，使原有框架能够支持用户进程复制。

这也说明，在基于已有工程进行开发时，应优先理解现有代码及其扩展方式，而不是机械地重新实现指导书中列出的每一个函数。

## 三、关键代码正确性检查

### 1. 多个 VMA 共用页表时，如何正确回收页表资源？

**提问内容（Codex）：**

针对 exit_range() 进行专项正确性检查，重点考虑以下情况：

- 两个不同 VMA 的地址落在同一个下级页表中。
- 释放一个 VMA 时，不能影响其他 VMA 仍在使用的页表。
- 只有所有下级目录项均无效时，才能释放上级页表页。
- 多次调用 exit_range() 时，不能重复释放或遗漏资源。

要求结合项目实际源码检查和修正，不修改其他无关模块。

**分析与处理：**

VMA 是软件层面的虚拟内存区域管理结构，而页表是按照虚拟地址索引组织的，两者并不是一一对应的关系。因此，释放某个 VMA 对应的页面后，不能直接释放其所在的下级页表。

通过检查页表中的有效目录项，只有确认页表不再包含有效映射或有效下级目录时，才允许释放相应的页表页。

该问题的分析有助于完善进程退出和 fork 失败时的资源回收机制。

### 2. 如何区分 COW 页面和真正的只读页面？

**提问内容（ChatGPT、Codex）：**

父子进程共享页面后，原本可写的页面会被设置为只读。如果仅根据页表项的写权限判断缺页原因，是否会错误地恢复代码段等只读页面的写权限？

**分析结果：**

仅通过 PTE_W 无法区分真正的只读页面与暂时取消写权限的 COW 页面，因此需要使用软件保留位定义独立的 PTE_COW 标记。

同时，父子双方的页表权限都需要修改。如果仅限制子进程的写权限，父进程仍然能够直接修改共享物理页面，无法保证内存隔离。

这一分析成为第六轮 COW 实现提示词中的重要设计约束。

### 3. COW 建立过程中发生内存分配失败，应该如何回滚？

**提问内容（Codex）：**

如果 fork 已经成功建立部分 COW 共享映射，但后续页表分配失败，如何释放子进程已经获得的资源？父进程此前设置的 COW 标记是否需要立即撤销？

**分析结果：**

子进程已经建立的映射应通过上层地址空间回收机制进行清理，并正确减少物理页面引用计数。

父进程已经设置的 COW 标记可以保留，避免在未确认页面是否仍被其他进程共享的情况下恢复写权限。如果该页面最终只剩下一个引用，后续写缺页处理可以直接恢复其写权限。

因此，资源回滚不仅要考虑内存是否泄漏，还需要维护页表权限和页面引用关系的一致性。

## 四、团队代码整合与异常排查

### 1. 如何解决本地 RISC-V 工具链与项目编译参数不兼容的问题？

**提问内容（ChatGPT、Codex）：**

团队代码整合后，本地 WSL 中的 RISC-V 工具链与项目 Makefile 使用的架构参数存在兼容性问题。如何在不影响团队代码的情况下完成本地编译？

**处理与验证：**

检查本地编译器和汇编器版本后，对本地 Makefile 中的架构参数进行适配，将：

```text
-march=rv64imac_zicsr_zifencei
```

调整为：

```text
-march=rv64imac
```

随后完成本地内核构建。该修改仅用于适配个人实验环境，不作为团队功能代码提交，避免影响其他成员的工具链配置。

### 2. 为什么完整编译成功，但 make grade 只有 77/130？

**提问内容（Codex，第七轮）：**

团队代码整合后，make clean 和 make 均成功，但自动评分仅为 77/130。要求结合实际源码和测试日志，分别排查以下问题：

1. 全部 13 个测试缺少评分脚本要求的物理内存管理器输出。
2. spin 测试无法正常完成子进程终止与等待操作。
3. forktest 测试缺少最终的内存资源检查成功信息。

要求保留历史实验功能，不通过修改评分脚本掩盖问题，并区分静态分析结论与实际测试结果。

**分析与处理：**

| 异常现象 | 主要排查方向 | 后续处理 |
| --- | --- | --- |
| 内存管理器输出不匹配 | 内存管理器名称、初始化输出与评分要求 | 统一输出名称，保留原有内存管理算法 |
| spin 测试失败 | 时钟中断、need_resched、进程调度机制 | 完善时钟中断触发的重新调度逻辑 |
| forktest 内存检查失败 | 页面引用计数、地址空间回收、kmalloc/kfree | 完善 SLOB 分配器空闲页回收机制 |

经过后续代码修正和重新测试，最终 make grade 得分达到 130/130。

这一过程说明，测试失败并不一定意味着当前负责的函数存在错误，也可能由历史模块、调度机制、资源管理机制或测试输出约定引起，需要结合整个系统的执行逻辑进行分析。

### 3. 自动评分通过是否意味着 COW 功能也已经通过验证？

**提问内容（ChatGPT、Codex）：**

make grade 中没有包含 cowtest，如何独立构建并运行 COW 测试程序？

**处理与验证：**

在项目的 code 目录中使用：

```bash
make build-cowtest
make qemu
```

通过独立运行 COW 测试，观察父子进程的全局变量与栈变量是否实现修改隔离，以及进程退出后内存资源是否能够正常回收。

最终观察到 cowtest pass! 和 init check memory pass. 等成功信息。

因此，基础功能自动评分和扩展功能测试需要分别进行，不能仅凭 make grade 的结果判断 Challenge 是否实现正确。

## 五、双 GDB 调试中的代表性 AI 交互

具体调试命令、寄存器数值及截图已经在实验报告第五部分展示，此处主要记录调试过程中具有代表性的问题及分析思路。

### 1. 如何同时观察客体指令执行与 QEMU 内部实现？

**提问内容（ChatGPT）：**

如何使用两个 GDB 分别调试 uCore 和 QEMU，并使两端的调试过程与同一次 fork 系统调用对应？

**辅助思路：**

使用 RISC-V GDB 连接 QEMU GDB Stub，观察客体指令、寄存器及内核函数；同时使用宿主机 GDB 附加到带调试符号的 QEMU 进程，观察 QEMU 的指令翻译和异常处理代码。

实际调试中，通过两端断点配合，成功观察了用户态 ECALL 指令及 QEMU 中对应的 trans_ecall() 和 riscv_cpu_do_interrupt() 执行路径。


### 2. 如何确认当前执行的是 COW 路径，而不是普通页面复制？

**提问内容（ChatGPT）：**

进入 do_fork() 后，应当选择哪些断点和变量，才能观察本人负责的地址空间复制及 COW 功能？

**辅助思路与验证：**

通过跟踪 copy_mm() 和 copy_range()，检查源页表、目标页表以及 share 参数，确认普通 fork 建立独立页表并进入 COW 共享模式。

继续观察 do_pgfault()，确认写缺页异常能够得到处理，并结合独立运行的 cowtest 验证父子进程的内存隔离。

需要注意的是，本次 GDB 调试并未逐项读取父子页表项及物理页面引用计数，因此不能将源码分析等同于对所有内部状态的动态验证。

### 3. 如何判断 AI 提供的调试步骤是否可靠？

**实际遇到的问题：**

调试过程中出现过编译优化导致变量无法直接读取、多个断点之间的执行顺序难以控制，以及程序结束后 QEMU 进入监控命令行等情况。

**处理与认识：**

通过实际调用栈、函数参数、寄存器及反汇编结果判断当前执行位置，而不是仅依赖 AI 对下一步执行结果的预测。

本次完成了 ECALL 翻译与异常处理、进程复制及 COW 写缺页处理的动态观察，但未独立完成 SRET 的动态跟踪。报告中对此进行了明确区分，没有将未完成的调试内容作为实际实验结果。
