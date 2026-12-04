# Lab5 Prompt 汇总
## 2413669 张懿鸾 （A）

以下记录按开发阶段排列。与进程加载、退出和等待、COW 缺页接口有关的进度说明已按合版更新，相应实测见报告 4.2、4.4.2、4.5.2 和 5.2 节。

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
> 本轮只处理异常入口，不要擅自引入新的进程终止流程。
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
> 请说明异常入口与 VMM 中 `do_pgfault()` 的链接关系，不要自行补桩。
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
> 6. 异常入口与 VMM 中 `do_pgfault()` 的链接关系。
> 7. 完整 Git diff。
> 8. `git diff --check` 结果。
>
> 本次不要求执行完整构建、QEMU、O0/O1/O2 或回归测试，由我后续自行运行。
>
> 不要暂存或提交 Git。

<details><summary>6 previous messages</summary>

> 我会只增加 `do_pgfault()` 声明和 Store Page Fault 异常分支。成功时保持 EPC 不变并直接返回；失败路径先打印 TrapFrame 和原因，再通过 panic 明确停止，避免简单返回后重复触发同一异常，本轮保持原有的进程退出流程。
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

   增加 `do_pgfault()` 声明，避免 `trap.c` 隐式调用。合版实现位于 `code/kern/mm/vmm.c`。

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

## 6. do_pgfault 的链接依赖与合版结果

异常入口通过头文件声明调用 `do_pgfault()`。

`trap.o` 符号检查显示：

```text
U do_pgfault
```

`U` 表示 `trap.o` 引用了其他目标文件定义的符号。合版中的 `vmm.o` 提供以下接口，完整链接使用其实际实现。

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
> 本次只负责测试程序的编写，不要求立即运行测试。联调覆盖 `copy_mm()`、`do_pgfault()` 和进程退出/等待机制。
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

## 4. 测试依赖与合版验证

`cowtest` 在合版中使用了以下已实现的底层功能。

- `copy_mm()` 支持复制用户进程地址空间并建立 COW 共享映射。
- `dup_mmap()` 和 `copy_range()` 对用户页进行 COW 处理。
- `do_fork()` 能复制普通用户进程，而不是只支持内核线程。
- `do_pgfault()` 能处理 Store Page Fault 并完成 COW 页复制。
- `do_wait()` 能等待并回收子进程，`wait()` 成功返回 0。
- `do_exit()` 能将当前进程转为僵尸态并保存退出码。
- 用户进程加载和用户栈页映射机制。

本轮负责测试程序本身。合版后父子进程的变量值通过断言，串口输出 `cowtest pass!`。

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

## make grade 的依赖与验证范围

合版已实现本轮检查时列出的接口与功能。

- `do_wait()`
- `do_execve()`
- `do_kill()`
- 完整 `do_exit()`
- 用户进程加载
- COW 的 `copy_mm()` / `do_pgfault()` 完整流程

`hello`、`exit`、`cowtest` 和本地补充用例 `waitretry` 均有独立的 QEMU 运行记录，见报告 4.2、4.4.2 与 4.5.2 节。完整评分以 `make grade` 的单独输出为准。

---

## 2412419 张祎然（B）

对话从领取实验要求开始，记录到第 10 批在 `kmonitor` 核对 `waitretry` 串口结果。

<a id="b-stage-setup"></a>

### 实验要求与小组分工

<a id="b-round-01"></a>

<details>
<summary>第 1 条 · 拉取 Lab5 分支并阅读实验要求</summary>

**张祎然**

[https://github.com/chiyi-creator/OS-Lab/tree/lab5](https://github.com/chiyi-creator/OS-Lab/tree/lab5)这是仓库地址和实验要求，现在本地桌面创建lab5，文件夹，拉取代码之后并了解实验内容，先不做实验

> **截图说明**
>
> 1. 实验目的，包括第一个用户进程的创建、系统调用和进程管理。
> 2. 实验内容概览，从内核线程过渡到用户进程，串起创建、装载、复制与退出。
> 3. 练习页按四项任务说明系统调用、首个用户进程、进程复制和退出，并列出 COW 扩展。
> 4. 项目目录树及 kern/mm、kern/process、kern/syscall、kern/trap、kern/schedule 和 user 的职责。
> 5. 实验流程概述，介绍 M、S、U 三种特权级，以及 ecall 和 sret 之间的控制流。
> 6. 用户进程一节，从 init_main 和 user_main 讲到装入并运行第一个用户程序。
> 7. 用户库的字符输出示例，图中 putch 经 sys_putc 请求内核输出字符。
> 8. 系统调用号定义及用户库通过 ecall 发起调用的实现示例。
> 9. sys_exit、sys_fork、sys_wait 等封装，以及用户库、陷入入口、内核分发三层的关系。
> 10. 首次进入用户态的过程，说明 do_execve、load_icode、kernel_execve 和 TrapFrame 的分工。
> 11. 中断处理部分，展示 trapentry.S 中内核栈、用户栈和寄存器现场的保存与恢复。
> 12. 退出与回收过程，包括僵尸状态、唤醒父进程、移交子进程及 do_wait 最终释放资源。
> 13. 双 GDB 调试任务，要求追踪系统调用进入内核及返回用户态的过程。
> 14. 实验报告的撰写与提交要求，含模块说明、提示词、调试记录和学号标记。

**助手（进度）**

我会把仓库的 `lab5` 分支克隆到桌面的 `lab5` 文件夹，再对照你发的要求阅读源码。这次只做准备，停在开始写代码和运行实验之前。

**助手（进度）**

已核对远端分支。这个仓库把实验源码放在 `code/`，报告和提示词文件放在 `report/`，和讲义里的示例路径不同。桌面克隆还在进行。

**助手回复**

已将 `lab5` 分支克隆到桌面。本地与远端 `origin/lab5` 都指向提交 `03df2ea`，工作区干净。此次通过系统代理完成下载，只阅读了要求和源码，未修改代码、编译或运行实验。[打开桌面 lab5 文件夹](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5>)

Lab 5 接续 Lab 4 的内核线程，目标是让 uCore 装载第一个 ELF 用户程序，通过 `sret` 进入用户态。用户程序再通过 `ecall` 请求内核服务，完成 `fork` 复制进程、`exec` 替换程序、`exit` 退出和 `wait` 回收。讲义还包括写时复制（COW）扩展练习，以及用双 GDB 跟踪系统调用进入和返回的调试任务。

仓库已经有系统调用分发代码和 `cowtest.c` 测试用例。当前的 `init_main` 只打印消息，`do_exit` 仍直接调用 `panic`，这两处对应后续的用户进程启动和退出任务。`report/` 下的报告和提示词文件目前都是空的。[查看进程管理源码](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:279>)

</details>

<a id="b-round-02"></a>

<details>
<summary>第 2 条 · 约定保留原有注释</summary>

**张祎然**

后面我写代码的时候不修改仓库原有的注释，也不要添加新注释

**助手回复**

记下了。后续写 Lab 5 时只改实现代码，原有注释逐字保留，包括 `YOUR CODE` 标记，也不新增注释。

</details>

<a id="b-round-03"></a>

<details>
<summary>第 3 条 · 小组分工、任务范围与实现顺序</summary>

**张祎然**

```markdown
我们这次实验的分工大致如下：\
成员 A：（我）\
代码迁移负责人\
迁移 + 模块一\
历史代码迁移\
Lab4 完整版与 Lab5 原始版比较\
迁移 Lab2、Lab3、Lab4 的已有实现\
建立 Lab5 基础分支\
负责整体代码整合和回归测试\
模块一：用户态系统调用功能\
exception_handler\
syscall\
sys_exit\
sys_fork\
sys_wait\
sys_exec\
sys_yield\
sys_kill\
sys_getpid\
sys_putc\
sys_pgdir\
模块四分配：\
\- do_yield\
Challenge 分配：\
COW 缺页异常的入口接入\
编写用户态 COW 测试程序\
整理 COW 状态转换图和设计报告\
GDB： 调试 getpid 或 putc 系统调用。\
成员 B\
用户进程创建负责人\
模块二\
模块二：创建加载第一个用户进程\
init_main\
alloc_proc\
kernel_thread\
do_wait\
user_main\
kernel_execve\
do_execve\
load_icode\
模块四分配：\
\- do_exit\
将 do_exit 与 do_wait 放在一起比较合理，因为两者共同负责进程退出、僵尸进程处理和资源回收。\
Challenge 分配：\
实现 COW 缺页处理逻辑\
处理写保护异常\
实现页面复制、引用计数更新和 TLB 刷新\
分析 Dirty COW 类错误及其修复方式\
GDB： 调试 waitpid 系统调用。\
成员 C\
进程复制负责人\
模块三\
模块三：复制用户进程\
do_fork\
copy_mm\
dup_mmap\
copy_range\
模块四分配：\
\- do_kill\
Challenge 分配：\
实现 fork 时的 COW 页面共享\
修改页面映射权限\
设置 COW 标记\
正确维护页面引用计数\
配合成员 B 完成 Dirty COW 类错误的复现测试\
GDB： 调试 fork 系统调用。

# [PROMPT]

我正在完成 uCore OS Lab5：用户进程实验，负责成员 B 的部分，学号为 2412419。



仓库：[chiyi-creator/OS-Lab 的 lab5 分支](https://github.com/chiyi-creator/OS-Lab/tree/lab5)。



我自己编写代码，你负责阅读源码、拆分任务、提供待填框架，以及检查我完成的代码。不要替我直接实现全部功能，也不要直接修改项目文件。



本轮先阅读源码，分析已有代码和需要完成的部分，安排后续实施顺序。完成分析后停止，等待我确认，再给第一批待填框架。



我负责的基础函数共 9 个：

1. alloc_proc()
2. kernel_thread()
3. init_main()
4. user_main()
5. kernel_execve()
6. do_execve()
7. load_icode()
8. do_exit()
9. do_wait()

后续还负责 COW 缺页处理、写保护异常处理、页面复制、引用计数更新、TLB 刷新、Dirty COW 类错误分析，以及 waitpid 系统调用的 GDB 调试。这些放在基础功能之后单独开展。

# [RELY]

请核对当前仓库、分支和工作区状态，目标为上述仓库的 lab5 分支。源码位于 code/ 下，具体路径以当前项目为准。



重点阅读：

1. kern/process/proc.c、proc.h，以及进程入口和上下文切换代码。
2. kern/mm/ 下的虚拟内存、物理内存、页表和内存布局相关代码，以及 ELF 结构定义。
3. kern/trap/ 下的 trap.c、trap.h、trapentry.S，以及调度相关代码。
4. kern/syscall/syscall.c、user/libs/ 下的系统调用封装和程序入口，以及现有用户测试程序。
5. Makefile、现有测试及评分脚本。

必须以当前 RISC-V Lab5 项目的实际实现为准，不要直接套用其他版本的 uCore。

# [GUARANTEE]

1. 本轮只阅读和分析，不修改文件，不生成补丁，不提交或推送代码。
2. 后续也由我自己填写实现。未经我明确要求，不要直接补全函数或替我修改文件。
3. 给框架时，保留函数签名、已有正确代码和必要的结构，在需要我填写的位置用 TODO 编号标明；具体要求在代码块外说明，不要把完整答案藏在注释或伪代码里。
4. 每个 TODO 应说明“需要完成什么、可以使用哪些已有接口、应满足什么条件”，但不要直接写出对应实现。
5. 每批按一个完整函数或一组紧密相关的小函数推进，不要每次只让我写一两行。较大的函数可以按完整功能阶段划分，但不要一次给出全部任务的框架。
6. 已有且正确的实现只检查，不挖空、不要求重写。不能仅凭 YOUR CODE 或 update 注释判断函数未完成，要检查实际代码。
7. 成员 A 负责历史迁移、系统调用入口及分发、各 sys\_\*、do_yield、COW 异常入口接入和用户态 COW 测试；成员 C 负责 do_fork、copy_mm、dup_mmap、copy_range、do_kill，以及 fork 时的 COW 共享映射。这些只作为依赖阅读，不代替其他成员实现。
8. 不擅自修改函数签名、结构体和已有接口，不改动既有 Lab2、Lab3、Lab4 功能及其他成员负责的调度、内存管理代码。发现依赖问题时，指出位置、影响和需要协调的内容。
9. 保留课程要求的 lab5 等原有标记。后续本人完成位置的 YOUR CODE 按要求替换为 2412419，不修改其他成员的署名。
10. 我填写完一批代码后，你先检查正确性，再指导验证。存在问题时，优先指出具体位置、原因和修改方向，让我自己修正；除非我明确要求，否则不要直接给整段替换实现。

# [SPECIFICATION]

本轮请完成以下分析。

## 一、检查当前代码状态

逐一检查我负责的 9 个函数，用表格列出：



“函数｜当前状态｜已有功能｜需要补充的内容｜依赖接口”。



区分已经实现、需要适配 Lab5、只有占位代码、尚未定义等情况。特别注意整体清零是否已经覆盖 PCB 新增字段，以及已有函数是否只是附近残留了待实现标记。

## 二、梳理两条主要流程

第一条：从 proc_init 创建 initproc，到 init_main 创建运行 user_main 的内核线程，再通过 kernel_execve、do_execve、load_icode 加载程序并首次进入用户态。



说明这些函数各自负责什么，以及用户地址空间、页表、ELF、用户栈、trapframe 和异常返回路径如何配合。kernel_execve 的实现思路必须结合当前 trapentry.S 分析，不要直接套用其他版本的 ebreak 或 ecall 方案。



第二条：从进程调用 exit，到 do_exit 释放地址空间、进入僵尸状态并唤醒父进程，再由 do_wait 完成回收。



说明退出码、父进程等待与唤醒、孤儿进程接管，以及内核栈和 PCB 延后回收的原因。

## 三、指出接口和实现注意事项

结合当前代码说明需要关注的 PCB 初始化、父子及兄弟关系、内核栈与用户栈、trapframe 与 context、页表切换、引用计数和失败路径清理。



核对 sys_exec、sys_wait 当前的参数处理方式，明确传给 do_execve、do_wait 的指针属于用户地址还是内核缓冲区，避免接口理解不一致。



对于其他成员尚未完成的依赖，明确说明会影响哪些编译、运行或验证步骤，不要自行补空实现绕过。

## 四、安排后续框架批次

根据实际代码给出合理顺序，每批列出：



“涉及函数｜我要完成的功能｜前置依赖｜验证方法”。



小而关联紧密的函数可以一起处理；load_icode 可以独立一批；do_exit 与 do_wait 放在同一功能阶段考虑。已有正确实现不安排重复编写。



明确建议第一批处理哪些内容，以及为什么从这里开始。



后续给框架时，按“本批目标 → 待填代码框架 → 各 TODO 的要求 → 检查标准”的形式组织。等我填写并发回后，再检查和验证，通过后进入下一批。



本轮完成源码分析和批次安排后停止，不给完整实现，也不直接修改代码。等待我确认第一批，再提供对应的待填框架。
```

**助手（进度）**

我会先核对桌面仓库的分支、提交和工作区状态，再沿启动与退出两条路径读源码。九个函数的判断会以函数体和调用方为准，本轮停在分析和批次安排。

</details>

<a id="b-round-04"></a>

<details>
<summary>第 4 条 · 确认负责成员 B 的部分</summary>

**张祎然**

我负责B部分

**助手（进度）**

按成员 B、学号 `2412419` 来分析。A 和 C 的代码只用于核对接口和联调依赖。

**助手（进度）**

九个函数里，`alloc_proc` 的整块清零已经覆盖 Lab5 新增字段，`kernel_thread` 也和当前 RISC‑V 汇编入口匹配，这两处可以直接验收。另一个要点是两种指针约定不同：`sys_exec` 交给 B 的是内核副本，`sys_wait` 交给 B 的仍是用户地址。

**助手回复**

按**成员 B，学号 `2412419`** 核对了桌面仓库。仓库是 `chiyi-creator/OS-Lab`，当前分支为 `lab5`，本地、`origin/lab5` 和 GitHub 远端都指向 `03df2ea`，工作区干净。本轮只读了源码和评分脚本，没有编译、运行实验或改动文件。[本地源码](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code>) · [远端提交](https://github.com/chiyi-creator/OS-Lab/commit/03df2ea1a8541b58c14ec4e6137c1219cfc61daf)

**九个函数中，`alloc_proc` 和 `kernel_thread` 可以直接验收。其余七个里，`init_main` 需要适配，`do_exit` 是占位实现，另五个尚无函数体。建议第一批从 `load_icode` 的 ELF 校验与段装载开始。** 这部分可以用项目自己的用户 ELF 和内存接口检查，不必等成员 C 完成用户进程复制。

## 一、九个函数的实际状态

| 函数 | 当前状态 | 已有功能 | 需要补充的内容 | 依赖接口 |
|---|---|---|---|---|
| `alloc_proc` | 已实现 | 分配并清零整个 PCB，再设置初始状态、`pid=-1`、启动页表物理地址，初始化两个链表节点 | 只验收。整块清零已覆盖 `exit_code`、`wait_state`、`parent`、`cptr/yptr/optr`、`mm` 和 `tf` | `kmalloc`、`boot_pgdir_pa`、`list_init` |
| `kernel_thread` | 已实现 | 用 `s0/s1` 保存函数和参数，设置 S 态入口及状态位，以 `CLONE_VM` 调用 `do_fork` | 只验收。现有实现与 `kernel_thread_entry` 的汇编约定一致 | `do_fork`、`copy_thread`、`kernel_thread_entry` |
| `init_main` | Lab4 实现，需适配 | 打印三条信息后返回 | 创建执行 `user_main` 的子线程，等待和回收子进程，检查收尾状态 | `kernel_thread`、`do_wait`、`initproc`、`nr_process` |
| `user_main` | 尚未定义 | 文件末尾已有选择内嵌用户程序的宏 | 根据构建参数选择用户程序，处理默认程序和启动失败 | `KERNEL_EXECVE`、`KERNEL_EXECVE2`、`TEST/TESTSTART/TESTSIZE` |
| `kernel_execve` | 尚未定义 | 宏已经调用该名字，汇编里也有可复用的返回入口 | 让当前内核线程完成装载，并从准备好的异常帧首次进入 U 态 | `do_execve`、`current->tf`、`forkrets` |
| `do_execve` | 已声明、已被调用，无定义 | `proc.h` 已固定签名，`sys_exec` 已准备好参数 | 替换当前进程的地址空间和名称，衔接装载，处理旧映像及失败路径 | `load_icode`、`set_proc_name`、`mm_count_dec`、`exit_mmap`、`put_pgdir`、`mm_destroy` |
| `load_icode` | 尚未定义 | 已有 ELF 结构、用户内存布局、建页表和分配映射页的接口 | 校验并装载 ELF，处理段权限和 BSS，建立用户栈，准备首次执行的 `trapframe` | `mm_create`、`setup_pgdir`、`mm_map`、`pgdir_alloc_page`、`page2kva` |
| `do_exit` | 只有占位代码 | 函数体只有无条件 `panic` | 释放当前进程持有的地址空间，记录退出码，进入僵尸态，唤醒父进程并移交子进程 | `boot_pgdir_pa`、`mm_count_dec`、`wakeup_proc`、`schedule` |
| `do_wait` | 已声明、已被调用，无定义 | `sys_wait` 已做入口参数检查，用户库已有 `wait` 和 `waitpid` | 查找符合条件的子进程，处理睡眠与唤醒，写回退出码，完成最终回收 | `find_proc`、`copy_to_user`、`unhash_proc`、`remove_links`、`put_kstack`、`kfree` |

`alloc_proc` 后面和 `kernel_thread` 附近都留有 `YOUR CODE` 标记，但函数体已经实现了各自的职责。`user_main` 和 `kernel_execve` 则恰好相反，能搜到名字和宏，却找不到函数定义。后续据此安排填写位置。[PCB 与公共声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.h:42>) · [进程实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:88>) · [程序选择宏](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:529>)

## 二、两条主要流程

### 首个用户进程怎样启动

1. **`proc_init` 到 `init_main` 的路径已经存在。** `proc_init` 建立 PID 0 的 `idleproc`，再通过 `kernel_thread` 创建 PID 1 的 `initproc`。`copy_thread` 将 `trapframe` 放在新线程内核栈顶下方，并让调度上下文从 `forkret` 开始。调度器第一次选中它时，`switch_to` 恢复内核 `context`，随后 `forkrets` 恢复异常帧，进入 S 态的 `kernel_thread_entry`，最终调用 `init_main`。这里的 `context` 保存调度切换用的 `ra/sp/s0…s11`，`trapframe` 则保存异常返回用的通用寄存器、`status` 和 `epc`。[进程创建](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:335>) · [上下文切换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/switch.S:8>) · [内核线程入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/entry.S:3>)
2. **`init_main` 要再创建一个运行 `user_main` 的内核线程。** 按当前启动顺序，它是 PID 2。Makefile 先把每个用户程序链接成 `obj/__user_*.out`，再把 ELF 文件作为二进制数据嵌入内核。`user_main` 从这些符号中选出目标，交给 `kernel_execve`。`make build-hello` 等目标会传入 `TEST`、`TESTSTART` 和 `TESTSIZE`，所以后续不能把所有测试都固定成 `exit`。未指定测试时，可以按讲义选 `exit` 作为默认程序。[用户程序构建](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/Makefile:120>) · [测试程序选择](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/Makefile:251>)
3. **`do_execve` 和 `load_icode` 把同一个 PID 变成运行新程序的进程。** 前者管理映像替换，后者根据 `elfhdr` 和 `proghdr` 建立新 `mm`。`mm_map` 只登记虚拟内存区，实际可执行的程序还需要物理页、正确的用户页权限、文件内容，以及清零的 BSS。当前用户栈顶是 `0x80000000`，栈区大小为 1 MiB，启动时要让实际使用的栈页可访问。执行入口取 ELF 的 `e_entry`。用户态从 `_start` 调用 `umain`，再调用 `main`，`main` 返回后会执行 `exit`。[ELF 定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/elf.h:9>) · [内存布局](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/memlayout.h:60>) · [用户入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/initcode.S:3>)
4. **`kernel_execve` 首次进入 U 态可以复用现有的 `forkrets`。** 本分支的 `forkrets` 接收帧地址，用它设置 `sp`，再跳到 `__trapret`。`RESTORE_ALL` 在 `SPP=0` 时，把“帧地址加 36 个寄存器槽”写入 `sscratch`，作为下次从用户态陷入时的内核栈顶。因此首启帧的位置必须与当前内核栈顶匹配，普通 C 局部变量不能随意充当最终帧。帧中还要有用户 `epc`、用户 `sp` 和适当的 `SPIE`，并保留当前内核访问用户内存所依赖的 `SUM` 设置。最后由 `sret` 进入用户程序。当前 `ebreak` 分支只打印断点信息，系统调用分发处理的是 `CAUSE_USER_ECALL`，首启已有直接可用的汇编入口。[异常返回汇编](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:68>) · [异常分发](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:166>)

### 进程怎样退出并被回收

1. 用户程序的 `exit(code)` 通过 `ecall` 进入内核，`sys_exit` 把退出码交给 `do_exit`。`do_exit` 要保护 `idleproc` 和 `initproc`，让普通进程脱离用户地址空间。当前进程必须先切离即将释放的活动页表。只有 `mm_count` 降到零，才能释放该地址空间的用户映射、各级页表及 `mm` 本身。[退出入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:138>) · [地址空间释放](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:209>)
2. 退出进程记录 `exit_code`、转为 `PROC_ZOMBIE`，唤醒正在 `WT_CHILD` 上等待的父进程。它自己的子进程要交给 `initproc`，其中若已有僵尸，也要让等待中的 `initproc` 有机会回收。`cptr` 指向最年轻的子进程，`optr` 通向较老兄弟，`yptr` 通向较年轻兄弟。重新挂接时要保留双向关系，并避免重复加入全局进程表或重复增加 `nr_process`。[父子及兄弟链接](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:127>)
3. `do_exit` 最终交给调度器。此时执行退出和上下文切换的代码还在使用当前内核栈和 PCB，所以这两项留给父进程释放。`do_wait` 对 `pid=0` 等待任一子进程，对正 PID 只接受自己的相应子进程。有匹配子进程但还活着时，要把检查与登记 `PROC_SLEEPING/WT_CHILD` 放在协调好的临界区内，醒来重新检查，并处理等待期间收到的退出请求。找到僵尸后，先完成需要的退出码写回，再从 PID 哈希和进程关系中摘除，最后释放内核栈与 PCB。这里成功返回 `0`。现成的 `exit.c` 还会验证负退出码能完整传回，以及同一子进程只能回收一次。[调度与唤醒](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/schedule/sched.c:7>) · [退出与等待用例](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/exit.c:19>)

## 三、接口约定与联调依赖

**`sys_exec` 给 B 的是内核缓冲区。** 它已检查用户区间，用 `kmalloc` 分配 `kernel_name` 和 `kernel_binary`，再用 `copy_from_user` 拷入。`do_execve` 借用这些数据，返回后由 `sys_exec` 释放。首启路径的名称和字节则来自内核镜像。两条路径都要求 B 按传入长度取名，尤其是 `set_proc_name` 固定读取 `PROC_NAME_LEN` 字节，短程序名也要有安全的源缓冲区。普通用户 `exec` 要更新本次系统调用正在返回的那一帧，分发器还持有该帧并会向 `a0` 写回结果。失败路径需要同时满足两点：旧映像已释放时不能返回旧 `epc`，调用方的两个临时缓冲区也要有途径释放。[内核侧 `sys_exec`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:71>) · [进程命名](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:112>)

**`sys_wait` 给 B 的仍是用户地址。** 对非空 `code_store`，它只检查了整数对齐、当前 `mm` 和可写用户区间，随后将原地址传给 `do_wait`。父进程可能中途睡眠，真正回收时应按当前父进程的 `mm` 安全写回，例如使用已有的 `copy_to_user`。写回失败时要保留子进程的可回收状态。`NULL` 表示不取退出码，内核中的 `init_main` 可以直接用这一形式。评分注入还明确检查 `do_wait(-1, NULL) == -E_BAD_PROC`。[内核侧 `sys_wait`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:43>) · [用户内存写回](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:236>) · [评分断言](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/test_lab5.c:50>)

**页表地址和两种引用计数要分别核对。** `mm->pgdir` 是内核可以解引用的虚拟地址，`proc->pgdir` 保存供 `satp` 使用的物理地址。当前 `lsatp` 只写寄存器，`proc_run` 写完还会刷新 TLB。`mm_create` 将 `mm_count` 初始化为零，挂接或脱离进程时要与之配对。物理页的 `Page.ref` 则由映射层维护。装载中途失败，要按实际取得的资源清理，避免重复减物理页引用，或释放 CPU 仍在使用的页表。[页表建立与回收](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:295>) · [实际页表切换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:483>) · [页映射与引用](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:447>)

| 影响阶段 | 当前源码中的具体问题 | 需要协调的内容 |
|---|---|---|
| 整核链接 | 系统调用表已经引用 B 的 `do_execve`、`do_wait` 和 C 的 `do_kill`。A 接入的写缺页分支也已直接引用 `do_pgfault`。这四个符号当前都缺定义 | B 可以先单独编译 `proc.o`。整机验证要等真实实现合入，尤其是计划后置的 `do_pgfault` 已经是链接依赖。[系统调用表](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:177>) · [缺页入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:186>) |
| 用户 `fork` 与 `waitpid` | C 的 `do_fork` 已有 PID、父子关系、内核栈和唤醒流程，但 `copy_mm` 仍断言 `current->mm == NULL`，`dup_mmap`、`copy_range` 只有声明。另一个独立问题是 A 的 `sys_fork` 传 `stack=0`，现有 `copy_thread` 会把子进程保存的 `sp` 指到内核帧 | A、C 需对齐零栈参数的含义，使用户子进程继承用户 `sp`。否则即使地址空间复制完成，`exit`、`badarg` 等用例仍可能在进入 B 的 `do_wait` 前失败。[`sys_fork` 调用点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:32>) · [复制内存与栈](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:318>) |
| 首次取指与页表自检 | 当前 `get_pte` 给两级非叶表项都设置了 `PTE_U`，旧自检也断言该位。RISC‑V 将非叶表项的 U 位保留，要求软件清零 | 这是 A 迁移基础代码时应核对的兼容点。若目标模拟器在页表自检或首次取指时报错，需要结合它与叶页权限一起定位。本轮未运行模拟器。[页表建立](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:285>) · [旧自检](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:538>) · [RISC-V 特权规范](https://docs.riscv.org/reference/isa/priv/supervisor.html) |
| 整体回归与评分 | 定时器分支保留了 Lab3 的计时、结束逻辑，没有为持续运行的用户进程设置重新调度请求，影响 `spin`。另外，评分脚本匹配 `default_pmm_manager`，当前分配器打印 `best_fit_pmm_manager` | 由 A 整合回归时核对。这两项分别影响抢占用例和公共输出评分，不能单凭总分判断 B 的退出回收是否正确。[定时器](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:126>) · [分配器名称](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/default_pmm.c:288>) · [评分匹配项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:320>) |

## 四、后续框架批次

以下是**后续验证方法**。对象文件和用户 ELF 可以先单独构建，涉及运行的检查等整核链接以及相应依赖就绪后再做。

| 涉及函数 | 我要完成的功能 | 前置依赖 | 验证方法 |
|---|---|---|---|
| **第 1 批** `load_icode`，ELF 与段装载阶段 | 校验 ELF 头、程序头表、文件范围和用户地址范围，处理可装载段的权限、非页对齐内容和 BSS | `elf.h`、`mm_create`、`setup_pgdir`、`mm_map`、`pgdir_alloc_page` | 在 `code/` 单编 `obj/kern/process/proc.o`。独立构建 `obj/__user_hello.out`，用 `readelf -h -l` 对照入口、段长度和权限 |
| **第 2 批** `load_icode`，用户栈与完成装载阶段 | 建立可用的用户栈，准备返回帧，补齐各阶段失败清理 | 第 1 批、`memlayout.h`、当前 `RESTORE_ALL` | 检查入口页可执行、栈顶下方可写、帧位置正确。联调后用 `testbss` 核对清零，注意该用例末尾会故意越界写 |
| **第 3 批** `do_execve` | 串起新映像装载、旧 `mm` 处理、命名和错误返回 | 完整 `load_icode`、`sys_exec` 的缓冲区所有权约定 | 分别检查首次装载时 `mm == NULL` 和用户已有旧 `mm` 两种情况，核对无效 ELF 或分配失败后的资源归属 |
| **第 4 批** `kernel_execve` | 让内核线程装载成功后经现有汇编入口首次进入 U 态 | `do_execve`、`forkrets`、稳定的栈顶帧 | 启动链合入后，在 `sret` 前核对 `sepc`、`SPP`、用户 `sp` 和 `sscratch`，随后观察 `_start` |
| **第 5 批，同一退出回收阶段** `do_exit`、`do_wait` | 先完成退出方，再完成等待方。两者共用同一套僵尸状态、唤醒条件、孤儿接管和资源所有权约定 | 现有进程树、调度器和内存释放接口。用户父子用例还依赖 C 的 `fork` | `exit` 检查 `-0x10384` 和重复等待，`badarg` 检查错误地址后仍能正确回收，`forktest` 检查多子进程回收，`forktree` 可补查孤儿接管 |
| **第 6 批** `user_main`、`init_main` | 接通默认及指定用户程序，启动 PID 2，等待全部子进程并检查最后只剩 `idleproc/initproc`。`init_main` 的自然返回会进入 `do_exit`，收尾要与保护 `initproc` 的约定一致 | 前五批、已有 `kernel_thread`、构建宏 | 先以 `hello` 验证首次进入用户态，再跑 `exit`、`badarg`。最后用 `make grade` 核对注入检查，以及实际回收后的 `all user-mode processes have quit.` 和 `init check memory pass.` |

`make grade` 会在临时副本中把检查插入 `proc_init` 末尾和 `init_main` 入口，其中等待参数的断言发生在创建第一个用户子线程之前。后续评审时，这条内核检查和用户侧的 `waitpid` 用例可以分别定位问题。[评分注入位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/inject.py:164>) · [用户程序评分项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:393>)

本轮停在分析和批次安排。你确认**第 1 批**后，再给这一阶段的待填框架。后续 TODO 编号只用于对话中定位填写位置，提交代码沿用原有注释，仅在你实际完成的位置按要求将 `YOUR CODE` 替换为 `2412419`。COW 缺页处理、Dirty COW 成因与修复分析、`waitpid` 的 GDB 调试均留到基础功能之后。

</details>

<a id="b-stage-load"></a>

### 第 1～4 批　ELF 装载、页表交接与首次进入用户态

<a id="b-round-05"></a>

<details>
<summary>第 5 条 · 第 1 批：ELF 校验与程序段装载框架</summary>

**张祎然**

```markdown
# [PROMPT]

确认按你建议的顺序，开始第 1 批：load_icode 的 ELF 校验与段装载。



我自己编写实现，请你提供待填框架和各个 TODO 的要求，不要直接给出完整答案，也不要修改项目文件。



本批一次给出完整的“ELF 校验、建立装载用地址空间、装载各个段、处理失败清理”框架，不要拆成每轮只写一两行的小任务。



用户栈、trapframe 和最终执行状态的准备留到第 2 批。

# [RELY]

沿用你刚才核对的 lab5 工作区和源码分析，不必重复分析整个仓库。需要时回查以下实际接口：

- proc.c 中的 setup_pgdir、put_pgdir 等辅助函数。
- elf.h 中的 ELF 文件头、程序头和权限定义。
- mm_create、mm_map、exit_mmap、mm_destroy。
- pgdir_alloc_page、page2kva 以及页表、物理页引用计数相关接口。
- 当前用户地址范围、页大小和内存布局定义。

函数签名、类型、宏和调用方式以本项目代码为准，不引入其他版本的接口。

# [GUARANTEE]

1. 只在回复中给出框架，由我手动填写，不直接编辑文件。
2. 框架保留必要的变量、外层结构和错误处理标签，需要我实现的位置使用 TODO 编号标明。不要把核心实现提前写好，也不要在注释或伪代码中给出完整答案。
3. 每个 TODO 在代码块外说明目标、可用接口、需要满足的条件和容易出错的地方。框架内只保留必要的 TODO 标记及课程要求的原有注释。
4. 本批分配的 mm、页目录、映射页及其他资源，要同步安排失败清理，明确哪些资源已由映射层接管，避免遗漏或重复释放。
5. 用户栈和执行上下文尚未准备好时，不要为了让半成品运行而提前挂接 current->mm、切换活动页表或释放旧映像。最终成功收尾应明确标为下一批内容，不能用临时 return 0 冒充整个函数已完成。
6. 不修改成员 A、C 的代码，不为通过整核链接补空函数、加桩或绕过现有检查。

# [SPECIFICATION]

请按以下顺序提供内容。

## 一、本批目标和填写位置

简要说明 load_icode 在整个用户进程启动流程中的职责、本批完成到哪里、哪些内容留到下一批。



指出函数应放在 proc.c 的什么位置，是否需要前置声明，以及它与已有辅助函数的关系。

## 二、待填代码框架

给出同一个 load_icode 函数的完整外层框架，本批详细划分以下任务：

1. 检查输入指针、文件大小和 ELF 文件头。
2. 检查程序头表及可装载段的文件范围、用户地址范围和长度关系，考虑计算溢出。
3. 创建新的 mm 和页目录，并处理创建失败。
4. 根据段属性建立 VMA，确定用户页的访问权限。
5. 分配和映射页面，完成非页对齐、跨页的段内容复制。
6. 正确处理 BSS 清零，避免覆盖已经装入的有效数据。
7. 完成本批各个失败位置对应的资源清理。

用户栈、trapframe、进程地址空间挂接及最终成功返回只保留清晰的下一批占位，不给出实现。



如果不同段可能涉及同一页，请结合本项目实际映射方式说明应如何处理，不要默认重复分配页面或整页清零一定正确。

## 三、逐项填写要求

按 TODO 编号说明：

- 这一块要完成什么。
- 可以使用哪些现有结构字段、宏和接口。
- 完成后应满足什么条件。
- 失败时应转到哪一类清理路径。

说明应足够让我自己动手，不要直接给逐行实现，也不要通过反复提问把本批拆得过碎。

## 四、本批检查标准

列出我填写后需要检查的关键点，以及适合当前阶段的验证方法。



明确区分：对象文件编译只能检查编译问题，readelf 只能帮助核对输入 ELF 的布局；这些不能证明整个 load_icode 或用户态启动已经完成。



给完本批框架和要求后停止，等我填写代码并发回，再检查我的实现。
```

**助手（进度）**

我会只回查装载器要用的接口，重点核对 `mm_map` 的页对齐行为、映射页的所有权，以及装载中途失败时能走哪条清理路径。框架只放在回复里。

**助手（进度）**

`mm_map` 会把段范围扩到整页，`pgdir_alloc_page` 也可能替换已有映射。框架会先确定每页的权限，再让同页的多个段把各自的字节写进同一个物理页。

**助手回复**

## 一、本批目标和填写位置

本批结束时，`load_icode` 应能判断一个 ELF 能否装载，并在局部变量 `mm` 指向的新地址空间里建立段映射。每个可装载段的文件内容要出现在正确的用户虚拟地址，BSS 要为零。**此时 `current` 仍使用原地址空间。** 用户栈、trapframe、页表切换和最终成功返回都留到第 2 批。

把函数放在 `proc.c` 末尾、已有的 `//lab5 function2 YOUR CODE` 标记下方，排在后续 `do_execve` 定义之前。按这个顺序，`setup_pgdir` 和 `put_pgdir` 都已经可见，`load_icode` 用文件内 `static` 定义即可，无需前置声明或修改 `proc.h`。框架里的 TODO 只标识待填位置，填写后移除，原有课程注释保留在原处。[填写位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:550>) · [页目录辅助函数](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:297>)

`binary` 是借用的内核可读缓冲区。当前 `sys_exec` 已经把用户提供的 ELF 复制到内核，并负责释放这份副本。首次启动使用的则是嵌入内核镜像的 ELF。两条路径都可以按字节读取 `binary`，它的所有权始终属于调用方。[`sys_exec` 的复制与释放](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:71>)

## 二、待填代码框架

框架分两遍扫描程序头。第一遍在分配资源前验证整个布局，第二遍建立 VMA 并填页。这样即使最后一个段有错，也能在分配第一个物理页之前发现。

```c
static int
load_icode(unsigned char *binary, size_t size)
{
    struct elfhdr elf = {0};
    const unsigned char *ph_table = NULL;
    struct mm_struct *mm = NULL;
    uintptr_t previous_mem_end = 0;
    uint32_t previous_access = 0;
    uintptr_t last_vma_end = 0;
    bool entry_in_exec = 0;
    int ret = -E_INVAL_ELF;

    /* TODO 1 */
    /* TODO 2 */

    for (size_t i = 0; i < elf.e_phnum; ++i) {
        struct proghdr ph;
        memcpy(&ph, ph_table + i * sizeof(ph), sizeof(ph));

        if (ph.p_type != ELF_PT_LOAD) {
            continue;
        }
        /* TODO 3 */
    }

    if (!entry_in_exec) {
        ret = -E_INVAL_ELF;
        goto out;
    }

    /* TODO 4a */
    if (mm == NULL) {
        ret = -E_NO_MEM;
        goto out;
    }

    /* TODO 4b */
    if (ret != 0) {
        goto discard_mm;
    }

    for (size_t i = 0; i < elf.e_phnum; ++i) {
        struct proghdr ph;
        memcpy(&ph, ph_table + i * sizeof(ph), sizeof(ph));

        if (ph.p_type != ELF_PT_LOAD || ph.p_memsz == 0) {
            continue;
        }

        uintptr_t page_begin, page_end;
        uint32_t vm_flags, perm;
        /* TODO 5 */

        for (uintptr_t va = page_begin; va < page_end; va += PGSIZE) {
            struct Page *page;
            unsigned char *kva;
            bool fresh;

            /* TODO 6 */

            if (fresh) {
                /* TODO 7 */
            }

            /* TODO 8 */
        }
    }

    /* TODO B2 */
    ret = -E_UNIMP;
    goto discard_image;

discard_image:
    /* TODO 9a */
discard_mm:
    /* TODO 9b */
out:
    return ret;
}
```

`TODO B2` 后的两行是本批的**负值回滚出口**。填完本批后，即使所有段都装载成功，单独调用该版本仍会释放临时映像并返回 `-E_UNIMP`。第 2 批在这个位置继续使用同一次调用中的 `mm`，完成用户栈、执行上下文和地址空间交接后，再替换这两行。

## 三、逐项填写要求

### TODO 1～3　先证明 ELF 可以安全读取和装载

| 位置 | 你要完成的工作 | 通过条件与失败去向 |
|---|---|---|
| **TODO 1** | 检查 `binary` 和 `size`。确认缓冲区容得下 `struct elfhdr` 后，用 `memcpy` 读入局部 `elf`。按本项目的 ELF64、小端、RISC-V 可执行文件核对魔数、身份、版本及 `e_ehsize`。本地结构把魔数单列为 `e_magic`，后续身份字节在 `e_elf` 中。 | 空指针可用 `-E_INVAL`。头部截断、格式或目标不符用 `-E_INVAL_ELF`。都去 `out`。 |
| **TODO 2** | 检查 `e_phoff`、`e_phnum`、`e_phentsize`。框架按 `sizeof(struct proghdr)` 步进，因此必须先确认表项大小与它一致。先验证表起点，再用剩余字节数判断能否容纳全部表项，最后才能赋值 `ph_table`。 | 两遍循环中的每一次 `memcpy` 都能读到完整表项。缺少程序头表、表截断或大小不符，带 `-E_INVAL_ELF` 去 `out`。 |
| **TODO 3** | 逐个验证 `ELF_PT_LOAD` 的文件范围、内存范围、对齐和共享页兼容性。用 `previous_mem_end` 记录上一个非空段的**字节末端**，用 `previous_access` 记录其访问权限。检查 `e_entry` 是否落在某个可执行段的实际内存范围内，据此设置 `entry_in_exec`。 | 所有段验证完才创建 `mm`。任一段无效，带 `-E_INVAL_ELF` 去 `out`。落在可执行段末页的对齐填充里，不能算入口有效。 |

项目里的字段名是 `p_va`，目标地址取自这里。`p_pa` 不参与本次装载。程序头可能位于未对齐的字节地址，框架把它复制到局部结构后再读取字段。[本项目 ELF 结构和标志](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/elf.h:9>)

**TODO 3 的四个边界判断值得单独对照。**

- **文件长度。** 先确认 `p_filesz <= p_memsz`。有文件字节时，先确认 `p_offset <= size`，再用 `size - p_offset` 检查文件数据长度。`p_memsz == 0` 的段只有在 `p_filesz` 也为零时才能跳过。`p_filesz == 0` 且 `p_memsz > 0` 是纯 BSS，仍需要内存。
- **用户地址。** 非空段必须完整落在 `[USERBASE, USERTOP)`。先用起点和可用余量证明末端可表示，再计算 `p_va + p_memsz` 和页对齐端点。当前宏值是 `USERBASE = 0x00200000`、`USERTOP = 0x80000000`，`USER_ACCESS` 接收左闭右开区间。[内存布局和范围宏](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/memlayout.h:63>)
- **段对齐。** 段首可以落在页中间。核对文件偏移与虚拟地址的对齐关系。`p_align` 大于 1 时应为 2 的幂，且两者对它取余应一致。可装载段按 `p_va` 递增排列，第二遍对共享边界页的处理依赖第一遍已经核对这个顺序。[ELF 程序头规范](https://gabi.xinuos.com/elf/07-pheader.html)
- **共享页策略。** 本框架选择支持**字节范围互不重叠、页权限一致**的段共用一页。若两个非空段实际占用同一字节，或同一页一段要求 `RX`、另一段要求 `RW`，本版在预检时报 `-E_INVAL_ELF`。这是给本实验装载器选定的兼容范围。一个硬件 PTE 只能表达一组页权限，直接取并集会让示例中的代码也可写。

### TODO 4～8　建立私有映像并填页

| 位置 | 可用接口与填写要求 | 完成条件与失败去向 |
|---|---|---|
| **TODO 4a / 4b** | 用 `mm_create` 创建局部 `mm`，再用 `setup_pgdir` 建根页目录，把后者的返回值交给 `ret`。`mm_create` 已初始化 VMA 链表、空页目录和零引用计数。 | 创建 `mm` 失败去 `out`。建根页目录失败去 `discard_mm`。成功后保持 `mm_count == 0`，活动页表和 `current->mm` 均保持原值。[`mm_create`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:42>) |
| **TODO 5** | 用 `ROUNDDOWN`、`ROUNDUP`、`PGSIZE` 求出整段的 `page_begin` 和 `page_end`。把 `ELF_PF_*` 分别转换为 VMA 的 `VM_*` 和叶 PTE 的 `PTE_U` 加相应 `PTE_R/W/X`。调用 `mm_map` 登记本段**尚未登记**的连续页范围，更新 `last_vma_end`。 | `page_begin` 仍指向整段第一页，后续复制要访问共享的首部页。`last_vma_end` 只帮助排除已登记的页，两个段之间的空洞仍应保留。新范围为空时跳过 `mm_map`。映射出错，保留其负返回值，去 `discard_image`。 |
| **TODO 6** | 用 `get_page(mm->pgdir, va, NULL)` 查询当前页。已由前段建立的共享页继续使用。缺页时用 `pgdir_alloc_page` 分配并映射，记录 `fresh`，再通过 `page2kva` 取得 `kva`。 | 同一用户虚拟页只有一个映射引用。复用已有页时无需增加引用计数。分配失败设 `-E_NO_MEM`，去 `discard_image`。通过 `kva` 写入也适用于最终只读的代码页。 |
| **TODO 7** | 用 `memset` 初始化刚分配的整页，覆盖页首填充、可能的 BSS 和页尾填充。`fresh` 的含义是“本次刚建立这一个页映射”。 | 该页第一次写入文件数据前已全部为零。后续段复用它时保留已有内容。这一步本身没有独立的分配失败路径。 |
| **TODO 8** | 求当前页 `[va, va + PGSIZE)` 与段的文件支持区间 `[p_va, p_va + p_filesz)` 的交集。只对非空交集调用 `memcpy`。源偏移从 `p_offset` 加上段内位移得到，目标偏移相对于当前页的 `kva` 计算。 | 每次复制都不跨当前页，首尾非对齐和跨页内容都能落对。纯 BSS 只需要已初始化的页。段内 `[p_va + p_filesz, p_va + p_memsz)` 自然保持为零，无需在段末再清一次整页。 |

这里有两个项目实现细节直接决定上述写法。`mm_map` 会自行把范围扩到整页，只建立 VMA。对共享边界页再次登记会形成重叠。`pgdir_alloc_page` 则会调用 `page_insert`，后者可能替换已有映射，所以共享页必须在分配前查找。新映射成功后，物理页引用已归映射层管理。[`mm_map`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:170>) · [`get_page`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:318>) · [`page_insert` 与 `pgdir_alloc_page`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:447>)

权限也要在预检和装载两遍保持一致。项目的 `PTE_USER` 包含完整 `RWX`，不适合直接赋给每个段。Sv39 中 `W=1、R=0` 是保留编码，`R/W/X` 全零表示下一级页表。按本框架严格保留权限的策略，预检应拒绝要求这两种叶映射的非空段。`pte_create` 已负责有效位。[项目 PTE 标志](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/mmu.h:73>) · [`pte_create`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:170>) · [RISC-V 页表权限](https://docs.riscv.org/reference/isa/v20240411/priv/supervisor.html)

### TODO 9　按已取得的资源回滚

| 到达位置时持有的资源 | 入口 | 你要填写的清理 |
|---|---|---|
| 只有借用的 `binary`，尚无 `mm` | `out` | 直接返回已有负错误码。 |
| 有 `mm`，根页目录尚未建成 | `discard_mm`，即 **TODO 9b** | 用 `mm_destroy` 释放 VMA 元数据和 `mm`，随后到 `out`。 |
| 根页目录已建成，可能还有部分 VMA、页表及映射页 | `discard_image`，即 **TODO 9a** | 先用 `exit_mmap` 撤销该 `mm` 的用户映射并清理下级页表，再用 `put_pgdir` 释放根页目录，然后自然落入 `discard_mm`。 |

**先登记 VMA，再分配它覆盖的页。** `exit_mmap` 依靠 VMA 链表找到装载中的映射。已经成功映射的页由解除映射路径减引用。`pgdir_alloc_page` 在插入失败时也会自行释放刚申请的数据页。这两类都无需在 `load_icode` 里额外 `free_page`。清理标签还应保留最初的负错误码，尤其注意前一次 `mm_map` 成功后 `ret` 可能已经是零。[`exit_mmap`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:209>) · [`mm_destroy`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:156>) · [`pgdir_alloc_page` 的失败处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:483>)

有一处回收依赖需要留给联调核实。现有 `exit_range` 按当前 VMA 涉及的中间目录项判断是否释放上一级目录。当多个 VMA 共用同一上级目录、却使用不同下级页表时，可能遗漏下级页表页。如果回滚后空闲页数对不上，这里应与内存模块负责人一起检查。[`exit_range` 的目录释放判断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:371>)

## 四、本批检查标准

1. **用一个非对齐段手算复制边界。** 假设 `p_va = 0x00800020`、`p_filesz = 0x1000`、`p_memsz = 0x1100`。第一页应复制 `0xFE0` 字节，第二页复制 `0x20` 字节，紧随其后的 `0x100` 字节为 BSS。用这个例子能检查源指针和目标页内偏移是否各自算对。
2. **用两个同页段检查数据是否保留。** 让后一段从前一段末页的剩余部分开始，权限相同。沿代码走一遍，预期只分配、清零该物理页一次，两个段的文件内容和各自的 BSS 都正确。再检查纯 BSS、程序头表截断、`p_filesz > p_memsz`、虚拟末端溢出和入口落在填充区这几种情况。
3. **沿每条失败路径点一次资源。** 分别从创建 `mm` 失败、建根目录失败、第二个 VMA 失败，以及已经填过一页后分配失败的位置往下走。检查返回值为负，每份已取得的资源只交给一个释放路径，`current` 和旧映像始终可用。
4. **分别验证编译和输入布局。** 填写后，可在项目的 `code` 目录用 `make obj/kern/process/proc.o` 检查本文件的语法、类型和接口调用。用 `make obj/__user_hello.out obj/__user_testbss.out` 构建用户 ELF，再用 `riscv64-unknown-elf-readelf -h -lW obj/__user_testbss.out` 核对入口以及各 `LOAD` 段的偏移、地址、`FileSiz`、`MemSiz` 和权限。对象文件编译只覆盖编译问题，`readelf` 只描述输入文件。实际页内容、失败回收和首次进入用户态仍需后续运行验证。[用户 ELF 的构建规则](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/Makefile:121>)

本轮只做了源码核对。等你发回填好的 `load_icode`，我先检查段边界、共享页和清理路径，再根据你的实现指导验证。

</details>

<a id="b-round-06"></a>

<details>
<summary>第 6 条 · 检查 ELF 入口、段映射和回滚</summary>

**张祎然**

```markdown
# [PROMPT]

我已填写并保存 load_icode 第 1 批的 TODO 1～9，请检查当前工作区中的实际实现。



TODO B2 仍按框架保留，用户栈、trapframe、地址空间交接和最终成功路径尚未实现。本轮先检查第 1 批，不进入下一批。

# [RELY]

以当前 proc.c、相关内存管理接口、ELF 定义，以及你上一轮给出的框架要求为准。请实际读取我保存后的代码，不要根据之前的框架推测我已经正确完成。

# [GUARANTEE]

1. 只检查和验证，不直接修改源码。
2. 发现问题时指出具体位置、原因和修改方向，让我自己修正，不直接给完整替换实现。
3. 不修改成员 A、C 的代码，不补空函数或绕过检查来通过整核链接。
4. 将我的实现问题与现有依赖问题分开说明，尤其注意之前发现的 exit_range 回收问题。
5. 不把对象文件编译通过当作段装载、资源回收或用户态启动已经验证通过。

# [SPECIFICATION]

请重点检查：

1. ELF 头和程序头表是否先验证范围再读取，长度计算是否可能溢出。
2. 各段的文件范围、用户地址范围、权限、对齐及入口检查是否正确。
3. 共享边界页是否避免重复登记 VMA、重复分配和重复清零。
4. 非页对齐、跨页复制、纯 BSS 和零长度段是否正确处理。
5. 每条失败路径的错误码、资源所有权和释放顺序是否正确。
6. 当前进程、活动页表及旧映像是否保持不变。
7. 本批末尾是否仍按约定回滚并返回 -E_UNIMP。

用表格列出“检查项｜结果｜问题位置及原因”。如果条件允许，再执行对象文件编译，并如实说明验证范围；如果被依赖或环境阻塞，说明具体原因。



检查完成后停止，等我修正或确认后再进入第 2 批。
```

**助手（进度）**

我会先定位你保存的 `proc.c`，逐条对照 ELF 边界、共享页和回滚路径，再检查能否单独编译 `proc.o`。审查意见会标到具体代码行，区分本次实现和已有内存管理依赖。

**助手（进度）**

已读到你保存的 `load_icode`。共享页的登记、分配和清零都有对应判断，末尾也保留了负值回滚。入口检查还少一个 RISC-V 对齐条件，我会结合实际目标文件和 `sepc` 的规则说明它的影响。

**助手回复**

已读取 `lab5` 工作区中你保存的实现。**第 1 批有一处建议修正：`e_entry` 已检查是否落在可执行段内，但还缺少 RISC-V 指令地址的对齐检查。** 共享页、跨页复制、BSS 和本函数的回滚顺序均符合上一轮框架。`proc.o` 已交叉编译通过。[本次审查的 `load_icode`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:553>)

**[P2] 校验 ELF 入口的指令对齐**

当前条件会接受落在可执行段内的奇数入口。RISC-V 的 sepc 最低位恒为零，后续 sret 无法跳到 ELF 声明的那个字节地址。建议在创建 mm 前把不满足目标指令对齐的入口归入现有的 -E_INVAL_ELF 路径。本次构建启用了 RVC，应允许按 2 字节对齐的入口。

[查看代码（第 633–635 行）](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:633>)

| 检查项 | 结果 | 问题位置及原因 |
|---|---|---|
| ELF 头与程序头表 | 静态检查通过 | 566～594 行先检查指针和头部长度，再用 `memcpy` 读取。程序头表先验证 `e_phoff <= size`，随后用剩余长度除以表项大小来检查数量，通过后才构造 `ph_table`。 |
| 段的文件范围、用户范围与对齐 | 静态检查通过 | 599～622 行先检查 `p_filesz <= p_memsz`，再用减法验证文件和用户地址范围，最后才计算末端。页内偏移一致性、`p_align` 为 0、1 或 2 的幂时的处理均正确。 |
| 权限与入口 | **入口需补对齐** | 623～638 行正确拒绝无法表示的叶页权限、字节重叠和同页权限冲突。入口按可执行段的实际字节范围检查，也排除了页尾填充。剩余问题是奇数入口仍可通过。异常返回路径会把入口写入 `sepc`。[异常返回代码](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:88>) · [RISC-V `sepc` 规范](https://docs.riscv.org/reference/isa/v20240411/priv/supervisor.html) |
| 共享边界页 | 静态检查通过 | 686～714 行用 `last_vma_end` 跳过已登记的 VMA 范围，复制循环仍从本段的 `page_begin` 开始。`get_page` 找到旧页时，代码会复用它，保留原内容和引用计数。 |
| 非页对齐、跨页复制、纯 BSS、零长度段 | 静态检查通过 | 605～608、697～723 行只清零新页，再复制当前页与文件数据区的交集。纯 BSS 不读取文件。零内存长度段在确认文件长度也为零后跳过。段首偏移 `0x20`、文件长度 `0x1000` 的例子，按本版计算恰好复制 `0xFE0` 和 `0x20` 两部分。 |
| 失败码与资源所有权 | 本函数检查通过 | 645～655、689～708、730～736 行区分了只有 `mm` 和已取得根页目录两种情况。`mm_map` 的错误原样传回，分配页失败返回 `-E_NO_MEM`。完整回滚按 `exit_mmap → put_pgdir → mm_destroy` 执行，没有重复释放映射页或借用的 `binary`。底层回收问题见下。 |
| 当前进程、活动页表与旧映像 | 静态检查通过 | 645～725 行操作的是局部 `mm->pgdir`，通过 `page2kva` 填页。该函数没有挂接 `current->mm`、写 `satp` 或释放旧映像。 |
| 第 1 批末尾 | 符合约定 | 727～728 行设置 `-E_UNIMP` 后进入 `discard_image`，清理完才返回。实际文件用这两行保留了 B2 的行为占位，没有字面上的 `TODO B2` 注释。 |

**已有内存管理依赖**

- **`exit_range` 的回收问题仍在。** 它只遍历当前 VMA 涉及的中间目录项，就决定是否释放上一级目录。多个 VMA 共用上级目录、使用不同下级页表时，可能提前释放父目录，遗留下级页表页。你的 `discard_image` 调用顺序正确，这个问题应由内存模块负责人核对。[`exit_range` 的释放判断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)
- `get_pte` 在新建两级**非叶**页表项时都设置了 `PTE_U`。RISC-V 规范要求非叶项的该位清零。这是后续硬件页表遍历的兼容性问题，与你在 `load_icode` 中给**用户叶页**设置 `PTE_U` 是两个位置。[`get_pte`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) · [RISC-V 页表规范](https://docs.riscv.org/reference/isa/v20240411/priv/supervisor.html)

**编译验证**

在 WSL Ubuntu 22.04 中，使用项目 Makefile 和 `riscv64-unknown-elf-gcc 15.1.0` 成功生成了 ELF64 RISC-V `proc.o`。默认 `-O2` 会省略当前尚无调用方的 `static load_icode`，因此我又用同一份源码加 `-fkeep-static-functions` 单独编译了一次，并用 `nm` 确认目标文件包含 `t load_icode`。两次产物均位于临时目录，项目源码未改动。

这验证了函数能够生成 RISC-V 目标代码。实际装入的页内容、回滚前后的空闲页数和用户态启动，本轮均未做运行验证。

</details>

<a id="b-round-07"></a>

<details>
<summary>第 7 条 · 第 2 批：用户栈与 TrapFrame 框架</summary>

**张祎然**

```markdown
# [PROMPT]

第 1 批的入口对齐问题已经修正，相关编译和测试也已完成。请基于当前保存的实现，直接提供 load_icode 第 2 批的待填框架：用户栈、trapframe、地址空间挂接和成功收尾。



我自己编写实现，你负责提供框架和填写要求，不直接修改项目文件，不给完整答案。



本批一次给齐上述功能，不拆成每轮只写一两行。

# [RELY]

以当前工作区的 load_icode 为基础，结合 memlayout.h、proc.h、trap.h、trapentry.S、riscv.h，以及现有内存管理和页表切换接口。



第 1 批已经完成 ELF 校验、段装载及对应清理，入口对齐也已补齐。当前末尾仍通过 -E_UNIMP 进入回滚路径，本批需要补上真正的成功路径。

# [GUARANTEE]

1. 保留第 1 批已经检查通过的代码，不重复修改入口对齐检查。
2. 只提供本批需要新增或替换位置的框架，说明前后衔接，不重新贴出整个函数。
3. 新增待填位置从 TODO 10 开始编号，填写要求在代码块外说明，不把完整实现写进注释或伪代码。
4. 本轮不实现 do_execve、kernel_execve 等后续函数，但要明确它们与 load_icode 的职责和调用前提。
5. 不修改其他成员的代码，不修改函数签名、结构体和已有接口。
6. exit_range 和非叶页表项 PTE_U 的问题继续作为依赖问题记录，不在 load_icode 中绕过或代替修复。

# [SPECIFICATION]

## 一、明确本批接口前提

先简要说明：

- 调用 load_icode 前，旧地址空间应由后续 do_execve 如何处理。
- current->tf 必须满足什么条件。
- 普通用户 exec 和首次从内核线程启动用户程序，在异常帧来源上有什么区别。
- load_icode 本批负责准备什么，哪些工作仍由后续 kernel_execve 和异常返回路径完成。

不要未经核实就重新选择异常帧地址，也不要让 current->tf 指向已经失效的 C 局部变量。

## 二、提供待填框架

### 1. 建立用户栈

根据实际用户栈范围和保护页约定，登记栈 VMA，并分配、映射和初始化启动时需要的物理页。



明确整个栈区大小与初始实际分配页数的区别，说明页数选择依据，并处理栈区与 ELF 段冲突、VMA 创建失败和物理页分配失败。

### 2. 准备 trapframe

说明用户栈指针、ELF 入口和状态寄存器分别对应哪些字段。



根据当前异常返回代码，说明相关状态位需要怎样设置或保留，特别注意当前项目依赖的 SUM 设置。



在仍可能失败的阶段，不要提前破坏原有异常帧；首次启动所需的稳定异常帧，应明确为后续 kernel_execve 的调用前提。

### 3. 完成地址空间交接

安排新 mm 的引用计数、current->mm、current->pgdir、活动页表和 TLB 更新。



区分 mm->pgdir 的内核虚拟地址与 current->pgdir 使用的物理地址，说明交接顺序及资源所有权变化。



把可能失败的分配和检查放在最终交接之前，避免交接后再进入释放新映像的回滚路径。

### 4. 接通成功和失败路径

指出原来 -E_UNIMP 阶段性出口应替换的位置。



成功时完成本函数职责并返回成功，不再释放已经交给进程的新地址空间；失败时进入正确的清理路径，保留原始错误码。



本函数完成映像和执行状态准备，不直接执行 sret，也不在本轮实现 kernel_execve。

## 三、填写要求与检查标准

按“本批目标 → 新增或替换位置 → 待填框架 → 各 TODO 要求 → 检查标准”的顺序输出。



说明哪些内容可以静态检查或单独编译，哪些必须等后续启动链及其他成员的依赖完成后才能运行验证。



给完第 2 批框架后停止，等我填写并保存，再检查实际代码。
```

**助手（进度）**

我会对照你保存的 `load_icode`、栈保护约定和异常返回汇编，核实哪些操作可能失败，以及从哪一步开始可以把新地址空间交给进程。框架只列出本批要替换的部分。

**助手（进度）**

当前源码把栈底第一页当作保护页，`mm_map` 又只先检查待登记区间的起点。第 1 批已经保存了最高 ELF 映射末端 `last_vma_end`，本批可以直接用它检查整个栈区是否冲突。

**助手回复**

## 一、本批目标与接口前提

第 2 批要把已经装好 ELF 段的局部 `mm` 交给当前进程。**交接前，任何失败都走现有回滚路径；交接后，只剩恢复中断状态和成功返回。** 我核对了保存版，第 640 行已经包含入口对齐检查，本批只需替换函数末尾的两行。[当前 `load_icode`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:640>)

先约定三个调用前提。

1. **旧地址空间由后续 `do_execve` 处理。** 按本实验先回收旧映像的流程，`do_execve` 先保证程序名和 ELF 均可从内核侧继续读取。若有旧 `mm`，先切到 `boot_pgdir_pa` 并刷新 TLB，同步 `current->pgdir`，摘下 `current->mm`，再放掉旧 `mm` 的引用。只有最后一个引用消失时才释放映射、根页表和 `mm`。进入 `load_icode` 时，约定 `current->mm == NULL`。若旧映像已经释放，装载失败后由调用方完成失败收尾，不能用旧 `epc` 返回用户态。[当前 `sys_exec` 的内核缓冲区](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:112>)
2. **普通用户 `exec` 复用本次系统调用的异常帧。** `trap()` 在分发前把本次 `tf` 放入 `current->tf`，分发后会恢复旧指针。汇编最终从栈上的那份实际异常帧恢复寄存器。因此 `load_icode` 应更新这份帧的**内容**，保留它的地址。[`trap()` 对异常帧的管理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:251>)
3. **首次由内核线程启动时，后续 `kernel_execve` 要先确认稳定的目标帧。** `copy_thread` 已在进程内核栈顶留出一份 trapframe。`kernel_execve` 应核实该槽属于当前进程、不会覆盖活跃的 C 调用帧，而且随后确实会交给 `forkrets`。这一点很重要，因为 `RESTORE_ALL` 返回用户态时会把**异常帧末端**写入 `sscratch`，作为下次陷入时的内核栈顶。`load_icode` 只准备帧和地址空间，首次转入 `forkrets → __trapret` 由 `kernel_execve` 完成，`sret` 由现有汇编执行。[`copy_thread` 的栈顶布局](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:340>) · [异常返回汇编](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:68>)

## 二、新增或替换位置

在段装载循环结束之后、`discard_image:` 标签之前，替换现有的 `ret = -E_UNIMP;` 和 `goto discard_image;`。下方三个清理标签继续使用。这里可以直接使用第 1 批留下的 `elf`、`mm`、`ret` 和 `last_vma_end`。[替换位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:727>)

## 三、待填框架

```c
    const uintptr_t stack_top = USTACKTOP;
    const uintptr_t stack_bottom = USTACKTOP - USTACKSIZE;
    const size_t initial_stack_pages = 4;
    struct trapframe *target_tf;
    struct trapframe next_tf = {0};
    uintptr_t new_pgdir_pa;
    bool intr_flag;

    /* TODO 10 */

    /* TODO 11 */
    if (ret != 0)
    {
        goto discard_image;
    }

    for (size_t i = 0; i < initial_stack_pages; ++i)
    {
        uintptr_t va;
        struct Page *page;

        /* TODO 12 */
    }

    /* TODO 13 */

    /* TODO 14 */

    local_intr_save(intr_flag);
    {
        /* TODO 15 */
    }
    local_intr_restore(intr_flag);

    return 0;
```

## 四、各 TODO 的填写要求

**TODO 10　确认交接对象。** 先检查 `current`，再取得 `target_tf`。核对旧地址空间已经脱开、`current->tf` 有效，并符合上面的调用约定。首次启动时，帧的生命周期和栈顶位置由调用方保证，仅靠非空检查无法证明这两点。前提不成立时，可设 `ret = -E_BAD_PROC` 后去 `discard_image`。此时新 `mm` 已有段映射，不能只走 `discard_mm`。

**TODO 11　检查冲突，登记完整栈 VMA。** 本项目 `PGSIZE` 为 4096，`USTACKPAGE` 为 256，完整栈区是 `[0x7ff00000, 0x80000000)`，共 1 MiB。登记整个区间，VMA 属性使用 `VM_READ`、`VM_WRITE`、`VM_STACK`。最低一页属于这个 VMA，`user_mem_check` 对它另有栈底写保护检查。[栈范围](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/memlayout.h:63>) · [栈底保护约定](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:351>)

这里可以直接利用你的 `last_vma_end`。它是全部已登记 ELF 页的最高右端点，而栈顶就是 `USERTOP`。因此：

- `last_vma_end` 等于 `stack_bottom` 时，两个区间恰好相邻，可以建栈。
- `last_vma_end` 大于 `stack_bottom` 时，ELF 已占用栈保留区，带 `-E_INVAL_ELF` 回滚。
- 确认无冲突后调用 `mm_map`，由 `ret` 接住它的原始返回值。单查 `find_vma(mm, stack_bottom)` 会漏掉**整个 ELF 段落在栈区内部**的情形。[`mm_map` 的重叠检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:170>)

**TODO 12　分配并清零启动所需的栈页。** 框架选择从栈顶向下预分配 **4 页，即 16 KiB**，给 `_start → umain → main` 和早期函数调用使用。4 是本框架的启动策略，仓库常量规定的是整个栈区的 256 页。当前源码也没有完整的普通栈缺页增长实现，因此后续只能把这 4 页视为已经可访问的启动栈。[用户程序入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/initcode.S:3>)

循环第一次应映射 `0x7ffff000`，最后一次映射 `0x7fffc000`。每次用 `pgdir_alloc_page` 在新页表中建立用户可读、可写、不可执行的页，再通过 `page2kva` 和 `memset` 清零整页。注意项目的 `PTE_USER` 包含执行位。栈顶地址本身是右开端点，栈底保护页也要保持无有效 PTE。分配失败时设 `-E_NO_MEM` 并去 `discard_image`，先前成功的栈页已归映射层管理。[页权限定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/mmu.h:73>) · [`pgdir_alloc_page`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:483>)

**TODO 13　准备局部 `next_tf`。** 这一阶段只填写草稿。`next_tf` 是 C 局部变量，最终把它的内容复制到 `target_tf`，不能把它的地址存入 PCB。

| 字段 | 填写要求 |
|---|---|
| `gpr.sp` | 使用 `stack_top`。它满足 16 字节对齐，用户栈第一次向下增长时会进入最高的已映射页。 |
| `epc` | 使用第 1 批已经验证过的 `elf.e_entry`。 |
| `status` 的 `SPP`、`SPIE`、`SIE` | 从可信的内核 `sstatus` 基线构造，保留执行宽度等既有架构设置。目标为 `SPP=0`、`SPIE=1`、`SIE=0`。这样 `sret` 返回 U 态，并把 `SPIE` 恢复到 `SIE`。汇编写回 `sstatus` 时尚有通用寄存器待恢复，故帧中要清 `SIE`。 |
| `status` 的 `SUM` | 保证 `SUM=1`。当前 `idt_init` 启用了它，`copy_from_user` 和 `copy_to_user` 会在 S 态直接访问用户虚拟地址。如果把新状态简单写成只有 `SPIE`，后续系统调用可能在内核拷贝用户数据时缺页。 |
| 其余通用寄存器、`cause`、`tval` | 使用草稿的零初值，避免将旧程序或内核线程的寄存器内容带入新映像。 |

字段对应关系以本仓库的 `struct trapframe` 为准。这里写的是将来由汇编恢复的状态，当前 CPU 的 `sepc`、`sstatus` 和 `sscratch` 由异常返回路径处理。[trapframe 定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.h:42>) · [内核启用 SUM](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:40>) · [用户内存拷贝](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:226>) · [RISC-V 状态位语义](https://docs.riscv.org/reference/isa/v20240411/priv/supervisor.html)

**TODO 14　算好根页表物理地址，结束所有可能失败的工作。** `mm->pgdir` 是内核可解引用的虚拟地址。用项目的 `PADDR` 得到根页表的**物理字节地址**，保存在 `new_pgdir_pa`。此刻栈和段都应准备完毕，`next_tf` 已可用于返回，`mm_count(mm)` 仍为 0。到这里为止，任一错误都可以安全走 `discard_image`。[`PADDR`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:55>)

**TODO 15　在短临界区内完成交接。** 用 `mm_count_inc` 给当前进程取得一次引用，将新 `mm` 和根页表物理地址登记到 PCB。按 `proc_run` 的约定切换活动页表并刷新 TLB。`lsatp` 接受物理**字节地址**，内部已经右移得到页号，调用者不要再移一次。在恢复中断之前，把 `next_tf` 按值交给原来的 `target_tf`。完成后，新 `mm` 的引用计数应为 1，函数经框架末尾返回 0，这条路径不再进入回滚标签。[进程页表切换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:491>) · [`lsatp`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/riscv.h:245>) · [`flush_tlb`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:164>)

还有两种同步要分清。项目的 `flush_tlb()` 执行 `sfence.vma`，负责地址翻译。对于刚由内核写入、即将在本 hart 执行的 ELF 代码，RISC-V 的本地取指同步使用 `fence.i`，位置应在最后一次写代码之后、首次用户取指之前。[RISC-V 取指同步规范](https://docs.riscv.org/reference/isa/v20240411/unpriv/zifencei.html)

## 五、检查标准

| 验证阶段 | 检查什么 |
|---|---|
| 静态检查 | 分别走一遍 ELF 恰好止于栈底、ELF 段完全落在栈区内部、第三个栈页分配失败这三条路径。失败时错误码明确，新 `mm` 引用计数仍为 0，目标异常帧的原始内容未被覆盖。 |
| 对象文件编译 | `make obj/kern/process/proc.o` 可检查类型、字段和接口。若 `load_icode` 还没有调用方，默认 `-O2` 可能省略它，可沿用第 1 批的 `-fkeep-static-functions` 补充编译检查。 |
| 启动链联调 | 待 `do_execve`、`kernel_execve` 和启动线程接通后，在 `sret` 前对照 `sepc`、`sp`、`sstatus`、`sscratch` 和 `satp`。再观察用户 `_start` 实际执行，以及第一次用户系统调用能否用正确的内核栈陷入并返回。 |
| 内存依赖联调 | `exit_range` 的多 VMA 回收问题会影响空闲页数回归，`get_pte` 给非叶项设置 `PTE_U` 的问题会影响实际页表遍历。两项继续记录在内存模块，B 的装载器沿用现有接口。[`exit_range`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>) · [`get_pte`](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) |

本轮只核对了现有源码并给出框架。等你填写保存后，再按这些条件检查实际实现。

</details>

<a id="b-round-08"></a>

<details>
<summary>第 8 条 · 检查用户栈、首个执行现场和页表交接</summary>

**张祎然**

```markdown
# [PROMPT]

我已填写并保存 load_icode 第 2 批的 TODO 10～15，请读取当前工作区中的实际代码，检查用户栈、trapframe、地址空间交接和成功收尾。



本轮只检查和验证，不直接修改源码，不进入 do_execve 等下一批任务。

# [RELY]

以当前保存的 load_icode、上一轮框架要求，以及实际内存管理、页表切换和异常返回接口为准。



第 1 批 ELF 校验、段装载和入口对齐已经完成，请重点检查本批新增部分与原有代码的衔接，不根据框架推测我已经正确实现。

# [GUARANTEE]

1. 发现问题时指出具体位置、原因和修改方向，让我自己修正，不直接给完整替换实现。
2. 不修改其他成员的代码，不为通过编译或测试补空函数、替换真实依赖或绕过检查。
3. 区分我的实现问题与现有依赖问题，继续记录 exit_range 和非叶页表项 PTE_U 的问题。
4. 如实区分静态检查、编译、独立测试和完整启动链验证，不能把编译通过表述为用户态启动通过。

# [SPECIFICATION]

请重点检查以下内容。

## 一、用户栈

- 完整栈 VMA 的范围、属性，以及与 ELF 段的冲突检查是否正确。
- 是否只按本批约定实际分配栈顶下方的 4 页，并将每页清零。
- 页权限是否为用户可读、可写、不可执行。
- 是否误映射栈顶右开端点，或给栈底保留页建立了有效映射。
- 任意一个栈页分配失败时，能否正确回滚此前取得的资源。

## 二、trapframe

- 是否保留原有 target_tf 的地址，仅在成功交接时按值更新其内容。
- 是否错误地让 current->tf 指向局部变量 next_tf。
- 用户 sp、epc，以及 SPP、SPIE、SIE、SUM 等状态位是否符合当前项目的异常返回要求。
- 在仍可能失败的阶段，原有异常帧是否保持未被覆盖。
- 对首次启动所需的稳定异常帧，是否明确依赖后续 kernel_execve 保证，而没有擅自假定任意非空指针都安全。

## 三、地址空间交接

- 是否遵守调用前旧地址空间已由 do_execve 脱开的约定。
- 新 mm 在交接前引用计数是否为 0，成功交给当前进程后是否恰好为 1。
- current->mm、current->pgdir 和实际活动页表是否一致。
- 是否正确区分根页表虚拟地址、物理字节地址和物理页号，避免重复右移。
- 页表切换、TLB 刷新和 fence.i 是否安排正确；取指同步是否覆盖两条 exec 路径。
- 临界区内是否已经没有可能失败的资源申请，结束时是否恢复原有中断状态。

## 四、成功与失败路径

- 原来的 -E_UNIMP 阶段性出口是否已被完整成功路径替换。
- 成功时是否返回 0，并保留已经交接的新映像。
- 成功路径是否可能误落入 discard_image 等清理标签。
- 交接之前的各个失败位置，是否保留正确错误码并完成对应清理。
- 是否存在释放正在使用的页表、重复释放、引用计数不匹配或提前破坏异常帧的问题。

请用表格给出“检查项｜结果｜问题位置及原因”，并进行当前条件允许的必要验证。



如果启动链或其他成员的依赖尚未就绪，请说明哪些结论已经验证、哪些仍需联调，不要通过临时绕过依赖来宣布整体通过。



检查完成后停止，等我修正或确认后再进入下一批。
```

**助手（进度）**

我会先读取你保存的 `load_icode`，沿栈页分配失败和成功交接两条路径核对页表、引用计数和异常帧，再用当前工具链验证实际代码。

**助手（进度）**

保存版把四个栈页都放在栈顶以下，原异常帧也只在成功交接时写回。我会在临时目录交叉编译，核对目标代码里的 `satp` 写入和两条栅栏指令，再用原项目的链接目标确认启动链目前卡在哪里。

**助手回复**

**第 2 批静态审查通过。** 我读取了当前保存的 `load_icode`。在“旧地址空间已脱开、目标异常帧有效”这两个调用前提下，未发现 TODO 10～15 需要你修改的地方。RISC-V 对象文件编译和反汇编已验证，首次进入用户态及分配失败后的实际空闲页数仍待联调。[本次审查的实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:727>)

| 检查项 | 结果 | 问题位置及原因 |
|---|---|---|
| 栈 VMA 与 ELF 冲突 | 通过 | 727～745 行登记 `[0x7ff00000, 0x80000000)`，属性为 `VM_READ \| VM_WRITE \| VM_STACK`。第 1 批留下的 `last_vma_end` 是最高 ELF 映射的右端点。等于栈底时允许相邻，大于栈底时报 `-E_INVAL_ELF`，也能识别完全落入栈区的 ELF 段。 |
| 四个栈页、清零和权限 | 通过 | 750～759 行实际分配的页基址从 `0x7ffff000` 向下到 `0x7fffc000`，每页清零 `PGSIZE` 字节。叶页有 `U/R/W`、无 `X`。栈顶右开端点和栈底保护页均未建立映射。 |
| 栈页分配失败 | 本函数回滚正确 | 743～759、783～789 行先登记 VMA，再分配物理页。任一页失败均以 `-E_NO_MEM` 进入 `discard_image`，此前映射成功的页由 `exit_mmap` 处理。`mm_map` 自身的错误码也原样保留。底层页表能否全部回收，受下述 `exit_range` 问题影响。 |
| 异常帧地址与写回时机 | 通过，首次启动前提待联调 | 731～736 行取现有 `current->tf`，777 行才按值写入 `*target_tf`。没有把 PCB 指向局部 `next_tf`，所有可失败的分配都在写回之前。这里实际只检查了非空。首次启动仍须由 `kernel_execve` 保证它是当前内核栈上持续有效、随后交给 `forkrets` 的同一份帧，因为汇编会用**帧末端**设置 `sscratch`。[异常返回汇编](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:72>) |
| 用户 `sp`、`epc` 和状态位 | 通过 | 762～766 行从零初始化的草稿设置 `sp = USTACKTOP`、`epc = elf.e_entry`。从当前 `sstatus` 构造的值满足 `SPP=0`、`SPIE=1`、`SIE=0`、`SUM=1`，与返回 U 态及本项目在 S 态拷贝用户内存的约定一致。 |
| 旧地址空间与新 `mm` 引用 | 本函数通过，旧根切换待联调 | 731 行拒绝 `current->mm != NULL`。它没有核验先前的活动 `satp`，旧根是否已安全切走仍由后续 `do_execve` 保证。新 `mm` 创建时计数为 0，失败路径保持为 0，仅在 772 行成功交接时增加一次，变为 1。[`mm_create` 的初值](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:55>) |
| 页表切换、TLB 与取指同步 | 通过，已核对机器指令 | 767～778 行用 `PADDR` 将根页表内核虚拟地址转成物理**字节地址**。PCB 和 `lsatp` 使用同一个值，仅由 `lsatp` 转成物理页号。成功路径依次执行 `csrw satp`、`sfence.vma`、`fence.i`。两种 `exec` 只要走这条公共成功路径，当前 hart 都会完成取指同步；两个调用方尚未接通。[`lsatp` 实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/riscv.h:245>) · [RISC-V 取指同步规范](https://docs.riscv.org/reference/isa/v20240411/unpriv/zifencei.html) |
| 临界区、成功与失败出口 | 通过 | 769～781 行的临界区内没有资源申请。代码写回异常帧、完成同步后按原状态恢复中断，并直接返回 0。原 `-E_UNIMP` 出口已移除。成功不会落入第 783 行的清理标签，所有回滚都发生在新页表成为活动页表之前。 |

### 实际验证范围

- **交叉编译与反汇编。** 在临时副本中用 GCC 15.1.0 编译了 `proc.o` 和 `trapentry.o`。默认 `-O2` 会省略当前尚无调用方的静态函数，因此又用 `-fkeep-static-functions` 编译，并在 `load_icode` 本身的反汇编中确认了上述三条指令及其顺序。
- **独立布局检查。** 20 项编译期断言通过，覆盖保存版中的四个栈页地址、区间边界、权限和 trapframe 布局。RV64 下该帧为 288 字节，`sp`、`status`、`epc` 的槽位与汇编吻合。另外，实际构建的 16 个用户 ELF 均未与预留栈区冲突。这些检查没有执行 `load_icode`，也没有测量内存不足时回滚前后的空闲页数。
- **整核构建。** 原样执行 `make bin/kernel` 时，GCC 15.1.0 在 `kmalloc.c` 第 92 行报错，`unsigned long kva` 被传给要求 `void *` 的 `kva2page`。构建停在编译阶段，尚未到链接。源码中 `do_execve`、`kernel_execve` 的启动链也尚未接通，因此没有 `sret` 或首个用户系统调用的运行结果。验证前后项目源文件哈希一致。[报错位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>) · [`kva2page` 签名](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:117>)

### 已有依赖问题

- `exit_range` 依据当前 VMA 扫到的目录项决定是否释放上一级目录。多个 VMA 共用该目录、却占用不同下级页表时，可能遗留下级页表页。应由内存模块核对整个目录是否已空；你的回滚标签无需额外 `free_page`。[目录释放判断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)
- `get_pte` 在第 298、312 行给新建的**非叶**页表项设置了 `PTE_U`，而 Sv39 要求非叶项的该位清零。你对用户栈**叶页**设置 `PTE_U` 是正确的，实际地址翻译仍受这个底层依赖影响。[建表位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) · [RISC-V 页表规范](https://docs.riscv.org/reference/isa/v20240411/priv/supervisor.html)

</details>

<a id="b-round-09"></a>

<details>
<summary>第 9 条 · 第 3 批：do_execve 框架</summary>

**张祎然**

```markdown
# [PROMPT]

收到，第 2 批 load_icode 的静态检查和编译验证已通过。现在进入第 3 批：do_execve。



我自己编写实现，请提供这个函数的完整待填框架、填写位置和各 TODO 的要求，不直接修改文件，不给完整答案，也不要拆成每轮只写一两行。

# [RELY]

以当前工作区的实际代码为准，重点核对：

1. proc.h 中 do_execve 的既有函数签名。
2. 已完成的 load_icode：要求调用时 current->mm == NULL、current->tf 有效；成功时已经挂接新 mm、切换页表并更新异常帧；失败时回收新映像，保留原异常帧内容。
3. sys_exec：传入的是已经复制到内核的 name、binary，调用 do_execve 返回后由 sys_exec 释放。
4. 首次启动时，后续 kernel_execve 会传入内核侧名称和内嵌 ELF，不能假设这些参数都来自 kmalloc。
5. set_proc_name 的固定长度复制行为，以及 mm 引用计数、地址空间释放和页表切换接口。

# [GUARANTEE]

1. 保留已经检查通过的 load_icode，不为方便实现而擅自改变其接口和行为。
2. 不修改 sys_exec、其他成员的函数、结构体和已有接口。
3. name、binary 按借用参数处理，不在 do_execve 中擅自释放。
4. 不允许旧映像已经销毁后，普通返回到原用户执行状态；也不能忽略调用方临时缓冲区的释放。
5. 本轮只实现范围内的框架，不进入 kernel_execve、do_exit 等后续函数。
6. 已知的 kmalloc.c 编译问题、exit_range 和非叶页表项问题继续单列，不在本函数中绕过。

# [SPECIFICATION]

## 一、先明确失败处理策略

请先核实当前 sys_exec 的清理约定，解决“do_execve 直接退出会跳过调用方缓冲区释放”的问题。



优先评估以下方式：



保留旧 mm 的有效引用，暂时将其从 current 脱开并切换到安全页表，使 current->mm == NULL；调用现有 load_icode；成功后再释放旧 mm 的引用，失败时恢复原 mm、PCB 页表地址及活动页表，再返回错误，让 sys_exec 执行自己的清理。



这与前面“装载前就销毁旧映像”的计划不同，请明确说明调整理由、引用计数如何保持，以及暂时同时持有新旧映像带来的内存开销。



如果实验要求明确不允许该方式，请指出依据并给出与现有参数所有权兼容的失败处理方案，不能为了沿用旧计划而留下泄漏或错误返回路径。



确定方案后再给框架。

## 二、给出完整待填框架

新增 TODO 从 16 开始，至少覆盖：

1. 检查当前进程、目标异常帧和输入参数，区分内核侧参数与用户指针，不重复把内核缓冲区当作用户地址校验。
2. 按 len 和 PROC_NAME_LEN 准备安全的名称缓冲区，避免 set_proc_name 固定长度复制时越界读取。
3. 保存后续需要的旧状态，说明旧 mm 的引用在各阶段由谁持有。
4. 在必要的短临界区内完成地址空间脱开和安全页表切换，不把整个 ELF 装载过程都放在关中断区间。
5. 调用已经完成的 load_icode，并分别处理成功和失败。
6. 成功时正确处理旧 mm 的引用及最终回收，更新进程名称，正常返回成功。
7. 失败时恢复所选方案要求恢复的状态，保留错误码，不重复回收 load_icode 已经释放的新映像。

必须覆盖首次装载时旧 mm 为 NULL，以及旧 mm 被其他进程共享的情况。不要改变 current->tf 的地址，也不要在本函数中直接执行 sret。



框架内只保留必要的 TODO 标记，具体要求放在代码块外，不提供逐行实现。

## 三、说明检查标准

用简短表格列出以下情况的预期结果：

- 内核线程首次装载成功或失败。
- 已有用户地址空间的进程替换程序成功或失败。
- 旧 mm 仍有其他引用。
- 名称过长、参数无效或 load_icode 返回错误。

重点说明各情况下的 mm 引用、活动页表、异常帧、进程名称和输入缓冲区由谁保留或释放。



区分当前可做的静态检查、编译检查与后续联调项目。给完本批框架后停止，等我填写并保存，再检查实际实现。
```

**助手（进度）**

我会先核对 `sys_exec` 在返回后释放哪些缓冲区、`set_proc_name` 实际读取多少字节，以及 `load_icode` 的成功和失败出口，再据此安排 `do_execve` 的引用交接和回滚框架。

**助手回复**

## 一、失败处理策略

**第 3 批采用“先脱开旧地址空间，装载成功后再释放旧引用”的方案。**

当前 `sys_exec` 已经检查用户地址，把名称和 ELF 分别复制到 `kernel_name`、`kernel_binary`。它调用 `do_execve` 后，会在同一个 `out` 出口释放两份缓冲区。若 `do_execve` 在装载失败时直接调用 `do_exit`，这两次 `kfree` 就没有机会执行。首次启动又会使用内核名称和内嵌 ELF，因此 `do_execve` 对两项输入都只借用，成功和失败都应返回调用方。[sys_exec 的复制、调用和清理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:120>)、[内嵌 ELF 的调用宏](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:529>)

现有 `load_icode` 要求调用时 `current->mm == NULL` 且 `current->tf` 有效。成功时，它已经给新 `mm` 增加一次引用、切换页表、按值更新异常帧并执行 `fence.i`。失败时，它沿自己的出口清理新映像，原异常帧内容保留。当前源码和可见评分脚本没有要求在调用它之前就物理释放旧页表。[装载前提](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:731>)、[装载提交和失败出口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:769>)

旧 `mm` 的引用按三个时刻处理：

| 时刻 | 旧 `mm` 的那一份引用 |
|---|---|
| 脱开时 | 当前进程把**已经计数的一份引用**暂交给本函数保存。计数不变，因此即使其他共享者此时退出，旧页表依然有效。 |
| 装载成功 | 新页表已经活动。此时对旧 `mm` 减一次引用，仅当结果为零时回收。 |
| 装载失败 | 把保留的引用交还给当前进程，恢复旧页表。计数不变，原进程可以接收错误返回。 |

这项调整的代价是峰值内存增加。装载期间，旧映像和正在建立的新映像同时驻留，普通用户 `exec` 还持有一份内核 ELF 副本。内存紧张时可能得到 `-E_NO_MEM`，但原程序仍有有效的地址空间可以继续执行。

## 二、填写位置和待填框架

当前 `proc.c` 的最后一个函数是 `load_icode`。把下面的定义放在它的结束花括号之后。`proc.h` 已声明相同签名，`load_icode` 和 `put_pgdir` 的定义都在前面，无需新增前置声明。框架中的 TODO 仅供填写定位，填完后保留仓库原有注释即可。[proc.c 填写位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:790>)、[proc.h 既有声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.h:85>)

```c
int
do_execve(const char *name, size_t len, unsigned char *binary, size_t size)
{
    char new_name[PROC_NAME_LEN + 1] = {0};
    struct mm_struct *old_mm;
    uintptr_t old_pgdir_pa;
    bool intr_flag;
    int ret;

    /* TODO 16 */
    /* TODO 17 */

    local_intr_save(intr_flag);
    {
        /* TODO 18 */
    }
    local_intr_restore(intr_flag);

    /* TODO 19 */

    if (ret != 0)
    {
        local_intr_save(intr_flag);
        {
            /* TODO 20 */
        }
        local_intr_restore(intr_flag);
        return ret;
    }

    if (old_mm != NULL)
    {
        bool last_owner;

        local_intr_save(intr_flag);
        {
            /* TODO 21 */
        }
        local_intr_restore(intr_flag);

        if (last_owner)
        {
            /* TODO 22 */
        }
    }

    /* TODO 23 */
    return 0;
}
```

## 三、各 TODO 的填写要求

| TODO | 要完成的工作 | 完成条件与易错点 |
|---|---|---|
| **16　检查调用前提** | 检查 `current`、`current->tf`、两个输入指针和两个长度。进程或异常帧缺失可返回 `-E_BAD_PROC`，空输入或零长度返回 `-E_INVAL`。 | 在改变任何状态前返回。入口允许 `current->mm` 为空或非空。传入的是调用方保证可读的内核缓冲区，用户地址检查已在 `sys_exec` 完成。普通 `exec` 使用当前系统调用帧，首次启动由后续 `kernel_execve` 提供在提交和异常返回期间都有效的帧。非空检查本身无法证明帧的生命周期。 |
| **17　准备名称** | 根据 `len`，最多从 `name` 读取 `PROC_NAME_LEN` 字节，放进已清零的 `new_name`。 | 本项目 `PROC_NAME_LEN` 为 15，`set_proc_name` 固定从源缓冲区读取 15 字节。短名称由本地数组补零，长名称截取前 15 字节，第 16 字节保持为零。这里无需对输入调用无界 `strlen`，也先不改 PCB 名称。[set_proc_name](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:112>) |
| **18　保存并脱开旧空间** | 在同一短临界区保存原 `current->mm` 和原 `current->pgdir`，让 PCB 表示当前暂用内核地址空间，并使活动页表与其一致。可用 `boot_pgdir_pa`、`lsatp` 和 `flush_tlb`。 | 临界区结束时应有 `current->mm == NULL`，PCB 和硬件都使用安全页表。旧引用计数不变。`old_pgdir_pa` 保存 PCB 原有的**物理字节地址**，首次装载也要保存。`lsatp` 内部已经右移，调用处不能再转换为页号。[proc_run 对页表地址的使用](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:494>)、[lsatp](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/riscv.h:245>) |
| **19　调用装载器** | 用借来的 `binary` 和 `size` 调用一次 `load_icode`，把实际返回值存入 `ret`。 | 在 TODO 18 的临界区外调用。恢复调用前的中断状态即可，若原先已关中断，不主动打开。ELF 校验、分配、异常帧写入和取指同步都沿用装载器。 |
| **20　装载失败时恢复** | 把保存的旧 `mm`、PCB 页表地址和活动页表一起恢复，并刷新 TLB。 | 返回原始 `ret`。旧 `mm` 为空时也能恢复原内核页表，全程无需解引用空指针。此处不增减旧引用，不再清理新映像，也不改名称或异常帧。 |
| **21　释放旧引用** | 用 `mm_count_dec` 交出本函数保留的那一份引用，根据**递减后的返回值**设置 `last_owner`。 | 每次成功替换只减一次。当前计数接口是普通读改写，短临界区内完成递减和判零。若结果仍大于零，其他进程继续使用旧空间。[mm_count_dec](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.h:88>) |
| **22　回收最后一份旧映像** | 仅对引用已归零的 `old_mm`，依次处理用户映射、根页表、VMA 和 `mm` 描述符，对应 `exit_mmap` → `put_pgdir` → `mm_destroy`。 | 此时新页表已活动，较长的回收过程放在短临界区外。三个接口的实参都是 `old_mm`。成功后的 `current->mm` 指向新映像。[exit_mmap](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:209>)、[put_pgdir](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:313>)、[mm_destroy](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:156>) |
| **23　提交名称并返回** | 用准备好的 `new_name` 调用 `set_proc_name`，让成功路径返回 `0`。 | 到达这里后没有可能失败的资源申请。保留装载器提交的新 `mm` 和帧内容，全函数保持 `current->tf` 的地址不变。返回调用方后，普通路径先释放输入副本，再沿异常返回路径进入新程序。 |

## 四、检查标准

| 场景 | `mm` 与活动页表 | 异常帧与名称 | 输入缓冲区 |
|---|---|---|---|
| 内核线程首次装载成功 | 旧 `mm` 为空。新 `mm` 引用为 1，PCB 和硬件使用新根页表。 | 调用方准备的稳定帧在原址获得新入口和用户栈，名称更新。 | 内核名称与内嵌 ELF 仍归调用方。 |
| 内核线程首次装载失败 | `current->mm` 恢复为空，使用原内核页表，错误返回 `kernel_execve`。 | 原帧和原名称保留。 | 内嵌数据继续有效。 |
| 已有用户映像，替换成功 | 新 `mm` 引用为 1，使用新页表。旧引用减一，归零才回收。 | 原帧地址承载新程序状态，名称更新。 | `sys_exec` 在收到 `0` 后释放两份副本。 |
| 已有用户映像，装载器报错 | 旧 `mm`、PCB 根地址和硬件页表全部恢复，旧引用无净变化。 | 保留原程序的返回帧和名称。外层 `syscall` 随后正常把错误码写入 `a0`。 | `sys_exec` 在收到原错误码后释放两份副本。[系统调用返回值写回](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:222>) |
| 旧 `mm` 仍被共享 | 例如原计数为 2，且另一进程一直持有引用，本次成功后为 1，失败后仍为 2。 | 另一进程的页表和执行状态不受本次替换影响。 | 按本次调用来源处理。 |
| 名称过长或参数无效 | 合法长名称照常装载。无效参数在脱开前返回，页表与引用均保持原状。 | 长名称仅在成功时截断写入。参数错误保留旧帧和旧名称。 | 本函数始终只借用。 |

**验证范围。** 本轮核对的是已保存源码中的接口和调用约定。你填写后，可先逐分支核对旧引用是否恰好交还或释放一次，再在 `code` 目录编译 `make obj/kern/process/proc.o`。对象编译能检查声明、类型和局部控制流。首次进入用户态、普通 `exec` 成功转入新入口、失败后旧程序取得错误码继续运行，以及共享者仍能访问旧映像，都需要后续在真实启动链上联调。

**已知独立依赖。** `kmalloc.c` 仍有整数实参与 `kva2page(void *)` 的类型问题。`exit_range` 判断能否释放上级页表时未完整检查其他表项，会影响页表回收验证。两处非叶页表项仍带 `PTE_U`，会影响实际页表遍历验证。这三项继续独立记录，本批按现有接口填写。[kmalloc.c](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>)、[exit_range](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)、[非叶页表项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>)

等你填写并保存 TODO 16～23 后，再检查实际实现。

</details>

<a id="b-round-10"></a>

<details>
<summary>第 10 条 · 检查映像替换和失败恢复</summary>

**张祎然**

```markdown
# [PROMPT]

我已填写并保存 do_execve 的 TODO 16～23，请读取当前工作区中的实际实现，检查本批代码及其与 load_icode、sys_exec 的衔接。



本轮只检查和验证，不直接修改源码，不进入 kernel_execve 等下一批任务。

# [RELY]

以当前保存的 proc.c、proc.h、syscall.c，以及实际引用计数、地址空间回收和页表切换接口为准。



本批采用“暂时脱开旧地址空间并保留引用，装载成功后释放旧引用，失败时恢复旧地址空间”的策略。不要按先销毁旧映像的方案检查，也不要仅根据之前的框架推测实现正确。

# [GUARANTEE]

1. 发现问题时指出具体位置、原因和修改方向，让我自己修正，不直接给完整替换实现。
2. 不修改已经检查通过的 load_icode 或其他成员负责的代码。
3. 不补空函数、替换真实依赖或绕过检查来取得通过结果。
4. 区分本函数问题与已有依赖问题，如实说明静态检查、编译和运行验证各自覆盖了什么。

# [SPECIFICATION]

请重点检查以下内容。

## 一、参数与名称

- 无效参数是否在改变进程状态之前返回。
- 是否允许旧 mm 为空和非空两种情况。
- 是否按调用约定处理内核侧 name、binary，没有误当作用户指针再次校验。
- 名称复制是否限制长度、保证本地缓冲区安全，并且只在装载成功后更新 PCB 名称。
- 是否始终只借用输入缓冲区，没有擅自释放或保存悬空指针。

## 二、旧地址空间的保存与脱开

- 是否在短临界区内保存原 mm 和原页表物理地址。
- 脱开后 current->mm、current->pgdir 与实际活动页表是否一致。
- 是否正确切换安全页表并刷新 TLB。
- 是否保留旧 mm 原来已经计数的引用，没有额外增加或提前减少。
- load_icode 是否在这段临界区外调用，并保持调用前的中断开关约定。

## 三、装载失败

- 是否恢复旧 mm、PCB 页表地址及活动页表，并刷新 TLB。
- 旧 mm 为空时是否也能正确恢复原内核状态。
- 本函数是否没有对旧引用计数产生净变化。
- 原异常帧内容和进程名称是否保持，current->tf 地址是否不变。
- 是否返回 load_icode 的原错误码。
- 是否避免重复清理装载器已回收的新映像，并能返回 sys_exec 执行输入缓冲区清理。

## 四、装载成功

- 是否只对非空 old_mm 减少一次引用，并根据递减后的结果判断是否为最后一个持有者。
- 引用仍大于零时，是否完整保留其他进程正在使用的旧地址空间。
- 引用归零时，是否对 old_mm 按 exit_mmap、put_pgdir、mm_destroy 的顺序回收。
- 是否确保回收旧页表时，新页表已经活动。
- 是否保留 load_icode 提交的新 mm 和异常帧，最后更新名称并返回 0。
- 各段临界区是否正确恢复中断状态，所有分支是否存在未初始化变量、重复释放或遗漏释放。

## 五、验证与结论

至少覆盖首次装载、已有用户映像、旧 mm 被共享、无效 ELF、分配失败、长名称及无效参数这些场景。



用表格列出“检查项｜结果｜问题位置及原因”，并进行当前条件允许的必要编译或验证。引用计数检查要区分本函数的操作与其他共享者可能造成的变化。



已知的 kmalloc.c 编译问题、exit_range 回收问题和非叶页表项 PTE_U 问题继续单列，不据此误判本函数，也不绕过它们宣布整体运行通过。



检查完成后停止，等我修正或确认后再进入下一批。
```

**助手（进度）**

我会先读取你保存的 `do_execve`，沿成功和失败两条路径核对旧 `mm`、页表、异常帧和输入缓冲区，再用现有 RISC-V 工具链验证能编译到哪一步。

**助手（进度）**

在保存的代码里，失败分支恢复旧页表后直接返回 `ret`，只有成功分支才递减旧 `mm` 的引用。接下来我会用原 Makefile 在临时目录编译调用方和实现方，核对两个对象之间的符号引用。

**助手回复**

**第 3 批 `do_execve` 静态检查通过，本批没有需要你修正的地方。** 当前保存的实现遵守了约定：脱开旧地址空间时保留已有引用，装载失败时恢复旧页表并返回原错误，装载成功后才释放旧引用。`proc.o` 和 `syscall.o` 均已用课程工具链编译通过。

| 检查项 | 结果 | 问题位置及原因 |
|---|---|---|
| 无效参数与调用前提 | 静态通过 | `current` 或 `current->tf` 为空时返回 `-E_BAD_PROC`，输入指针为空或长度为零时返回 `-E_INVAL`。这些检查都发生在修改进程状态之前。入口允许旧 `mm` 为空或非空，未对内核缓冲区重复做用户地址检查。首次启动仍由调用方保证异常帧有效。[入口检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:795>) |
| 长名称与输入所有权 | 静态通过 | 本地数组有 16 字节，先清零，最多复制 15 字节。短名称供 `set_proc_name` 固定读取时有足够空间，长名称截断后仍以零结尾。只有装载成功才更新 PCB 名称。`do_execve` 没有释放或长期保存 `name`、`binary`。普通调用成功或失败都能返回 `sys_exec`，由它释放两份副本。内嵌 ELF 仍归调用方。[名称复制](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:804>)、[输入释放出口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:130>) |
| 保存旧空间、切换安全页表 | 静态通过 | 同一短临界区内保存 `old_mm` 和原页表物理字节地址，将 `current->mm` 置空，并使 `current->pgdir` 与硬件都使用 `boot_pgdir_pa`，随后刷新 TLB。这里没有增减旧引用，也没有重复右移页表地址。恢复原中断状态后才调用 `load_icode`。[脱开与调用](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:810>)、[lsatp 的地址转换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/riscv.h:245>) |
| 首次装载，旧 `mm == NULL` | 两条分支静态通过 | 成功时，装载器提交引用为 1 的新 `mm`，按值更新原址上的异常帧，`do_execve` 跳过旧空间回收。失败时恢复空 `mm` 及保存的原内核页表并刷新 TLB，整个分支无需解引用 `old_mm`。[新映像提交](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:769>)、[失败恢复](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:824>) |
| 已有用户映像，遇到无效 ELF 或分配失败 | 静态通过 | 装载器从相应出口返回，如 `-E_INVAL_ELF` 或 `-E_NO_MEM`。`do_execve` 恢复旧 `mm`、PCB 页表地址和活动页表，刷新 TLB 后原样返回 `ret`。它没有再次清理新映像，也没有覆盖原名称、原异常帧或改变 `current->tf` 地址。普通系统调用随后由分发层把错误码写入 `a0`，原程序可沿原返回帧继续执行。[装载器失败出口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:783>)、[错误码写回](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:222>) |
| 已有用户映像，替换成功 | 静态通过 | `load_icode` 返回 `0` 时新页表已经活动。随后仅对非空 `old_mm` 减一次引用。如果递减后为零，依次对 **`old_mm`** 调用 `exit_mmap`、`put_pgdir`、`mm_destroy`。成功出口保留新映像和新帧内容，更新名称并返回 `0`。[引用递减与成功出口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:835>) |
| 旧 `mm` 被共享 | 静态通过 | `mm_count_dec` 返回递减后的值。只要仍有其他持有者，三个回收调用全部跳过。就**本次调用**而言，脱开和失败恢复对旧引用的净变化为 `0`，成功替换为 `-1`。其他共享者在此期间独立取得或释放引用，可能改变观测到的总数。[计数接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.h:88>) |
| 中断状态与局部变量 | 静态通过 | 脱开、失败恢复、成功递减引用的三处 `save/restore` 均配对。进入时已关中断的路径不会被强制开中断。旧状态、`ret`、`last_owner` 均先赋值后使用。未发现本函数自身的重复释放或漏交还引用。[中断保存与恢复](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/sync/sync.h:10>) |

**编译验证。** 我用 `riscv64-unknown-elf-gcc 15.1.0` 和仓库原 Makefile，在临时目录编译了 `proc.o`、`syscall.o`。`proc.o` 导出 `do_execve`，`syscall.o` 中存在指向它的 `R_RISCV_CALL_PLT` 调用重定位。编译使用的 `proc.c` 与 Windows 工作区保存文件的 SHA-256 一致。

**已有依赖问题仍单列。**

- **`kmalloc.c`，已实际复现。** 构建 `bin/kernel` 时，GCC 在第 92 行报告 `kva2page` 需要 `void *`，实参为 `unsigned long`。整核构建停在编译阶段，未进入链接。[报错调用](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>)、[接口声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:117>)
- **`exit_range`，源码问题仍在。** 回收上级页表的判断没有完整检查当前范围之外的其他表项。因此可以确认 `do_execve` 调用了正确的回收接口和顺序，实际页表页是否全部正确回收仍待验证。[上级页表回收判断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)
- **非叶页表项 `PTE_U`，源码问题仍在。** 两处非叶项仍带 `PTE_U`，实际 Sv39 页表遍历和首次用户态取指仍待联调。[第一处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>)、[第二处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:312>)

本轮未修改源码，未运行独立执行用例或 QEMU。首次启动、旧程序收到错误后继续执行、共享者继续访问旧映像，这三项均已核对源码路径，仍待真实启动链验证。

</details>

<a id="b-round-11"></a>

<details>
<summary>第 11 条 · 第 4 批：kernel_execve 框架</summary>

**张祎然**

```markdown
# [PROMPT]

现在进入第 4 批：kernel_execve。



我自己编写实现，请提供这个函数的完整待填框架、填写位置和各 TODO 的要求，不直接修改文件，不给完整答案。



本批一次完成首启前提检查、调用 do_execve、失败返回和成功进入异常返回路径，不拆成每轮只写一两行。

# [RELY]

以当前工作区的实际代码为准，重点结合：

1. 已完成的 do_execve 和 load_icode。
2. KERNEL_EXECVE、KERNEL_EXECVE2 等宏的实际调用方式。
3. copy_thread 中异常帧的位置和内核线程初始 sp。
4. kernel_thread_entry、forkret、forkrets、\_\_trapret 和 RESTORE_ALL。
5. 当前中断控制接口及 trapframe 定义。

do_execve 成功时，已经完成新地址空间、页表切换、取指同步和异常帧更新；失败时恢复旧状态并返回原错误。kernel_execve 不重复这些工作。

# [GUARANTEE]

1. 保留前面已经检查通过的实现，不修改其他成员负责的代码。
2. 不修改既有函数签名、结构体和汇编接口。根据现有调用方式确定 kernel_execve 的定义位置及文件内可见性。
3. 新增待填位置从 TODO 24 开始编号，具体要求放在代码块外，不把完整实现写进注释或伪代码。
4. 名称和 ELF 数据继续按借用处理，不擅自释放。
5. 本轮不实现 user_main、init_main、do_exit、do_wait。
6. 不另写一套 ecall、ebreak 或内联汇编返回方案，优先复用本项目已有的 forkrets 和异常返回路径。

# [SPECIFICATION]

## 一、先说明首启异常帧为什么安全

结合实际代码说明：

- copy_thread 把异常帧放在内核栈的什么位置。
- 内核线程初始 sp 指向哪里，后续 C 函数调用的栈空间如何增长。
- 为什么已经预留的异常帧可以在调用 do_execve 后继续使用。
- RESTORE_ALL 根据异常帧末端设置 sscratch，对帧的位置有什么要求。

请明确需要检查的 current、kstack、current->tf 及首启状态条件。不要只检查指针非空就认为安全，也不要把普通 C 局部变量当作最终异常帧。



优先复用现有稳定帧，不随意改变 current->tf 的地址，不清零或覆盖仍在使用的 C 调用栈。

## 二、给出完整待填框架

至少包含以下部分。

### 1. 输入和调用前提检查

在读取名称长度前检查名称指针，并检查必要的进程、内核栈、目标异常帧及 ELF 输入条件。



所有能够正常返回错误的前提检查，尽量放在调用 do_execve 之前。说明错误码及返回方式。

### 2. 调用 do_execve

按既有签名准备名称长度，调用已经完成的 do_execve。



不要重新分配用户栈、装载 ELF、修改页表或构造另一份最终异常帧。成功后使用的是原目标帧地址上已经更新的新内容。

### 3. 处理装载失败

若 do_execve 返回错误，原样返回给调用方。



保持其已经恢复的进程状态和原有中断状态，不重复清理新旧映像，也不释放借用的输入数据。

### 4. 成功后进入异常返回路径

成功返回后，使用现有接口关闭 CPU 当前的 S 态中断，再将同一份稳定异常帧交给 forkrets。



请说明：

- 为什么仅在目标帧中清除 SIE 仍然不够。
- 为什么不能在调用 forkrets 前重新恢复中断。
- 为什么不必在整个 ELF 装载期间额外保持关中断。
- 后续由哪些汇编指令恢复寄存器、设置 sscratch 并执行 sret。
- 成功路径为什么不会正常返回 user_main。

如果 forkrets 意外返回，说明应如何处理这一内部错误，不要将其伪装成普通装载失败，也不要直接返回 0 继续执行原内核线程。

## 三、检查标准

列出本批完成后需要核对的关键点：

- 失败路径正常返回，且没有破坏旧状态。
- 成功路径复用正确的异常帧。
- 最后关中断与调用 forkrets 的顺序正确。
- 没有重复执行装载器已经完成的工作。
- 静态函数暂时没有调用方时，如何确认编译确实生成了对应机器代码。
- 哪些运行结果必须等 user_main、init_main 和其他依赖接通后才能验证。

按“本批目标 → 填写位置 → 待填框架 → 各 TODO 要求 → 检查标准”的顺序输出。



给完第 4 批框架后停止，等我填写并保存，再检查实际实现。
```

**助手（进度）**

我会沿着 `copy_thread`、`kernel_thread_entry` 和 `forkrets` 核对首启时的栈布局，再根据实际的异常返回汇编确定帧地址检查和最后关中断的位置。

**助手回复**

## 一、本批目标

`kernel_execve` 有两个出口：装载失败时，把错误码返回给内核调用方。装载成功时，把**已经校验过的同一份异常帧**交给 `forkrets`，由汇编进入用户程序。调用 `do_execve` 之前，应完成所有可以正常返回错误的前提检查。

### 首启异常帧为什么可以复用

设内核栈顶为 `T = current->kstack + KSTACKSIZE`。当前项目为内核栈分配两页。RV64 的 `struct trapframe` 有 32 个通用寄存器槽和 4 个状态槽，共 288 字节。`copy_thread` 把初始帧按值复制到 **`[T - 288, T)`**，因此 PCB 指向的帧具有与该内核栈相同的生命周期。[内核栈分配](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:256>)、[异常帧放置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:335>)、[帧结构定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.h:42>)

这里要区分两次进入汇编返回路径的用途。

1. **第一次启动的是内核线程。** `kernel_thread` 传给 `do_fork` 的 `stack` 为零。`copy_thread` 因而把 `context.sp` 和初始帧的 `gpr.sp` 都设为帧首地址，把 `context.ra` 设为 `forkret`。`switch_to` 恢复这个上下文，`forkret` 调用 `forkrets`。初始帧的 `SPP=1`，这次 `sret` 进入 S 态的 `kernel_thread_entry`。它从 `s1` 取参数，通过 `jalr s0` 调用线程函数。自此，C 调用栈从帧首向低地址增长，栈顶预留的 288 字节仍可使用。[内核线程初始状态](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:420>)、[forkret](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:213>)、[kernel_thread_entry](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/entry.S:3>)
2. **本批要启动的是用户程序。** `load_icode` 在提交时把新状态按值写到 `*target_tf`。新页表继承了内核映射，因此切换页表后，这个内核栈地址仍然有效。返回 U 态时，`RESTORE_ALL` 会把**帧首地址加 288 字节**写入 `sscratch`，供下一次从 U 态陷入时取得内核栈顶。这正是本批要检查“帧末端恰好等于 `T`”的原因。普通 C 局部帧无法提供这个位置保证。[内核映射的继承](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:297>)、[异常帧按值提交](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:769>)、[sscratch 的设置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:72>)

## 二、填写位置

把定义放在 `proc.c` 的 `do_yield` 结束之后、`#define __KERNEL_EXECVE` 之前，使用 **`static int`**。`KERNEL_EXECVE` 和 `KERNEL_EXECVE2` 最终都在本文件内给它传入名称、内嵌 ELF 首地址和字节数。这个位置可以直接使用 `proc.h` 已声明的 `do_execve`、文件前部已声明的 `forkrets`，无需增加头文件声明。宏本身会先读取 `current->pid` 打印日志，因此宏调用点也要求 `current` 有效。[填写位置及宏](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:529>)、[forkrets 声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:82>)、[do_execve 声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.h:85>)

## 三、待填框架

TODO 仅用于本次填写定位，完成后保留仓库原有注释即可。

```c
static int
kernel_execve(const char *name, unsigned char *binary, size_t size)
{
    struct trapframe *target_tf;
    size_t len;
    int ret;

    /* TODO 24 */

    target_tf = current->tf;
    /* TODO 25 */

    /* TODO 26 */

    /* TODO 27 */
    if (ret != 0)
    {
        /* TODO 28 */
    }

    /* TODO 29 */

    /* TODO 30 */
}
```

## 四、各 TODO 要求

| TODO | 填写要求 |
|---|---|
| **24　检查首启状态** | 在框架读取 `current->tf` 前，确认 `current` 有效、`kstack` 非零、`tf` 非空，并且 `current->mm == NULL`。这是从内核线程首次装载的入口。当前项目的内核线程初始 `pgdir` 是 `boot_pgdir_pa`，可一并核对首启页表状态。这些进程前提不满足时返回 `-E_BAD_PROC`。 |
| **25　验证稳定帧的位置** | 核对 `target_tf` **恰好**位于 `copy_thread` 预留的位置。可按 `uintptr_t` 比较字节地址，先确认帧首不低于栈底，再核对两者的差等于 `KSTACKSIZE - sizeof(*target_tf)`。位置不符返回 `-E_BAD_PROC`。后面一直保留这个指针。此时执行中的 C 栈已经向下增长，不能要求此刻 CPU 的 `sp` 仍等于帧首。 |
| **26　检查输入并取得名称长度** | 先检查 `name`、`binary` 和 `size`，再对调用方保证以 NUL 结尾的内核名称求 `strlen`。空指针、空名称或零大小返回 `-E_INVAL`。`len` 使用实际字节数，不含结尾 NUL。宏传入的 `size` 已经是 ELF 字节数。名称截断由 `do_execve` 负责，ELF 格式由 `load_icode` 校验。 |
| **27　发起装载** | 按 `proc.h` 的既有签名，将名称、`len`、借用的 ELF 地址及 `size` 交给 `do_execve`，用 `ret` 接收结果。调用时维持入口的中断状态。成功返回意味着新 `mm`、活动页表、用户栈、异常帧和取指同步都已就绪。 |
| **28　正常返回装载错误** | 把 `ret` 原样返回给调用方。`do_execve` 已恢复旧状态，本分支没有待回收的映像，没有待释放的输入，也没有本函数额外关闭的中断。 |
| **29　完成不可返回的交接** | 仅在成功分支，先用项目已有的 `intr_disable()` 关闭 CPU **当前**的 S 态中断，紧接着把先前保存的 `target_tf` 交给 `forkrets`。从关中断到汇编接管之间保持中断关闭。[intr_disable](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/driver/intr.c:8>) |
| **30　处理汇编意外返回** | `forkrets` 在 C 中声明为 `void`，汇编的正常终点是 `sret`。如果控制流走到下一条 C 语句，用项目的 `panic` 报告内部错误。此时新映像已经提交，不能再当作普通装载失败返回。`kernel_execve` 本身保留 `int` 返回类型，供前面的真实失败路径使用。[panic 接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/debug/assert.h:7>) |

**TODO 29 的顺序取决于实际汇编。** `load_icode` 清除的是内存中目标帧的 `SIE`，并且在提交结束后恢复调用前的中断状态。`forkrets` 先执行 `move sp, a0`、`j __trapret`。随后 `RESTORE_ALL` 在 U 态返回分支中**先写 `sscratch`，后写 `sstatus`**。若提前恢复中断，CPU 就可能在仍处于 S 态、而 `sscratch` 已表示用户态返回布局的窗口里再次陷入。这个窗口需要最后一次关中断。此前 ELF 装载使用普通内核调用栈，装载器已有自己的短临界区。若在内核 C 路径中发生中断，`trap` 会在处理后恢复先前的 `current->tf`。[返回汇编](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:68>)、[嵌套异常帧的恢复](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:251>)

汇编接着恢复 `sepc`、`sstatus` 和通用寄存器，最后恢复 `x2/sp`。`sret` 根据帧中的 `SPP=0` 进入 U 态，从 `sepc` 指定的 ELF 入口执行，并按 `SPIE` 恢复 `SIE`。成功后，原来调用 `kernel_execve` 的 `user_main` 不会继续执行。[寄存器恢复与 sret](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:123>)、[RISC-V 规范中的 SPP 和 SPIE](https://docs.riscv.org/reference/isa/priv/supervisor.html)

## 五、检查标准

| 检查层次 | 通过条件 |
|---|---|
| **失败路径静态检查** | 前提错误在调用 `do_execve` 前返回。装载错误原样返回。所有普通返回都位于最终 `intr_disable()` 之前，保留调用前的中断状态和原异常帧。 |
| **成功路径静态检查** | 传给 `forkrets` 的地址与装载前校验的 `target_tf` 相同。最终顺序为关当前中断、交给 `forkrets`、意外返回则 `panic`。本函数只调用一次装载接口，保留装载器提交的页表和帧内容。 |
| **对象文件检查** | 当前 Makefile 使用 `-O2`。尚无调用方时，成功编译 `proc.o` 仍可能看不到该静态函数。可在单独的临时对象中加 `-fkeep-static-functions`，用 `nm` 确认存在本地文本符号 `t kernel_execve`，再用 `objdump` 查看函数指令以及对 `intr_disable`、`forkrets` 的调用顺序。[GCC 15.1 对该选项的说明](https://gcc.gnu.org/onlinedocs/gcc-15.1.0/gcc/Optimize-Options.html#index-fkeep-static-functions) |
| **后续运行联调** | 等 `user_main`、`init_main` 接通且整核依赖就绪后，才能观察首次 `sret` 进入用户程序时的 `pc`、用户 `sp` 和 `sscratch`，以及下一次用户态陷入能否使用正确的内核栈顶。已知的 `kmalloc.c` 构建问题、`exit_range` 回收问题和非叶 `PTE_U` 问题继续独立记录。 |

填写保存后，可在 WSL 的项目 `code` 目录用以下命令生成独立的验证对象。临时目录也可避免 `make` 复用之前按其他选项生成的 `proc.o`。

```sh
check_dir=$(mktemp -d)
cross="$HOME/riscv-elf-toolchains/bin/riscv64-unknown-elf-"
proc_obj="$check_dir/obj/kern/process/proc.o"

make GCCPREFIX="$cross" OBJDIR="$check_dir/obj" BINDIR="$check_dir/bin" \
    DEFS=-fkeep-static-functions "$proc_obj"
"${cross}nm" --defined-only "$proc_obj"
"${cross}objdump" -dr --disassemble=kernel_execve "$proc_obj"
```

本轮只给出框架。等你保存 TODO 24～30 后，再检查实际代码和生成的机器指令。

</details>

<a id="b-round-12"></a>

<details>
<summary>第 12 条 · 检查内核线程首次进入用户态</summary>

**张祎然**

```markdown
# [PROMPT]

我已填写并保存 kernel_execve 的 TODO 24～30，请读取当前工作区中的实际实现，检查首启前提、异常帧复用、失败返回和成功交接。



本轮只检查和验证，不直接修改源码，不进入下一批任务。

# [RELY]

以当前保存的 kernel_execve、do_execve、load_icode，以及 copy_thread、kernel_thread_entry、forkrets、RESTORE_ALL 和中断控制接口为准。



请检查实际代码及生成的机器指令，不根据之前的框架推测我已经正确实现。

# [GUARANTEE]

1. 发现问题时指出位置、原因和修改方向，让我自己修正，不直接给完整替换实现。
2. 不修改前面已经检查通过的函数和其他成员负责的代码。
3. 不补空函数、替换真实依赖或绕过检查取得通过结果。
4. 如实区分静态检查、对象文件验证和真实用户态启动验证。已有整核依赖问题继续单列。

# [SPECIFICATION]

请重点检查以下内容。

## 一、首启状态与异常帧

- 是否先检查 current，再读取其字段。
- 内核栈、异常帧、mm 和必要的首启页表状态是否符合调用约定。
- target_tf 是否恰好指向 copy_thread 在内核栈顶预留的异常帧。
- 地址计算是否避免下溢，是否使用实际结构大小。
- 是否保留这份稳定帧的地址，没有改指向局部变量，也没有覆盖正在使用的 C 调用栈。
- 是否错误地要求当前 CPU 的 sp 仍等于初始帧首地址。

## 二、输入与装载调用

- 是否先检查名称指针，再调用 strlen。
- 空名称、空 ELF 指针和零大小是否正确处理。
- 名称长度和 ELF 字节数是否按既有接口传递。
- 是否只调用一次 do_execve。
- 是否没有重复分配用户栈、修改页表、覆盖异常帧或释放借用的输入数据。

## 三、失败路径

- 前提检查失败是否发生在装载之前。
- do_execve 返回错误时，是否原样返回 ret。
- 是否保留调用前的中断状态和 do_execve 恢复的进程状态。
- 是否没有重复回收映像、释放输入或额外改变 current->tf。

## 四、成功交接

- 传给 forkrets 的是否仍是装载前校验的 target_tf，使用其已更新的新内容。
- 是否先关闭 CPU 当前的 S 态中断，再调用 forkrets。
- 两者之间是否没有重新开中断或恢复中断的操作。
- 是否没有把“目标帧中 SIE 已清零”误当作“CPU 当前已经关中断”。
- 是否没有在成功提交后继续执行可以正常返回错误的操作。
- forkrets 意外返回时是否进入 panic，而不是普通返回 0 或错误码。
- 是否复用了现有异常返回汇编，没有另写 ecall、ebreak 或 sret 路径。

## 五、编译与结论

按实际课程工具链编译验证。如果该静态函数尚无调用方，使用适当方式确保它确实生成了机器代码，并检查：

1. kernel_execve 符号存在。
2. do_execve 的调用和错误返回分支正确。
3. 成功路径中 intr_disable、forkrets 的调用顺序正确。
4. forkrets 后存在意外返回的处理路径。

用表格列出“检查项｜结果｜问题位置及原因”，说明实际执行了哪些验证。



首次 sret 进入用户态、用户程序入口执行及下一次用户态陷入，若尚未具备运行条件，应明确标为待联调，不以对象文件验证代替。



检查完成后停止，等我修正或确认后再进入下一批。
```

**助手（进度）**

我会先读取保存后的 `kernel_execve` 和两端的调用代码，再用课程 RISC-V 工具链生成独立对象，逐条核对错误返回分支、关中断、`forkrets` 和 `panic`。

**助手回复**

**第 4 批 `kernel_execve` 的源码检查和对象文件验证均通过，TODO 24～30 没有需要修正的地方。** 反汇编确认，`do_execve` 失败时保留原错误码返回，成功时先关闭 CPU 当前的 S 态中断，再把装载前校验的同一份异常帧交给 `forkrets`。真实用户态启动仍待联调。

我用课程工具链 `riscv64-unknown-elf-gcc 15.1.0` 和原 Makefile 在临时目录编译，编译输入的 `proc.c` 与工作区文件哈希一致。默认 `-O2` 构建中，这个尚无调用方的静态函数没有生成符号。单独加入 `-fkeep-static-functions` 后，`nm -S` 显示 **`t kernel_execve`，大小为 `0xba` 字节**。下表中的 `+0x…` 均为该函数在验证对象中的相对偏移。

| 检查项 | 结果 | 问题位置及原因 |
|---|---|---|
| 首启状态 | 通过 | 先对 `current` 判空，再读取 `kstack`、`tf`、`mm` 和 `pgdir`。要求内核栈和帧有效、`mm == NULL`、PCB 页表为 `boot_pgdir_pa`，不满足时在装载前返回 `-E_BAD_PROC`。反汇编也先对 `current` 执行 `beqz`，再读取字段。[首启检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:532>) |
| 稳定帧位置与 C 栈 | 通过 | 先检查帧地址是否低于栈底，再做无符号减法，避免下溢。使用 `sizeof(*target_tf)`，本次编译得到的偏移为 `8192 − 288 = 7904`，与 `copy_thread` 的放置位置一致。内核线程的初始 `sp` 在帧首，后续 C 调用栈向低地址增长。本函数没有要求当前 CPU 的 `sp` 等于帧首，也没有重设 `current->tf` 或覆盖 C 调用栈。[帧地址校验](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:538>)、[copy_thread](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:335>) |
| 输入与单次装载 | 通过 | 名称指针、ELF 指针和 `size` 的检查都在 `strlen` 前，空名称也在装载前返回 `-E_INVAL`。对象中 `+0x58` 调用 `strlen`，随后按 `name、len、binary、size` 准备四个参数，`+0x6a` 是唯一一次 `do_execve` 调用。输入始终按借用处理。[输入与装载调用](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:546>) |
| 装载失败 | 通过 | `+0x72` 的 `beqz a0` 仅在返回值为零时跳到成功路径。非零时只恢复 C 调用保存的寄存器和栈，在 `+0x7c` 执行 `ret`，期间没有改写返回值 `a0`。这条分支保留 `do_execve` 已恢复的页表、进程状态和中断状态，没有重复回收映像。[错误返回](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:556>)、[do_execve 回滚](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:859>) |
| 成功交接与关中断顺序 | 通过 | 装载前校验的帧地址保存在 `s0`。成功路径依次在 `+0x8c` 调用 `intr_disable`，在 `+0x94` 执行 `mv a0,s0`，在 `+0x96` 调用 `forkrets`。中间没有重新开中断。`intr.o` 中实际生成了 `csrrci a5,sstatus,2`，确实清除了 CPU 当前的 `SIE`。该帧的新内容已由 `load_icode` 按值写入，包装函数没有重复装载或切换页表。[成功交接](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:562>)、[装载器提交异常帧](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:810>) |
| 异常返回与意外返回 | 通过 | `trapentry.o` 中的 `forkrets` 执行 `mv sp,a0` 后跳至 `__trapret`。U 态返回分支将帧首加 288 写入 `sscratch`，恢复 `sepc`、`sstatus` 和寄存器，最后恢复 `sp` 并执行 `sret`。包装函数复用了这条路径。若 `forkrets` 意外返回，后续控制流在 `+0xb2` 调用 `__panic`，没有普通成功或错误返回出口。[异常返回汇编](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:137>)、[意外返回处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:564>) |

**整核及运行验证**

- **`kmalloc.c` 构建阻塞已复现。** 默认 `bin/kernel` 目标停在第 92 行。`kva2page` 需要 `void *`，调用处传入 `unsigned long`，整核尚未链接。[报错调用](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>)、[接口声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:117>)
- **`exit_range` 回收问题仍在。** 释放上级页表前没有完整核对当前范围外的表项，影响页表回收验证。[回收判断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)
- **非叶页表项仍带 `PTE_U`。** 两处设置均保留，实际 Sv39 页表遍历仍待验证。[第一处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>)、[第二处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:312>)

当前 `init_main` 仍只打印并返回，首启调用链尚未接通。因此，**首次 `sret` 进入 U 态、ELF 入口指令实际执行、下一次用户态陷入使用正确内核栈顶**，三项均标为待联调。本轮未修改项目源码。[当前 init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:286>)

</details>

<a id="b-stage-exit"></a>

### 第 5～6 批　退出回收与首个用户进程

<a id="b-round-13"></a>

<details>
<summary>第 13 条 · 第 5 批：do_exit 与 do_wait 框架</summary>

**张祎然**

```markdown
# [PROMPT]

我正在完成 uCore OS Lab5，负责成员 B 的用户进程创建、装载与退出回收部分。



目前 `load_icode()`、`do_execve()`、`kernel_execve()` 已完成前几批的源码检查和对象文件验证，真实用户态启动仍待联调。



现在进入**第 5 批：`do_exit()` 与 `do_wait()`**。



这两个函数共同完成“退出 → 僵尸状态 → 父进程回收”，请作为一个完整批次给出待填框架，不要拆成每次只填一两行的小步骤。



**我自己写实现。你本轮只阅读当前源码、说明设计并给出 TODO 框架，不修改文件，不直接填完两个函数。**

# [RELY]

以当前 `lab5` 工作区保存的代码为准，重新核对必要接口，不沿用旧行号或其他版本的实现。



重点阅读：

1. `kern/process/proc.c`、`proc.h`：进程状态、退出码、等待状态、父子和兄弟指针，以及 `set_links`、`remove_links`、`find_proc`、`unhash_proc`、`put_kstack`、`put_pgdir`。
2. 调度和唤醒代码：`schedule`、`wakeup_proc`、中断保存与恢复接口。
3. 地址空间及引用管理：`mm_count_dec`、`exit_mmap`、`mm_destroy`，以及页表切换接口。
4. 用户结果写回：`user_mem_check`、`copy_to_user`，结合 `sys_wait` 的实际参数检查。
5. `sys_exit`、`sys_wait`、`PF_EXITING`、`WT_CHILD`，以及异常返回前处理退出请求的现有路径。
6. `user/exit.c`、`user/badarg.c`、`user/waitkill.c` 和现有评分脚本，确认本项目的返回值及等待语义。

已完成的装载函数只作为依赖阅读，保留其现有实现。

# [GUARANTEE]

1. 本轮不修改源码，只给框架和填写要求。
2. 保留函数签名、结构体、已有接口、课程注释及其他成员的署名。
3. 不修改成员 A 的系统调用、异常处理、代码迁移部分。
4. 不修改成员 C 的 `do_fork`、`copy_mm`、`dup_mmap`、`copy_range`、`do_kill`。
5. 不修改调度器和虚拟内存辅助函数。发现依赖问题时说明影响，单独记录。
6. 本批只处理 `do_exit`、`do_wait`，暂不实现 `user_main`、`init_main`、COW 或 GDB 调试任务。

# [SPECIFICATION]

## 一、先明确状态和资源分工

用一张简洁表格说明：

- 运行中的进程退出后，哪些资源由 `do_exit` 处理；
- 僵尸进程还必须保留哪些资源；
- `do_wait` 最后回收哪些资源；
- 哪个阶段移除 PID 哈希、全局链和父子关系，哪个接口负责减少 `nr_process`。

特别说明：进程执行 `do_exit` 时仍使用自己的内核栈和 PCB，不能提前释放它们。退出进程在被回收前仍应保持必要的登记，避免 PID 提前复用。

## 二、给出 `do_exit()` 的完整待填框架

框架应覆盖以下流程，并解释各 TODO 的完成条件：

1. 检查不能正常退出的特殊进程，包括 `idleproc` 和 `initproc`。
2. 处理当前进程可能没有用户 `mm` 的情况。
3. 有用户地址空间时，先安全切离其活动页表，使 PCB 页表记录与硬件一致，再交出本进程持有的引用。
4. 仅在旧 `mm` 引用归零时，按现有接口回收映射、根页表和 `mm`。说明短临界区与较长回收操作的边界。
5. 保存完整的退出码，设置僵尸状态，并按实际等待状态唤醒父进程。
6. 把自己的所有子进程移交给 `initproc`，包括仍在运行的子进程和已经成为僵尸的子进程。
7. 正确维护 `parent`、`cptr`、`yptr`、`optr`。重挂子进程不能改变其全局登记和进程总数，因此要特别检查 `set_links/remove_links` 的副作用，不能直接机械套用。
8. 如果接管了可回收的僵尸子进程，适当唤醒正在等待的 `initproc`。
9. 调用调度器离开当前进程。正常情况下不再返回；如果意外返回，使用项目已有方式报告内部错误。

本函数不得释放自身的内核栈或 PCB，也不得提前把自身从父进程的子链、PID 哈希或全局进程链中移除。

## 三、给出 `do_wait()` 的完整待填框架

先结合源码和测试确认以下语义：

- `pid == 0`：等待任意一个自己的子进程。
- `pid > 0`：只能等待指定的自己的子进程。
- `pid < 0`：按本项目要求返回错误，不套用其他系统的负 PID 语义。
- 没有符合条件的子进程时返回错误。
- 成功回收一个子进程时返回 `0`。
- `code_store == NULL` 合法，表示不接收退出码。
- 退出码按完整的有符号 `int` 传递，不截断为 8 位。

框架需要覆盖：

1. **参数与结果地址检查。** 内核中的 `init_main` 后续可能调用 `do_wait(0, NULL)`，不能一概要求 `current->mm != NULL`。非空结果地址按本项目现有接口验证和写回。
2. **查找匹配子进程。** 区分“根本没有匹配子进程”和“有匹配子进程，但尚未退出”。
3. **避免丢失唤醒。** 检查子进程状态与登记 `PROC_SLEEPING/WT_CHILD` 必须形成受保护的整体。结合现有 `schedule` 说明中断恢复和调度的位置。
4. **被唤醒后重新检查。** 重新扫描子进程，不把一次唤醒直接当成等待成功，也不沿用睡眠前已经失效的判断。
5. **处理退出请求。** 核对进入等待前以及唤醒后的 `PF_EXITING`，按项目约定进入退出路径，避免被 kill 后再次睡眠。注意 `wakeup_proc` 会修改 `wait_state`，退出请求应按独立标志判断。
6. **先写回结果，再不可逆回收。** 找到僵尸子进程后，非空 `code_store` 必须成功接收退出码，才能摘链和释放资源。如果现有复制接口报告失败，返回错误并保留该僵尸，允许之后重新等待。
7. **只回收一次。** 核对 `unhash_proc`、`remove_links`、`put_kstack`、`kfree` 的职责和顺序。`remove_links` 已处理的进程计数不能再手动减少一次，也不要重复释放退出方已经处理过的 `mm`。

请说明用户内存复制接口目前能保证什么；若缺页或后续 COW 还需要其他模块配合，单独列为依赖，本批不扩展内存模块。

## 四、框架格式与填写位置

请提供两个函数各自完整的待填骨架，包括必要局部变量、主要分支、等待循环和出口，关键实现留为 TODO。

- TODO 从 **31** 开始连续编号。
- 每个 TODO 说明可用接口、应满足的状态，以及失败时是否已经取得或移交资源。
- 根据当前文件给出实际放置位置。
- 特别检查：原 `do_exit` 的位置在 `put_pgdir` 定义之前。如需前置声明，只给出匹配现有签名的文件内声明方案，不随意修改 `proc.h`。
- 不贴出两个函数的完整参考答案。

## 五、检查标准

给出以下场景的预期结果，方便我填写后逐条核对：

1. 子进程先退出，父进程随后等待。
2. 父进程先等待，子进程退出后将其唤醒。
3. 等待指定子进程、等待任意子进程、等待非子进程，以及重复等待已经回收的进程。
4. 无效结果地址导致等待失败，之后使用合法地址仍能完成回收。
5. 父进程退出时仍有运行中和僵尸子进程，二者都能正确移交。
6. 旧 `mm` 被共享时，只交出自身引用，不提前销毁其他进程仍使用的地址空间。
7. 等待中的进程收到退出请求，能结束等待并进入退出流程。
8. 内核线程没有用户 `mm` 时正常退出，以及 `init_main` 使用空结果指针等待。

分别说明哪些可以静态检查、哪些只能通过编译检查、哪些必须等启动链和其他成员的功能接通后运行验证。



此前记录的 `kmalloc.c` 构建问题、`exit_range` 回收问题、非叶页表项 `PTE_U` 问题，请核对当前是否仍存在；若仍存在，独立记录，不在本批修改，也不要据对象文件编译通过就宣布整核或运行测试通过。



**完成设计说明、两个待填框架和检查标准后停止，等待我填写并保存，再检查实际实现。**
```

**助手（进度）**

我会先核对 `sys_wait` 实际传入哪种指针、`remove_links` 会改哪些登记，以及调度器如何唤醒等待者。这三处决定了退出码应写到哪里、何时可以摘链，以及怎样避免丢失唤醒。

**助手（进度）**

源码里有两处会直接影响框架：评分注入的断言要求 `do_wait(-1, NULL)` 精确返回 `-E_BAD_PROC`，而 `sys_wait` 把校验过的用户地址原样传给 `do_wait`。因此退出码要在摘链前写回，失败时必须让这个子进程仍可再次等待。

**助手回复**

## 一、状态与资源分工

**`do_exit` 把退出的进程变成可等待的僵尸，`do_wait` 在退出码交付成功后才完成回收。** 两者之间，PID、PCB 和内核栈都必须有效。

| 阶段 | 地址空间 | 内核栈、PCB 和退出码 | PID、进程链和计数 |
|---|---|---|---|
| `do_exit` 切离用户空间 | 切到内核页表，交出当前进程持有的一份 `mm` 引用。最后一个持有者负责销毁旧空间。 | 当前进程仍在自己的内核栈上执行，仍通过 PCB 访问父子关系。 | 保留自身全部登记。 |
| `PROC_ZOMBIE` 等待回收 | 当前进程已脱开用户 `mm`。 | 保留内核栈、PCB 和完整的 `int exit_code`。自己的子进程已移交 `initproc`。 | 自身仍在父进程的子链、PID 哈希和全局 `proc_list` 中，`nr_process` 不变。`get_pid` 会扫描全局链，僵尸 PID 因此不会提前复用。 |
| `do_wait` 成功回收 | 退出方已经处理其 `mm`。 | 父进程先交付退出码，再用 `put_kstack` 释放子进程内核栈，最后 `kfree` 子 PCB。 | `unhash_proc` 摘 PID 哈希。`remove_links` 摘全局链、修复父子及兄弟关系，并且**已经执行 `nr_process--`**。 |

当前 `set_links` 每次都会把进程加入全局链并增加计数。因此，**子进程改挂父进程只调整亲属指针**。整套登记和摘除接口分别留给创建和最终回收。[set_links 与 remove_links](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:127>)、[get_pid](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:163>)、[PID 哈希接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:218>)

## 二、`do_exit` 的填写位置和框架

当前 `do_exit` 的函数体只有一条 `panic`。保留它上方的课程注释，在原位置填写。`put_pgdir` 的定义位于它之后，在 `proc.c` 前部现有的 `forkrets`、`switch_to` 声明旁补下面这个**文件内前置声明**即可。`proc.h` 已声明 `do_exit` 和 `do_wait`，无需改动。[do_exit 原位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:274>)、[put_pgdir 现有定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:313>)、[proc.h 既有声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.h:83>)

```c
static void put_pgdir(struct mm_struct *mm);
```

下面的 TODO 只用于本次填写定位。框架末尾保留了原有 `panic`，用来捕获调度器意外返回。

```c
int
do_exit(int error_code)
{
    struct mm_struct *old_mm;
    bool last_mm_ref = 0;
    bool adopted_zombie = 0;
    bool intr_flag;

    /* TODO 31 */

    local_intr_save(intr_flag);
    {
        old_mm = current->mm;
        if (old_mm != NULL)
        {
            /* TODO 32 */
        }
    }
    local_intr_restore(intr_flag);

    if (last_mm_ref)
    {
        /* TODO 33 */
    }

    local_intr_save(intr_flag);
    {
        /* TODO 34 */

        while (current->cptr != NULL)
        {
            struct proc_struct *child = current->cptr;
            /* TODO 35 */
        }

        /* TODO 36 */
    }
    local_intr_restore(intr_flag);

    /* TODO 37 */
    panic("process exit!!.\n");
}
```

| TODO | 填写要求与完成条件 |
|---|---|
| **31　保护特殊进程** | 在读取字段、移交资源前检查 `current`。没有当前进程，或试图退出 `idleproc`、`initproc`，都应使用项目的 `panic` 报告内部错误。普通内核线程即使没有用户 `mm` 也应继续退出。 |
| **32　切页表并交出引用** | 在短临界区内脱开 `current->mm`，使 `current->pgdir` 和硬件都改用 `boot_pgdir_pa`，并刷新 TLB。`lsatp` 接受物理**字节地址**，内部才转页号。切离旧根之后，对 `old_mm` 调用一次 `mm_count_dec`，用其**递减后的值**判断 `last_mm_ref`。无用户 `mm` 时跳过这一组操作。[页表切换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/riscv.h:245>)、[引用计数](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.h:88>) |
| **33　销毁最后一个旧空间** | 仅在旧引用归零时，对同一个 `old_mm` 依次执行 `exit_mmap`、`put_pgdir`、`mm_destroy`。这时旧页表已经退出使用。耗时的逐页回收放在恢复原中断状态之后。其他进程仍持有引用时，旧空间完整保留。[exit_mmap](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:209>) |
| **34　发布退出状态并通知原父进程** | 保存原样的有符号 `error_code`，使当前进程成为 `PROC_ZOMBIE`，清理自身等待状态。原父进程处于 `PROC_SLEEPING` 且 `wait_state == WT_CHILD` 时，才调用 `wakeup_proc`。`WT_CHILD` 含有公共的 `WT_INTERRUPTED` 位，仅检测二者按位与非零会误认其他可中断等待。[状态与标志定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.h:58>) |
| **35　移交每个子进程** | `cptr` 是子链头，沿 `optr` 走向更老的兄弟，`yptr` 指向更年轻的兄弟。每轮取旧链头，**先保住旧 `optr`**，再把该子进程接到 `initproc` 子链头。完成后，两条链各自的新头都满足 `yptr == NULL`，相邻兄弟双向一致，孩子的 `parent` 指向 `initproc`。运行中和僵尸孩子都要移交，保留其状态与退出码。遇到僵尸时记入 `adopted_zombie`。本步不动 `list_link`、`hash_link` 或 `nr_process`。 |
| **36　通知接管者** | 如果移交了僵尸，并且 `initproc` 此刻确实睡在 `WT_CHILD`，唤醒它一次。若原父进程本来就是 `initproc`，TODO 34 可能已将它唤醒，这里按最新状态判断即可。 |
| **37　离开僵尸进程** | 退出状态和亲属关系都已完整发布，调用 `schedule` 交出 CPU。调度器只挑选 `PROC_RUNNABLE` 进程，正常路径不会回到这里。自身的内核栈、PCB 和登记全部留给父进程。[schedule](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/schedule/sched.c:30>) |

## 三、`do_wait` 的语义和待填框架

把 `do_wait` 的定义放在 `do_exit` 之后、现有 `init_main` 注释之前。当前文件尚无该函数体，所用的进程查找、摘链和内核栈释放接口在这个位置都已可见。

有三条项目约定直接决定写法。

- **PID 和返回值。** `pid == 0` 等任意一个亲生或已接管的子进程。`pid > 0` 只等指定的自己的子进程。`pid < 0` 或没有匹配子进程返回 `-E_BAD_PROC`，成功回收一个返回 `0`。评分注入有精确断言 `do_wait(-1, NULL) == -E_BAD_PROC`。系统调用参数无法表示为 `int` 时，另由 `sys_wait` 提前返回 `-E_INVAL`。[评分断言](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/test_lab5.c:50>)、[sys_wait](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:43>)
- **结果地址。** `sys_wait` 对非空地址检查对齐、当前用户 `mm` 和写权限，然后把**原用户地址**传入 `do_wait`。实际写回由 `do_wait` 完成。`code_store == NULL` 合法，直接跳过地址检查和写回，所以没有用户 `mm` 的 `init_main` 可以调用 `do_wait(0, NULL)`。对内核直接调用，现有 `user_mem_check(NULL, ...)` 对非空地址采用 `KERN_ACCESS` 规则。[地址检查实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:331>)、[用户 wait 封装](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/ulib.c:19>)
- **退出码。** `sys_exit` 将参数作为 `int` 传入 `do_exit`。`user/exit.c` 要求读回 `-0x10384`，`badarg.c` 要求读回 `0xbeaf`。因此写回的是完整 `int`，没有低八位截断或额外编码。[sys_exit](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:139>)、[负退出码断言](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/exit.c:27>)、[badarg 断言](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/badarg.c:16>)

```c
int
do_wait(int pid, int *code_store)
{
    bool intr_flag;

    /* TODO 38 */

    for (;;)
    {
        struct proc_struct *zombie = NULL;
        bool has_match = 0;
        int exit_code;

        local_intr_save(intr_flag);

        if (current->flags & PF_EXITING)
        {
            local_intr_restore(intr_flag);
            /* TODO 39 */
        }

        if (pid == 0)
        {
            /* TODO 40 */
        }
        else
        {
            /* TODO 41 */
        }

        if (!has_match)
        {
            local_intr_restore(intr_flag);
            return -E_BAD_PROC;
        }

        if (zombie == NULL)
        {
            /* TODO 42 */
            local_intr_restore(intr_flag);
            schedule();
            continue;
        }

        exit_code = zombie->exit_code;
        local_intr_restore(intr_flag);

        if (code_store != NULL)
        {
            /* TODO 43 */
        }

        local_intr_save(intr_flag);
        {
            /* TODO 44 */
        }
        local_intr_restore(intr_flag);

        /* TODO 45 */
        return 0;
    }
}
```

| TODO | 填写要求与完成条件 |
|---|---|
| **38　入口与地址检查** | 缺少 `current` 或 PID 为负时返回 `-E_BAD_PROC`。非空结果地址按项目约定检查 `sizeof(int)` 对齐，并用 `user_mem_check` 验证完整一个 `int` 可写，失败返回 `-E_FAULT`。空地址直接进入等待逻辑。此时没有选中或消耗任何子进程。 |
| **39　响应待退出标志** | 恢复本轮原中断状态后，按现有异常返回路径的约定进入 `do_exit(-E_KILLED)`，结束这条控制流。这个检查位于循环顶部，覆盖首次等待和每次调度返回。`wakeup_proc` 会清零 `wait_state`，所以 kill 的依据始终是独立的 `flags & PF_EXITING`。[陷阱返回前的退出处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:258>)、[wakeup_proc](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/schedule/sched.c:7>) |
| **40　等待任意子进程** | 从 `current->cptr` 沿 `optr` 扫描。发现任一子进程就应反映在 `has_match` 中；遇到一个 `PROC_ZOMBIE` 才设置 `zombie` 并结束扫描。这样才能区分“没有孩子”和“有孩子但都活着”。 |
| **41　等待指定子进程** | 用 `find_proc(pid)` 查 PID，再核对 `parent == current`。只有两者都满足才算匹配，只有匹配者已经成为僵尸才可回收。另一个进程的孩子即便已经退出，也不能被当前进程等待。[find_proc](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:234>) |
| **42　登记睡眠** | 在**扫描所在的同一个关中断区间**登记 `PROC_SLEEPING` 和 `WT_CHILD`，随后按框架恢复中断并调度。若唤醒刚好发生在恢复中断和 `schedule()` 之间，父进程已变为 `PROC_RUNNABLE`，`schedule` 不会把它重新写成睡眠。返回后从循环顶部重查标志和子链。等待指定 PID 时，也可能由另一个孩子退出触发一次唤醒。 |
| **43　交付退出码** | 用 `copy_to_user` 将本地 `exit_code` 写到 `code_store`，长度取一个 `int`。该接口返回布尔值，**返回 0 表示复制失败**。此时返回 `-E_FAULT`，保留僵尸的全部登记和资源。成功后才准进入摘链阶段。[copy_to_user](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:236>) |
| **44　一次性摘除登记** | 在短临界区对选中的同一僵尸调用 `unhash_proc`、`remove_links`。可以用断言核对它仍是当前进程的僵尸孩子。`remove_links` 已处理兄弟关系、父进程链头和进程总数。这里是成功回收的不可逆点。 |
| **45　释放剩余资源** | 在恢复原中断状态后，对这个子进程先 `put_kstack`，再 `kfree` PCB。释放后不再读取它。退出码已经交付，`mm` 已由退出方处理，栈上的异常帧随内核栈一并回收。[put_kstack](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:269>) |

把用户写回放在摘链临界区之外，依据是本项目按**父 PCB**决定回收资格。当前父进程执行这次 `do_wait` 时，同一个 PCB 没有并行的第二条等待执行流，其他共享 `mm` 的进程也不能回收它的孩子。因此选出的僵尸可以跨这次写回保留。真正调用 `schedule()` 的分支则从头扫描，不跨睡眠保存候选。

## 四、填写后的检查标准

| 场景 | 预期结果 |
|---|---|
| 1. 子先退出，父后等待 | 子以僵尸状态保留 PID 和退出码。父进程直接回收，返回 `0`，`nr_process` 只减一次。 |
| 2. 父先等待，子后退出 | 父以 `PROC_SLEEPING/WT_CHILD` 登记。子发布退出码和僵尸状态后唤醒父。父重新扫描并取得完整退出码。 |
| 3. 指定、任意、非子进程、重复等待 | 指定 PID 只回收该孩子。PID 为零每次最多回收一个。非子进程、负 PID 或再次等待已回收的 PID 返回 `-E_BAD_PROC`。 |
| 4. 错误地址后重试 | 坏地址返回 `-E_FAULT`，后续合法地址仍可收到退出码。`badarg.c` 的坏地址通常在 `sys_wait` 就被拦下，因此还要单独检查 TODO 43 的复制失败出口确实位于摘链之前。 |
| 5. 同时接管活孩子与僵尸 | 原父的 `cptr` 最终为空。两类孩子均可从 `initproc->cptr` 找到，双向兄弟链接一致，PID、状态和总数不因重挂而改变。若有可回收僵尸，正在等待的 `initproc` 被唤醒。 |
| 6. 退出时旧 `mm` 被共享 | 本次退出只交出自己的一份引用。递减后仍非零时，其他持有者继续使用旧页表；最后一份引用才触发销毁。 |
| 7. 等待者被 kill | 依赖 `do_kill` 设置 `PF_EXITING` 并唤醒可中断的等待者。父进程恢复后在循环顶部进入 `do_exit(-E_KILLED)`，不会再次睡眠。`waitkill.c` 要求被杀父进程不会从 `waitpid` 回到用户代码执行后面的 `panic`。[waitkill 用例](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/waitkill.c:46>) |
| 8. 无用户 `mm` 的内核线程 | 普通内核线程跳过用户地址空间回收，仍可退出为僵尸。`init_main` 调用 `do_wait(0, NULL)` 时，有孩子就等待或回收，无孩子就返回 `-E_BAD_PROC`。`initproc` 自身仍受退出保护。 |

**验证范围。** 静态检查可核对指针方向、引用交接、先写回后摘链，以及每条分支的中断恢复。填写后，`make obj/kern/process/proc.o` 可检查声明、类型和接口使用，`nm` 可确认 `do_exit`、`do_wait` 都有已定义的文本符号。唤醒时序、父子切换、真实用户写回和物理页回收数量都要运行验证。当前 `grade.sh` 明列了 `badarg`、`exit`、`spin` 和 `forktest`，`waitkill` 是另一个独立用户用例。[评分脚本](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:393>)

## 五、当前依赖

| 依赖 | 本轮源码核对及影响 |
|---|---|
| `kmalloc.c` 编译问题 | `__slob_free_pages` 仍将 `unsigned long` 传给接受 `void *` 的 `kva2page`。这就是上一批课程 GCC 整核构建的阻塞点。[调用处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:90>)、[参数类型](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:117>) |
| `exit_range` 与非叶 `PTE_U` | `exit_range` 决定释放上级页表时，仍未完整检查本次区间外的表项。两处非叶页表项也仍带 `PTE_U`。前者影响回收完整性，后者影响实际地址翻译。[回收判断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)、[第一处非叶项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>)、[第二处非叶项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:312>) |
| 用户写回、缺页与 COW | `user_mem_check` 能检查地址范围、VMA 写权限及栈底保护页。`copy_to_user` 复查后直接 `memcpy`，没有保证目标页已驻留、PTE 已可写，也没有把所有硬件缺页转换成布尔失败。当前 S 态 store page fault 会进入 `panic`。本批实现“复制接口报告失败则保留僵尸”；缺页和 COW 写回需要内存及异常模块配合。[写回实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:236>)、[S 态写缺页分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:186>) |
| 启动、复制和 kill 联调 | 当前 `init_main` 仍打印后返回，`copy_mm` 仍断言父进程没有用户 `mm`，`do_kill` 仍只有声明和调用。另一个影响 `waitkill` 的条件是，其第一个孩子会一直忙循环，而当前时钟中断未设置 `need_resched`。即使等待逻辑正确，该用例也可能无法把 CPU 交给发送 kill 的孩子。[init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:286>)、[copy_mm](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:321>)、[时钟中断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:126>)、[忙循环用例](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/waitkill.c:17>) |

本轮只读源码，未修改文件，也未运行编译或测试。等你保存 TODO 31～45 后，再按上述场景检查实际实现。

</details>

<a id="b-round-14"></a>

<details>
<summary>第 14 条 · 对照已保存的退出与等待函数体</summary>

**张祎然**

```markdown
# [PROMPT]

我正在完成 uCore OS Lab5，负责成员 B 的用户进程创建、装载与退出回收部分。



目前 `load_icode()`、`do_execve()`、`kernel_execve()` 已完成前几批的源码检查和对象文件验证，真实用户态启动仍待联调。



现在进入**第 5 批：`do_exit()` 与 `do_wait()`**。



这两个函数共同完成“退出 → 僵尸状态 → 父进程回收”，请作为一个完整批次给出待填框架，不要拆成每次只填一两行的小步骤。



**我自己写实现。你本轮只阅读当前源码、说明设计并给出 TODO 框架，不修改文件，不直接填完两个函数。**

# [RELY]

以当前 `lab5` 工作区保存的代码为准，重新核对必要接口，不沿用旧行号或其他版本的实现。



重点阅读：

1. `kern/process/proc.c`、`proc.h`：进程状态、退出码、等待状态、父子和兄弟指针，以及 `set_links`、`remove_links`、`find_proc`、`unhash_proc`、`put_kstack`、`put_pgdir`。
2. 调度和唤醒代码：`schedule`、`wakeup_proc`、中断保存与恢复接口。
3. 地址空间及引用管理：`mm_count_dec`、`exit_mmap`、`mm_destroy`，以及页表切换接口。
4. 用户结果写回：`user_mem_check`、`copy_to_user`，结合 `sys_wait` 的实际参数检查。
5. `sys_exit`、`sys_wait`、`PF_EXITING`、`WT_CHILD`，以及异常返回前处理退出请求的现有路径。
6. `user/exit.c`、`user/badarg.c`、`user/waitkill.c` 和现有评分脚本，确认本项目的返回值及等待语义。

已完成的装载函数只作为依赖阅读，保留其现有实现。

# [GUARANTEE]

1. 本轮不修改源码，只给框架和填写要求。
2. 保留函数签名、结构体、已有接口、课程注释及其他成员的署名。
3. 不修改成员 A 的系统调用、异常处理、代码迁移部分。
4. 不修改成员 C 的 `do_fork`、`copy_mm`、`dup_mmap`、`copy_range`、`do_kill`。
5. 不修改调度器和虚拟内存辅助函数。发现依赖问题时说明影响，单独记录。
6. 本批只处理 `do_exit`、`do_wait`，暂不实现 `user_main`、`init_main`、COW 或 GDB 调试任务。

# [SPECIFICATION]

## 一、先明确状态和资源分工

用一张简洁表格说明：

- 运行中的进程退出后，哪些资源由 `do_exit` 处理；
- 僵尸进程还必须保留哪些资源；
- `do_wait` 最后回收哪些资源；
- 哪个阶段移除 PID 哈希、全局链和父子关系，哪个接口负责减少 `nr_process`。

特别说明：进程执行 `do_exit` 时仍使用自己的内核栈和 PCB，不能提前释放它们。退出进程在被回收前仍应保持必要的登记，避免 PID 提前复用。

## 二、给出 `do_exit()` 的完整待填框架

框架应覆盖以下流程，并解释各 TODO 的完成条件：

1. 检查不能正常退出的特殊进程，包括 `idleproc` 和 `initproc`。
2. 处理当前进程可能没有用户 `mm` 的情况。
3. 有用户地址空间时，先安全切离其活动页表，使 PCB 页表记录与硬件一致，再交出本进程持有的引用。
4. 仅在旧 `mm` 引用归零时，按现有接口回收映射、根页表和 `mm`。说明短临界区与较长回收操作的边界。
5. 保存完整的退出码，设置僵尸状态，并按实际等待状态唤醒父进程。
6. 把自己的所有子进程移交给 `initproc`，包括仍在运行的子进程和已经成为僵尸的子进程。
7. 正确维护 `parent`、`cptr`、`yptr`、`optr`。重挂子进程不能改变其全局登记和进程总数，因此要特别检查 `set_links/remove_links` 的副作用，不能直接机械套用。
8. 如果接管了可回收的僵尸子进程，适当唤醒正在等待的 `initproc`。
9. 调用调度器离开当前进程。正常情况下不再返回；如果意外返回，使用项目已有方式报告内部错误。

本函数不得释放自身的内核栈或 PCB，也不得提前把自身从父进程的子链、PID 哈希或全局进程链中移除。

## 三、给出 `do_wait()` 的完整待填框架

先结合源码和测试确认以下语义：

- `pid == 0`：等待任意一个自己的子进程。
- `pid > 0`：只能等待指定的自己的子进程。
- `pid < 0`：按本项目要求返回错误，不套用其他系统的负 PID 语义。
- 没有符合条件的子进程时返回错误。
- 成功回收一个子进程时返回 `0`。
- `code_store == NULL` 合法，表示不接收退出码。
- 退出码按完整的有符号 `int` 传递，不截断为 8 位。

框架需要覆盖：

1. **参数与结果地址检查。** 内核中的 `init_main` 后续可能调用 `do_wait(0, NULL)`，不能一概要求 `current->mm != NULL`。非空结果地址按本项目现有接口验证和写回。
2. **查找匹配子进程。** 区分“根本没有匹配子进程”和“有匹配子进程，但尚未退出”。
3. **避免丢失唤醒。** 检查子进程状态与登记 `PROC_SLEEPING/WT_CHILD` 必须形成受保护的整体。结合现有 `schedule` 说明中断恢复和调度的位置。
4. **被唤醒后重新检查。** 重新扫描子进程，不把一次唤醒直接当成等待成功，也不沿用睡眠前已经失效的判断。
5. **处理退出请求。** 核对进入等待前以及唤醒后的 `PF_EXITING`，按项目约定进入退出路径，避免被 kill 后再次睡眠。注意 `wakeup_proc` 会修改 `wait_state`，退出请求应按独立标志判断。
6. **先写回结果，再不可逆回收。** 找到僵尸子进程后，非空 `code_store` 必须成功接收退出码，才能摘链和释放资源。如果现有复制接口报告失败，返回错误并保留该僵尸，允许之后重新等待。
7. **只回收一次。** 核对 `unhash_proc`、`remove_links`、`put_kstack`、`kfree` 的职责和顺序。`remove_links` 已处理的进程计数不能再手动减少一次，也不要重复释放退出方已经处理过的 `mm`。

请说明用户内存复制接口目前能保证什么；若缺页或后续 COW 还需要其他模块配合，单独列为依赖，本批不扩展内存模块。

## 四、框架格式与填写位置

请提供两个函数各自完整的待填骨架，包括必要局部变量、主要分支、等待循环和出口，关键实现留为 TODO。

- TODO 从 **31** 开始连续编号。
- 每个 TODO 说明可用接口、应满足的状态，以及失败时是否已经取得或移交资源。
- 根据当前文件给出实际放置位置。
- 特别检查：原 `do_exit` 的位置在 `put_pgdir` 定义之前。如需前置声明，只给出匹配现有签名的文件内声明方案，不随意修改 `proc.h`。
- 不贴出两个函数的完整参考答案。

## 五、检查标准

给出以下场景的预期结果，方便我填写后逐条核对：

1. 子进程先退出，父进程随后等待。
2. 父进程先等待，子进程退出后将其唤醒。
3. 等待指定子进程、等待任意子进程、等待非子进程，以及重复等待已经回收的进程。
4. 无效结果地址导致等待失败，之后使用合法地址仍能完成回收。
5. 父进程退出时仍有运行中和僵尸子进程，二者都能正确移交。
6. 旧 `mm` 被共享时，只交出自身引用，不提前销毁其他进程仍使用的地址空间。
7. 等待中的进程收到退出请求，能结束等待并进入退出流程。
8. 内核线程没有用户 `mm` 时正常退出，以及 `init_main` 使用空结果指针等待。

分别说明哪些可以静态检查、哪些只能通过编译检查、哪些必须等启动链和其他成员的功能接通后运行验证。



此前记录的 `kmalloc.c` 构建问题、`exit_range` 回收问题、非叶页表项 `PTE_U` 问题，请核对当前是否仍存在；若仍存在，独立记录，不在本批修改，也不要据对象文件编译通过就宣布整核或运行测试通过。



**完成设计说明、两个待填框架和检查标准后停止，等待我填写并保存，再检查实际实现。**
```

**助手（进度）**

我会重新读取当前 `lab5` 源码，核对等待错误码、退出码写回和子进程重挂的实际接口，再把两个函数的框架放在同一批给你。

**助手（进度）**

当前 `proc.c` 已有 `do_exit`、`do_wait` 两个函数体，`put_pgdir` 的文件内前置声明也已存在。我会把 TODO 31～45 作为对照框架给出，现有代码可以保留。本轮按你的要求停在设计说明，不编译或运行测试。

**助手回复**

当前 `lab5` 工作区里，`do_exit` 和 `do_wait` **已经有函数体**，`put_pgdir` 的文件内前置声明也已经存在。下面沿用 **TODO 31～45** 给出对照框架，现有实现和课程注释可以保留。本轮只读源码，未编译或运行第 5 批代码。[do_exit 当前位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:280>)、[do_wait 当前位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:355>)

## 一、状态和资源分工

| 阶段 | 地址空间 | 内核栈、PCB 和退出码 | PID 与进程关系 |
|---|---|---|---|
| `do_exit` | 切离用户页表，交出本进程持有的一份 `mm` 引用。引用归零才销毁旧空间。 | 退出代码仍在自己的内核栈上执行，仍需通过 PCB 访问父进程和子链。 | 把自己的孩子转交 `initproc`，保留自己在父进程子链中的位置。 |
| `PROC_ZOMBIE` | 已脱开用户 `mm`。 | 保留内核栈、PCB 和完整的 `int exit_code`，供父进程等待。 | 保留 PID 哈希、全局链和父子关系，`nr_process` 不变。`get_pid` 会扫描全局链，因此僵尸 PID 仍被占用。 |
| `do_wait` 成功回收 | 地址空间已由退出方处理。 | 先交付退出码，再由父进程释放子进程的内核栈和 PCB。 | `unhash_proc` 摘 PID 哈希。`remove_links` 摘全局链、修复父子及兄弟关系，并且**已经执行 `nr_process--`**。 |

`set_links` 也会修改全局链并执行 `nr_process++`。因此，给孩子更换父进程时只调整亲属指针；创建和最终回收才使用整套登记接口。[set_links 与 remove_links](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:130>)、[PID 分配](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:164>)、[PID 哈希摘除](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:228>)

## 二、`do_exit` 对照框架

`do_exit` 位于 `put_pgdir` 定义之前。当前文件第 84 行已有匹配的声明 `static void put_pgdir(struct mm_struct *mm);`，保留这一处即可。两个公开函数的签名也已在 `proc.h` 声明。[前置声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:84>)、[put_pgdir 定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:469>)、[公开接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.h:83>)

```c
int
do_exit(int error_code)
{
    struct mm_struct *old_mm;
    bool last_mm_ref = 0;
    bool adopted_zombie = 0;
    bool intr_flag;

    /* TODO 31 */

    local_intr_save(intr_flag);
    old_mm = current->mm;
    if (old_mm != NULL)
    {
        /* TODO 32 */
    }
    local_intr_restore(intr_flag);

    if (last_mm_ref)
    {
        /* TODO 33 */
    }

    local_intr_save(intr_flag);
    /* TODO 34 */

    while (current->cptr != NULL)
    {
        struct proc_struct *child = current->cptr;
        /* TODO 35 */
    }

    /* TODO 36 */
    local_intr_restore(intr_flag);

    /* TODO 37 */
    panic("process exit!!.\n");
}
```

| TODO | 填写要求与完成条件 |
|---|---|
| **31　检查退出者** | 在读取进程字段前检查 `current`。没有当前进程，或退出者是 `idleproc`、`initproc`，应通过 `panic` 报告内部错误。此时尚未移交资源。普通内核线程允许 `mm == NULL`。 |
| **32　切离旧页表并交出引用** | 在同一短临界区内，使 `current->mm` 脱开，PCB 的 `pgdir` 和硬件都切到 `boot_pgdir_pa`，并刷新 TLB。随后对 `old_mm` 减一次引用，用**递减后的值**决定 `last_mm_ref`。`lsatp` 接受物理字节地址，内部才右移为页号。无用户 `mm` 时跳过本步。[lsatp](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/riscv.h:245>)、[mm_count_dec](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.h:88>) |
| **33　回收最后一份旧空间** | 仅在引用归零时，对同一个 `old_mm` 依次使用 `exit_mmap`、`put_pgdir`、`mm_destroy`。此时旧根页表已退出使用。逐页解除映射和释放 VMA 放在恢复原中断状态之后。其他持有者仍有引用时，保留旧空间。[exit_mmap](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:209>) |
| **34　发布退出状态并通知原父进程** | 把 `error_code` 原样存入 PCB，发布 `PROC_ZOMBIE`，清理自身等待状态。原父进程存在且处于 `PROC_SLEEPING`、`wait_state == WT_CHILD` 时，调用 `wakeup_proc`。这里要识别完整的 `WT_CHILD`，因为它与其他可中断等待共用 `WT_INTERRUPTED` 位。[等待标志定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.h:63>) |
| **35　重挂每个子进程** | `cptr` 是子链头，`optr` 指向更老的兄弟，`yptr` 指向更年轻的兄弟。每次取旧链头，先保住接下来要遍历的旧 `optr`，再将孩子接到 `initproc` 子链头。完成后，两边的新链头都满足 `yptr == NULL`，相邻兄弟能双向对应，孩子的 `parent` 已更新。活孩子与僵尸都转交，保留其状态、退出码、全局登记和计数。发现僵尸时记入 `adopted_zombie`。 |
| **36　通知接管者** | 如果接管了僵尸，而且 `initproc` 此刻仍睡在 `WT_CHILD`，唤醒一次。原父进程就是 `initproc` 时，TODO 34 可能已经唤醒它，按最新状态判断即可。 |
| **37　离开当前进程** | 退出状态和亲属关系完整发布后调用 `schedule`。当前调度器只选择 `PROC_RUNNABLE` 进程，僵尸正常不会再次执行。保留末尾 `panic` 处理意外返回，自身内核栈和 PCB 留给父进程。[调度器](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/schedule/sched.c:30>) |

## 三、`do_wait` 的语义和对照框架

当前定义位于 `do_exit` 之后、`init_main` 之前。源码和测试确定了三项接口约定。

- **PID 与返回值。** `pid == 0` 等任意一个自己的子进程，`pid > 0` 只等指定的自己的子进程。负 PID 或没有匹配子进程返回 `-E_BAD_PROC`，成功回收一个返回 `0`。评分代码精确断言 `do_wait(-1, NULL) == -E_BAD_PROC`。系统调用参数超出 `int` 表示范围时，由 `sys_wait` 提前返回 `-E_INVAL`。[评分断言](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/test_lab5.c:50>)、[sys_wait](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:43>)
- **结果地址。** `sys_wait` 对非空地址检查对齐、用户 `mm` 和写权限，把**原用户地址**交给 `do_wait`。因此实际写回必须在 `do_wait` 内完成。`code_store == NULL` 时跳过检查和写回，内核 `init_main` 可以合法调用 `do_wait(0, NULL)`。直接内核调用若给出非空地址，现有 `user_mem_check(NULL, ...)` 使用 `KERN_ACCESS` 检查。[用户 wait 封装](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/ulib.c:19>)、[地址检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:331>)
- **退出码。** `sys_exit` 把参数作为 `int` 传入。`exit.c` 检查负数 `-0x10384`，`badarg.c` 检查 `0xbeaf`，两者都要求完整写回一个有符号 `int`。[sys_exit](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:139>)、[exit.c](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/exit.c:27>)、[badarg.c](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/badarg.c:16>)

```c
int
do_wait(int pid, int *code_store)
{
    bool intr_flag;

    /* TODO 38 */

    for (;;)
    {
        struct proc_struct *zombie = NULL;
        bool has_match = 0;

        local_intr_save(intr_flag);

        if (current->flags & PF_EXITING)
        {
            local_intr_restore(intr_flag);
            /* TODO 39 */
        }

        if (pid == 0)
        {
            /* TODO 40 */
        }
        else
        {
            /* TODO 41 */
        }

        if (!has_match)
        {
            local_intr_restore(intr_flag);
            return -E_BAD_PROC;
        }

        if (zombie == NULL)
        {
            /* TODO 42 */
            local_intr_restore(intr_flag);
            schedule();
            continue;
        }

        int exit_code = zombie->exit_code;
        local_intr_restore(intr_flag);

        if (code_store != NULL)
        {
            /* TODO 43 */
        }

        local_intr_save(intr_flag);
        /* TODO 44 */
        local_intr_restore(intr_flag);

        /* TODO 45 */
        return 0;
    }
}
```

| TODO | 填写要求与完成条件 |
|---|---|
| **38　检查参数** | 缺少当前进程或 PID 为负时返回 `-E_BAD_PROC`。非空 `code_store` 需满足项目的 `int` 对齐约定，并通过 `user_mem_check` 对完整一个 `int` 的可写检查。失败返回 `-E_FAULT`。此阶段没有消耗任何子进程。 |
| **39　响应退出请求** | 在已恢复原中断状态的分支中，按项目约定进入 `do_exit(-E_KILLED)`，结束本次等待。把检查放在循环顶部，第一次扫描和每次唤醒后的扫描都会经过它。`wakeup_proc` 会清零 `wait_state`，`PF_EXITING` 才是识别待退出请求的依据。[唤醒实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/schedule/sched.c:7>)、[异常返回前的同一约定](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:258>) |
| **40　扫描任意子进程** | 从 `current->cptr` 沿 `optr` 遍历。遇到孩子就记录 `has_match`，找到任一 `PROC_ZOMBIE` 才设置 `zombie`。有活孩子但没有僵尸时，应进入等待分支。 |
| **41　查找指定子进程** | 用 `find_proc(pid)` 查找，再核对其 `parent == current`。这两项满足才算匹配，状态为僵尸才可回收。存在于 PID 哈希中的其他进程不构成匹配。[find_proc](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:235>) |
| **42　登记睡眠** | 在**扫描子进程的同一个关中断区间**发布 `PROC_SLEEPING` 和 `WT_CHILD`，随后恢复原中断状态并调度。若唤醒恰好发生在恢复中断与 `schedule()` 之间，父进程已经变为可运行，`schedule()` 不会把它重新标为睡眠。返回后从头扫描，因为退出的也可能是另一个孩子。 |
| **43　先交付退出码** | 用 `copy_to_user` 将本地 `exit_code` 写入 `code_store`，长度取一个 `int`。该接口**返回 0 表示失败**。此时返回 `-E_FAULT`，僵尸仍在哈希、全局链和父子链中，下一次等待仍可回收它。[copy_to_user](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:236>) |
| **44　摘除登记** | 在短临界区核对选中者仍是当前进程的僵尸孩子，然后用 `unhash_proc` 和 `remove_links` 各摘一次。这里是不可逆的回收点。计数只由 `remove_links` 减少。 |
| **45　释放剩余资源** | 恢复原中断状态后，先 `put_kstack(zombie)`，再 `kfree` 子 PCB。异常帧随内核栈释放，退出码已交付，`mm` 已由退出方处理。释放 PCB 后不再读取它。[put_kstack](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:270>) |

**为什么写回可以放在两段临界区之间？** 本项目以父 PCB 决定回收资格。一个父 PCB 只有一条正在执行的等待路径，共享同一 `mm` 的其他进程也不能代它回收孩子。选中的僵尸因此可以保留到本次写回结束。真正调用 `schedule()` 的分支则丢弃本轮判断，重新查找。`local_intr_restore` 恢复的是入段前的状态，调用方原先已关中断时会继续保持关闭。

## 四、八个场景的检查标准

| 场景 | 预期结果 |
|---|---|
| 1. 子先退出，父后等待 | 子先保留为僵尸。父无需睡眠即可取得退出码并返回 `0`，进程总数只减一次。 |
| 2. 父先等待，子后退出 | 父已登记 `PROC_SLEEPING/WT_CHILD`。子发布退出状态后将其唤醒，父重新扫描并回收。 |
| 3. 指定、任意、非子进程、重复等待 | 指定 PID 只回收该孩子，PID 为零每次最多回收一个。非子进程和重复等待已回收的 PID 返回 `-E_BAD_PROC`。 |
| 4. 无效地址后重试 | 坏地址返回 `-E_FAULT`。之后传合法地址仍能收到退出码。`badarg.c` 的坏地址通常在 `sys_wait` 已被拦截，故还要单独核对 TODO 43 的失败出口位于摘链前。 |
| 5. 同时接管活孩子和僵尸 | 原父的 `cptr` 最终为空。两类孩子都能从 `initproc` 的子链找到，兄弟链接双向一致，PID 和总数不因重挂而改变。等待中的 `initproc` 可因接管僵尸被唤醒。 |
| 6. 旧 `mm` 被共享 | 本次退出只交出一份引用。其余持有者仍能使用原地址空间，最后一份引用才触发销毁。 |
| 7. 等待者被 kill | `do_kill` 设置待退出标志并唤醒可中断等待者后，父进程在循环顶部进入退出路径，不会再次睡眠。`waitkill.c` 要求它不会回到用户态执行 `waitpid` 后面的 `panic`。[waitkill 用例](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/waitkill.c:49>) |
| 8. 无用户 `mm` 的内核线程 | 普通内核线程跳过用户地址空间回收，仍然可以成为僵尸。`init_main` 调用 `do_wait(0, NULL)` 时，有子进程就等待或回收，无子进程则返回 `-E_BAD_PROC`。 |

**静态检查**能核对指针方向、临界区边界、引用移交次数和失败出口。**对象编译**可用 `make obj/kern/process/proc.o` 检查前置声明、类型和接口使用，`nm` 可确认两个函数都有已定义的文本符号。**运行验证**才覆盖实际唤醒时序、用户地址写回、孤儿接管和物理页回收数量。当前评分脚本列出了 `badarg`、`exit`、`spin` 和 `forktest`，`waitkill` 需要单独运行。[评分脚本](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:393>)

## 五、独立依赖

| 依赖 | 当前源码状态及影响 |
|---|---|
| `kmalloc.c` 构建 | `__slob_free_pages` 仍把 `unsigned long` 传给参数类型为 `void *` 的 `kva2page`。上批课程 GCC 的整核构建停在这里，本轮只复查了源码。[调用处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:90>)、[参数类型](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:117>) |
| `exit_range` 回收 | 判断能否释放上级页表时，仍未完整核对本次区间以外的表项。即使 `do_exit` 的释放顺序正确，实际页表页回收数量仍要独立验证。[回收判断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>) |
| 非叶页表项 `PTE_U` | 两处非叶项仍设置 `PTE_U`，会影响 Sv39 实际地址翻译验证。[第一处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>)、[第二处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:312>) |
| 用户写回和缺页 | `user_mem_check` 检查地址范围、VMA 写权限及栈底保护页。`copy_to_user` 复查后直接 `memcpy`，通过检查并不保证目标页已驻留或 PTE 已可写。当前 S 态写缺页会进入 `panic`。因此，本批能保证的是**复制接口报告失败时保留僵尸**；缺页或 COW 写回需要内存和异常模块配合。[写回实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:236>)、[S 态写缺页处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:186>) |
| 启动、复制与 kill | 当前 `init_main` 仍打印后返回，`copy_mm` 仍要求父进程没有用户 `mm`，`do_kill` 尚无函数定义。另一个影响 `waitkill` 的条件是其孩子会忙循环，而当前时钟中断未设置 `need_resched`。这些都会影响运行结果，应与等待逻辑分别定位。[init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:442>)、[copy_mm](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:477>)、[时钟中断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:126>) |

</details>

<a id="b-round-15"></a>

<details>
<summary>第 15 条 · 检查 TODO 31～45 和进程回收</summary>

**张祎然**

```markdown
# [PROMPT]

上一轮已经确认，当前 `lab5` 工作区中的 `do_exit()`、`do_wait()` 已经有函数体，`put_pgdir` 的文件内前置声明也已经存在。



现在请直接读取当前保存的实际实现，按照上一轮 TODO 31～45 的要求进行源码审查和必要验证。



**我自己修改代码。本轮请检查并指出问题，不修改源码，不重新生成两个函数的完整实现，也不要用对照框架覆盖现有代码。**

# [RELY]

以当前工作区为准，重点核对：

- `proc.c`、`proc.h` 中两个函数及其调用的进程管理辅助函数。
- `set_links`、`remove_links`、`unhash_proc`、`find_proc`、`put_kstack`、`put_pgdir`。
- `mm_count_dec`、`exit_mmap`、`mm_destroy` 和页表切换接口。
- `schedule`、`wakeup_proc`、`proc_run`、中断保存与恢复，以及 `trap` 中调度和退出请求的处理条件。
- `user_mem_check`、`copy_to_user`、`sys_wait`、`sys_exit`。
- `user/exit.c`、`user/badarg.c`、`user/waitkill.c` 和现有评分脚本。

不要只检查代码是否长得像上一轮框架，要判断实际状态变化、资源所有权和执行顺序是否正确。

# [GUARANTEE]

1. 不修改源码，不覆盖或撤销工作区已有改动。
2. 不修改函数签名、结构体、课程注释或已有接口。
3. 不修改成员 A、C 的系统调用、异常处理、进程复制、`do_kill`、调度和内存管理代码。
4. 保留已经完成的 `load_icode`、`do_execve`、`kernel_execve`。
5. 编译产物放在临时目录，使用实际保存的源码和项目原 Makefile。
6. 本轮不进入 `user_main`、`init_main`、COW 或 GDB 的下一批实现。

# [SPECIFICATION]

## 一、检查 `do_exit()`

重点检查：

1. **特殊进程与空地址空间。** 是否先检查 `current`，保护 `idleproc`、`initproc`，同时允许普通内核线程在 `mm == NULL` 时退出。
2. **旧地址空间处理。** 是否先切离活动的用户页表，使 PCB 页表记录与硬件一致，再交出当前进程持有的一份引用；只有引用归零才依次回收映射、根页表和 `mm`。
3. **资源保留。** 是否保留自身内核栈、PCB、PID 哈希和必要的进程关系，供父进程之后回收。
4. **退出状态与通知。** 是否完整保存有符号 `int` 退出码、发布僵尸状态，并按实际等待状态唤醒父进程。
5. **孤儿接管。** 是否正确转交所有活孩子和僵尸孩子，维护 `parent/cptr/yptr/optr`，并在需要时唤醒 `initproc`。重挂过程中不能重复登记全局链或改变进程总数。
6. **最终调度。** 退出信息和子链调整完成后，是否正确离开当前进程，且不会正常返回。

特别结合当前 `trap`、时钟中断和调度器，检查“发布僵尸状态、恢复中断、调用 `schedule`”之间的执行窗口。说明当前代码为什么安全或具体哪里不安全，不要仅凭恢复中断的位置就机械判错。

## 二、检查 `do_wait()`

重点检查：

1. **项目语义。** 负 PID、非子进程和无匹配子进程的错误处理正确；PID 为零等待任意自己的孩子，正 PID 只等待指定的自己的孩子；成功返回 `0`，每次最多回收一个。
2. **空结果指针。** `code_store == NULL` 合法，内核 `init_main` 在没有用户 `mm` 时也能调用 `do_wait(0, NULL)`。
3. **等待与唤醒。** 查找子进程和发布 `PROC_SLEEPING/WT_CHILD` 是否处于同一个受保护区间，避免丢失唤醒。恢复执行后是否重新扫描，而不是把一次唤醒直接视为成功。
4. **退出请求。** 第一次等待前及唤醒后是否检查 `PF_EXITING`，按项目约定进入退出路径，避免被 kill 后再次睡眠。
5. **退出码写回。** 是否用正确接口写回完整一个 `int`，并正确理解 `copy_to_user` 返回零表示失败。写回失败时，僵尸的哈希、链表、内核栈和 PCB 必须完整保留，之后仍能再次等待。
6. **最终回收。** 是否在写回成功后才摘除登记，随后释放子进程内核栈和 PCB；`remove_links` 已执行的 `nr_process--` 不能再重复执行，也不能重复销毁退出方已经处理的 `mm`。
7. **候选指针的有效性。** 如果写回位于两个临界区之间，请结合当前进程回收资格和内核执行模型，说明保存的僵尸指针为何在这段时间内仍有效，不能只依赖后面的断言。

区分“复制接口返回失败”和“直接 `memcpy` 遇到缺页而触发内核异常”。后者若仍需要内存或异常模块配合，应单独记录，不能宣称已覆盖所有坏地址或 COW 情况。

## 三、沿关键场景检查

请结合实际实现核对：

- 子先退出、父后等待。
- 父先睡眠、子退出后唤醒。
- 等待指定孩子、任意孩子、非子进程，以及重复等待。
- 坏结果地址失败后，换合法地址再次等待。
- 父进程退出时同时拥有活孩子和僵尸孩子。
- 旧 `mm` 仍有其他共享者。
- 等待中的进程收到退出请求。
- 普通内核线程退出，以及 `init_main` 使用空结果指针等待。

逐项区分“源码路径检查通过”和“已经实际运行验证”，不要混写。

## 四、编译和运行验证

先使用课程工具链及原 Makefile，在临时目录重新编译 `proc.o`，检查声明、类型和接口使用，并用 `nm` 确认 `do_exit`、`do_wait` 都有已定义的文本符号。必要时再检查相关反汇编。



若完整运行条件已经具备，再使用现有测试验证；若尚未具备，明确列出阻塞，不为了运行测试修改其他组员代码、补临时实现或放宽编译检查。



此前记录的 `kmalloc.c`、`exit_range`、非叶页表项 `PTE_U`，以及启动链、用户进程复制、`do_kill` 和时钟调度依赖，请核对当前状态。源码未变的既有阻塞保留记录即可，不必反复构建重现同一个问题。

## 五、输出要求

1. 先给出本批结论：通过，或有哪些需要我修改的地方。
2. 用表格列出“检查项、结果、实际位置及原因”。
3. 如果发现问题，指出具体语句、触发条件和最小修改方向，让我自己改；不要直接重写整段函数。
4. 单独列出实际执行的验证及结果，以及仍待联调的项目。
5. 如果当前函数体仍有占位或遗漏，也请明确指出，不能仅因为函数已经存在就判定完成。

**完成审查后停止，等待我修改或确认，再进入下一批。**
```

**助手（进度）**

我会先核对两处临界区之间谁能调度、谁有资格回收僵尸，再用当前保存的源码和原 Makefile 在临时目录重编 `proc.o`，检查 `do_exit`、`do_wait` 的符号和关键指令。

**助手（进度）**

已核对两个关键窗口。当前 `trap` 只在从用户态陷入时检查退出请求和调度标志，`do_wait` 也确实在写回退出码后才摘链。我会再检查课程工具链生成的对象，以及现有测试能覆盖哪些场景。

**助手回复**

**第 5 批通过源码审查和 `proc.o` 编译验证。** 当前 `lab5` 工作区中的 `do_exit()`、`do_wait()` 均有完整函数体，TODO 31～45 涉及的退出、等待和回收路径都已接通，未发现需要你修改的语句。以下场景均已核对源码，本轮尚未运行整核用户态测试。[do_exit 实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:280>) · [do_wait 实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:355>)

### 源码审查

下表行号均指当前保存的 `proc.c`。

| 检查项 | 结果 | 实际位置及原因 |
|---|---|---|
| 特殊进程、无用户地址空间的内核线程 | 源码通过 | 第 286 行先检查 `current`，并保护 `idleproc`、`initproc`。普通内核线程的 `mm == NULL` 时跳过地址空间释放，继续发布退出状态。第 363、422 行均允许 `code_store == NULL`，因此无用户 `mm` 的 `init_main` 可以调用 `do_wait(0, NULL)`。 |
| 切离页表、释放共享 `mm` | 源码通过 | 第 291～307 行在短临界区内清除 `current->mm`，将 PCB 和硬件切到 `boot_pgdir_pa`，刷新 TLB，再交出本进程的一份引用。仅当递减结果为零，才在恢复原中断状态后依次调用 `exit_mmap`、`put_pgdir`、`mm_destroy`。其他共享者仍持有引用时，旧映射保留。 |
| 子先退出、父后等待 | 源码通过 | 第 311～318 行保存完整 `int` 退出码、发布 `PROC_ZOMBIE`，并检查父进程是否正在等孩子。子进程保留 PID 哈希、全局链、父子关系、内核栈和 PCB，父进程之后仍能找到它，PID 也不会提前复用。 |
| 父先等待、子后退出 | 源码通过 | 第 375～417 行把扫描孩子和登记 `PROC_SLEEPING/WT_CHILD` 放在同一临界区。即使唤醒发生在恢复中断与 `schedule()` 之间，父进程也已变为可运行。恢复执行后通过 `continue` 重新扫描，能正确处理其他孩子引起的唤醒。 |
| 同时接管活孩子和僵尸孩子 | 源码通过 | 第 321～346 行逐个从原子链头取出孩子，修复原链头的 `yptr`，再接到 `initproc` 子链头，同时更新 `parent`、`optr` 和相邻反向指针。重挂保留全局登记及 `nr_process`。接管了僵尸且 `initproc` 正在等孩子时，唤醒一次。 |
| 指定、任意、非子进程及重复等待 | 源码通过 | 第 359、382～409 行对负 PID 返回 `-E_BAD_PROC`。零 PID 扫描自己的子链，正 PID 经 `find_proc` 后还检查 `child->parent == current`。无匹配孩子或对刚回收的孩子再次等待均返回 `-E_BAD_PROC`。第 436 行每次成功只回收一个，返回 `0`。 |
| 等待中收到退出请求 | 源码通过，触发待联调 | 第 375～379 行在首次扫描及每次唤醒后的扫描前检查独立的 `PF_EXITING`，恢复中断状态后进入 `do_exit(-E_KILLED)`。`wakeup_proc` 清除 `wait_state` 不影响该标志。 |
| 坏结果地址、退出码写回和重试 | 源码通过，缺页另见下文 | 第 363～367 行先检查对齐和可写范围。第 420～425 行用 `copy_to_user` 写回完整一个 `int`，正确地将返回零视为失败。两处 `-E_FAULT` 均在摘链前返回，已成为僵尸的孩子仍可用合法地址重新等待。`sys_wait` 传入的是经过初检的原用户地址。[系统调用入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:43>) |
| 最终回收与进程计数 | 源码通过 | 第 428～436 行在写回成功或调用方放弃退出码后，依次执行 `unhash_proc` 和 `remove_links`，再释放子进程内核栈和 PCB。`nr_process--` 仅由第 159 行的 `remove_links` 执行一次。此处没有再次释放 `mm`。 |

**退出后的调度窗口在当前实现中安全。** 第 348 行恢复的是进入临界区时的中断状态。即使此时允许时钟中断，嵌套陷入也来自 S 态。当前时钟处理器只更新时钟等状态，`trap` 只在原陷入来自用户态时检查 `PF_EXITING` 和 `need_resched`；`wakeup_proc` 只将父进程置为可运行。在当前单核执行模型下，父进程因此无法在第 350 行 `schedule()` 之前运行并释放子进程正在使用的栈。调度器只选择 `PROC_RUNNABLE`，其后的 `panic` 是意外返回保护。[时钟中断](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:126>) · [trap 返回条件](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:259>) · [唤醒和调度](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/schedule/sched.c:7>)

**写回期间的僵尸指针也有明确的存活依据。** 第 421～428 行之间，回收资格只属于 `zombie->parent` 指向的这个 PCB。共享同一 `mm` 的其他进程没有这项资格，僵尸自身也不能再次运行。当前父进程正在执行这一次 `do_wait`；只有它自己退出才会把孩子交给 `initproc`，而退出后不会返回这次等待。第 429 行的断言用于核验这一关系。真正睡眠的分支会重新扫描，不跨 `schedule()` 沿用候选指针。[写回与摘链位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:420>)

### 实际执行的验证

- 在新的 WSL 临时目录中使用课程工具链 `riscv64-unknown-elf-gcc 15.1.0` 和项目原 Makefile 重新构建 `obj/kern/process/proc.o`，退出码为 `0`。编译前核对了临时副本与工作区 `proc.c`、Makefile 的 SHA-256，均一致。产物随临时目录清理。
- `riscv64-unknown-elf-nm -S --defined-only` 得到 `00000000000001b6 T do_exit` 和 `00000000000002b4 T do_wait`，其中数值为函数大小。反汇编确认 `do_exit` 中存在 `csrw satp`、`sfence.vma`，并可见三个地址空间回收调用；`do_wait` 中可见 `copy_to_user`、`schedule`、`do_exit` 和最终释放调用。
- 已对照现有用例。`exit` 检查负退出码 `-0x10384` 和重复等待，`badarg` 检查坏地址后改用合法地址取得 `0xbeaf`，`waitkill` 检查等待者被终止。评分脚本包含 `exit` 和 `badarg`，未列入 `waitkill`。本轮三者均未实际执行。[exit](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/exit.c:27>) · [badarg](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/badarg.c:16>) · [waitkill](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/waitkill.c:51>) · [评分脚本](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:393>)

### 仍待联调的依赖

| 依赖 | 当前状态与影响 |
|---|---|
| 整核构建 | `kmalloc.c` 仍将 `unsigned long` 传给形参为 `void *` 的 `kva2page`，此前的课程工具链构建阻塞仍有对应源码。本轮没有重复构建整核。`do_kill`、`do_pgfault` 在当前内核源码中也只有声明或调用，缺少可链接的函数定义。[kmalloc 调用点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>) · [kva2page 签名](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:117>) |
| 页表回收和权限 | `exit_range` 仍可能仅扫描当前 VMA 覆盖的部分下级项，就决定释放整个上级页表页；`get_pte` 构造的两级非叶项仍带 `PTE_U`。因此可以确认 `do_exit` 的调用顺序，实际页表回收完整性及用户映射仍待验证。[exit_range](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>) · [非叶项构造](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) |
| 用户地址写回时缺页 | `user_mem_check` 检查范围和 VMA 权限，`copy_to_user` 通过检查后直接 `memcpy`。若目标 VMA 可写但实际页缺失，或页仍受 COW 写保护，S 态写缺页会进入 `panic`，无法走 `do_wait` 的 `-E_FAULT` 重试路径。这与复制接口明确返回零是两种结果。[复制接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:236>) · [S 态写缺页分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:186>) |
| 启动、复制和时钟调度 | `init_main` 仍在打印后返回，尚未创建 `user_main` 或进入等待循环。`copy_mm` 仍断言 `current->mm == NULL`，用户进程 `fork` 无法走通。时钟中断也未设置 `need_resched`，`waitkill` 中忙循环孩子所需的抢占条件尚未具备。[init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:442>) · [copy_mm](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:482>) · [waitkill 忙循环](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/waitkill.c:19>) |

</details>

<a id="b-round-16"></a>

<details>
<summary>第 16 条 · 确认个人交付范围</summary>

**张祎然**

先只用完成我的部分的代码，现在没有改我的内容以外的框架吧，没有改其他队员的内容，我的部分完成就可以交付了，先不用整个调试，只用确定我这部分有没有问题

**助手（进度）**

上一轮我只读了源码，编译也在临时目录完成。我再只读核对当前 Git 改动和你负责的 9 个基础函数，确认哪些已经可以交付。

**助手回复**

**没有改成员 A、C 的代码，也没有改公共框架。** 我只读取了源码，上一轮的编译产物都在临时目录。刚对照本地 `lab5` 分支的 `HEAD` 核实过，`code/` 下有 96 个文件仅有换行符差异。唯一有实质改动的是 `proc.c`，改动集中在你负责的 5 个函数、`put_pgdir` 的文件内声明和你的学号标记。[查看 proc.c](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c>)

**第 5 批 `do_exit`、`do_wait` 可以按源码审查和对象编译结果交付，未发现需要你修改的问题。** 就你负责的 9 个基础函数而言：

- `load_icode`、`do_execve`、`kernel_execve`、`do_exit`、`do_wait` 已通过此前的源码检查和对象编译。`alloc_proc`、`kernel_thread` 可沿用现有实现。
- **还差 `init_main` 和 `user_main`。** 当前 `init_main` 只打印后返回，尚未创建用户启动线程或等待子进程；`user_main` 还没有函数定义。[查看 init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:442>)

按你定的范围，补齐这两处并检查通过，就可以交付 **B 的基础代码**。整核调试可留到小组合并后。

</details>

<a id="b-round-17"></a>

<details>
<summary>第 17 条 · 核对新增文件</summary>

**张祎然**

没有新增文件吧

**助手回复**

没有新增项目文件。刚才的 `git status` 未显示新增或未跟踪文件，临时编译产物也已清理。

</details>

<a id="b-round-18"></a>

<details>
<summary>第 18 条 · 第 6 批：user_main 与 init_main 框架</summary>

**张祎然**

```markdown
# [PROMPT]

我正在完成 uCore OS Lab5，负责成员 B 的用户进程创建、装载和退出回收。



目前以下函数已经完成前几批的源码检查和对象文件验证：

- `load_icode`
- `do_execve`
- `kernel_execve`
- `do_exit`
- `do_wait`

`alloc_proc`、`kernel_thread` 沿用已经核对过的实现。真实用户态启动仍待联调。



现在进入**第 6 批：`user_main()` 与 `init_main()`**，把已经完成的功能接成完整启动和回收流程。



**我自己写代码。本轮请阅读当前源码，给出两个函数的完整待填框架和填写要求，不修改文件，不直接给出完整实现。** 两个函数作为一批，不拆成每次只填一两行。

# [RELY]

以当前 `lab5` 工作区保存的代码为准，重点核对：

1. `proc.c` 中现有 `init_main`、`kernel_thread`、`kernel_execve`、`do_wait`、`do_exit` 及进程登记方式。
2. `KERNEL_EXECVE`、`KERNEL_EXECVE2` 和相关宏的实际展开结果。
3. `Makefile` 的 `build-%`、`TEST`、`TESTSTART`、`TESTSIZE`，以及用户 ELF 嵌入内核时的符号命名。
4. `kernel_thread_entry`，确认线程函数返回后如何进入 `do_exit`。
5. 用户程序的 `_start`、`umain`、`main` 和退出路径，以及 `hello`、`exit` 等现有用例。
6. `tools/grade.sh`、`tools/inject.py`，确认输出要求、测试注入位置和运行结束条件。
7. `nr_free_pages`、`kallocated` 及其真实实现，确认内存统计能够证明什么。
8. 已有 `kmonitor`、`readline` 和相关中断接口，确定 `init_main` 完成回收后的正常去向。

# [GUARANTEE]

1. 本轮只分析和给框架，不修改源码。
2. 保留已有函数签名、结构体、课程标记及其他成员的署名。
3. 不重写前五批已经完成的函数。
4. 不修改成员 A、C 的系统调用、异常处理、进程复制、`do_kill`、调度和内存管理代码。
5. 必要时可以说明应在 `proc.c` 增加哪一处文件内声明或包含已有头文件，但不新增公共接口。
6. 本批不实现 COW，不开展完整 GDB 调试，也不为了运行测试临时补写其他成员的函数。

# [SPECIFICATION]

## 一、先说明启动关系

简洁说明：

- `init_main` 在 `initproc` 中执行。
- `init_main` 通过 `kernel_thread` 创建执行 `user_main` 的子线程。
- `user_main` 调用已有装载接口，使这个子线程变成用户进程。
- `kernel_execve` 成功后不再返回原来的 C 调用路径。
- `initproc` 保持内核进程身份，负责等待和回收子进程。

特别区分“创建子进程”和“在当前进程中替换程序映像”，避免直接在 `initproc` 中执行用户程序。

## 二、给出 `user_main()` 的待填框架

框架应包括：

1. **程序选择。** 按实际 Makefile 和课程约定处理默认程序，以及定义了 `TEST/TESTSTART/TESTSIZE` 的构建分支。指定测试时使用对应的嵌入 ELF，不能把所有构建都固定成同一个程序。
2. **复用执行宏。** 使用现有 `KERNEL_EXECVE` 或 `KERNEL_EXECVE2`，核对宏是否能返回 `kernel_execve` 的结果，不改宏接口，也不手工拼错 ELF 符号。
3. **成功路径。** 成功时已经进入用户程序，后续普通 C 语句不应继续执行；不要重复切换页表、重建异常帧或再次调用装载器。
4. **失败路径。** 装载失败返回负错误码时，明确报告失败，并按已有内核线程退出约定处理。保留实际错误码，不用 `return 0` 掩盖失败。
5. **输入所有权。** 名称与嵌入 ELF 始终按已有约定借用，不释放内嵌数据。

默认程序按当前项目约定选择；首次联调可以通过构建参数选择 `hello`，不为避开其他模块而破坏测试程序选择机制。

## 三、给出 `init_main()` 的待填框架

框架应覆盖以下完整流程：

### 1. 创建前准备

确认当前执行者和必要状态，在创建用户启动线程前记录合理的资源检查基线。



说明基线包含哪些已经存在的资源，避免把 `idleproc`、`initproc` 自身的资源误算成泄漏。

### 2. 创建用户启动线程

通过 `kernel_thread` 创建一个执行 `user_main` 的子线程，保存实际返回的 PID，并检查创建失败。



不要手工指定 PID，也不要为了测试多个程序额外创建线程，影响现有评分约定。

### 3. 等待并回收

通过 `do_wait(0, NULL)` 持续等待：

- 成功回收一个孩子后继续等待。
- 除最初创建的子进程外，也要处理之后转交给 `initproc` 的后代。
- 只有项目约定的“没有子进程”结果才表示回收完成。
- 其他错误应明确诊断，不能把任意非零返回值都当作所有进程已经退出。
- 不要仅等待最初那个 PID 一次就结束。

### 4. 核对最终状态和资源

根据当前实现检查子链、进程计数和必要的全局登记状态。



内存检查必须结合实际统计接口：

- 核对创建前后的物理空闲页数。
- 核对 `kallocated` 是否真正统计分配量。
- 如果统计接口仍是占位实现，或分配器保留缓存页，说明检查的局限。
- 不修改内存模块，不为了通过检查删除必要判断或伪造计数。
- `exit_range` 等已有问题可能导致检查失败，应单独定位。

保留评分要求的完成信息，例如：

- `all user-mode processes have quit.`
- `init check memory pass.`

但必须说明每条信息对应的实际成立条件，不能无条件打印来代替检查。

### 5. 正常收尾并保持 `initproc` 存活

当前 `do_exit` 禁止 `initproc` 退出，因此不能让 `init_main` 普通返回后，经 `kernel_thread_entry` 进入 `do_exit(initproc)`。



请核对当前评分脚本是否仍以 `readline` 为断点，并结合现有 `kmonitor` 选择正常收尾方式：

- 保持 `initproc` 存活。
- 能与评分脚本的运行终点配合。
- 不借助故意触发 `panic` 来进入结束路径。
- 若调用的监视器可能返回，应保证不会继续落到 `init_main` 的普通返回。
- 说明需要的头文件和中断状态，保持修改范围最小。

## 四、框架格式和放置位置

- TODO 从 **46** 开始连续编号。
- 提供两个函数各自完整的骨架，包括局部变量、编译条件分支、等待循环和失败出口。
- 关键实现留给我填写，不给完整参考答案。
- 每个 TODO 说明可用接口、完成条件和容易混淆的地方。
- 给出当前文件中的实际放置位置。

特别检查定义顺序：`user_main` 使用执行宏时，宏必须已经定义；如果较早的 `init_main` 引用后面定义的 `user_main`，说明所需的文件内 `static` 前置声明，不重复添加声明。

## 五、填写后的检查标准

请给出分层验证方案：

1. **静态检查：** 创建失败、装载失败、单个孩子退出、接管后代、全部回收及正常收尾。
2. **编译检查：** 默认程序分支和指定 `TEST` 分支都能编译，声明与宏展开正确。
3. **链接检查：** 嵌入 ELF 的起始地址和大小符号能够正确解析。对象文件编译成功不能代替链接验证。
4. **首次运行：** 优先用 `hello` 验证实际进入用户入口、输出、退出、父进程回收及最终收尾。
5. **后续联调：** `exit`、`badarg`、`forktest`、`waitkill` 分别依赖哪些尚未完成的复制、kill、异常和时钟功能。

核对此前记录的整核构建、缺失符号、页表权限和回收问题；若仍存在，明确标为外部依赖，不在本批替其他成员补实现，也不要把源码路径接通说成运行测试已经通过。



**完成说明、两个待填框架和检查标准后停止，等待我填写保存，再检查实际实现。**
```

**助手（进度）**

我会先核对默认程序和 `build-%` 实际选中的 ELF，再沿评分脚本查到 `readline` 的结束条件，让两个待填框架与当前仓库一致。

**助手（进度）**

源码里有两个会影响收尾设计的细节。`kallocated()` 当前恒为 0，不能用它证明堆内存已全部释放。评分脚本确实停在 `readline`，而控制台通过 SBI 轮询，全部回收后可以关闭 S 态中断，再从正常路径进入监视器。

**助手回复**

第 6 批只需在现有 `proc.c` 中接上两个入口。**`init_main` 留在 `initproc` 中做父进程，`user_main` 在新建的子线程中调用装载器。** `kernel_thread` 创建子进程并分配 PID，`kernel_execve` 替换调用者的程序映像并保留其 PID。这样，用户程序退出后，`initproc` 仍能运行 `do_wait`。本轮已只读核对源码，并用 GNU 预处理器核对了两个执行宏的展开，没有修改或新增项目文件。

### 一、启动关系与填写位置

| 执行者 | 这一步做什么 |
|---|---|
| `initproc` | `proc_init` 已经通过 `kernel_thread(init_main, ...)` 创建它。进入 `init_main` 后，记录基线，创建一个入口为 `user_main` 的子线程，随后等待自己的孩子。 |
| 用户启动子线程 | `user_main` 选取内嵌 ELF。装载成功后，已有的 `kernel_execve → forkrets → __trapret → sret` 使同一进程进入 U 态。装载失败时，`user_main` 可以返回错误码，`kernel_thread_entry` 会把返回值留在 `a0` 中交给 `do_exit`。 |
| 用户程序 | ELF 入口 `_start` 调用 `umain`，`umain` 调用 `main` 并将返回值传给用户库 `exit`，最终经系统调用进入 `do_exit`。`initproc` 负责回收，包括后来由它接管的后代。 |

可对照[内核线程入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/entry.S:3>)、[异常返回入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:137>)和[用户程序入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/umain.c:6>)。

填写位置有三处，均在同一个文件中。

1. 在文件顶部已有声明附近增加一次 `static int user_main(void *arg);`。为监视器包含已有的 `<kmonitor.h>`。当前 `<sync.h>` 已引入中断接口，`put_pgdir` 的声明也已存在。[声明区](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:81>)
2. 在现有 `init_main` 原位填写，保留函数签名、前面的课程注释和已有启动输出。[init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:442>)
3. 把 `user_main` 的定义放在 `KERNEL_EXECVE2` 宏定义之后、现有 `//lab5 function2 2412419` 标记之前。这样宏在使用时已经可见，原标记仍跟随 `load_icode`。[执行宏末尾](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:741>)

下列 `TODO_nn` 是回复中的占位符，填写时直接替换为表达式或语句，无需把编号作为新注释留在源码中。

### 二、`user_main` 待填框架

```c
static int
user_main(void *arg)
{
    int ret;
    (void)arg;

#ifdef TEST
    ret = TODO_46;
#else
    ret = TODO_47;
#endif

    if (ret < 0) {
        TODO_48;
        return ret;
    }

    TODO_49;
}
```

| TODO | 填写要求 |
|---|---|
| 46 | 指定测试时使用 `KERNEL_EXECVE2`，把 Makefile 提供的 `TEST`、`TESTSTART`、`TESTSIZE` 交给它。外层宏让 `TEST` 先展开，内层再将程序名字符串化。例如 `build-hello` 实际得到名称 `"hello"`，起点 `_binary_obj___user_hello_out_start`，大小 `_binary_obj___user_hello_out_size`。`_size` 是链接器绝对符号，其数值就是字节数，交给现有宏处理。 |
| 47 | 普通构建使用 `KERNEL_EXECVE`，程序名传未加引号的标识符。本批按课程材料的示例取 **`exit`** 作为默认程序。当前 Makefile 只为 `build-%` 指定测试名，未规定普通构建的默认值。首次联调用 `build-hello` 选择 `hello`。 |
| 48 | 用 `cprintf` 或 `warn` 报告装载失败和实际 `ret`，随后由骨架原样返回。两个宏的最后一个表达式都保留 `kernel_execve` 的返回值。程序名和 ELF 均为借用数据，这里没有要释放的缓冲区。 |
| 49 | 填写不返回的内部错误诊断，例如使用已有的 `panic`。正常成功已经通过 `sret` 离开这条 C 路径。执行到这里意味着装载器意外返回了非负值。 |

Makefile 先生成形如 `obj/__user_hello.out` 的用户 ELF，再通过 `--format=binary` 将其嵌入内核。执行宏会在装载**之前**打印 `kernel_execve: pid = ...`，看到这行只能确认选中了哪个程序。[用户 ELF 与内核链接规则](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/Makefile:170>) · [build-% 参数](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/Makefile:251>)

### 三、`init_main` 待填框架

```c
static int
init_main(void *arg)
{
    size_t free_pages_before, heap_before;
    int child_pid, wait_ret;

    TODO_50;

    cprintf("this initproc, pid = %d, name = \"%s\"\n",
            current->pid, get_proc_name(current));
    cprintf("To U: \"%s\".\n", (const char *)arg);
    cprintf("To U: \"en.., Bye, Bye. :)\"\n");

    TODO_51;
    child_pid = TODO_52;
    if (child_pid <= 0) {
        TODO_53;
    }

    for (;;) {
        wait_ret = TODO_54;
        if (wait_ret == 0) {
            continue;
        }
        if (wait_ret == TODO_55) {
            break;
        }
        TODO_56;
    }

    TODO_57;
    TODO_58;
    TODO_59;
    for (;;) {
        TODO_60;
    }
}
```

| TODO | 填写要求 |
|---|---|
| 50 | 在首次读取 `current` 字段前核对执行者。应当是有效的 `initproc`，仍持有内核页表，`mm == NULL`，父进程为 `idleproc`。当前 `proc_init` 建成的起始状态是两个进程，`initproc` 尚无孩子。 |
| 51 | 在创建子线程之前，分别用 `nr_free_pages()` 和 `kallocated()` 记录基线。此时启动页表、`idleproc` 的 PCB 和启动栈、`initproc` 的 PCB 和内核栈，以及分配器已经取得的页都已存在。 |
| 52～53 | 通过 `kernel_thread` 创建**一个**入口为 `user_main` 的子线程。它不需要启动参数，调用方可以传空参数、零附加标志，`kernel_thread` 自己会加 `CLONE_VM`。保存实际 PID。创建返回负值时报告该值，零也不是有效的子 PID。此处的失败出口应终止本次启动，例如用 `panic` 诊断，不能从 `init_main` 普通返回。 |
| 54～56 | 每次调用 `do_wait(0, NULL)`。返回 `0` 表示刚回收一个孩子，继续等。结合已确认的有效 `current`、零 PID 和空结果指针，只有 **`-E_BAD_PROC`** 表示已经没有孩子，可以结束循环。其他错误保留实际 `wait_ret` 并进入失败诊断。`do_wait` 内部已负责睡眠、调度和重扫，外层只负责反复收割。 |
| 57 | 核对 `initproc->cptr == NULL`、`nr_process == 2`。本项目的 `idleproc` 单独计数，未加入 `proc_list`，因此全局链表头的前后指针都应指向 `initproc->list_link`。还可用 `find_proc` 确认 `initproc` 仍可查到、最初的 `child_pid` 已不可查。通过后打印 `all user-mode processes have quit.` 并换行。 |
| 58 | 获取结束时的两项资源值，与创建前基线比较。物理空闲页数应恢复，保留堆统计的对应比较。检查失败时报告实际值和基线，通过后才打印 `init check memory pass.` 并换行。 |
| 59～60 | 两项完成信息输出后，再用 `intr_disable()` 关闭当前 CPU 的 S 态中断。循环内调用已有的 `kmonitor(NULL)`。监视器命令返回负值时，`kmonitor` 可以返回，外层循环使 `initproc` 再次进入监视器。创建和等待阶段保持原有中断约定。 |

**资源检查的含义。** `nr_free_pages()` 读取物理页管理器的真实空闲页数。`kallocated()` 则调用当前恒返 `0` 的 `slob_allocated()`，所以堆统计前后相等不能证明每个堆对象都已释放。SLOB 的小块释放会合并回自己的空闲链，新取得的页可能仍留在分配器内。如果物理页基线未恢复，应区分 SLOB 留页和 `exit_range` 漏回收页表等原因，保留检查和真实差值。[物理页统计](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:79>) · [SLOB 回收与统计](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:158>)

**正常收尾的依据。** `grade.sh` 将断点设在 `readline`，命中后结束 QEMU 并检查串口输出。`kmonitor(NULL)` 会调用 `readline("K> ")`，控制台输入通过 SBI 轮询，在 S 态中断关闭后仍能工作。当前时钟代码在 `DEBUG_GRADE` 下到达 100 ticks 会触发 `panic`，普通构建达到计数阈值会关机，因此只在全部回收完成后关闭中断，适合这里的最终监视器。评分副本会在 `proc_init` 末尾注入创建测试，在 `init_main` 函数体开头注入系统调用和进程控制测试，保留现有函数名与唯一函数体即可。[评分断点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:317>) · [监视器](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/debug/kmonitor.c:95>) · [时钟处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:21>) · [测试注入位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/inject.py:165>)

### 四、填写后的检查标准

| 层次 | 核对内容 |
|---|---|
| 静态检查 | 创建失败时不进入等待或打印完成信息。装载失败时，子线程记录并返回原错误码。单个孩子退出和接管多个后代两种情况下，`initproc` 都持续等待至 `-E_BAD_PROC`。注意 `do_wait(0, NULL)` 主动放弃退出码，因此两条完成信息只能说明回收和基线检查的结果，不能证明用户 ELF 启动成功。 |
| 对象编译 | 用课程工具链和原 Makefile，在两份独立临时副本中重编 `obj/kern/process/proc.o`。一份不定义 `TEST`，另一份使用 `build-hello` 对应的三个 `-D` 定义。用 `nm -u` 核对两份对象分别引用 `exit` 和 `hello` 的 `_out_start`、`_out_size`，避免旧对象掩盖分支错误。 |
| 最终链接 | 依赖齐备后检查 `bin/kernel` 中对应的起点和大小符号已定义，`_out_size` 的值等于实际用户 ELF 的字节数。对象中的未解析引用可以验证程序选择，只有最终链接才能验证这些符号被正确提供。 |
| 首次运行 | 用 `build-hello`。依次观察宏报告选中 `hello`、用户态打印 `Hello world!!.`、`I am process 2.`、`hello pass.`，再观察父进程的两条完成信息和 `readline` 终点。`hello` 自身不调用 `fork`，适合区分首次启动问题和用户进程复制问题。[hello 用例](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/hello.c:5>) |
| 后续联调 | `exit` 验证用户 `fork`、完整有符号退出码和重复等待。`badarg` 还验证非法 PID、坏结果地址及合法地址重试。`forktest` 连续创建并回收 32 个孩子，会检验复制和页表回收。`waitkill` 额外依赖 `do_kill` 唤醒可中断等待、trap 返回前处理 `PF_EXITING`，以及时钟能抢占忙循环的孩子。 |

**当前批外依赖仍在。** `kmalloc.c` 中整数地址传给 `kva2page(void *)` 的构建问题仍可见，内核中仍缺 `do_kill`、`do_pgfault` 的可链接定义。`copy_mm` 仍要求父进程 `mm == NULL`，用户地址空间复制尚未接通。非叶页表项仍带 `PTE_U`，`exit_range` 仍存在局部扫描后决定释放上级页表的问题，时钟中断也尚未设置 `need_resched`。这些分别影响整核链接、用户访存、回收检查和抢占联调。本轮实际完成的是源码核对和宏预处理，两个待填函数的编译与运行结果需以你保存后的代码为准。[kmalloc 调用点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>) · [copy_mm](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:477>) · [非叶页表项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) · [exit_range](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)

</details>

<a id="b-round-19"></a>

<details>
<summary>第 19 条 · 检查 TODO 46～60</summary>

**张祎然**

```markdown
# [PROMPT]

我已按照第 6 批框架填写并保存 `user_main()`、`init_main()`，以及必要的文件内前置声明和头文件。



请读取当前工作区的实际代码，按照 TODO 46～60 的要求进行源码审查和必要的编译验证。



**本轮只检查，不修改源码。我自己修改问题，请不要直接给出两个函数的完整替代实现。**

# [RELY]

以当前保存版为准，结合以下代码判断：

- `proc.c` 中的 `user_main`、`init_main`、执行宏和已有进程管理函数。
- `kernel_thread_entry`、`kernel_execve`，以及用户程序入口和退出路径。
- `Makefile` 中用户 ELF 的构建、嵌入符号及 `TEST/TESTSTART/TESTSIZE`。
- `do_wait` 的返回约定、进程链表和计数辅助函数。
- `nr_free_pages`、`kallocated` 及其真实实现。
- `kmonitor`、`readline`、中断控制，以及当前评分脚本和测试注入脚本。

之前完成的函数作为依赖检查，不重新实现。所有位置和行号以本次实际读取的文件为准。

# [GUARANTEE]

1. 不修改、覆盖或撤销工作区已有代码。
2. 不修改函数签名、结构体、课程标记和其他成员的署名。
3. 不修改成员 A、C 的系统调用、异常处理、进程复制、`do_kill`、调度和内存管理代码。
4. 编译使用课程工具链和原 Makefile，在临时工程副本中进行。
5. 不为了通过测试补写其他模块、放宽编译检查或忽略资源差额。
6. 本轮不开始 COW、GDB 或下一批实现。

# [SPECIFICATION]

## 一、检查声明和启动关系

确认：

- `user_main` 的文件内前置声明与定义一致，没有重复声明或定义。
- 执行宏在 `user_main` 定义处已经可见。
- 必要头文件能够提供实际使用的声明。
- `init_main` 通过 `kernel_thread` 创建执行 `user_main` 的子线程，没有直接把 `initproc` 装载成用户进程。
- 只创建约定的一个启动子线程，使用实际返回的 PID，没有手动指定 PID。

## 二、检查 `user_main()`

重点核对：

1. 定义 `TEST` 时，确实使用对应的 `TEST/TESTSTART/TESTSIZE`；普通构建按本批约定选择默认的 `exit`。
2. 两条宏分支都正确取得返回值，程序名称、ELF 起始地址和字节数没有混淆。
3. 装载失败时打印真实错误码并原样返回，由既有线程入口进入退出路径。
4. 成功进入用户态后不会继续执行普通 C 返回路径；意外返回非负值时能够报告内部错误。
5. 不释放内嵌 ELF，不重复装载、切换页表或构造异常帧。

特别检查宏展开后的语义，不只检查调用形式看起来是否正确。

## 三、检查 `init_main()`

重点核对：

1. **入口状态。** 在读取字段前确认执行者有效，仍是持有内核地址空间的 `initproc`。
2. **资源基线。** 基线在创建启动子线程前取得，已有的 `idleproc`、`initproc` 和分配器资源已包含在基线中。
3. **创建失败。** `kernel_thread` 返回无效 PID 时明确报告错误，不进入等待循环或打印完成信息，也不从 `init_main` 普通返回。
4. **持续等待。** `do_wait(0, NULL)` 返回零后继续等待，能够回收最初的孩子和后来接管的后代。
5. **结束条件。** 仅将约定的 `-E_BAD_PROC` 作为没有孩子的正常终点，其他错误不被吞掉。
6. **最终进程状态。** 子链、进程计数、全局链及必要的 PID 查找结果与当前实现一致，没有重复摘链或重复减少计数。
7. **完成信息。** 对应检查通过后才打印完成信息，失败路径不会落入成功输出。
8. **正常收尾。** 完成回收后才关闭当前 S 态中断，随后循环进入现有 `kmonitor(NULL)`，保持 `initproc` 存活，并能到达评分脚本使用的 `readline` 终点。
9. **所有出口。** 检查整个函数不存在普通返回后进入 `do_exit(initproc)` 的路径；监视器意外返回时也不会落出函数。

不要把“所有孩子已回收”解释为“所有用户程序均成功执行”。装载失败的启动子线程也可能被正常回收，实际启动结果需要独立判断。

## 四、单独检查内存统计的含义

请确认实际比较了哪些值，以及失败时如何处理。

- 如果 `kallocated()` 仍通过恒返零的实现取得结果，明确说明这项比较不能证明堆对象已经全部释放。
- 如果物理空闲页数与基线不一致，保留真实差值，区分 SLOB 保留页和页表等资源漏回收的可能性。
- 不删除必要检查，不硬编码成功结果，不为了出现 `init check memory pass.` 而忽略差额。
- 说明这条完成信息实际覆盖的检查范围，不把它扩展成完整的内存泄漏验证。

相关内存模块问题继续单列，不在本批修改。

## 五、进行必要验证

### 1. 两条构建分支

使用两份独立临时工程副本，保留正常的 `obj/` 相对目录，分别重新编译 `proc.o`：

- 普通构建，不定义 `TEST`。
- 使用 `build-hello` 对应的三个测试宏定义。

核对声明、类型、控制流和宏展开后的接口调用，并用 `nm -u` 检查两份对象引用的嵌入 ELF 符号分别对应 `exit` 和 `hello`。



不要复用旧对象，也不要仅凭上一轮的宏预处理结果宣布本次编译通过。若编译器内联了某个静态函数，不应仅因缺少独立符号就判错。

### 2. 链接和运行条件

核对批外依赖的当前状态。若此前阻塞仍未变化，明确记录，不必反复构建重现同一个错误。



只有完整链接条件具备时，才进一步验证嵌入 ELF 的起始地址和大小符号。只有实际运行条件具备时，才使用 `build-hello` 验证：

- 实际选中了 `hello`；
- 用户程序执行并打印预期内容；
- 用户退出后由 `initproc` 回收；
- 对应资源检查通过；
- 最终到达监视器的 `readline`。

看到装载宏日志，不能直接认定已经执行用户入口；看到父进程完成信息，也不能替代用户态运行证据。



`exit`、`badarg`、`forktest`、`waitkill` 的进一步验证按各自依赖单独列出，不替其他成员补实现。

## 六、输出要求

1. 先给出结论：本批通过，或需要我修改哪些地方。
2. 用表格列出“检查项、结果、实际位置及原因”。
3. 有问题时指出具体语句、触发条件和最小修改方向，由我自己修改。
4. 分开列出实际执行的编译、链接、运行验证，以及尚未执行的项目。
5. 将本批函数问题与外部依赖问题分开，不能把源码路径接通或对象编译通过写成整核运行成功。

**完成检查后停止，等待我修改或确认，不直接开始下一批。**
```

**助手（进度）**

我会先读你保存的两个函数，再用两份独立临时副本分别编译默认分支和 `hello` 分支，核对各自引用的 ELF 符号。链接和运行会按当前依赖是否齐备单独判断。

**助手（进度）**

两份 `proc.o` 都已从头编译成功。`nm -u` 确认默认对象只引用 `exit` 的嵌入符号，指定测试的对象只引用 `hello`。我再用评分脚本的定位逻辑核对注入点，不执行注入或整核测试。

**助手回复**

**第 6 批通过。** 当前保存的 `user_main()`、`init_main()` 符合 TODO 46～60 的要求，默认和 `hello` 两种配置的 `proc.o` 均已重新编译通过，**没有发现需要你修改的地方**。结合前五批结果，按你约定的源码审查和对象编译范围，成员 B 的 **9 个基础函数可以交付**。真实用户态启动和整核回收仍待联调。本轮未修改或新增项目文件。

### 源码审查

下表行号对应本次读取的 [init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:444>) 和 [user_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:793>) 所在的 `proc.c`。

| 检查项 | 结果 | 实际位置及原因 |
|---|---|---|
| 声明与定义顺序 | 通过 | 第 86 行仅有一次 `static int user_main(void *arg);`，与第 792～793 行的唯一定义一致。执行宏在第 772～790 行已定义。`kmonitor.h` 提供监视器声明，现有 `sync.h` 引入中断接口。 |
| 程序选择与宏返回值 | 两个对象均通过 | 第 798～802 行。实际预处理结果显示，普通构建将 `"exit"` 与 `exit` 的起点、大小传给 `kernel_execve`，指定测试构建传入对应的 `"hello"` 和 `hello` 符号。两支均将宏最后一次调用的结果赋给 `ret`，没有解引用大小符号。 |
| 装载失败与成功交接 | 源码通过 | 第 803～808 行对负值打印真实错误码并原样返回，`kernel_thread_entry` 随后将其交给 `do_exit`。成功路径在第 767～769 行经 `forkrets` 转入异常返回汇编。意外的非负返回进入 `panic`。`user_main` 没有重复装载或释放内嵌 ELF。[线程返回入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/entry.S:3>) |
| `initproc` 身份、基线与创建 | 通过 | 第 446～449 行先确认 `current` 有效且等于 `initproc`，再检查父进程、空 `mm`、启动页表和初始进程数。第 456～458 行在创建前取基线，仅调用一次 `kernel_thread(user_main, NULL, 0)`。PID 来自真实返回值，非正值立即报告并 `panic`。 |
| 等待孩子和接管的后代 | 源码通过 | 第 464～475 行反复调用 `do_wait(0, NULL)`。返回 `0` 会进入下一轮，只有 `-E_BAD_PROC` 才结束，其他错误保留原值并报告。结合已经确认的执行者和参数，这里的 `-E_BAD_PROC` 对应没有孩子。 |
| 最终登记与完成输出 | 通过 | 第 477～481 行检查子链为空、进程数为 2、全局链表头的前后都指向 `initproc`，并确认 `initproc` 的 PID 仍可查、启动子线程的 PID 已不可查。这与 `idleproc` 单独计数的实现一致。检查通过才打印 `all user-mode processes have quit.`，没有额外摘链或减计数。 |
| 正常收尾与评分终点 | 源码通过 | 第 491～497 行在资源检查通过后打印第二条完成信息，再关闭 S 态中断，循环调用 `kmonitor(NULL)`。监视器即使返回也会重新进入，`init_main` 没有普通返回出口。监视器调用 `readline`，控制台通过 SBI 轮询，符合评分脚本的断点设置。[监视器入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/debug/kmonitor.c:95>) · [评分断点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:317>) |

**两条完成信息各有明确含义。** `do_wait(0, NULL)` 放弃接收退出码，因此装载失败的启动子线程也能被正常回收。第一条信息说明孩子已回收、进程登记检查通过。用户程序是否真正执行，需要它自身的输出作为证据。

第 483～491 行实际比较了创建前后的物理空闲页数和 `kallocated()` 值。任一不等都会打印两组前后原值并 `panic`，不会打印 `init check memory pass.`。`nr_free_pages()` 读取真实物理页计数，而 `kallocated()` 当前经 `slob_allocated()` 恒返 `0`。因此第二条信息能确认物理空闲页数回到基线，无法证明每个堆对象均已释放。若以后出现页数差额，当前诊断保留了区分 SLOB 留页与页表漏回收所需的原始数值。[物理页统计](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:79>) · [SLOB 统计](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:209>)

### 实际执行的验证

使用课程工具链 `riscv64-unknown-elf-gcc 15.1.0` 和项目原 Makefile，在两份独立、起初均无 `obj/` 的临时副本中构建 `obj/kern/process/proc.o`。已核对两份源码和构建规则与工作区一致，临时产物已清理。

| 配置 | 编译结果 | `nm -u` 实际查到的嵌入 ELF 符号 |
|---|---|---|
| 普通构建，无 `TEST` | 通过 | `_binary_obj___user_exit_out_start`、`_binary_obj___user_exit_out_size` |
| `build-hello` 对应的三个宏 | 通过 | `_binary_obj___user_hello_out_start`、`_binary_obj___user_hello_out_size` |

两份对象都生成了 `user_main`、`init_main` 的本地文本符号。反汇编可见 `init_main` 调用 `kernel_thread`、`do_wait`，并在正常收尾处先调用 `intr_disable` 再调用 `kmonitor`。另外，只读执行了评分脚本的函数定位逻辑，能唯一定位 `proc_init` 和 `init_main`，未执行测试注入。[注入位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/inject.py:165>)

### 链接与运行状态

**整核链接未执行。** 此前的 `kmalloc.c` 整数地址与 `kva2page(void *)` 参数类型问题仍在，当前内核也仍缺少 `do_kill`、`do_pgfault` 的可链接定义。本轮已验证两个对象请求了正确的符号，最终内核中的 ELF 地址和实际字节数尚未验证。非叶页表项的 `PTE_U` 和 `exit_range` 的上级页表回收判定也仍是批外问题。[kmalloc 调用点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>) · [非叶页表项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) · [exit_range](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)

**用户态用例均未运行。** 各项待验证内容如下。

| 用例 | 待联调内容 |
|---|---|
| `hello` | 用户态实际打印 `hello pass.`，随后退出、由 `initproc` 回收、通过资源检查并抵达 `readline`。 |
| `exit` | 用户 `fork`、完整负退出码和重复等待。当前 `copy_mm` 仍要求父进程 `mm == NULL`。[copy_mm](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:526>) |
| `badarg` | 用户进程复制接通后，验证坏结果地址失败，以及换用合法地址后成功回收。 |
| `forktest` | 连续创建并回收 32 个孩子，核对页表和进程资源能否回到基线。 |
| `waitkill` | `do_kill` 唤醒等待者、`PF_EXITING` 触发退出，以及时钟抢占忙循环孩子。当前时钟分支尚未设置 `need_resched`。[时钟处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:126>) |

</details>

<a id="b-round-20"></a>

<details>
<summary>第 20 条 · 再次核对首启入口与对象文件</summary>

**张祎然**

```markdown
# [PROMPT]

我已按照第 6 批框架填写并保存 `user_main()`、`init_main()`，以及必要的文件内前置声明和头文件。



请读取当前工作区的实际代码，按照 TODO 46～60 的要求进行源码审查和必要的编译验证。



**本轮只检查，不修改源码。我自己修改问题，请不要直接给出两个函数的完整替代实现。**

# [RELY]

以当前保存版为准，结合以下代码判断：

- `proc.c` 中的 `user_main`、`init_main`、执行宏和已有进程管理函数。
- `kernel_thread_entry`、`kernel_execve`，以及用户程序入口和退出路径。
- `Makefile` 中用户 ELF 的构建、嵌入符号及 `TEST/TESTSTART/TESTSIZE`。
- `do_wait` 的返回约定、进程链表和计数辅助函数。
- `nr_free_pages`、`kallocated` 及其真实实现。
- `kmonitor`、`readline`、中断控制，以及当前评分脚本和测试注入脚本。

之前完成的函数作为依赖检查，不重新实现。所有位置和行号以本次实际读取的文件为准。

# [GUARANTEE]

1. 不修改、覆盖或撤销工作区已有代码。
2. 不修改函数签名、结构体、课程标记和其他成员的署名。
3. 不修改成员 A、C 的系统调用、异常处理、进程复制、`do_kill`、调度和内存管理代码。
4. 编译使用课程工具链和原 Makefile，在临时工程副本中进行。
5. 不为了通过测试补写其他模块、放宽编译检查或忽略资源差额。
6. 本轮不开始 COW、GDB 或下一批实现。

# [SPECIFICATION]

## 一、检查声明和启动关系

确认：

- `user_main` 的文件内前置声明与定义一致，没有重复声明或定义。
- 执行宏在 `user_main` 定义处已经可见。
- 必要头文件能够提供实际使用的声明。
- `init_main` 通过 `kernel_thread` 创建执行 `user_main` 的子线程，没有直接把 `initproc` 装载成用户进程。
- 只创建约定的一个启动子线程，使用实际返回的 PID，没有手动指定 PID。

## 二、检查 `user_main()`

重点核对：

1. 定义 `TEST` 时，确实使用对应的 `TEST/TESTSTART/TESTSIZE`；普通构建按本批约定选择默认的 `exit`。
2. 两条宏分支都正确取得返回值，程序名称、ELF 起始地址和字节数没有混淆。
3. 装载失败时打印真实错误码并原样返回，由既有线程入口进入退出路径。
4. 成功进入用户态后不会继续执行普通 C 返回路径；意外返回非负值时能够报告内部错误。
5. 不释放内嵌 ELF，不重复装载、切换页表或构造异常帧。

特别检查宏展开后的语义，不只检查调用形式看起来是否正确。

## 三、检查 `init_main()`

重点核对：

1. **入口状态。** 在读取字段前确认执行者有效，仍是持有内核地址空间的 `initproc`。
2. **资源基线。** 基线在创建启动子线程前取得，已有的 `idleproc`、`initproc` 和分配器资源已包含在基线中。
3. **创建失败。** `kernel_thread` 返回无效 PID 时明确报告错误，不进入等待循环或打印完成信息，也不从 `init_main` 普通返回。
4. **持续等待。** `do_wait(0, NULL)` 返回零后继续等待，能够回收最初的孩子和后来接管的后代。
5. **结束条件。** 仅将约定的 `-E_BAD_PROC` 作为没有孩子的正常终点，其他错误不被吞掉。
6. **最终进程状态。** 子链、进程计数、全局链及必要的 PID 查找结果与当前实现一致，没有重复摘链或重复减少计数。
7. **完成信息。** 对应检查通过后才打印完成信息，失败路径不会落入成功输出。
8. **正常收尾。** 完成回收后才关闭当前 S 态中断，随后循环进入现有 `kmonitor(NULL)`，保持 `initproc` 存活，并能到达评分脚本使用的 `readline` 终点。
9. **所有出口。** 检查整个函数不存在普通返回后进入 `do_exit(initproc)` 的路径；监视器意外返回时也不会落出函数。

不要把“所有孩子已回收”解释为“所有用户程序均成功执行”。装载失败的启动子线程也可能被正常回收，实际启动结果需要独立判断。

## 四、单独检查内存统计的含义

请确认实际比较了哪些值，以及失败时如何处理。

- 如果 `kallocated()` 仍通过恒返零的实现取得结果，明确说明这项比较不能证明堆对象已经全部释放。
- 如果物理空闲页数与基线不一致，保留真实差值，区分 SLOB 保留页和页表等资源漏回收的可能性。
- 不删除必要检查，不硬编码成功结果，不为了出现 `init check memory pass.` 而忽略差额。
- 说明这条完成信息实际覆盖的检查范围，不把它扩展成完整的内存泄漏验证。

相关内存模块问题继续单列，不在本批修改。

## 五、进行必要验证

### 1. 两条构建分支

使用两份独立临时工程副本，保留正常的 `obj/` 相对目录，分别重新编译 `proc.o`：

- 普通构建，不定义 `TEST`。
- 使用 `build-hello` 对应的三个测试宏定义。

核对声明、类型、控制流和宏展开后的接口调用，并用 `nm -u` 检查两份对象引用的嵌入 ELF 符号分别对应 `exit` 和 `hello`。



不要复用旧对象，也不要仅凭上一轮的宏预处理结果宣布本次编译通过。若编译器内联了某个静态函数，不应仅因缺少独立符号就判错。

### 2. 链接和运行条件

核对批外依赖的当前状态。若此前阻塞仍未变化，明确记录，不必反复构建重现同一个错误。



只有完整链接条件具备时，才进一步验证嵌入 ELF 的起始地址和大小符号。只有实际运行条件具备时，才使用 `build-hello` 验证：

- 实际选中了 `hello`；
- 用户程序执行并打印预期内容；
- 用户退出后由 `initproc` 回收；
- 对应资源检查通过；
- 最终到达监视器的 `readline`。

看到装载宏日志，不能直接认定已经执行用户入口；看到父进程完成信息，也不能替代用户态运行证据。



`exit`、`badarg`、`forktest`、`waitkill` 的进一步验证按各自依赖单独列出，不替其他成员补实现。

## 六、输出要求

1. 先给出结论：本批通过，或需要我修改哪些地方。
2. 用表格列出“检查项、结果、实际位置及原因”。
3. 有问题时指出具体语句、触发条件和最小修改方向，由我自己修改。
4. 分开列出实际执行的编译、链接、运行验证，以及尚未执行的项目。
5. 将本批函数问题与外部依赖问题分开，不能把源码路径接通或对象编译通过写成整核运行成功。

**完成检查后停止，等待我修改或确认，不直接开始下一批。**
```

**助手（进度）**

我会重新读取 `lab5` 当前保存的源码，并在两份干净的临时副本中分别构建默认和 `hello` 两个分支。源码审查、对象符号和运行验证会分别说明。

**助手（进度）**

两次编译都已通过。默认对象只引用 `exit` 的起点和大小符号，测试对象只引用 `hello` 的对应符号。反汇编还确认 `kmonitor` 返回后会跳回循环，`init_main` 不会落到普通返回路径。

**助手回复**

**第 6 批通过。** 已重新读取当前 `lab5` 工作区，`user_main()`、`init_main()` 的源码和两种配置的对象编译均通过，TODO 46～60 没有发现需要你修改的地方。按成员 B 基础代码的交付范围，这两个函数可以交付。本轮未修改项目文件，整核链接和用户态运行仍待联调。

### 源码审查

下表行号对应当前保存的 [init_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:444>) 和 [user_main](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:793>) 所在的 `proc.c`。

| 检查项 | 结果 | 实际位置及原因 |
|---|---|---|
| 声明、头文件与宏顺序 | 通过 | 第 86 行是唯一的 `user_main` 前置声明，与第 792～793 行的 `static` 定义一致。第 772～790 行已定义执行宏。`kmonitor.h` 提供监视器声明，`sync.h` 引入中断接口。 |
| 程序选择与参数 | 两个分支均通过 | 第 798～802 行。实际预处理结果中，默认分支传入 `"exit"`，测试分支传入 `"hello"`。两者都将对应的 `_out_start` 作为 ELF 起点、`_out_size` 的符号值作为字节数，并将 `kernel_execve` 的返回值赋给 `ret`。 |
| `user_main` 的成功与失败出口 | 通过 | 第 803～808 行打印负错误码并原样返回，`kernel_thread_entry` 会将该值交给 `do_exit`。成功路径由第 767～769 行经 `forkrets`、`sret` 进入用户态。意外的非负返回进入 `panic`。函数没有释放内嵌 ELF，也没有重复装载或切换页表。[线程返回入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/entry.S:3>) |
| `initproc` 身份、基线与创建 | 通过 | 第 446～449 行先确认 `current` 有效且等于 `initproc`，再读取父指针、`mm`、页表和子链。第 456～461 行先记录两项资源基线，再仅创建一个执行 `user_main` 的子线程。保存的 PID 来自 `kernel_thread` 实际返回值，非正值立即报告并终止。 |
| 等待初始孩子和接管的后代 | 通过 | 第 464～475 行使用 `do_wait(0, NULL)`。每次返回 `0` 都回到循环顶部。只有 `-E_BAD_PROC` 才结束等待，其他错误携原错误码进入 `panic`。这与当前 `do_wait` 和孤儿接管实现一致。 |
| 最终进程状态 | 通过 | 第 477～481 行检查子链为空、`nr_process == 2`、全局链仅余 `initproc`，并确认 `initproc` 仍可查、启动子线程 PID 已不可查。`idleproc` 单独计数，故这些条件相符。这里只检查，没有重复摘链或减计数。 |
| 正常收尾 | 源码和反汇编通过 | 第 491～497 行在资源检查通过后才关闭 S 态中断，再循环调用 `kmonitor(NULL)`。反汇编确认监视器调用返回后会跳回循环，`init_main` 不会普通返回并触发 `do_exit(initproc)`。监视器通过 SBI 轮询读取输入，源码路径可达评分断点 `readline`。[监视器](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/debug/kmonitor.c:95>) · [评分断点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/grade.sh:317>) |

**两条完成信息的范围正确。** `all user-mode processes have quit.` 在进程登记检查通过后打印。由于 `do_wait(0, NULL)` 放弃接收退出码，装载失败的启动子线程也可以被正常回收。用户程序是否执行成功，仍要看它自身的输出。

`init check memory pass.` 只在第 483～491 行的两组前后值均相等时打印。任何差额都会触发 `panic` 并输出两组原值。`nr_free_pages()` 读取真实物理空闲页数，`kallocated()` 当前调用的 `slob_allocated()` 恒返 `0`。因此前者可以检查物理页基线，后者无法证明堆对象已全部释放。若以后观察到页数差额，仍需区分 SLOB 保留页和页表漏回收。本轮没有运行时页数测量。[物理页统计](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:79>) · [SLOB 统计](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:209>)

### 实际验证结果

使用课程工具链 `riscv64-unknown-elf-gcc 15.1.0` 和原 Makefile，在两份起初均无 `obj/` 的独立临时副本中重新构建了 `obj/kern/process/proc.o`。两份对象均有 `init_main`、`user_main` 的本地文本符号，临时副本已清理。

| 构建配置 | 编译 | `nm -u` 实际查到的嵌入 ELF 符号 |
|---|---|---|
| 默认，无 `TEST` | 退出码 `0` | `_binary_obj___user_exit_out_start`、`_binary_obj___user_exit_out_size` |
| `build-hello` 对应的三个测试宏 | 退出码 `0` | `_binary_obj___user_hello_out_start`、`_binary_obj___user_hello_out_size` |

另外，只读执行了评分脚本的函数定位逻辑，`init_main` 和 `proc_init` 各有唯一匹配，测试注入位置有效。[注入脚本](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/tools/inject.py:165>)

### 批外依赖与未执行项目

**整核链接未执行。** 已记录的 `kmalloc.c` 整数实参与 `kva2page(void *)` 类型问题仍在，内核源码中仍缺 `do_kill`、`do_pgfault` 的可链接定义。本次已确认对象请求的符号名，最终内核中的 ELF 起始地址和实际字节数尚未验证。非叶页表项的 `PTE_U` 和 `exit_range` 对上级页表的回收判定也仍需在内存模块处理。[kmalloc 调用点](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>) · [非叶页表项](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) · [exit_range](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:394>)

**QEMU 用户态用例均未运行。**

| 用例 | 仍待验证的结果或依赖 |
|---|---|
| `hello` | 用户态实际打印 `hello pass.`，随后退出、由父进程回收、通过资源检查并到达 `readline`。 |
| `exit` | 用户 `fork`、完整负退出码和重复等待。当前 `copy_mm` 仍要求父进程 `mm == NULL`。[copy_mm](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:526>) |
| `badarg` | 用户进程复制接通后，验证坏结果地址失败、改用合法地址后能再次等待并取得退出码。 |
| `forktest` | 连续创建并回收 32 个孩子，检查进程登记与内存回收。 |
| `waitkill` | `do_kill` 唤醒等待者、trap 返回前处理 `PF_EXITING`，以及时钟抢占忙循环的孩子。当前时钟分支尚未设置 `need_resched`。[时钟处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:126>) |

</details>

<a id="b-round-21"></a>

<details>
<summary>第 21 条 · 检查个人代码并提交基础部分</summary>

**张祎然**

再检查一下有没有修改其他成员代码或者代码框架，没有的话提交到仓库，名字命名为2412419，不要出现codex

**助手（进度）**

我会先逐块核对 `lab5` 的改动，区分成员 B 的实现、必要声明和换行差异。确认范围后，只提交核对过的内容，提交名用 `2412419`，推送后再核对远端提交号。

**助手（进度）**

已对照分支基线核实，只有 `proc.c` 有实质改动，范围是你负责的 7 个函数、必要的头文件和前置声明，以及你的学号标记。其余 96 个文件只有换行差异。现在核对远端分支位置。

**助手回复**

已推送到 `lab5`，并确认本地与远端提交一致。提交标题、作者名和提交者名均为 `2412419`。[查看提交 75cf92c](https://github.com/chiyi-creator/OS-Lab/commit/75cf92cfa6c2b468134b831339f4d7a7ac5e2bd0)

本次只修改了已有的 `proc.c`，范围限于成员 B 的 7 个函数、必要的头文件和前置声明，以及学号标记。没有修改其他成员的代码或公共框架，也没有新增文件。

</details>

<a id="b-stage-cow"></a>

### 第 7～8 批　COW 写缺页与内核写回

<a id="b-round-22"></a>

<details>
<summary>第 22 条 · 第 7 批：COW 写缺页框架</summary>

**张祎然**

```markdown
# [PROMPT]

我负责 uCore OS Lab5 成员 B 的任务，前六批基础函数已经完成源码审查和对象编译验证。



成员 C 的第一阶段代码已经合并到远程 `lab5`，合并提交为 `5a1ef66`，仓库地址：



[https://github.com/chiyi-creator/OS-Lab/tree/lab5](https://github.com/chiyi-creator/OS-Lab/tree/lab5)



现在进入**第 7 批：COW 写缺页处理**。



**我自己写代码。请先核对最新代码和接口，然后给出 `do_pgfault()` 的完整待填框架，不直接填写实现。** 本批把整个处理函数作为一个完整单元，不拆成每次一两行。



`copy_to_user()` 的 COW 接入先给出具体方案，下一批再填写。

# [RELY]

## 版本与工作区

先检查当前分支、工作区改动和远程状态，确认是否已包含 `5a1ef66`。



允许获取远程更新，并在不覆盖本地改动的前提下安全同步。若当前分支无法直接安全快进，可使用独立 worktree 核对远程代码，并说明与当前工作区的差异。



保留我已完成的基础函数，不使用强制重置、清理或覆盖文件来取得远程版本。

## 已有约定

成员 C 已提供：

- `PTE_COW = 0x100`。
- 普通 fork 使用独立页表，共享物理页。
- 原可写页在父子映射中清除 `PTE_W`、设置 `PTE_COW`。
- 原只读页保持原权限，不能因为共享就获得写权限。
- `copy_range` 支持共享和复制两种方式。
- `page_insert`、`page_remove` 管理映射引用计数。
- `exit_range` 已有回收修正。

请核对实际实现，不只依据交接说明。



重点阅读：

- `vmm.c`、`vmm.h`：`do_pgfault` 声明、VMA、`user_mem_check`、`copy_to_user`、`dup_mmap`。
- `pmm.c`、`pmm.h`：查页、分配、映射替换、引用计数和 TLB 接口。
- `mmu.h`、`memlayout.h`：COW 标记、权限、物理页引用和用户范围。
- `trap.c`：异常原因、故障地址、成功返回和失败处理。
- `sync.h`：中断控制和锁的实际行为。

# [GUARANTEE]

1. 本轮允许安全同步已有合并代码，但不写入新的 COW 实现。
2. 不重新定义 COW 标志，不修改已有函数签名、结构体和公共接口。
3. 不修改 C 的 fork、页面共享、`do_kill` 和回收实现，不修改 A 的异常入口或系统调用。
4. 保留前六批基础函数、课程标记和其他成员署名。
5. 不扩展普通按需分配、换页或其他未要求的内存功能。
6. 发现接口问题时具体说明，不能为了绕过问题临时改变其他模块的语义。

# [SPECIFICATION]

## 一、先确认当前接口

用简洁表格说明：

- `do_pgfault` 的实际签名、填写位置和返回值约定。
- `error_code` 当前实际接收什么。必须按本项目传入的 RISC-V 异常原因处理，不套用其他版本的错误码位定义。
- 如何区分普通只读映射与 COW 映射。
- `page_insert` 在“同页修改权限”和“替换为新页”时，分别怎样处理引用和 TLB。
- 新页在分配后、安装成功后、安装失败时分别由谁负责释放。

区分物理页的引用计数与地址空间的 `mm_count`，不能混用。

## 二、给出 `do_pgfault()` 的完整待填框架

TODO 从 **61** 开始连续编号。框架应覆盖以下内容。

### 1. 验证故障是否属于本批处理范围

检查 `mm`、页表、异常原因和用户地址。



确认故障地址属于允许写入的 VMA，并遵守当前栈底保护约定。查找现有 PTE 时，不为无效地址顺便创建页表或数据页。



核对映射确实是有效的用户叶映射，具有 COW 标记，并符合当前的只读 COW 状态。



以下情况不能通过“复制一页并开放写权限”解决：

- 普通只读代码页。
- 没有合法 VMA 的地址。
- 无效、缺失或不符合本项目要求的映射。
- 不属于本批支持范围的异常。

给出这些情况的错误返回约定。本函数不擅自决定终止整个内核，也不能返回成功掩盖无法处理的故障。

### 2. 处理引用为 1 的 COW 页

这种情况合法，例如另一方已经退出，或者 fork 失败回滚后只剩父映射。



要求：

- 不申请和复制新物理页。
- 恢复必要的写权限并清除 COW 标记。
- 保留原映射的其他有效属性。
- 物理页引用计数保持正确。
- 完成必要的 TLB 同步。

### 3. 处理仍被共享的 COW 页

要求：

- 先申请新页。
- 通过内核可访问地址复制完整一页。
- 复制完成后再替换当前地址空间中的映射。
- 只修改当前页表的对应映射，其他地址空间继续使用原页。
- 新权限保留原有相关属性，增加写权限并清除 COW，不能直接套用包含全部 RWX 的固定常量。
- 正确使用 `page_insert` 的引用管理，不手动重复增加新引用、减少旧引用或释放旧页。

特别检查：不能先移除旧映射再申请新页，否则分配失败时无法保持原状态。

### 4. 失败回滚

分别说明：

- 分配新页失败。
- 新页已经复制，但映射安装失败。
- 非法引用状态或映射状态。

失败时，原映射、原内容和原引用关系应保持有效。尚未交给映射层的新页只释放一次；安装成功后不能再由本函数额外释放。

### 5. 同步与返回

结合当前单核执行模型、`mm_lock` 和中断接口，说明保护范围及各出口的恢复方式。



注意当前锁等待可能调用调度器，不能机械拼接锁和关中断操作。若在读取旧 PTE 后释放保护，再回来提交，说明怎样避免使用已经变化的映射状态。



成功返回后由异常入口重试原来的写指令，**不得像处理系统调用那样增加 `epc`**。



同时保留未来从内核复制路径复用处理逻辑的可能，不强制依赖某个当前异常帧的内容来代替函数参数。

## 三、说明下一批如何接入 `copy_to_user()`

本批先给方案，不修改该函数。



重点回答：

1. 当前 `copy_to_user` 对 COW 目标页直接 `memcpy` 会发生什么？
2. 在当前 S 态写缺页会触发 `panic` 的情况下，能否在复制前主动检查并解除目标页的 COW？
3. 怎样复用本批处理逻辑，同时保留普通可写页、普通只读页和 `mm == NULL` 路径的原有语义？
4. 跨页写入怎样逐页检查，分配或解除 COW 失败时怎样返回？
5. 怎样保持现有布尔返回接口，并让 `do_wait` 在复制失败时继续保留僵尸供重试？

不能为了避开缺页，直接通过内核地址写进仍被共享的旧物理页，那样会破坏父子隔离。

## 四、更新联调依赖

请根据新版本更新状态：

- `do_kill`、用户地址空间复制、`PTE_COW` 和 `exit_range` 的对应修正已经合入，不再沿用旧版“尚未实现”的结论。
- 核对 `sys_fork` 传入的栈参数与 `copy_thread` 的用户栈处理是否匹配。若仍不匹配，作为 A/C 的接口问题单列，不在本批直接修改。
- 核对 `kmalloc.c` 构建问题、非叶页表项权限和异常失败处理等依赖是否仍存在。
- COW 函数返回错误后，当前异常入口是否会直接 `panic`，也应说明其运行影响。

区分“源码已有修正”和“已通过完整运行验证”，不要把两者混为一谈。

## 五、给出填写后的检查标准

至少覆盖：

1. 两个映射共享一页，一方写入后内容隔离，旧页与新页引用正确。
2. 另一方退出后，剩余 COW 映射以引用为 1 的分支恢复可写，不额外分配。
3. fork 失败回滚后，父进程仍能处理遗留的单引用 COW 映射。
4. 已经带 COW 标记的页面再次 fork 后，写入仍能正确分离。
5. 普通只读页的写入不会被错误放行。
6. 非法地址、缺失映射和分配失败不会破坏旧状态。
7. 同一进程后续再次写入已经分离的页面，不会重复进行 COW 复制。
8. 下一批接入后，`copy_to_user` 向 COW 页写入不会修改其他进程的数据。

分别说明哪些可以静态检查、哪些可以通过独立测试验证、哪些必须等待 QEMU 联调。



**完成接口核对、完整待填框架、逐项要求和检查标准后停止，等待我填写保存，再检查实际实现。**
```

**助手（进度）**

我会先核对本地改动和远端 `lab5` 的提交关系，确认可以快进后再同步。然后沿 `fork` 的页表共享、写缺页入口和映射替换三条路径读源码，据此给出待填框架。

**助手（进度）**

本地 `lab5` 已快进到 `5a1ef66`，工作区干净。逐一比对后，前六批的九个函数体都与同步前一致。我接下来核对成员 C 的映射代码，重点看替换页面时由谁更新引用，以及写缺页失败后异常入口会怎样处理。

**助手（进度）**

已确认 `page_insert` 能直接处理单引用 COW 页的权限恢复，也会在替换物理页时更新新旧引用。另有一个联调问题仍在：`sys_fork` 传入的栈参数是 `0`，而 `copy_thread` 会把它解释为使用内核栈。这个问题会影响用户态测试，我会把它与本批填写内容分开列明。

**助手回复**

本地 `lab5` 已从 `75cf92c` 安全快进到远端合并提交 `5a1ef66`。同步后工作区干净，新增项目文件 0 个。你负责的九个基础函数已逐一比对，函数体与同步前一致。本批的填写位置在 `vmm.c`，当前 `do_pgfault()` 已有声明和调用，尚无函数体。[合并提交](https://github.com/chiyi-creator/OS-Lab/commit/5a1ef66e17f279b8d404b55aa5ac3ac5e7aaf40b)

## 一、当前接口与资源所有权

| 核对项 | 当前代码的实际行为 |
|---|---|
| 函数与填写位置 | 签名为 `int do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr)`。建议在 `vmm.c` 的 `exit_mmap()` 结束后、`copy_from_user()` 之前填写。文件开头已有所需头文件，头文件中已有公共声明。[声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.h:52>) · [填写位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:254>) |
| 原因、地址与返回值 | 异常入口传入 `(uint32_t)tf->cause` 和 `tf->tval`。本批接受 `CAUSE_STORE_PAGE_FAULT`，值为 `0xf`，涵盖 RISC-V 的 store/AMO 写缺页。入口只区分 `0` 与非零。成功返回 `0`，保留原 `epc`，恢复执行时重试同一条指令。[异常入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:180>) |
| 合法 COW 映射 | 故障字节位于可写 VMA，现有用户叶 PTE 有 `V、U、R、COW`，且 `W` 为零。`PTE_COW` 已定义为 `0x100`。普通只读页即使有多个引用，也没有因此获得写权限的依据。[标志定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/mmu.h:70>) · [fork 设置权限](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:455>) |
| `page_insert` 安装同一物理页 | 直接重写叶 PTE，调用 `tlb_invalidate`，返回 `0`。这个分支**完全不增减物理页引用**，适合处理单引用 COW 页。[同页分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:522>) |
| `page_insert` 替换为不同物理页 | 内部通过 `page_remove` 交还旧映射的一份引用，再给新页增加一份映射引用、写入 PTE 并刷新 TLB。旧引用降到零时由移除路径释放。当前 `tlb_invalidate` 执行针对该虚拟地址的本地 `sfence.vma`。[替换路径](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:514>) · [旧页回收](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:335>) |
| 新页归属 | `alloc_page()` 成功后，新页尚无映射引用，由本函数持有。安装成功后归映射层管理。当前 `page_insert` 唯一的错误返回发生在移除旧映射之前，若安装失败，由本函数释放未安装的新页一次。判断是否共享使用 `page_ref(old_page)`；`mm_count` 统计共享整个地址空间的进程，本批不改变它。[页引用接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:141>) |

## 二、`do_pgfault()` 完整待填框架

下面的 `TODO_61`～`TODO_72` 是回复中的占位符。填写时直接替换，无需往仓库添加 TODO 注释。框架保留了两个引用分支、错误码传递和统一的中断恢复出口。

```c
int
do_pgfault(struct mm_struct *mm, uint32_t error_code, uintptr_t addr)
{
    bool intr_flag;
    uintptr_t va;
    pte_t *ptep;
    pte_t old_pte;
    uint32_t perm;
    struct Page *old_page, *new_page;
    int refs;
    int ret = -E_FAULT;

    if (TODO_61) {
        return -E_INVAL;
    }

    local_intr_save(intr_flag);

    if (TODO_62) {
        goto out;
    }

    va = TODO_63;
    TODO_64;
    if (ptep == NULL) {
        goto out;
    }

    old_pte = *ptep;
    if (TODO_65) {
        goto out;
    }

    TODO_66;
    if (refs <= 0) {
        ret = -E_INVAL;
        goto out;
    }

    perm = TODO_67;
    if (refs == 1) {
        ret = TODO_68;
        goto out;
    }

    new_page = TODO_69;
    if (new_page == NULL) {
        ret = -E_NO_MEM;
        goto out;
    }

    TODO_70;
    ret = TODO_71;
    if (ret != 0) {
        TODO_72;
    }

out:
    local_intr_restore(intr_flag);
    return ret;
}
```

### 各 TODO 的填写要求

| TODO | 要完成什么 | 完成条件与失败处理 |
|---|---|---|
| 61 | 检查 `mm`、`mm->pgdir` 和 `error_code`，先判空再读字段。 | 仅接受 `CAUSE_STORE_PAGE_FAULT`。入参或原因不合适时返回 `-E_INVAL`。直接使用形参，后续内核复制路径也能调用。 |
| 62 | 检查**原始故障字节**是否可写。可复用 `user_mem_check(mm, addr, 1, 1)`。 | 地址应在 `[USERBASE, USERTOP)` 内，有覆盖它的 `VM_WRITE` VMA。现有接口也拒绝 `VM_STACK` 最低一页的写入。失败走 `out`，返回 `-E_FAULT`。[实际检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:359>) |
| 63 | 用 `ROUNDDOWN`、`PGSIZE` 得到故障页的页首 `va`。 | 查 PTE、重新安装映射都使用此页首。页内偏移只用于定位原故障字节。 |
| 64 | 用 `get_pte` 查已有槽位，**创建参数取 `0`**。 | 中间页表缺失可得到 `NULL`；中间页表存在时也可能得到内容为零的槽位，留给 65 拒绝。该接口按项目的 4 KiB 页表向下走，只检查上级 `V`。若检查含上级大页或异常页号的页表，应在下钻前拒绝这类目录项。[查表实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:285>) |
| 65 | 验证 `old_pte` 是可处理的用户 COW 叶，并在转为 `struct Page *` 前核对物理页号。 | 要求 `V、U、R、COW` 有效且 `W` 清零。`X` 可以保留其原值。缺失项、普通只读页、非法权限组合或超出项目描述符范围 `[nbase, npage)` 的页号，均返回 `-E_FAULT`，保留原映射。[物理页转换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:103>) |
| 66 | 用 `pte2page` 取得 `old_page`，用 `page_ref` 取得 `refs`。 | 有效映射应至少有一份物理页引用。非正值按内部状态异常返回 `-E_INVAL`，保留现场。 |
| 67 | 从旧 PTE 提取权限和软件标志，构造恢复后的 `perm`。 | 可沿用 `copy_range` 按 `PTE_PPN_SHIFT` 提取低位属性的方式。只增加 `W`、清除 `COW`，保留原有 `R/X/U/A/D` 等有效属性。`PTE_USER` 包含 `X`，直接拿它作固定权限会给数据页增加执行权限。[现有权限提取方式](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:463>) |
| 68 | 单引用时，使用 `page_insert` 把**原页**按新权限装回 `mm->pgdir` 的同一 `va`。 | 物理页号不变、引用仍为 `1`、无新页分配。直接传回映射接口的结果，TLB 同步已在接口内完成。 |
| 69 | 共享分支用 `alloc_page()` 申请一页。 | 申请失败返回 `-E_NO_MEM`。到这里为止，旧 PTE、旧内容和旧引用均应保持原值。 |
| 70 | 通过 `page2kva`，把旧页的完整 `PGSIZE` 字节复制到新页。 | 新页是目的，旧页是源。复制应覆盖页首至页尾，并在替换映射前完成。 |
| 71 | 用 `page_insert` 将新页安装到传入的 `mm->pgdir`、同一 `va`。 | 成功后新页获得一份映射引用，旧页减少一份，其他地址空间继续映射旧页。保留接口返回码；引用变化和旧页移除均由接口负责。 |
| 72 | 安装失败时用 `free_page` 归还尚未交接的新页。 | 只释放这一个新页一次，保留 `ret`。合法叶始终处于保护下时，当前实现通常不会走到安装失败分支；仍应按接口契约写好清理。 |

**同步边界。** 以上框架按当前单 hart 实现，从检查 VMA、读取 PTE 和引用，一直保护到复制一页、完成安装或回滚。当前物理分配器在空闲链中查找，不睡眠；`local_intr_restore` 按入场状态恢复中断。`dup_mmap` 使用的 `lock_mm` 在竞争时会调用 `schedule()`，因此这个区间只使用保存／恢复中断，不在里面等待 `mm_lock`。这样从读出 `old_pte` 到提交之间没有释放保护的窗口。若以后把复制移到保护区外，就必须先保证旧页存活，重新获得保护后再次核对 PTE、物理页号、COW 状态和引用，再决定是否提交。[中断与锁](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/sync/sync.h:10>) · [物理页分配](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:54>) · [异常返回时的调度条件](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:254>)

## 三、下一批 `copy_to_user()` 的接入方案

当前 `copy_to_user` 只检查 VMA，再直接 `memcpy`。COW 页的 VMA 仍然可写，因此会通过第一步，但 S 态实际写入只读叶时会产生写缺页。当前异常入口对 **S 态写缺页直接 `panic`**，没有机会再调用本批处理函数。接入点应放在 `memcpy` **之前**。[复制接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:264>) · [S 态异常分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:186>)

1. **保留原地址检查。** 继续校验整个目标区间的长度、边界和写权限。`mm == NULL` 保留现有 `KERN_ACCESS` 检查及内核地址复制语义。用户地址分支通过用户虚拟地址写入时，要求对应页表处于活动状态；当前 `do_wait` 传入的正是 `current->mm`。
2. **逐页预检。** 对每个与目标区间相交的页，选取区间内实际要写的字节。合法的普通可写用户叶直接通过；只读 COW 叶主动调用 `do_pgfault(mm, CAUSE_STORE_PAGE_FAULT, 该地址)`；普通只读页、保护页、缺失映射或矛盾权限返回 `0`。整个过程不需伪造异常帧。
3. **全部页通过后才复制数据。** 保证最后一次检查到实际写入之间映射稳定。当前单 hart 下，`do_wait` 的一个 `int` 可用外层中断保护覆盖预检和复制，内层处理函数恢复自己的入场状态。若后页解除 COW 失败，此前成功分离的页可以保留，目标数据仍未写入。最终经已验证的目标虚拟地址复制，成功返回 `1`。
4. **保留等待重试语义。** `do_wait` 收到复制结果 `0` 时，会在摘哈希、摘链和释放内核栈之前返回 `-E_FAULT`，僵尸仍可再次等待。现有 `cowtest` 调用 `wait()`，它传的是 `NULL`；验证内核写 COW 页需另用带结果指针的 `waitpid`。`sys_wait` 要求 `int` 对齐，所以跨页复制还应单独用较长缓冲区验证。[回收顺序](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:422>) · [用户封装](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/ulib.c:19>) · [对齐检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:54>)

## 四、当前联调依赖

| 项目 | `5a1ef66` 的实际状态 |
|---|---|
| 成员 C 的第一阶段 | `do_kill` 已有实现。普通 fork 创建独立 `mm` 和根页表，`dup_mmap` 调用共享模式的 `copy_range`。原可写页变为只读 COW，原只读页保持权限，已有 COW 标记可传给下一代。`copy_range` 也保留独立复制分支。`exit_range` 已修正扫描边界，并在确认下级页表为空后回收。这些均已从源码核实。[地址空间复制](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:556>) · [共享映射](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:442>) · [页表回收](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:371>) |
| A/C 的用户栈参数 | **仍不匹配。** `sys_fork` 调用 `do_fork(0, 0, current->tf)`；`copy_thread` 遇到 `stack == 0` 就把子帧的 `gpr.sp` 改为内核栈上的 trapframe 地址。用户子进程恢复后，首次使用栈就可能失败，影响 `cowtest` 的判断。应由 A/C 对齐普通用户 fork 继承用户 `sp` 与内核线程使用初始内核栈的约定。[传参](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:32>) · [接收分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:605>) |
| 非叶页表项 `PTE_U` | `get_pte` 建立两级中间项时仍写入 `PTE_U \| PTE_V`，自检还断言中间项含 `U`。按 RISC-V 规范，非叶项的 `U` 应清零。遵循该规则的地址翻译可能在到达用户叶之前失败；这需要在页表模块与其自检中协调。[两级建表](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:285>) · [现有自检](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:609>) · [RISC-V 特权规范](https://docs.riscv.org/reference/isa/v20260120/priv/supervisor.html) |
| 异常失败策略 | 用户写缺页处理中返回任何非零值，当前入口都会打印异常帧并 `panic`。因此本函数可以正确拒绝普通只读写入或报告内存不足，但在现有整核策略下，这些用例会停止内核。S 态写缺页更早进入 `panic`。[失败分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:188>) |
| `kmalloc.c` 构建问题 | 源码中的类型不匹配仍在：`__slob_free_pages` 将 `unsigned long kva` 传给形参为 `void *` 的 `kva2page`。本轮默认 WSL 环境未找到课程编译器，未取得新的编译诊断。这里只确认源码现状。[调用处](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:90>) · [接口定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:119>) |

## 五、填写后的检查标准

| 场景 | 应观察到的结果 | 验证层次 |
|---|---|---|
| 两份映射共享一页，一方写入 | 写方得到新物理页，另一方保留旧页。起始引用为 `2` 时，结果为旧页 `1`、新页 `1`。页内其他字节完整，写入内容相互隔离。 | 用真实 PMM 和两张页表独立检查页号、引用、整页内容；QEMU 验证真实写指令重试。 |
| 另一方先退出 | 剩余 COW 页引用为 `1`。处理后仍是原物理页，恢复可写、清除 COW，空闲页数不因这次处理减少。 | 独立页表测试；真实退出链在 QEMU 联调。 |
| fork 部分失败并回滚 | 子映射释放后，父页可以合法地剩下 `ref == 1`、`COW == 1`。下次写走原页恢复分支。 | 静态核对 `copy_mm` 的失败清理；独立构造该状态验证处理结果。 |
| 已带 COW 的页再次 fork | 再次共享时保留 COW，各方写入只分离自己的映射，引用随实际映射数变化。 | 独立多页表测试；多代用户 fork 在 QEMU 联调。 |
| 普通只读页被写 | 返回 `-E_FAULT`，PTE、页号、内容和引用保持原值。 | 独立调用可检查返回码；当前整核异常入口会 `panic`。 |
| 非法地址、保护页、缺失映射、分配失败 | 非法映射不补页；新页分配失败返回 `-E_NO_MEM`。失败前后旧 PTE、内容及引用一致。安装失败的未交接新页释放一次。 | 独立边界和内存不足测试；安装错误出口同时做静态所有权审查。 |
| 同一进程再次写已分离的页 | PTE 已可写，后续正常写不再因 COW 陷入，物理页号不再变化。 | 独立检查 PTE；连续执行两次用户写需 QEMU。 |
| 下一批内核写回 COW 缓冲区 | `waitpid` 能写入自己的退出码，其他地址空间的数据保持原值。跨页预检失败返回 `0`，`do_wait` 保留僵尸供重试。 | 下一批分别做跨页独立测试和 QEMU 系统调用联调。 |

本轮实际完成了 Git 同步、基础函数比对和源码接口核对。仓库中的 `do_pgfault` 仍待你填写；上述独立测试和 QEMU 场景均尚未运行。

</details>

<a id="b-round-23"></a>

<details>
<summary>第 23 条 · 检查 COW 的页权限、引用计数和取指同步</summary>

**张祎然**

```markdown
# [PROMPT]

我已按照第 7 批框架填写并保存 `do_pgfault()`，包括 TODO 61～72，以及补充的 TODO 73：共享分支复制并成功安装可执行新页后，完成本 hart 的取指同步。



请读取当前保存的实际实现，进行源码审查和必要验证。



当前基础版本已经包含成员 C 的合并提交 `5a1ef66`，无需重新移植其代码。



**本轮只检查，不修改源码。我自己修改问题，请不要直接重写整个函数，也不要提前实现 `copy_to_user()`。**

# [RELY]

以当前工作区为准，结合以下实际接口判断：

- `vmm.c` 中的 `do_pgfault`、`user_mem_check`、VMA 和后续复制接口。
- `pmm.c`、`pmm.h` 中的查页、物理页转换、引用计数、分配和映射替换。
- `mmu.h`、`memlayout.h` 中的权限、COW 标记和地址范围。
- `sync.h` 的中断保存恢复及锁行为。
- `trap.c` 的调用参数、错误处理和指令重试路径。
- 已有 `load_icode` 的本地取指同步方式。

不要只对照 TODO 的表面形式，要检查真实的控制流、资源所有权和生成代码。

# [GUARANTEE]

1. 不修改、覆盖或撤销工作区源码。
2. 不修改函数签名、结构体、课程标记或其他成员署名。
3. 不修改成员 C 的复制、共享和回收实现，不修改成员 A 的异常入口和系统调用。
4. 不顺带修改 `get_pte`、`page_insert`、调度器或同步接口。
5. 必要验证在临时副本中进行，不向项目加入测试文件。
6. 不用宿主机模拟结果代替真实 PMM、硬件页表或 QEMU 的验证结论。

# [SPECIFICATION]

## 一、检查输入、权限和查表顺序

重点核对：

1. 先检查 `mm`，再读取 `mm->pgdir`，并按当前接口接受正确的 RISC-V 写缺页原因。
2. 使用原始故障字节检查用户范围、可写 VMA 和栈底保护，再按页对齐处理映射。
3. 查找现有 PTE 时不创建页表，不为非法地址补页。
4. 在调用 `pte2page` 前，已经验证有效用户 COW 叶、必要权限和物理页号范围。
5. 普通只读页、缺失映射、无合法 VMA、保护页和不支持的异常不会被错误放行。
6. 恢复权限时只做必要变化，保留原有相关属性，不使用固定 RWX 权限扩大权限。

明确查表接口的支持边界：当前框架面向项目正常建立的三级、4 KiB 用户映射。



如果实现仅在 `get_pte` 返回后检查叶物理页号，不能声称它已经防御任意损坏的上级目录或支持大页。若测试涉及这类输入，需要在解引用之前有相应保护；不要为了本批扩展成新的通用页表遍历实现。

## 二、检查两个引用分支

### 单引用分支

确认：

- 使用物理页引用计数判断，而不是 `mm_count`。
- COW 页引用为 1 是合法情况。
- 仍映射原物理页，不申请、不复制新页。
- 恢复可写并清除 COW，引用计数不变。
- 正确使用现有映射接口的 TLB 刷新。

### 多引用分支

确认：

- 先分配新页，再把旧页的完整 `PGSIZE` 字节复制到新页。
- 复制方向、地址转换和长度正确。
- 复制完成前不移除或修改旧映射。
- 只替换传入 `mm` 的对应映射，其他地址空间继续使用旧页。
- 引用变化交给映射接口，不手动重复增减，不提前释放旧页。
- 新页安装成功后不再由本函数额外释放。

## 三、检查回滚、同步和返回

分别核对：

1. 分配失败时，旧 PTE、内容和引用保持原值。
2. 新页已经申请但安装失败时，只释放未交接的新页一次，并保留原错误码。
3. 每个保存中断状态后的出口都正确恢复原状态，不能统一强制开中断。
4. 从读取旧映射到提交期间，没有未受保护的映射变化窗口，也没有在该保护区间中等待会调度的锁。
5. 局部变量使用前均已赋值，清理路径不访问未初始化或已释放的页面。
6. 成功返回 `0`，不修改异常返回地址，不跳过原写指令。
7. 不改变地址空间的 `mm_count`，不重建当前进程的执行上下文。

### 取指同步补充检查

对于共享分支中新复制、成功安装且保留 `PTE_X` 的页面，检查是否在返回前完成了本 hart 的 `fence.i`，并采用正确的编译器内存约束。



区分 `sfence.vma` 与 `fence.i` 的用途。失败路径不能因此被当作成功，普通数据页不应被赋予执行权限。



这次同步只覆盖本函数复制新页产生的写入；不能据此宣称下一批 `copy_to_user` 对可执行页的后续写入也已经同步。

## 四、进行必要验证

### 1. 对象文件验证

先检查前几批实际使用过的课程工具链位置及 `GCCPREFIX`，不要仅因为默认 PATH 中找不到编译器就忽略已有安装位置。



工具链可用时，使用实际保存的源码和原 Makefile，在独立临时副本中重新编译 `vmm.o`，并检查：

- `do_pgfault` 已有定义。
- 引用分支、映射接口和失败清理能够正确生成代码。
- 可执行新页的成功路径中存在预期的取指同步。

如果工具链确实不可用，明确说明未执行编译，不宣称编译通过。

### 2. 行为与资源检查

在具备条件时验证：

- 共享页写入后分离，旧页和新页引用正确，整页内容保留。
- 单引用 COW 恢复权限，不新增物理页。
- fork 失败后遗留的单引用 COW 状态能够处理。
- 已经带 COW 的页面再次共享后仍能正确分离。
- 普通只读页、非法地址、保护页和缺失映射被拒绝。
- 分配失败及安装失败不破坏旧状态、不泄漏未交接的新页。

若使用宿主机桩测试，请明确哪些分配、映射、中断或刷新操作被替换。这些结果不能描述为真实硬件执行结果。



不为了验证某个出口修改项目中的其他函数。没有条件实际执行的场景，给出静态检查结果并标为待验证。

## 五、单列剩余依赖

本轮不实现 `copy_to_user`，但要确认本函数的接口仍能供下一批主动解除 COW 使用。



继续单列当前确实存在的联调问题，包括：

- 用户 fork 的栈参数约定。
- 非叶页表项权限。
- 内核态写缺页与用户缺页失败处理。
- 整核构建问题。

已经由 C 修正的内容不再沿用旧版“尚未实现”的结论，也不要把本函数通过对象编译写成整个 COW 已经完成。

## 六、输出要求

1. 先给出本批结论：通过，或需要我修改什么。
2. 用表格列出检查项、结果、实际位置及原因。
3. 有问题时给出触发条件和最小修改方向，由我自己修改，不直接替换整个函数。
4. 分开报告源码审查、对象编译、独立测试和 QEMU 验证的实际完成情况。

**完成检查后停止，等待我修改或确认，再进入 `copy_to_user()` 的下一批。**
```

**助手（进度）**

我会先读出工作区里保存的 `do_pgfault()`，沿实际的查表、引用计数和失败出口逐项核对，再定位前几批使用的工具链，在临时副本中编译并检查 `vmm.o` 的反汇编。

**助手（进度）**

已找到 WSL 中课程使用的 `riscv64-unknown-elf` 工具链。当前保存版里，共享分支在 `page_insert` 成功后直接走到中断恢复出口，没有看到 TODO 73 的 `fence.i`。我会用这份源码重新编译，核对该分支实际生成的指令。

**助手（进度）**

新编译的 `vmm.o` 已确认了 TODO 73 的缺口。课程 GCC 也复现了 `kmalloc.c:92` 的既有构建错误。我会在临时目录用项目原有的物理页分配器和页表函数做独立验证，分别记录页内容、引用计数和失败回滚的结果。

**助手回复**

**本批需要你补一处：TODO 73。** 当前保存版通过了 TODO 61～72 的源码审查和独立行为测试。共享的可执行页复制并安装成功后，函数直接恢复中断并返回。新编译的 `vmm.o` 也确认，`do_pgfault` 中的 `fence.i` 指令数为 **0**。[共享分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:325>)

**[P2] 共享可执行页安装成功后缺少取指同步**

当旧页引用大于 1、复制成功、page_insert 返回 0 且最终权限保留 PTE_X 时，应在恢复中断前执行本 hart 的 fence.i。可沿用 load_icode 第 1104 行带 memory clobber 的写法。把同步放在共享分支的成功出口，保留安装失败时的原错误码和清理路径。

[查看代码（第 326–330 行）](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:326>)

`page_insert` 已执行的 `sfence.vma` 同步地址翻译。这里还需要 `fence.i`，才能保证本 hart 后续取指可见刚刚复制的指令字节。这个同步点只覆盖本次整页复制；下一批 `copy_to_user` 随后写入的新字节有自己的同步时点。[项目中的现成写法](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:1104>) · [RISC-V 取指同步规范](https://docs.riscv.org/reference/isa/unpriv/zifencei.html)

### 源码审查

| 检查项 | 结果 | 实际位置及原因 |
|---|---|---|
| 入参、VMA、栈底保护 | 通过 | 短路判断先检查 `mm`，再读 `mm->pgdir`，只接受原因 `0xf`。用原始 `addr` 检查一个可写字节，通过后才向下页对齐。保护页、VMA 空洞和只读 VMA 均被拒绝。[入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:264>) · [范围检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:442>) |
| 查表顺序与支持边界 | 通过 | 两级目录都在下钻前检查 `PTE_TABLE` 和页号范围，再以 `create=0` 查叶。实现能拒绝上级叶项和越界页号，适用于项目的三级、4 KiB 映射。范围内的物理页是否真的存放页表，单凭这些位无法判定。[目录检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:254>) |
| 叶权限与物理页转换 | 通过 | 在 `pte2page` 前要求 `V/U/R/COW`、`W` 清零，且页号在 `[nbase, npage)`。新权限保留原低位属性，只置 `W`、清 `COW`；普通数据页不会获得 `X`。[叶检查与权限构造](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:294>) |
| 单引用恢复 | 通过 | 用 `page_ref(old_page)` 分流。引用为 `1` 时，将原物理页交给 `page_insert` 的同页分支，页号、引用数和空闲页数均保持原值，接口负责刷新 TLB。[单引用分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:303>) · [同页安装](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:522>) |
| 多引用分离与回滚 | 数据和引用处理通过 | 先分配，再从旧页向新页复制完整 `4096` 字节，最后替换传入 `mm` 的映射。分配失败返回 `-E_NO_MEM`。安装失败只释放未交接的新页一次，保留 `page_insert` 的错误码。安装成功后的可执行页同步仍缺 TODO 73。[共享分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:319>) |
| 中断、返回与后续复用 | 通过 | 从读映射到提交都在同一单 hart 保护区内，没有等待可调度锁。保存中断后的出口均恢复入场状态，清理路径只访问已取得的页。函数不改 `mm_count`、异常帧或 `epc`，可供下一批按 `mm`、原因和地址主动调用。异常入口成功后保留原写指令地址。[统一出口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:332>) · [异常入口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:201>) |

### 实际执行的验证

| 层次 | 实际结果 |
|---|---|
| 对象编译与反汇编 | 在独立临时副本中，用原 Makefile 和课程 GCC 15.1.0 重新生成 `vmm.o`。`GCCPREFIX` 为 `/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf-`。`nm` 确认 `T do_pgfault`。反汇编显示共享分支依次调用 `alloc_pages`、`memcpy`、`page_insert`，仅错误分支调用 `free_pages`；成功分支直接走中断恢复出口。[反汇编](<//wsl.localhost/Ubuntu-22.04/tmp/lab5-cow-review.SfHH1mVH/do_pgfault.dis>) |
| 独立行为测试 | 在单 hart QEMU 7.0.0 的 S 态，链接项目真实的 PMM、页表、引用和中断实现。实测覆盖两份映射从 `2` 分为 `1+1`、整页内容与写后隔离、再次共享后分离、另一方释放后的单引用恢复、普通只读与非法映射拒绝，以及真实耗尽页池后的失败回滚。还实际触发了 `copy_range` 部分成功后失败，验证子映射回收后父页能原地恢复。五组检查通过，页池最终回到初始 **64 页**。[测试日志](<//wsl.localhost/Ubuntu-22.04/tmp/lab5-cow-probe.WKj498VN/console.log>) |
| 安装失败出口 | 已核对源码和机器码。处理函数已确认叶槽存在，随后一直持有单 hart 保护；当前 `page_insert` 唯一的失败点是取得页表槽失败。因此本次未在 `do_pgfault` 内动态触发该出口。上面实测的 `-E_NO_MEM` 来自真实的新页分配失败。 |
| 用户态与整核 | 独立测试使用 `satp=Bare`，由测试入口直接调用处理函数。真实 Sv39 用户写缺页、异常返回后重试，以及从新页实际取指，均待整核联调。课程 GCC 已复现 `kmalloc.o` 的构建错误：第 92 行将 `unsigned long` 传给要求 `void *` 的 `kva2page`。[构建错误位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>) |

### 剩余联调依赖

- **用户 fork 的栈参数仍不匹配。** `sys_fork` 传入栈参数 `0`，`copy_thread` 会将子进程的 `sp` 设为内核 trapframe 地址。这会影响用户子进程恢复后使用栈。[传参](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:39>) · [接收分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:615>)
- **非叶页表项仍设置 `PTE_U`。** 两级建表语句仍写入 `PTE_U | PTE_V`；严格的 Sv39 地址翻译可能在到达叶项前失败。[建表代码](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) · [RISC-V 特权规范](https://docs.riscv.org/reference/isa/v20260120/priv/supervisor.html)
- **异常失败策略仍会停止内核。** S 态写缺页直接 `panic`，用户写缺页返回非零也会 `panic`。当前 `copy_to_user` 仍在 VMA 检查后直接 `memcpy`，主动解除 COW 留在下一批。成员 C 的共享复制、`do_kill` 和 `exit_range` 修正已包含在当前版本。[异常分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:186>) · [当前复制接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:347>)

审查前后，临时副本与工作区 `vmm.c` 的 SHA-256 一致。最终 Git 状态只有你已保存的 `vmm.c` 改动，项目内新增文件为 **0**。

</details>

<a id="b-round-24"></a>

<details>
<summary>第 24 条 · 复查可执行页的 fence.i</summary>

**张祎然**

```markdown
# [PROMPT]

我已经手动补充并保存了 `do_pgfault()` 的 TODO 73。



请读取当前本地 `lab5` 工作区中的实际实现，只复查这一处补充，并进行必要的对象编译和反汇编验证。本轮不要修改代码。

# [RELY]

请以当前保存的 `code/kern/mm/vmm.c` 为准，结合以下现有实现核对：

- `proc.c` 中 `load_icode()` 的取指同步写法；
- `pmm.c` 中 `page_insert()` 的成功、失败和 TLB 刷新行为；
- `do_pgfault()` 的共享页分支及统一中断恢复出口。

上一轮 TODO 61～72 已通过源码审查和五组独立行为测试。本轮重点确认新增同步的位置、条件和机器指令，不必重复全部测试。

# [GUARANTEE]

1. 只检查，不修改项目源码，不自动提交或推送。
2. 不重写已经通过的 COW 校验、引用计数和回滚逻辑。
3. 不开始下一批 `copy_to_user()`，不修改其他组员负责的异常入口、fork 或页表管理代码。
4. 编译验证使用独立临时产物，避免旧对象影响结论，不向项目添加测试文件。

# [SPECIFICATION]

请完成以下检查：

1. **确认同步条件和位置**
   - 发生在多引用分支的整页复制完成之后；
   - 只有 `page_insert()` 成功，并且新权限包含 `PTE_X` 时，进入新增同步分支；
   - `fence.i` 位于恢复中断之前；
   - 内联汇编保留 `volatile` 和 `"memory"` clobber。
2. **确认原有分支没有被破坏**
   - 安装失败仍只释放未安装的新页一次，并保留原返回码；
   - 单引用原页恢复分支没有额外分配或复制；
   - 普通数据页不会新增执行权限；
   - 原有中断保存、统一恢复和资源所有权保持正确。
3. **重新编译并检查控制流**
   - 使用上一轮课程工具链和项目原 Makefile，重新生成独立的 `vmm.o`；
   - 检查 `do_pgfault` 自身的反汇编；
   - 不仅确认存在 `fence.i`，还要核对到达它的条件，以及它与 `memcpy`、`page_insert`、中断恢复的先后关系。
   - 如果工具链当前不可用，请明确说明未完成哪项验证，不要沿用旧对象作为本次结果。
4. **明确验证范围**
   - 若本次改动仅涉及上述同步分支，不重复运行上一轮全部独立测试；
   - 若发现改动影响了其他逻辑，只补充针对该风险的检查；
   - 对象编译和反汇编不能代替真实 Sv39 用户态取指验证；
   - 本处同步只覆盖本次整页复制，后续 `copy_to_user` 写入后的同步留到下一批。

请简洁给出：是否通过、实际修改位置、编译结果、反汇编中的条件与顺序，以及仍待联调的范围。



完成后停止，等待我确认，再开始下一批框架。
```

**助手（进度）**

我会把当前保存的 `vmm.c` 与上一轮验证的版本比较，再用同一套课程工具链重新编译 `vmm.o`，沿 `do_pgfault` 的成功和失败分支核对 `fence.i` 的位置。

**助手回复**

**TODO 73 复查通过，无需修改。** 与上一轮快照相比，`vmm.c` 只新增了第 331～334 行。共享页安装成功且 `perm` 含 `PTE_X` 时，才执行 `asm volatile("fence.i" ::: "memory")`。写法与 `load_icode()` 一致，位置在统一恢复中断之前。[新增分支](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:331>) · [已有写法](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:1104>)

已用课程 GCC 15.1.0 和原 Makefile，在全新临时副本中重编 `vmm.o`。`nm` 确认 `do_pgfault` 为已定义的文本符号，函数反汇编中恰有一条 `fence.i`。[本次反汇编](<//wsl.localhost/Ubuntu-22.04/tmp/lab5-todo73-review.oanwJKbj/do_pgfault.dis>)

| 路径 | 反汇编核对结果 |
|---|---|
| 共享页安装成功 | `+0x1aa` 调用 `memcpy` 复制 4096 字节，`+0x1ba` 调用 `page_insert`。返回成功后，`+0x1ca` 以掩码 `8` 检查执行位。仅执行位置位时到达 `+0x1ce fence.i`，随后按保存值恢复中断。普通数据页跳过同步，权限不会新增 `X`。 |
| 安装失败 | `+0x1c8` 跳到清理分支，只释放未安装的新页一次，返回原错误码。 |
| 单引用原页 | `+0x13a` 跳到同页安装分支，直接恢复权限，不分配、不复制。 |

本次只改动同步分支，未重跑上一轮五组行为测试。真实 Sv39 用户态从新页取指仍待联调。本次同步覆盖整页复制产生的写入，后续 `copy_to_user()` 的写入留到下一批。

</details>

<a id="b-round-25"></a>

<details>
<summary>第 25 条 · 第 8 批：copy_to_user 接入 COW</summary>

**张祎然**

```markdown
# [PROMPT]

第 7 批 `do_pgfault()` 的 TODO 61～73 已完成并通过检查。



现在开始第 8 批：为 `copy_to_user()` 接入 COW 处理，重点支持 `do_wait()` 向用户空间写回退出码。



我自己填写代码。请先读取当前保存的源码，再给出本函数完整的待填框架、填写位置、各 TODO 的要求和检查标准，不要直接替我实现。



本批一次覆盖参数与范围检查、逐页准备、COW 解除、实际复制、必要的取指同步及失败返回。TODO 编号从 74 开始，不要拆成每次只填写一两行。

# [RELY]

以当前本地 `lab5` 工作区为准，阅读：

- `vmm.c`：已完成的 `do_pgfault()`、现有 `copy_to_user()`、`user_mem_check()`，以及已有的安全查表辅助代码；
- `vmm.h`：复制接口的函数签名和返回类型；
- `pmm.c`、`pmm.h`、`mmu.h`：查表、叶权限、物理页号范围和页面映射接口；
- `memlayout.h`：用户区间、内核区间和栈底保护约定；
- `proc.c` 中的 `do_wait()`，以及项目中其他 `copy_to_user()` 调用点；
- 中断保存与恢复接口，以及当前活动页表的使用约定。

当前 `do_pgfault()` 已支持单引用原页恢复、多引用复制、映射失败清理，以及复制可执行页后的取指同步。本批复用它。

# [GUARANTEE]

1. 本轮只分析并给待填框架，不修改项目文件，不提供填满 TODO 的完整实现。
2. 保留 `copy_to_user()` 的既有签名和布尔返回约定：成功为 `1`，失败为 `0`，不能直接返回负错误码。
3. 不重写已经通过的 `do_pgfault()`，不修改其他组员负责的异常入口、fork、页表管理和调度函数。
4. 保留已有课程注释和署名，不添加无关注释，不新增项目测试文件。
5. 完成框架后停止，等我填写并保存，再检查实际实现。

# [SPECIFICATION]

## 1. 保留现有接口语义

先说明源缓冲区和目标缓冲区的调用约定。



目标区间必须经过完整的范围、长度和写权限检查，不能在确认安全之前计算可能溢出的末地址或进入逐页循环。



保留当前零长度区间返回 `0` 的行为，不擅自改成空操作成功。



`mm == NULL` 时保留现有内核地址检查和复制语义，不进入用户 COW 处理，也不能跳过 `KERN_ACCESS` 所对应的限制。

## 2. 明确用户地址空间前提

用户分支通过目标用户虚拟地址执行复制，因此用于检查和解除 COW 的 `mm`，必须对应实际复制时的活动页表。



请根据现有调用点说明需要检查哪些进程、`mm` 和页表状态。不能检查一张页表，却在另一张活动页表下向同一虚拟地址写入；本批不为非活动地址空间临时切换页表。

## 3. 逐页准备整个目标区间

先通过整个区间的 `user_mem_check`，再处理每个实际涉及的页面。



沿用已审查的安全查表方式，避免未经检查就下钻上级叶项或把非法物理页号转换成 `struct Page *`。



区分以下情况：

- 合法、已可写且没有 COW 标记的用户叶页：可以继续。
- 合法、只读且带 COW 标记的用户叶页：调用现有 `do_pgfault()` 解除 COW。
- 普通只读页、缺失映射、无用户访问权限、非法物理页号或 `W+COW` 矛盾状态：返回失败。

本批不增加普通按需分配页面或用户栈自动增长功能。

## 4. 正确调用 COW 处理函数

调用时使用传入的 `mm`、`CAUSE_STORE_PAGE_FAULT`，以及本次复制区间内实际要写入的地址。



首尾可能不按页对齐，不能无条件把页首当作原始写入地址。



处理成功后重新读取或核对当前叶项，确认该页已经可写且 COW 标记清除。不要使用处理前缓存的旧物理页继续写入。



保留原有权限，不给数据页新增执行权限，不直接通过旧共享页的内核映射绕过 COW。

## 5. 全部页面准备成功后才复制新数据

只有所有目标页都准备成功，才能开始把 `src` 中的数据写入目标区间。



如果后续页面处理失败，可以保留此前已经成功解除 COW 的私有映射，不要求重新合并页面；但本次源数据尚未开始写入，目标内容应保持原值。



本函数不重复维护 `do_pgfault()` 已经处理的页面引用计数，也不释放已经交给映射层管理的页面。

## 6. 保证检查到写入之间映射稳定

按当前单 hart 模型，在用户分支使用适当的外层中断保存与恢复，覆盖逐页检查、解除 COW、实际复制和必要的取指同步。



所有出口恢复进入前的中断状态。嵌套调用 `do_pgfault()` 时，其内部恢复操作不能提前打开外层已经关闭的中断。



不要在这个保护区内等待可能调用 `schedule()` 的锁，也不要将当前方案描述为已经支持多 hart 并发。

## 7. 在实际写入后处理取指同步

记录本次实际写入区间是否涉及可执行页。



如果涉及，在最终数据复制完成后、恢复中断之前完成本 hart 的取指同步，保留项目已有内联汇编的编译器内存屏障。



第 7 批 `do_pgfault()` 中的 `fence.i` 只覆盖解除 COW 时的整页复制，不能替代本次随后写入新数据后的同步。

## 8. 保留 do_wait 的失败重试行为

任何准备失败都应返回 `0`，由 `do_wait()` 转换为 `-E_FAULT`。



确认 `do_wait()` 仍在写回成功之后才摘哈希、摘链和释放子进程资源，使失败后可以换用合法结果地址重新等待。



本批只核对这个调用关系，不修改已经通过检查的 `do_wait()`。

## 9. 给出填写后的验证标准

至少覆盖：

- 普通可写页复制成功；
- 多引用 COW 页分离，其他地址空间内容不变；
- 单引用 COW 页恢复可写，不额外分配物理页；
- 首尾非页对齐及跨页复制；
- 前页准备成功、后页缺失或分配失败时，没有写入本次源数据；
- 普通只读页、栈底保护页、非法范围和零长度请求被拒绝；
- `mm == NULL` 的既有内核复制路径；
- 写入可执行页时，最终复制之后存在取指同步；
- `waitpid` 使用非空退出码地址，验证内核写回 COW 页。

请区分对象编译、独立行为测试和真实 Sv39 用户态联调各自能证明什么。若设计独立复制测试，要说明目标用户虚拟地址如何在活动页表下访问，不能直接用上一批 `satp=Bare` 下调用缺页处理函数的结果代替验证。



本轮输出：实际填写位置、完整待填框架、各 TODO 的要求，以及上述检查标准。不要提前声称尚未填写的实现已经通过编译或运行。
```

**助手（进度）**

我会先读当前保存的 `copy_to_user()`、`do_pgfault()` 和 `do_wait()`，再核对 `current->pgdir` 与 `satp` 的表示。框架会把整段范围检查、逐页解除 COW 和最终写入放在同一条可核对的路径上。

**助手回复**

## 填写位置与调用约定

在当前 `lab5` 的 `vmm.c` 第 351 行原地填写 `copy_to_user()`。保留 `vmm.h` 中的签名和 `1` 成功、`0` 失败的约定。同文件前面已有 `valid_nonleaf_pte()` 和 `do_pgfault()`，可以直接复用。[填写位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:351>) · [接口声明](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.h:66>)

当前唯一的调用点是 `do_wait()`。它以内核栈上的 `&exit_code` 为 `src`，以调用者提供的 `code_store` 为 `dst`，传入 `current->mm`。调用方保证 `src` 至少有 `len` 个可读字节，且源与目标不重叠。`dst` 根据 `mm` 走用户或内核地址检查。写回返回 `0` 时，`do_wait()` 在摘哈希、摘链和释放资源之前返回 `-E_FAULT`，因此可以换一个合法地址再次等待同一个子进程。[写回与回收顺序](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:422>)

## 完整待填框架

`TODO_74`～`TODO_87` 是回复中的占位符，填写时直接替换。用户分支先准备整个目标区间，再一次性写入。

```c
bool copy_to_user(struct mm_struct *mm, void *dst, const void *src, size_t len)
{
    uintptr_t start = (uintptr_t)dst;
    uintptr_t lower = mm == NULL ? KERNBASE : USERBASE;
    uintptr_t upper = mm == NULL ? KERNTOP : USERTOP;

    if (TODO_74) {
        return 0;
    }

    if (mm == NULL) {
        if (!user_mem_check(NULL, start, len, 1)) {
            return 0;
        }
        memcpy(dst, src, len);
        return 1;
    }

    uintptr_t end = TODO_75;
    bool intr_flag;
    bool touches_exec = 0;
    bool success = 0;

    local_intr_save(intr_flag);

    if (TODO_76) {
        goto out;
    }
    if (TODO_77) {
        goto out;
    }

    for (uintptr_t addr = start; addr < end;) {
        uintptr_t page_va = TODO_78;
        pte_t *ptep;
        TODO_79;
        if (ptep == NULL) {
            goto out;
        }

        pte_t leaf = *ptep;
        if (TODO_80) {
            goto out;
        }

        if (leaf & PTE_COW) {
            if (TODO_81) {
                goto out;
            }
            TODO_82;
        }

        if (TODO_83) {
            goto out;
        }
        TODO_84;
        addr = TODO_85;
    }

    TODO_86;
    if (touches_exec) {
        TODO_87;
    }
    success = 1;

out:
    local_intr_restore(intr_flag);
    return success;
}
```

## 各 TODO 的要求

| TODO | 完成条件 |
|---|---|
| **74 输入与长度** | 拒绝空 `src`、零长度和区间外的起点。先确认 `start` 在 `[lower, upper)`，再比较 `len` 与 `upper - start`，避免越界减法和末地址溢出。右端恰好等于 `upper` 合法。内核分支保留 `user_mem_check(NULL, ...)` 对 `KERN_ACCESS` 的检查。[地址范围宏](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/memlayout.h:63>) |
| **75 右开端点** | 通过长度检查后计算 `end`。它表示目标区间 `[start, end)` 的右开端点。 |
| **76 活动地址空间** | 在中断保护内确认 `current` 有效、`current->mm == mm`，且根页表是内核直接映射区内的页对齐地址。`mm->pgdir` 是内核虚拟地址，用 `PADDR` 转成物理字节地址后与 `current->pgdir` 核对。再读 `satp`，确认 MODE 为 `SATP_MODE_SV39`，用 `SATP64_PPN` 取根页号并与该物理地址的 `PPN` 比较。用户虚拟地址将由 S 态直接写入，也要确认 `sstatus.SUM` 已置位。任一条件失败走 `out`，保持当前页表和权限状态。[页表切换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:767>) · [SATP 定义](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/libs/riscv.h:131>) · [SUM 规范](https://github.com/riscv/riscv-isa-manual/blob/main/src/priv/supervisor.adoc) |
| **77 整段 VMA 检查** | 用 `user_mem_check(mm, start, len, 1)` 验证完整目标区间。它检查用户范围、VMA 连续覆盖、`VM_WRITE` 和栈底保护页。通过后才进入逐页检查。[实际检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:446>) |
| **78 本页页首** | 使用 `ROUNDDOWN` 和 `PGSIZE` 从 `addr` 得到 `page_va`。`addr` 始终是本次复制实际涉及的字节，`page_va` 用于查页。 |
| **79 安全查叶** | 沿用 `do_pgfault()` 的两级目录检查。先验证根目录项，才用 `KADDR` 下钻。再验证中间目录项，才以 `create=0` 调用 `get_pte`。复用 `valid_nonleaf_pte()` 检查目录项类型和 `[nbase, npage)` 页号范围。目录缺失、上级叶项或页号越界走失败出口。[已有查表顺序](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:255>) |
| **80 分类叶权限** | 要求 `V/U/R` 置位，且叶页号在 `[nbase, npage)`。合法状态是 `W` 与 `COW` 恰有一个置位。普通只读页、缺失叶项、无用户权限、`W+COW` 或非法页号都失败。此处可以只读 PTE，无须转换为 `struct Page *`。 |
| **81 主动解除 COW** | 对只读 COW 叶调用 `do_pgfault`，传入 `mm`、`CAUSE_STORE_PAGE_FAULT` 和 `addr`。首个页传原始目标起点，即使它不对齐。处理器返回非零就走 `out`，由本接口返回 `0`。 |
| **82 重读叶项** | `do_pgfault()` 成功后刷新 `leaf`。当前保护区内 `page_insert()` 更新既有槽位，可以从同一个 `ptep` 重读 PTE。共享分支的物理页可能已变，后续复制统一走 `dst` 的虚拟地址。[映射替换](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:514>) |
| **83 确认写入条件** | 最终叶项须满足有效用户可读写映射、合法页号、`COW` 清除。任一检查失败都在实际复制前退出。 |
| **84 累计执行属性** | 按准备完成后的叶项记录 `PTE_X`。任一页可执行，就让 `touches_exec` 在剩余循环中保持为真。 |
| **85 推进到下一页** | 将 `addr` 推进到当前页的下一页起点，继续由 `addr < end` 判定是否处理。`end` 若恰好是页边界，该边界所在的页不属于本次复制。 |
| **86 写入源数据** | 所有页准备成功后，才用 `memcpy` 从 `src` 向 `dst` 复制 `len` 字节。若后页准备失败，前页已解除 COW 的映射可以保留，目标字节仍与调用前一致。引用计数和页面所有权由 `do_pgfault()` 及映射接口负责。 |
| **87 同步本次写入** | `touches_exec` 为真时，在最终 `memcpy` 之后、恢复中断之前执行本 hart 的 `fence.i`。采用项目已有的 `asm volatile` 和 `"memory"` clobber。`do_pgfault()` 里的同步覆盖解除 COW 时的整页复制，本处同步覆盖随后写入的源数据。[现有取指同步](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:331>) |

整个用户准备和写入过程使用一次外层中断保护。嵌套的 `do_pgfault()` 读到 `SIE` 已清零，退出时会维持关中断状态。外层统一出口按入场状态恢复。此设计依赖当前**单 hart**模型，保护区内使用现有非睡眠路径，避开竞争时可能调用 `schedule()` 的 `mm_lock`。[中断保存与锁](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/sync/sync.h:10>)

## 填写后的检查标准

| 场景 | 预期结果 |
|---|---|
| 普通可写页、多引用 COW、单引用 COW | 普通页直接复制。多引用页分离后只改变本地址空间的数据，其他映射保留原内容。单引用页保持原页号，空闲物理页数没有减少。 |
| 非页对齐和跨页 | 首尾只写目标区间内的字节。各页分别准备，右开端点所在的额外页不被访问。 |
| 前页成功、后页缺失或分配失败 | 返回 `0`，整个目标区间的数据仍与调用前一致。前页已经完成的私有映射允许保留。 |
| 普通只读、保护页、非法范围、零长度 | 全部返回 `0`。同时检查长度溢出、`W+COW`、非活动 `mm`，以及活动页表根不匹配。 |
| `mm == NULL` | 合法内核区间按原路径复制成功，越界区间返回 `0`，两种情况都不进入用户 COW 流程。 |
| 写入可执行页 | 最终复制后执行一次本函数的 `fence.i`，随后才恢复中断。纯数据区间走普通复制路径，页权限保留原执行位。 |
| `waitpid` 非空退出码指针 | 确认调用时结果页仍是 COW，并能收到完整的 `int`。验证多引用分离时需留一个活着的共享者，因为退出的子进程已经交出了自己的映射。用对齐、VMA 合法但缺少叶映射的结果地址，可以覆盖写回失败后换地址重试的路径。现有 `cowtest` 使用 `wait()`，其结果指针为空。[现有 COW 用例](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/cowtest.c:38>) · [等待封装](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/ulib.c:19>) |

- **对象编译**用课程工具链和原 Makefile 重建 `vmm.o`。反汇编核对逐页准备和最终 `memcpy` 的先后关系、执行位分支中的 `fence.i`、失败出口和中断恢复。
- **独立行为测试**在临时测试环境中使用真实 PMM 和活动 Sv39 页表。让测试 `current->mm`、PCB 根地址和 `satp` 一致，保留内核代码、栈与 `src` 的映射，开启 `SUM`，通过真正的用户虚拟地址 `dst` 写入。用合规的非叶项建立测试映射。上一批 `satp=Bare` 的直接调用只覆盖软件查表和缺页处理，本批还要验证硬件翻译下的实际写入。
- **整核联调**用非空结果指针的 `waitpid` 验证系统调用、COW 写回、失败重试及最终回收。整核仍需处理此前核对的 `kmalloc.c` 构建错误、用户 fork 栈参数和非叶 `PTE_U` 问题。当前异常入口遇到 S 态写缺页仍会 `panic`，因此软件查页通过之后，实际 Sv39 写入仍是单独的验证项。[构建位置](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:92>) · [fork 传参](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:39>) · [非叶建表](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:298>) · [异常路径](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:186>)

当前保存版仍是原有的 `user_mem_check()` 加 `memcpy()`。以上是第 8 批填写后要核对的结果。

</details>

<a id="b-round-26"></a>

<details>
<summary>第 26 条 · 检查内核向用户页写回的实现</summary>

**张祎然**

```markdown
# [PROMPT]

我已经手动填写并保存了 `copy_to_user()` 的 TODO 74～87。



请读取当前本地 `lab5` 工作区的实际实现，进行源码审查和必要的对象文件编译、反汇编检查。本轮不要修改代码。



第 9、10 批的运行测试和 GDB 调试由我自己在终端执行并提供截图，本轮先不自动开展这些工作。

# [RELY]

以当前保存的 `vmm.c` 为准，结合：

- 已通过检查的 `valid_nonleaf_pte()` 和 `do_pgfault()`；
- `user_mem_check()`、`vmm.h` 中的复制接口；
- `pmm.h` 中的地址转换和物理页号范围；
- `riscv.h` 中的 SATP、SUM 定义；
- `do_wait()` 中的写回与回收顺序；
- 中断保存和恢复接口。

不要把上一轮的待填框架当作当前实现，也不要仅根据 TODO 已消失就判定通过。

# [GUARANTEE]

1. 本轮只检查，不修改源码，不自动提交或推送。
2. 不重写已通过的函数，不修改其他组员负责的接口。
3. 编译使用独立临时产物，避免旧对象影响结果。
4. 不自动运行 QEMU、整核测试或新增独立测试程序。
5. 发现问题时指出具体位置、原因和修正方向，由我手动修改，不直接给出整函数替换实现。

# [SPECIFICATION]

请重点检查以下内容：

1. **输入、范围与返回值**
   - 零长度、空源指针、非法起点和长度越界均正确拒绝；
   - 先确认起点范围，再计算可用长度及右开端点；
   - 右端恰好等于上界时允许；
   - `mm == NULL` 保留内核地址检查和原复制语义；
   - 全函数只返回布尔成功或失败，不把负错误码当作返回值。
2. **活动地址空间与安全查表**
   - 先检查 `current`、`mm->pgdir` 等前提，再读取字段或执行地址转换；
   - 根页表地址、页对齐及物理页号范围检查正确；
   - PCB 根地址、活动 `satp` 根页号和传入 `mm` 一致；
   - MODE 的掩码、移位与 `SATP_MODE_SV39` 比较正确，PPN 比较不混入 MODE 或 ASID；
   - 用户虚拟地址写入所需的 SUM 前提满足；
   - 两级非叶项先验证、后下钻，查叶时不创建页表。
3. **逐页分类与解除 COW**
   - 合法普通可写页可以通过；
   - 合法只读 COW 页调用现有 `do_pgfault`；
   - 缺失映射、普通只读页、无用户权限、非法页号及 `W+COW` 均被拒绝；
   - 调用使用本次复制区间内的实际地址；
   - 成功后重读叶项，确认已可写且 COW 清除；
   - 不重复调整引用计数，不通过旧共享页的内核地址绕过保护。
4. **跨页与失败边界**
   - 非对齐首尾、跨页和右开端点处理正确；
   - 所有页准备成功之前，不写入本次源数据；
   - 后页失败时，允许前页保留已完成的私有化，但目标原有内容保持不变；
   - 不额外释放已经交给映射层的页面。
5. **复制、取指同步和中断恢复**
   - 最终 `memcpy` 位于整个逐页准备过程之后；
   - 执行属性累计正确，不给数据页新增 `PTE_X`；
   - 涉及可执行页时，在实际复制之后、恢复中断之前执行 `fence.i`；
   - 所有用户分支出口均恢复入场中断状态；
   - 嵌套 `do_pgfault` 不提前打开外层关闭的中断。
6. **等待重试语义**
   - 核对复制失败返回 `0` 后，`do_wait` 仍在摘链和释放子进程资源之前返回 `-E_FAULT`；
   - 本轮仅检查调用关系，不修改 `do_wait`。
7. **对象文件验证**
   - 使用课程工具链和原 Makefile，重新生成独立的 `vmm.o`；
   - 在 `copy_to_user` 的反汇编中核对准备路径、最终复制、条件取指同步和中断恢复的控制流；
   - 不仅统计 `fence.i` 数量，也检查到达它的条件和执行顺序；
   - 不因正常的编译器优化改变了源码表面形态，就误判控制流。

请简洁输出检查结论、需要修正的位置，以及实际完成的编译和反汇编验证。



明确区分本轮已经验证的内容与第 9 批待运行的 Sv39、COW 写回和失败重试场景。若检查通过，停止并等待我提供手动运行结果。
```

**助手（进度）**

我会先读取当前保存的 `copy_to_user()`，重点检查活动页表、跨页失败出口和 `do_wait()` 的回收顺序，再用课程工具链从临时副本重编 `vmm.o`，核对复制与取指同步的机器指令。

**助手回复**

**第 8 批通过，TODO 74～87 无需修改。** 与上一轮快照相比，`vmm.c` 的改动仅在 `copy_to_user()`。本轮审查和编译使用的源码与工作区保存版一致。[当前实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:351>)

| 检查项 | 结论 |
|---|---|
| 参数与范围 | 先拒绝空源、零长度和非法起点，再计算 `upper - start`。右开端点等于上界时允许。`mm == NULL` 仍经 `KERN_ACCESS` 检查后复制，所有返回值均为 `0` 或 `1`。[入口检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:353>) |
| 活动页表与查表 | 先核对 `current->mm`、根地址范围和页对齐，再比较 PCB 根物理地址、`satp` 的 Sv39 MODE 和独立掩出的 PPN，同时检查 `SUM`。两级目录都先验证再下钻，查叶使用 `create=0`。[页表检查](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:375>) |
| COW 与跨页失败 | 合法普通可写页直接通过。只读 COW 页用实际写入地址调用 `do_pgfault()`，成功后重读叶项并确认可写、COW 已清除。缺失映射、普通只读页、非法页号和 `W+COW` 均被拒绝。后页准备失败时，前页可保留已分离的映射，本次源数据尚未写入。[逐页处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:398>) |
| 复制与中断恢复 | 全部页准备成功后才复制。按最终叶项累计执行位，涉及可执行页时在复制后执行带 `"memory"` clobber 的 `fence.i`。所有用户路径按入场状态恢复中断，嵌套 `do_pgfault()` 也会维持外层的关中断状态。[复制出口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/vmm.c:438>) · [中断接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/sync/sync.h:10>) |
| 等待重试 | `copy_to_user()` 返回 `0` 时，`do_wait()` 在摘哈希、摘链和释放子进程之前返回 `-E_FAULT`，仍可换合法地址重试。[回收顺序](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:422>) |

**对象文件验证通过。** 在独立临时副本中用课程 GCC 15.1.0 和原 Makefile 重编了 RISC-V `vmm.o`，`nm` 确认 `T copy_to_user`。反汇编中，COW 调用在 `+0x2c4`，返回非零即走失败出口，成功则重读叶项。逐页循环在 `+0x30e` 检查是否还有下一页，完成后在 `+0x31a` 调用 `memcpy`。`+0x324` 根据累计执行位决定是否执行 `+0x326` 的 `fence.i`，随后按保存值恢复中断。编译器另生成了一条空循环复制路径，但入口已保证 `len > 0` 且末地址无回绕，该路径不可达。[本次反汇编](<//wsl.localhost/Ubuntu-22.04/tmp/lab5-copy-to-user-review.0kInDRiu/copy_to_user.annotated.dis>)

**第 9 批待手动验证**实际 Sv39 写入、COW 写回的进程间隔离，以及 `waitpid` 写回失败后重试。本轮完成的是源码和对象文件验证，运行测试与 GDB 调试留待你提供结果。

</details>

<a id="b-stage-tests"></a>

### 第 9 批　QEMU 构建与运行验证

<a id="b-round-27"></a>

<details>
<summary>第 27 条 · 第 9 批：开始整核运行验证</summary>

**张祎然**

```markdown
# [PROMPT]

第 8 批 `copy_to_user()` 已通过源码审查和对象文件验证。现在开始第 9 批：COW 验证与整核联调。



我要自己在终端手动输入命令，再把截图或输出发给你。请一条一条指导我，不要替我运行测试，也不要一次给出全部命令。

# [RELY]

当前项目位于：



`D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code`



我使用 WSL Ubuntu，课程工具链前缀为：



`/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf-`



请以当前本地源码、Makefile 和我实际提供的终端输出为准。QEMU 版本需要通过终端确认。



已有基础函数、`do_pgfault()` 和 `copy_to_user()` 已通过各自的源码及对象文件检查，完整用户态运行和 COW 联调仍待验证。

# [GUARANTEE]

1. 你可以只读检查源码和 Makefile，帮助确定正确命令，但不要自行执行编译、QEMU、运行测试或 GDB 调试。
2. 每轮只给一条可直接复制的命令。不要把多步操作合成脚本、长命令链或一大段命令。
3. 我执行并提供截图或文本后，你先判断结果，再给下一条命令。
4. 不修改源码，不自动拉取、切换分支、提交或推送。
5. 如果发现代码问题，指出负责的函数、原因和修正方向，由我手动处理。其他组员负责的问题单独说明。
6. 不根据“编译成功”或一条成功输出，就声称整个 COW 功能已经验证通过。

# [SPECIFICATION]

请按以下顺序逐步推进：

1. 确认工作目录、分支、当前修改和工具链。
2. 核对项目实际构建方式，完整构建并运行 `hello`。
3. 验证用户进程创建、退出、等待和资源回收。
4. 验证 COW 写入隔离、单引用恢复，以及 `waitpid` 向 COW 页面写回退出码。
5. 验证写回失败后可以换合法地址重试，并记录尚未覆盖的场景。

每一轮请采用这个格式：

- **本步目标：** 用一句话说明。
- **执行位置：** 说明在哪个终端、哪个目录执行。
- **命令：** 只给一条，不在命令中添加注释。
- **发回内容：** 明确需要截图或复制哪些输出。

遇到报错时，先根据实际输出定位，必要时给下一条诊断命令，不要直接跳到后面的测试。此前记录的构建错误和接口问题，也要以当前源码或实际报错确认。



第 10 批 GDB 调试同样由我手动执行，等第 9 批完成后再开始。



现在先只给第一条命令，然后等待我的截图。
```

**助手回复**

- **本步目标** 确认 WSL 终端当前所在的目录。
- **执行位置** 在准备运行实验的 WSL Ubuntu 终端中，直接在当前目录执行。
- **命令**

  ```bash
  pwd
  ```

- **发回内容** 请发回输出的完整路径，截图或文字都可以。

</details>

<a id="b-round-28"></a>

<details>
<summary>第 28 条 · 确认 WSL 当前目录</summary>

**张祎然**

一次可以输入多条，方便写实验报告

> **截图说明**　WSL 中执行 pwd，当前目录是桌面的 lab5 仓库。

**助手回复**

可以。后面按实验报告的小节分组，每组给几条可连续执行的命令。你发回结果后，我再给下一组。

## 第 1 组 · 确认实验环境

- **本步目标** 确认源码目录、Git 分支与改动、课程编译器和 QEMU 版本。
- **执行位置** 截图显示你在 WSL Ubuntu 的 `lab5` 仓库根目录。第一条命令进入构建目录。
- **命令**

  ```bash
  cd /mnt/d/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code
  pwd
  git status --short --branch
  git log -1 --oneline
  /home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf-gcc --version
  command -v qemu-system-riscv64
  qemu-system-riscv64 --version
  ```

- **发回内容** 请发回工作目录、Git 状态、最新提交、GCC 版本，以及 QEMU 的路径和版本。截图或文本都可以。若有报错，把完整报错一并发回。

</details>

<a id="b-round-29"></a>

<details>
<summary>第 29 条 · 核对工具版本，选用 QEMU 4</summary>

**张祎然**

QEMU要用4那个

> **截图说明**　终端列出 lab5 分支、当前提交、工作区改动，以及默认的交叉编译器和 QEMU 版本。

**助手（进度）**

截图里默认的 QEMU 是 7.0.0。后续会显式指定你要的 QEMU 4.1.1。我先核对当前 Makefile 接收 QEMU 路径的方式，也会根据 Git 输出区分实际代码改动和换行符或文件权限差异。

**助手回复**

后续联调用 **QEMU 4.1.1**，运行时显式指定它的绝对路径。截图确认当前是 `lab5` 分支、提交 `5a1ef66`，课程 GCC 是 `15.1.0`。目前默认的 `qemu-system-riscv64` 指向 `7.0.0`，而 Makefile 支持通过 `QEMU` 参数指定另一套安装。[Makefile](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/Makefile:14>)

## 第 2 组 · 确认 QEMU 4.1.1 和实际改动

- **本步目标** 确认 QEMU 4.1.1 可执行，并区分截图中的大量 `M` 是源码内容变化，还是换行符或文件权限差异。
- **执行位置** 保持在截图所示的 WSL Ubuntu 构建目录 `/mnt/d/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code`。
- **命令**

  ```bash
  /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 --version
  git --no-pager diff --summary HEAD | head -n 10
  git ls-files --eol -- Makefile kern/mm/vmm.c tools/grade.sh
  git --no-pager -c core.filemode=false diff --ignore-cr-at-eol --numstat HEAD | awk '$1 != "0" || $2 != "0"'
  ```

- **发回内容** 请发回 QEMU 版本行和三条 Git 命令的输出。最后一条列出排除权限位和行尾 CR 差异后仍有内容变化的文件。若有报错，请保留原文。

</details>

<a id="b-round-30"></a>

<details>
<summary>第 30 条 · 检查 QEMU 4.1.1 和文件差异</summary>

**张祎然**

> **截图说明**　终端确认指定路径下的 QEMU 为 4.1.1，并列出文件换行格式及 vmm.c 的实际改动。

**助手回复**

已确认 **QEMU 4.1.1** 可用。排除行尾 CRLF 差异后，只有 `vmm.c` 有内容改动，新增 182 行、删除 2 行。现在可以用当前源码构建 `hello`。

## 第 3 组 · 完整构建 `hello`

- **本步目标** 用课程 GCC 和原 Makefile 在全新的临时目录构建 `hello` 镜像，保存完整日志。临时副本会包含你已保存的 `vmm.c` 改动。
- **执行位置** 从当前 WSL Ubuntu 终端的 `/mnt/d/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code` 开始。命令会切换到临时构建目录。
- **命令**

  ```bash
  lab5_run=$(mktemp -d /tmp/lab5-hello.XXXXXX)
  tar --exclude=./obj --exclude=./bin -cf - . | tar -xf - -C "$lab5_run"
  cd "$lab5_run"
  pwd
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-hello 2>&1 | tee build-hello.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **发回内容** 请发回临时目录路径、构建输出末尾和 `make exit`。如果失败，附上第一条 `error:` 及其上下文。如果成功，保留当前终端和目录，下一组用 QEMU 4.1.1 启动这份镜像。

</details>

<a id="b-round-31"></a>

<details>
<summary>第 31 条 · 构建 hello 时遇到类型错误</summary>

**张祎然**

> **截图说明**　build-hello 在编译 kmalloc.c 时停止。kva2page 需要指针，调用处传入了 unsigned long，make 返回 2。

**助手（进度）**

构建停在 `kmalloc.o`，还没生成可启动的镜像。我会只读核对分配器的调用链，确定这个编译错误可以怎样在临时副本中手动修正。

**助手回复**

`make exit = 2` 确认 `hello` 构建停在 `kmalloc.o`，还没有生成启动镜像。问题出在既有的 SLOB 分配器。`kfree()` 把 `void *block` 转成了 `unsigned long`，而 `__slob_free_pages()` 又把这个整数直接传给要求 `void *` 的 `kva2page()`，GCC 15.1.0 因此报错。[分配器调用](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c:284>) · [页转换接口](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.h:119>)

## 第 4 组 · 修正临时副本中的类型后重建

- **本步目标** 保留首次失败的日志，用同一套 GCC 验证修正后能否生成 `hello` 镜像。
- **执行位置** 留在截图所示的 WSL 临时构建目录。只在这个副本中手动修正 `kern/mm/kmalloc.c` 的两处：第 90 行将 `__slob_free_pages()` 的首个形参改为 `void *kva`，第 284 行调用时直接传 `block`。这样地址在整条调用链上都保持指针类型。
- **命令** 保存后执行。

  ```bash
  pwd
  diff -u --strip-trailing-cr /mnt/d/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c kern/mm/kmalloc.c
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-hello 2>&1 | tee build-hello-retry.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **发回内容** 请发回两处差异、构建输出末尾和 `make exit`。如果还有编译或链接错误，请带上第一条错误的完整上下文。报告可将首次失败记为既有分配器的类型兼容问题，将重建结果记在临时副本验证小节。

</details>

<a id="b-round-32"></a>

<details>
<summary>第 32 条 · 检查临时目录中是否保存了修正</summary>

**张祎然**

> **截图说明**　临时目录与原文件比较没有差异，再次编译时出现相同的参数类型错误。

**助手回复**

截图里 `diff` 没有输出，GCC 仍读到 `unsigned long kva`。这次重建用的临时副本还没有保存那两处修正。

## 第 4 组补一步 · 编辑并确认保存

- **本步目标** 让分配器从 `kfree()` 到 `kva2page()` 一直传递 `void *`。
- **执行位置** 留在截图所示的 WSL 临时构建目录。用下面的命令打开临时副本里的文件。

  ```bash
  nano +90 "$lab5_run/kern/mm/kmalloc.c"
  ```

- **手动修改** 将第 90 行的函数头改为 `static inline void __slob_free_pages(void *kva, int order)`。再用 `Alt+G` 跳到第 284 行，把调用改为 `__slob_free_pages(block, bb->order);`。按 `Ctrl+O`、回车保存，再按 `Ctrl+X` 退出。
- **保存后执行**

  ```bash
  diff -u --strip-trailing-cr /mnt/d/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/kmalloc.c "$lab5_run/kern/mm/kmalloc.c"
  ```

- **发回内容** 发回 `diff` 显示的两处改动。确认保存到正确副本后，再重建 `hello`。

</details>

<a id="b-round-33"></a>

<details>
<summary>第 33 条 · 核对分配器的参数改动</summary>

**张祎然**

> **截图说明**　差异显示 `__slob_free_pages` 的首参改为 `void *`，调用处直接传入 `block`。

**助手回复**

两处修改已正确保存到临时副本。`__slob_free_pages()` 接收 `void *`，调用处直接传入 `block`。截图里的红叉是 `diff` 发现差异时的正常状态。

## 第 4 组 · 重建 `hello`

- **本步目标** 用同一套课程 GCC 重新构建，确认能否生成 `bin/ucore.img`。
- **执行位置** 在当前 WSL 临时构建目录执行。
- **命令**

  ```bash
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-hello 2>&1 | tee build-hello-fixed.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **发回内容** 请发回构建输出末尾和 `make exit`。若失败，附上第一条编译或链接错误。若成功，保留当前目录，下一组用 QEMU 4.1.1 启动镜像。

</details>

<a id="b-round-34"></a>

<details>
<summary>第 34 条 · 完成 hello 构建</summary>

**张祎然**

> **截图说明**　重新构建后链接出 `bin/kernel`，`make` 返回 0。日志中仍可见 `testbss.c` 的编译警告。

**助手（进度）**

截图里的 `+ ld bin/kernel` 和 `make exit = 0` 表明临时副本已构建成功。我会核对项目的镜像加载地址和之前使用 QEMU 4.1.1 的固件设置，再给你手动启动命令。

**助手回复**

`+ ld bin/kernel` 和 `make exit = 0` 确认临时副本已完成 `hello` 构建。`testbss.c` 的数组越界诊断是警告，构建继续完成了链接。

## 第 5 组 · 用 QEMU 4.1.1 启动 `hello`

- **本步目标** 验证内核能进入用户态运行 `hello`，并观察退出、回收和内存检查的结果。
- **执行位置** 留在刚才的 WSL 临时构建目录。启动参数沿用项目 Makefile，将镜像加载到 `0x80200000`。[启动规则](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/Makefile:217>)
- **命令**

  ```bash
  ls -lh bin/kernel bin/ucore.img
  /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 \
    -machine virt -nographic -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    2>&1 | tee run-hello.log
  ```

- **发回内容** 请截取从 `kernel_execve` 到最后一行的输出。重点看 `Hello world!!.`、`hello pass.`、`all user-mode processes have quit.`、`init check memory pass.` 和 `K>`。若出现 `panic` 或停在启动阶段，请发回错误及其前几行。截图后可按 `Ctrl+A`，再按 `x` 退出 QEMU。

</details>

<a id="b-round-35"></a>

<details>
<summary>第 35 条 · 内核监视器重复打印提示符</summary>

**张祎然**

？

> **截图说明**　终端连续打印内核监视器的 `K>` 提示符。

**助手（进度）**

先按 `Ctrl+A`，松开后按 `x`，退出正在刷屏的 QEMU。`K>` 是 uCore 的监视器提示符，启动结果还可以从刚才保存的 `run-hello.log` 里取出来。

**助手回复**

`K>` 是 uCore 的内核监视器提示符。没有串口输入时，旧版 SBI 可能返回 `-1`，`readline()` 随即返回，监视器马上再打印一次 `K>`。截图确认已经进入监视器，`hello` 和回收检查的结果在刷屏前的日志里。[读取逻辑](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/libs/readline.c:25>) · [监视器循环](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/debug/kmonitor.c:105>) · [SBI 串口接口](https://docs.riscv.org/reference/sbi/v1.0.0/ext-legacy.html)

- **本步目标** 取出刷屏前的启动结果。
- **执行位置** 先在 QEMU 终端按 `Ctrl+A`，松开后按小写 `x`。回到 WSL 提示符后，在当前临时构建目录执行。
- **命令**

  ```bash
  head -c 16384 run-hello.log | sed -e 's/K> .*//' -e '/^[[:space:]]*$/d'
  ```

- **发回内容** 发回这段输出，重点保留 `hello pass.`、`all user-mode processes have quit.`、`init check memory pass.` 或任何 `panic`。这段比刷屏截图更适合放进实验报告。

</details>

<a id="b-round-36"></a>

<details>
<summary>第 36 条 · 核对 hello 输出与内存检查</summary>

**张祎然**

> **截图说明**　过滤串口日志后可见 `hello` 在 PID 2 执行，随后打印 `hello pass.` 和 `init check memory pass.`。

**助手（进度）**

日志确认 PID 2 的 `hello` 已在用户态运行，退出后也通过了 `init_main` 的回收和内存检查。下一步用 `exit` 覆盖 `fork` 和退出码写回。我会把串口日志限制在开头一段，避免 `K>` 再刷屏。

**助手回复**

**`hello` 联调通过。** QEMU 4.1.1 和 OpenSBI v0.4 启动后，PID 2 在用户态打印了 `hello pass.`。随后 `init_main` 输出 `all user-mode processes have quit.` 和 `init check memory pass.`，确认这次退出、回收和空闲页检查通过。这张截图可以作为报告里的 `hello` 运行证据。

## 第 6 组 · 验证 `fork`、退出与 `waitpid`

- **本步目标** 运行 `exit` 用例，验证父子进程创建、负退出码的完整写回，以及已回收子进程不能被再次等待。[用例源码](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/exit.c:7>)
- **执行位置** 在当前 WSL 临时构建目录执行。
- **构建命令**

  ```bash
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-exit 2>&1 | tee build-exit.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **构建返回 `0` 后运行**。串口日志只保存开头 16 KiB，QEMU 有 8 秒采集时限，终端不会再被 `K>` 刷屏。

  ```bash
  timeout -k 2s 8s /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 \
    -machine virt -nographic -monitor none -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    </dev/null 2>&1 | head -c 16384 > run-exit.log
  sed -e 's/K> .*//' -e '/^[[:space:]]*$/d' run-exit.log
  ```

- **发回内容** 请发回构建退出码和从 `kernel_execve` 开始的运行输出。成功时重点保留 `I am the child.`、`waitpid ... ok.`、`exit pass.` 和内存检查结果。如果出现异常，保留异常地址和 `panic` 前后的内容。

</details>

<a id="b-round-37"></a>

<details>
<summary>第 37 条 · 定位 exit 中子进程的用户栈故障</summary>

**张祎然**

> **截图说明**　exit 创建 PID 3，父进程开始等待，随后在 0xffffffffc04c2ea8 发生写缺页，终端打印 TrapFrame。

**助手（进度）**

这次镜像构建成功，父进程也已创建子进程。故障出现在父进程开始等待之后，地址 `0xffffffffc04c2ea8` 落在内核地址范围。我会核对 `fork` 传入的栈值和子进程恢复现场时使用的 `sp`。

**助手回复**

**`exit` 构建成功，运行卡在用户 fork 的子进程栈初始化。** 父进程已创建 PID 3 并开始等待。子进程随后写入内核地址 `0xffffffffc04c2ea8`，触发写缺页。当前 `sys_fork()` 把栈参数传成 `0`，`copy_thread()` 因此把子进程的用户 `sp` 设到了内核栈上的 trapframe。`do_pgfault()` 正确拒绝了这个地址，运行在退出码写回之前中断。[fork 传参](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c:39>) · [子栈初始化](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:615>)

## 第 6 组补充 · 修正临时副本的 fork 传参

- **本步目标** 让用户子进程继承父进程保存的用户栈指针。这是 A/C 的 fork 接口问题，正式修正由组内协调。
- **执行位置** 保持在当前 WSL 临时构建目录。先打开临时副本中的 `syscall.c`。

  ```bash
  nano +39 "$lab5_run/kern/syscall/syscall.c"
  ```

- **手动修改** 将 `sys_fork()` 的返回语句改成下面这一行。按 `Ctrl+O`、回车保存，再按 `Ctrl+X` 退出。

  ```c
  return do_fork(0, current->tf->gpr.sp, current->tf);
  ```

- **保存后执行**

  ```bash
  diff -u --strip-trailing-cr /mnt/d/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/syscall/syscall.c "$lab5_run/kern/syscall/syscall.c"
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-exit 2>&1 | tee build-exit-sp.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **发回内容** 请发回 `diff` 和构建退出码。保留原来的 `run-exit.log`，其中的内核地址写缺页可以作为报告里定位 fork 栈问题的证据。

</details>

<a id="b-round-38"></a>

<details>
<summary>第 38 条 · 修正 sys_fork 的栈参数并重新构建</summary>

**张祎然**

> **截图说明**　sys_fork 的差异显示传入了 current->tf->gpr.sp，随后重新构建 exit，make 返回 0。

**助手回复**

截图确认临时副本的 `sys_fork()` 已传入父进程保存的用户 `sp`，修正后的 `exit` 镜像也已重新链接，`make exit = 0`。

## 第 6 组 · 重跑 `exit`

- **本步目标** 验证子进程能使用继承的用户栈继续执行，父进程能收到完整的负退出码并回收子进程。
- **执行位置** 在当前 WSL 临时构建目录执行。新结果写入 `run-exit-sp.log`，便于和首次失败的 `run-exit.log` 对照。
- **命令**

  ```bash
  timeout -k 2s 8s /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 \
    -machine virt -nographic -monitor none -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    </dev/null 2>&1 | head -c 16384 > run-exit-sp.log
  sed -e 's/K> .*//' -e '/^[[:space:]]*$/d' run-exit-sp.log | tail -n 60
  ```

- **发回内容** 请发回 `I am the child.`、`waitpid ... ok.`、`exit pass.` 和回收检查结果。如果仍有异常，请保留故障地址、`cause` 和 `panic`。

</details>

<a id="b-round-39"></a>

<details>
<summary>第 39 条 · 核对 exit 的等待结果</summary>

**张祎然**

> **截图说明**　子进程打印 `I am the child.`，父进程打印 `waitpid 3 ok.` 和 `exit pass.`，最后通过内存检查。

**助手回复**

**`exit` 联调通过。** 临时副本修正 fork 栈传参后，PID 3 正常执行。`waitpid 3 ok.` 表明父进程收到了完整的负退出码 `-0x10384`，重复等待已回收进程也按预期失败。最后 `init` 的回收与内存检查均通过。[退出用例断言](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/exit.c:19>)

## 第 7 组 · 验证 COW 写入隔离

- **本步目标** 运行现有 `cowtest`，观察子进程修改全局变量和栈变量后，父进程仍能读到原值。[COW 用例](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/cowtest.c>)
- **执行位置** 当前 WSL 临时构建目录。
- **构建命令**

  ```bash
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-cowtest 2>&1 | tee build-cowtest.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **构建返回 `0` 后运行**

  ```bash
  timeout -k 2s 8s /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 \
    -machine virt -nographic -monitor none -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    </dev/null 2>&1 | head -c 16384 > run-cowtest.log
  sed -e 's/K> .*//' -e '/^[[:space:]]*$/d' run-cowtest.log | tail -n 60
  ```

- **发回内容** 请保留 `kernel_execve` 选中 `cowtest` 的一行、父子变量值、`cowtest pass!` 和内存检查。预期子进程读到 `300 / 400`，父进程仍读到 `100 / 200`。若有异常，发回故障地址和 `panic` 上下文。

现有 `cowtest` 通过 `wait()` 回收孩子，退出码指针为空。单引用原地恢复和 `waitpid` 向 COW 页写回，留作后续单独验证。

</details>

<a id="b-round-40"></a>

<details>
<summary>第 40 条 · 运行 cowtest 检查父子数据隔离</summary>

**张祎然**

> **截图说明**　cowtest 中子进程把全局量和栈变量写成 300、400，父进程仍读到 100、200，测试通过。

**助手（进度）**

`cowtest` 的日志确认了父子写入隔离，退出后的空闲页检查也通过了。我会核对现有 `pgdir` 接口能否观察到同一虚拟页的物理地址和写权限，这样可以在第 9 批验证单引用原地恢复。

**助手回复**

**`cowtest` 隔离验证通过。** 子进程写入 `300 / 400` 后，父进程仍读到 `100 / 200`，随后出现 `cowtest pass!` 和 `init check memory pass.`。下一组直接观察单引用页写入前后的物理地址和权限。

## 第 8 组 · 验证单引用 COW 原地恢复

- **本步目标** 让子进程先退出并被回收，再由父进程写入一张独占数据页。用现有 `print_pgdir()` 对比写前和写后的同一页。[页表输出格式](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/mm/pmm.c:740>)
- **执行位置** 当前 WSL 临时构建目录。测试文件放在临时副本的 `user` 目录。
- **命令** 打开新测试文件。

  ```bash
  nano "$lab5_run/user/cowsingle.c"
  ```

  粘贴下面的用例，按 `Ctrl+O`、回车保存，再按 `Ctrl+X` 退出。`probe` 独占一页，子进程退出前只读它。

  ```c
  #include <stdio.h>
  #include <ulib.h>

  static volatile int probe[1024] __attribute__((aligned(4096))) = {100};

  int main(void)
  {
      int child = fork();
      if (child == 0) {
          assert(probe[0] == 100);
          exit(0);
      }

      assert(child > 0);
      assert(waitpid(child, NULL) == 0);
      assert(probe[0] == 100);

      cprintf("single before: va=0x%016lx value=%d\n",
              (unsigned long)&probe[0], probe[0]);
      print_pgdir();

      probe[0] = 200;
      assert(probe[0] == 200);
      cprintf("single after: value=%d\n", probe[0]);
      print_pgdir();

      cprintf("cowsingle pass.\n");
      return 0;
  }
  ```

- **保存后构建**

  ```bash
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-cowsingle 2>&1 | tee build-cowsingle.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **构建返回 `0` 后运行**

  ```bash
  timeout -k 2s 8s /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 \
    -machine virt -nographic -monitor none -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    </dev/null 2>&1 | head -c 16384 > run-cowsingle.log
  sed -e 's/K> .*//' -e '/^[[:space:]]*$/d' run-cowsingle.log | tail -n 48
  ```

- **发回内容** 请发回从 `single before` 到 `cowsingle pass.` 的输出，以及最后的内存检查。报告里用 `single before` 打印的 `va` 在两份页表中找同一页。预期 `pa` 相同，权限从 `ur--` 变为 `urw-`，值从 `100` 变为 `200`。

</details>

<a id="b-round-41"></a>

<details>
<summary>第 41 条 · 运行 cowsingle 观察原页恢复写权限</summary>

**张祎然**

> **截图说明**　cowsingle 写入前后，0x801000 始终映射到 0x804c6000，权限由 ur-- 变为 urw-，数据从 100 变为 200。

**助手（进度）**

这张图已证实单引用原地恢复。虚拟页 `0x801000` 写前写后都映射到 `0x804c6000`，权限从 `ur--` 变成 `urw-`。下一组会保留一个共享者，观察 `waitpid` 写回时父进程是否换到新物理页。

**助手回复**

**单引用 COW 原地恢复通过。** 虚拟页 `0x801000` 写前写后都映射到 `0x804c6000`，权限从 `ur--` 变成 `urw-`，值从 `100` 变成 `200`。`cowsingle pass.` 和内存检查也都出现了。

## 第 9 组 · 验证 `waitpid` 写回共享 COW 页

- **本步目标** 保留一个仍映射旧页的子进程，让父进程通过 `waitpid` 把另一个子进程的退出码写入该页。观察父进程是否换到新物理页，以及共享者是否仍读到 `100`。
- **执行位置** 当前 WSL 临时构建目录。
- **命令** 打开临时测试文件。

  ```bash
  nano "$lab5_run/user/cowwait.c"
  ```

  粘贴以下用例，按 `Ctrl+O`、回车保存，再按 `Ctrl+X` 退出。

  ```c
  #include <stdio.h>
  #include <ulib.h>

  static volatile int result_page[1024] __attribute__((aligned(4096))) = {100};

  static void show_page(const char *phase)
  {
      cprintf("%s va=0x%016lx value=%d\n",
              phase, (unsigned long)&result_page[0], result_page[0]);
      print_pgdir();
  }

  int main(void)
  {
      const int expected = -0x10384;

      int holder = fork();
      if (holder == 0) {
          show_page("holder page");
          for (;;) {
              assert(result_page[0] == 100);
              cprintf("holder value=%d\n", result_page[0]);
              yield();
          }
      }
      assert(holder > 0);

      int child = fork();
      if (child == 0) {
          exit(expected);
      }
      assert(child > 0);

      assert(result_page[0] == 100);
      show_page("wait before");
      assert(waitpid(child, (int *)&result_page[0]) == 0);
      assert(result_page[0] == expected);
      show_page("wait after");

      yield();
      assert(kill(holder) == 0);
      assert(waitpid(holder, NULL) == 0);

      cprintf("cowwait pass.\n");
      return 0;
  }
  ```

- **保存后构建**

  ```bash
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-cowwait 2>&1 | tee build-cowwait.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **构建返回 `0` 后运行**

  ```bash
  timeout -k 2s 8s /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 \
    -machine virt -nographic -monitor none -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    </dev/null 2>&1 | head -c 16384 > run-cowwait.log
  sed -e 's/K> .*//' -e '/^[[:space:]]*$/d' run-cowwait.log | tail -n 55
  ```

- **发回内容** 请保留 `holder page`、`wait before`、`wait after` 和对应虚拟地址的页表行。预期父进程写前的 `pa` 与共享者一致，写后换到新 `pa`，值变为 `-66436`。还要保留写回后出现的 `holder value=100`、`cowwait pass.` 和内存检查结果。

</details>

<a id="b-round-42"></a>

<details>
<summary>第 42 条 · 运行 cowwait 观察内核写回共享页</summary>

**张祎然**

> **截图说明**　cowwait 写回后，接收方的物理页变为 0x804e2000，读到 -66436，另一个进程仍读到 100。

**助手（进度）**

日志里，父进程和共享者写回前都映射到 `0x804d2000`。写回后父进程换到 `0x804e2000` 并读到 `-66436`，共享者随后仍读到 `100`。接下来我会核对栈 VMA 的装载范围，选一个通过 VMA 检查但没有叶 PTE 的地址来验证失败重试。

**助手回复**

**`waitpid` 写回共享 COW 页验证通过。** 写回前，父进程和共享者的虚拟页 `0x801000` 都映射到 `0x804d2000`，权限为 `ur--`。写回后，父进程换到 `0x804e2000`，权限变为 `urw-`，读到退出码 `-66436`。共享者随后仍读到 `100`。进程回收和内存检查也通过了。

## 第 9 批收尾 · 验证写回失败后重试

- **本步目标** 第一次等待向一个未映射的用户地址写回并得到 `-E_FAULT`。第二次用合法地址等待同一个 PID，读到原退出码。第三次确认该 PID 已回收。
- **执行位置** 当前 WSL 临时构建目录。地址 `0x7ff80000` 对齐且位于可写栈 VMA 中，实际装载的只有栈顶四页。这样第一次等待能通过 VMA 检查，再由 `copy_to_user()` 拒绝缺少叶映射的目标。[用户栈装载](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:1069>) · [写回与回收顺序](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:422>)
- **命令** 打开临时测试文件。

  ```bash
  nano "$lab5_run/user/waitretry.c"
  ```

  粘贴以下代码。按 `Ctrl+O`、回车保存，再按 `Ctrl+X` 退出。

  ```c
  #include <error.h>
  #include <stdio.h>
  #include <ulib.h>

  int main(void)
  {
      const int expected = -0x10384;
      int *const missing = (int *)0x7ff80000UL;
      int child = fork();

      if (child == 0) {
          exit(expected);
      }
      assert(child > 0);

      cprintf("retry target: pid=%d va=0x%016lx\n",
              child, (unsigned long)missing);
      print_pgdir();

      int first = waitpid(child, missing);
      cprintf("retry first: pid=%d ret=%d\n", child, first);
      assert(first == -E_FAULT);

      int code = 0;
      int second = waitpid(child, &code);
      cprintf("retry second: pid=%d ret=%d code=%d\n", child, second, code);
      assert(second == 0 && code == expected);

      int third = waitpid(child, NULL);
      cprintf("retry reaped: pid=%d ret=%d\n", child, third);
      assert(third == -E_BAD_PROC);

      cprintf("waitretry pass.\n");
      return 0;
  }
  ```

- **保存后构建**

  ```bash
  make GCCPREFIX=/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf- build-waitretry 2>&1 | tee build-waitretry.log
  printf 'make exit = %s\n' "${PIPESTATUS[0]}"
  ```

- **构建返回 `0` 后运行**

  ```bash
  timeout -k 2s 8s /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64 \
    -machine virt -nographic -monitor none -bios default \
    -device loader,file=bin/ucore.img,addr=0x80200000 \
    </dev/null 2>&1 | head -c 16384 > run-waitretry.log
  sed -e 's/K> .*//' -e '/^[[:space:]]*$/d' run-waitretry.log | tail -n 55
  ```

- **发回内容** 请发回来从 `retry target` 到 `waitretry pass.` 的输出和内存检查。报告里重点保留同一个 PID 的三次结果 `-6`、`0`、`-2`，以及第二次收到的 `-66436`。

</details>

<a id="b-round-43"></a>

<details>
<summary>第 43 条 · 运行 waitretry 检查失败重试和回收</summary>

**张祎然**

> **截图说明**　`waitretry` 对 PID 3 连续等待三次，依次返回 `-6`、`0`、`-2`。第二次写回 `-66436`，随后通过内存检查。

**助手回复**

**第 9 批计划内的整核验证通过。** 最后一张图确认，PID 3 的第一次 `waitpid` 因目标 `0x7ff80000` 缺少叶映射而返回 `-6`（`-E_FAULT`）。换用合法地址后，同一 PID 返回 `0`，写回原退出码 `-66436`。第三次等待返回 `-2`（`-E_BAD_PROC`），说明子进程在成功写回后才被回收。随后出现 `waitretry pass.` 和 `init check memory pass.`。

| 用例 | 可写入报告的结果 |
|---|---|
| `hello` | PID 2 进入用户态并打印 `hello pass.`，退出和回收检查通过。 |
| `exit` | 父进程收到完整的负退出码 `-66436`，重复等待已回收的子进程按预期失败。 |
| `cowtest` | 子进程将全局变量和栈变量改成 `300 / 400`，父进程仍读到 `100 / 200`。 |
| `cowsingle` | 物理页保持 `0x804c6000`，权限从 `ur--` 变为 `urw-`，验证单引用原地恢复。 |
| `cowwait` | 内核写回时，父进程从共享页 `0x804d2000` 分离到 `0x804e2000`。父进程收到退出码，共享者仍读到 `100`。 |
| `waitretry` | 同一 PID 的三次等待依次返回 `-6`、`0`、`-2`，验证写回失败后可重试，成功后只回收一次。 |

报告注明环境为 **WSL Ubuntu、课程 GCC 15.1.0、QEMU 4.1.1、OpenSBI v0.4**。运行使用临时副本，其中修正了 `kmalloc` 的指针类型和 `sys_fork` 的用户栈传参。`init check memory pass.` 对应本轮用例的空闲页基线检查，当前 `kallocated()` 恒返零。

本轮整核尚未覆盖跨页写回中后页失败、整核内存耗尽、写入可执行页后的实际取指，以及其他 Sv39 实现对非叶 `PTE_U` 的兼容性。第 9 批可以收尾，第 10 批 GDB 调试单独进行。

</details>

<a id="b-stage-gdb"></a>

### 第 10 批　双 GDB 跟踪 waitpid

<a id="b-round-44"></a>

<details>
<summary>第 44 条 · 第 10 批：开始跟踪一次 waitpid</summary>

**张祎然**

继续第10批

**助手（进度）**

第 10 批以成员 B 的 `waitpid` 为调试目标。我先核对当前项目的 GDB 启动规则和用户 ELF 命名，再用第 9 批留下的 `waitretry` 镜像开始手动调试。

**助手回复**

第 10 批用刚跑通的 `waitretry` 做双 GDB 调试。以第二次 `waitpid` 为主线，观察用户态传参、`ecall` 进入内核、退出码写回，以及 `sret` 返回用户态。

## 第 1 组 · 确认调试工具和符号文件

- **本步目标** 确认当前内核镜像选中的是 `waitretry`，并核对用于调试 uCore 和 QEMU 的两套 GDB。
- **执行位置** WSL Ubuntu 终端，第 9 批留下的临时构建目录。
- **命令**

  ```bash
  cd /tmp/lab5-hello.8frX0X
  pwd
  ls -lh bin/kernel bin/ucore.img obj/__user_waitretry.out
  /home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf-nm -u obj/kern/process/proc.o | grep -E '_binary_.*_out_(start|size)$'
  /home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf-gdb --version | head -n 1
  gdb --version | head -n 1
  file /home/zhangyiran/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64
  ```

- **发回内容** 请发回完整输出。重点确认 `nm` 中的 `start` 和 `size` 都对应 `waitretry`，以及 `file` 是否显示 QEMU 带有 `debug_info`。这决定下一组用哪份 QEMU 可执行文件进行宿主调试。

</details>

<a id="b-round-45"></a>

<details>
<summary>第 45 条 · 检查 waitretry 镜像及 GDB 工具</summary>

**张祎然**

> **截图说明**　终端列出内核镜像、waitretry 用户 ELF 和对应符号，显示两套 GDB 的版本与安装版 QEMU 的符号状态。

**助手（进度）**

镜像和符号文件都对应 `waitretry`，两套 GDB 也都在。截图显示安装版 QEMU 已被剥离符号。我会核对 QEMU 4.1.1 源码中的异常入口名称，再让你检查编译目录里的可执行文件是否保留了调试信息。

**助手回复**

`proc.o` 的两个嵌入符号都指向 `waitretry`，内核镜像和用户 ELF 已对上。RISC-V GDB 和宿主 GDB 均可用。安装版 QEMU 显示 `stripped`，下一步检查编译目录里的 QEMU 4.1.1。

## 第 2 组 · 确认 QEMU 宿主调试符号

- **本步目标** 确认可用的 QEMU 4.1.1 带有调试信息，能定位处理 `ecall` 陷入的 `riscv_cpu_do_interrupt` 和处理返回的 `helper_sret`。
- **执行位置** 当前 WSL Ubuntu 终端，保持在临时构建目录。
- **命令**

  ```bash
  lab5_qemu_dbg=/home/zhangyiran/lab1-tools/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64
  "$lab5_qemu_dbg" --version | head -n 1
  file "$lab5_qemu_dbg"
  readelf -SW "$lab5_qemu_dbg" | grep -E '\.(debug_info|zdebug_info|symtab)'
  nm -an "$lab5_qemu_dbg" | grep -E ' [Tt] (riscv_cpu_do_interrupt|helper_sret)$'
  ls -l /home/zhangyiran/lab1-tools/qemu-4.1.1-install/share/qemu/opensbi-riscv64-virt-fw_jump.bin
  ```

- **发回内容** 请发回版本、调试段和那两个函数符号的输出。若路径不存在、符号缺失或固件找不到，请附上原始报错。

</details>

<a id="b-round-46"></a>

<details>
<summary>第 46 条 · 确认 QEMU 调试符号和固件</summary>

**张祎然**

> **截图说明**　构建目录中的 QEMU 4.1.1 带有调试信息，可找到 riscv_cpu_do_interrupt 和 helper_sret，固件文件也已找到。

**助手回复**

编译版 **QEMU 4.1.1** 保留了 `.debug_info` 和 `.symtab`，也能找到 `riscv_cpu_do_interrupt` 和 `helper_sret`。它与第 9 批用的安装版 Build ID 一致，固件文件也已确认。

## 第 3 组 · 连接两套 GDB

- **本步目标** 用宿主 GDB 启动 QEMU，再用 RISC-V GDB 连接暂停的虚拟机，确认 `waitpid` 和 `do_wait` 的符号都能解析。
- **执行位置** 两个 WSL Ubuntu 终端，均进入 `/tmp/lab5-hello.8frX0X`。

**终端 A · 宿主 GDB**

```bash
cd /tmp/lab5-hello.8frX0X
gdb -q --args /home/zhangyiran/lab1-tools/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64 \
  -machine virt -nographic -monitor none -serial file:gdb-waitretry-serial.log \
  -bios /home/zhangyiran/lab1-tools/qemu-4.1.1-install/share/qemu/opensbi-riscv64-virt-fw_jump.bin \
  -device loader,file=bin/ucore.img,addr=0x80200000 \
  -gdb tcp:127.0.0.1:1234 -S
```

出现 `(gdb)` 后输入。`-S` 会让虚拟 CPU 停在启动位置，等待终端 B 连接。

```gdb
set pagination off
run
```

**终端 B · RISC-V GDB**

```bash
cd /tmp/lab5-hello.8frX0X
/home/zhangyiran/riscv-elf-toolchains/bin/riscv64-unknown-elf-gdb -q bin/kernel
```

出现 `(gdb)` 后输入。

```gdb
set pagination off
set confirm off
target remote 127.0.0.1:1234
info registers pc
add-symbol-file obj/__user_waitretry.out
info address waitpid
info address do_wait
```

- **发回内容** 请发回终端 B 的连接结果、`pc` 和两个符号地址。若终端 A 报端口或固件错误，请把原文一并发回。两个终端保持打开，虚拟机停在当前 PC。

</details>

<a id="b-round-47"></a>

<details>
<summary>第 47 条 · 连接宿主与客体 GDB，加载用户符号</summary>

**张祎然**

> **截图说明**　左侧由宿主 GDB 启动 QEMU，右侧 RISC-V GDB 连到复位地址 0x1000，加载了 waitpid 和 do_wait 的符号。

**助手回复**

两套 GDB 已连通，虚拟 CPU 停在复位地址 `0x1000`。用户态 `waitpid` 和内核的 `do_wait` 符号也都已加载。

## 第 4 组 · 停在第二次 `waitpid` 入口

- **本步目标** 捕获 `waitretry` 中使用合法结果指针的那次调用，记录 PID、目标地址和写回前的值。
- **执行位置** 只在终端 B 的 RISC-V GDB 中输入。终端 A 保持运行。
- **命令**

  ```gdb
  thbreak *waitpid if $a0 == 3 && $a1 != 0x7ff80000 && $a1 != 0
  continue
  info registers pc a0 a1 sp
  set $wait_store = $a1
  x/wd $wait_store
  disassemble /r waitpid
  ```

  在 `waitpid` 的 C 函数入口，`a0` 是子进程 PID，`a1` 是退出码指针。断点条件排除了第一次的未映射地址，以及第三次的空指针。

- **发回内容** 请发回断点命中提示、寄存器、`x/wd` 和反汇编。停在这个断点。若 `continue` 一直没有停住，在终端 B 按 `Ctrl+C` 后发回当前输出。

</details>

<a id="b-round-48"></a>

<details>
<summary>第 48 条 · 停在第二次 waitpid 入口</summary>

**张祎然**

> **截图说明**　右侧停在 waitpid 入口，PID 为 3，退出码指针为 0x7fffffdc，该地址的初值是 0。

**助手（进度）**

右侧已经停在第二次 `waitpid()`。子进程 PID 是 3，结果地址 `0x7fffffdc` 当前值为 0。我先核对用户态封装的传参顺序，再引导你走到 `ecall` 前。

**助手回复**

已确认停在第二次 `waitpid()`。结果地址 `0x7fffffdc` 的初值是 `0`，当前指令会跳到用户态的 `sys_wait`，地址是 `0x8000fc`。

## 第 5 组 · 定位 `ecall` 指令

- **本步目标** 进入用户态 `sys_wait`，从实际反汇编中找到 `ecall` 的地址。
- **执行位置** 终端 B 的 RISC-V GDB。
- **命令**

  ```gdb
  si
  info registers pc a0 a1 a2
  disassemble /r $pc
  ```

  第一条 `si` 只执行截图中的跳转。封装在 `ecall` 前会将 `a0` 设为系统调用号 `SYS_wait`（3），将子进程 PID 放入 `a1`，将退出码指针放入 `a2`。[传参实现](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/user/libs/syscall.c:7>)

- **发回内容** 请发回 `pc` 和完整反汇编，尤其是 `ecall` 所在行。停在 `sys_wait` 入口，下一步按实际地址设置断点。

</details>

<a id="b-round-49"></a>

<details>
<summary>第 49 条 · 反汇编用户库的 sys_wait</summary>

**张祎然**

> **截图说明**　右侧反汇编 sys_wait，ecall 位于 0x800108，下一条指令位于 0x80010c。

**助手（进度）**

反汇编确认 `ecall` 在 `0x800108`，返回地址是 `0x80010c`。截图里的 `a2=-6` 还会被入口的 `mv a2,a1` 覆盖。我先核对 QEMU 4.1.1 的异常状态结构，给你设置只匹配这次调用的宿主断点。

**助手回复**

反汇编确认 `ecall` 位于 `0x800108`，下一条指令在 `0x80010c`。入口的 `mv a2,a1` 会把结果地址 `0x7fffffdc` 放入 `a2`。

## 第 6 组 · 在 `ecall` 前停住并设置宿主断点

- **本步目标** 记录实际传给内核的三个寄存器，并让宿主 GDB 只捕获这一次 `waitpid` 陷入。

**终端 B · RISC-V GDB**

```gdb
thbreak *0x800108
continue
x/i $pc
info registers pc a0 a1 a2
```

预期当前指令是 `ecall`，`a0=3` 是系统调用号，`a1=3` 是子进程 PID，`a2=0x7fffffdc` 是写回地址。

**终端 A · 宿主 GDB**

等终端 B 停在 `ecall` 后，在终端 A 按 `Ctrl+C`。出现 `(gdb)` 后输入。

```gdb
tbreak *riscv_cpu_do_interrupt if ((CPUState *)$rdi)->exception_index == 8 && ((RISCVCPU *)$rdi)->env.pc == 0x800108
info breakpoints
continue
```

这里的 `$rdi` 是 x86-64 宿主传给 QEMU 函数的首个参数。条件匹配异常原因 8 和虚拟 CPU 的指令地址 `0x800108`。

- **发回内容** 请发回终端 B 的 `ecall` 和寄存器截图，以及终端 A 的断点设置结果。终端 B 保持停在 `0x800108`，下一组再执行这条指令。

</details>

<a id="b-round-50"></a>

<details>
<summary>第 50 条 · 核对 ecall 前的寄存器和宿主断点</summary>

**张祎然**

> **截图说明**　右侧停在 ecall 前，a0、a1、a2 分别为 3、3、0x7fffffdc。左侧列出 QEMU 异常处理函数上的两个断点。

**助手回复**

终端 B 已停在 `0x800108` 的 `ecall` 前。实际参数是 `a0=3`（`SYS_wait`）、`a1=3`（子进程 PID）、`a2=0x7fffffdc`（退出码地址）。终端 A 有两个重叠断点，其中 1 号少了 PC 比较，保留条件完整的 2 号即可。

## 第 7 组 · 观察 QEMU 将 `ecall` 从 U 态送入 S 态

**终端 A · 宿主 GDB**

按 `Ctrl+C`，等 `(gdb)` 出现后输入。

```gdb
delete 1
info breakpoints
continue
```

**终端 B · RISC-V GDB**

单步执行 `ecall`。右侧会等待左侧处理宿主断点。

```gdb
si
```

**终端 A · 命中断点后**

先记录陷入前的异常编号、特权级、PC 和异常向量地址，再用 `finish` 执行完 QEMU 的异常处理函数。

```gdb
set $wait_cpu = (RISCVCPU *)$rdi
p/d ((CPUState *)$rdi)->exception_index
p/d $wait_cpu->env.priv
p/x $wait_cpu->env.pc
p/x $wait_cpu->env.stvec
finish
p/d $wait_cpu->env.priv
p/x $wait_cpu->env.scause
p/x $wait_cpu->env.sepc
p/x $wait_cpu->env.pc
```

- **发回内容** 请发回终端 A 从命中断点到最后一个 `pc` 的输出。预期 `priv` 从 `0`（U 态）变为 `1`（S 态），`scause=0x8`，`sepc=0x800108`，新 `pc` 等于异常向量入口。终端 A 保持在 `finish` 后的停点。

</details>

<a id="b-round-51"></a>

<details>
<summary>第 51 条 · 跟踪 QEMU 交付用户态异常</summary>

**张祎然**

> **截图说明**
>
> 1. 左侧记录 QEMU 处理异常前后的 priv、scause、sepc 和 pc，特权级从 0 变为 1。
> 2. 右侧输入 `si`，在宿主 QEMU 暂停期间等候单步完成。

**助手回复**

宿主 GDB 已记录完整的陷入变化。QEMU 将特权级从 `0`（U 态）切到 `1`（S 态），写入 `scause=0x8`、`sepc=0x800108`，并将 PC 切到 `stvec=0xffffffffc0200df8`。右侧 `si` 正在等待左侧恢复 QEMU。

## 第 8 组 · 观察内核取参与退出码写回

**终端 A · 宿主 GDB**

```gdb
continue
```

**终端 B · RISC-V GDB**

等右侧重新出现 `(gdb)` 后，先确认当前指令。

```gdb
x/i $pc
```

看到内核异常入口附近的地址后，捕获本次 `do_wait`。

```gdb
thbreak *do_wait if $a0 == 3 && $a1 == $wait_store
continue
info registers pc a0 a1
p/d current->pid
p/x current->tf->cause
p/x current->tf->epc
```

这里预期当前进程是 PID 2，等待的孩子是 PID 3。`trapframe` 中的 `epc` 应为 `0x80010c`，因为内核在分发系统调用前将它加了 4。

**继续在终端 B 观察写回**

```gdb
thbreak *copy_to_user if $a1 == $wait_store && $a3 == 4
continue
info registers a1 a2 a3
x/wd $a2
x/wd $wait_store
finish
p/d $a0
x/wd $wait_store
```

- **发回内容** 请发回 `do_wait` 处的 `cause`、`epc`，以及 `copy_to_user` 前后的内存值。预期源是 `-66436`，目标从 `0` 变为 `-66436`，复制接口返回 `1`。停在 `finish` 返回的 `do_wait` 中。若最初的 `x/i $pc` 已显示用户地址，请先发回该行。

</details>

<a id="b-round-52"></a>

<details>
<summary>第 52 条 · 观察 do_wait 和退出码写回</summary>

**张祎然**

> **截图说明**
>
> 1. 右侧命中 do_wait 和 copy_to_user，比较同一目标地址，4 字节退出码从 0 变为 -66436。
> 2. 左侧宿主 GDB 已执行 `continue`，等待后续断点。

**助手（进度）**

右侧已经看到内核把四字节退出码 `-66436` 写入 `0x7fffffdc`，`copy_to_user()` 返回了 `1`。我会核对异常返回的汇编入口，下一组在恢复寄存器前记录 `do_wait()` 的返回值和保存帧。

**助手回复**

`do_wait()` 收到了 PID 3 和结果地址 `0x7fffffdc`。内核保存帧中的 `epc` 已从 `0x800108` 推进到 `0x80010c`。`copy_to_user()` 返回 `1`，并把目标值从 `0` 改成 `-66436`。

## 第 9 组 · 核对回收和异常返回现场

- **本步目标** 观察子进程摘链、`do_wait()` 返回，以及返回用户态前保存的 PC 和 `a0`。
- **执行位置** 终端 B 的 RISC-V GDB。终端 A 保持运行。

先记录写回完成时的子进程状态，再让 `do_wait()` 执行完毕。

```gdb
p/d current->cptr->pid
p current->cptr->state
finish
p/d (int)$a0
p/x current->cptr
```

预期回收前子进程是 PID 3、状态为 `PROC_ZOMBIE`。返回值应为 `0`，父进程子链应为空。

接着停在 `__trapret` 入口。此时 `sp` 指向待恢复的异常帧。

```gdb
thbreak *__trapret if current->pid == 2 && ((struct trapframe *)$sp)->epc == 0x80010c
continue
set $wait_tf = (struct trapframe *)$sp
p/x $wait_tf->epc
p/d (int)$wait_tf->gpr.a0
p/d (($wait_tf->status >> 8) & 1)
x/i ((char *)&forkrets - 4)
```

最后一行应显示 `sret`。它紧邻 `forkrets`，长度为 4 字节。确认后停到这条指令前。[异常返回汇编](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trapentry.S:137>)

```gdb
thbreak *((char *)&forkrets - 4)
continue
x/i $pc
info registers a0 sp
```

- **发回内容** 请发回子进程回收前后的结果、保存帧中的 `epc`、`a0` 和 `SPP`，以及最后的 `sret` 指令行。虚拟 CPU 保持停在 `sret` 前。

</details>

<a id="b-round-53"></a>

<details>
<summary>第 53 条 · 检查僵尸进程摘链和 trap 返回</summary>

**张祎然**

> **截图说明**　右侧先看到 PID 3 为 PROC_ZOMBIE，随后子进程指针清空；执行到 sret 前，a0 已恢复为 0。

**助手（进度）**

来宾已经停在 `sret`。我核对一下 QEMU 4.1.1 的 `helper_sret`，确认宿主 GDB 应该查看哪些值。

**助手回复**

截图确认 PID 3 在写回退出码后仍是 `PROC_ZOMBIE`，随后被 `do_wait` 回收，`current->cptr` 变为 `0x0`。第一次 `finish` 停在 `return 0` 所在行，当时的 `a0` 还是中间值。到 `__trapret` 时，保存的 `a0` 已是 `0`，执行 `sret` 前恢复出的 `a0` 也是 `0`。

### 第 10 批第 10 组 · 跟踪 `sret` 返回用户态

**1. 左侧宿主 GDB** 按 `Ctrl+C`，等 `(gdb)` 出现后设置断点。

```gdb
tbreak *helper_sret if ((CPURISCVState *)$rdi)->sepc == 0x80010c && ((CPURISCVState *)$rdi)->priv == 1
continue
```

**2. 右侧 RISC-V GDB** 现在停在 `sret`。在用户态返回地址设断点，再继续运行。

```gdb
thbreak *0x80010c
continue
```

**3. 左侧命中 `helper_sret` 后**，读取执行前后的特权级和宿主函数的返回值。

```gdb
set $wait_env = (CPURISCVState *)$rdi
p/d $wait_env->priv
p/x $wait_env->sepc
p/d (($wait_env->mstatus >> 8) & 1)
finish
p/d $wait_env->priv
p/x $rax
```

预期 `priv` 从 `1`（S 态）变成 `0`（U 态），`SPP=0`，宿主 `$rax=0x80010c`，即 `helper_sret` 返回的来宾 PC。截下这段输出后，在左侧输入 `continue`。 [QEMU 4.1.1 的 `helper_sret` 实现](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/op_helper.c#L69-L94)

**4. 右侧命中返回地址后**，确认用户态看到的结果。

```gdb
x/i $pc
info registers pc a0 sp
x/wd $wait_store
```

预期 PC 停在 `0x80010c` 的 `sext.w a0,a0`，`a0=0` 表示 `waitpid` 成功，`*$wait_store=-66436` 是回写的子进程退出码。右侧保留在这个断点，把两边的输出发来。

</details>

<a id="b-round-54"></a>

<details>
<summary>第 54 条 · 区分两个窗口中的地址与操作</summary>

**张祎然**

右侧哪有命中缓存地址，在左边还是右边输入捏能说清楚吗

> **截图说明**　左侧 `finish` 后停在 QEMU 的 `code_gen_buffer`，`rax` 为 `0x80010c`。右侧已设置用户地址断点并显示 `Continuing.`。

**助手回复**

**现在先在左边输入 `continue`。** 左边的宿主 GDB 执行 `finish` 后暂停了 QEMU。右边已经设好 `0x80010c` 的 7 号断点，目前正在等待。

**左边输入**

```gdb
continue
```

**然后看右边**。等右边显示 `Temporary breakpoint 7` 并重新出现 `(gdb)`，再在**右边**输入：

```gdb
x/i $pc
info registers pc a0 sp
x/wd $wait_store
```

预期右边显示 `pc=0x80010c`、`a0=0`，以及写回的退出码 `-66436`。

</details>

<a id="b-round-55"></a>

<details>
<summary>第 55 条 · 确认返回用户态的 PC 和退出码</summary>

**张祎然**

> **截图说明**　左侧继续执行 QEMU，右侧命中用户地址 0x80010c，a0 为 0，退出码缓冲区内为 -66436。

**助手（进度）**

右侧已经命中 `0x80010c`，读到了 `a0=0` 和退出码 `-66436`。我核对一下测试结束后的断点位置，方便保留最后的串口输出。

**助手回复**

`waitpid` 的双 GDB 跟踪已完成。左边看到 `helper_sret` 将特权级从 S 态切到 U 态，右边在 `0x80010c` 命中，确认 `a0=0`，用户栈里写回了退出码 `-66436`。

### 第 10 批收尾 · 核对串口日志

**下面两步都在右边输入。左边保持 `Continuing.`。**

**1. 右边**设断点并继续，让测试跑完后停在内核监视器入口。这个入口在 `init check memory pass.` 之后。 [初始化代码](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:522>)

```gdb
thbreak *kmonitor
continue
```

**2. 等右边命中 `kmonitor` 并重新出现 `(gdb)`**，还在右边输入下面这条，查看本次运行的串口日志。 [GDB 的 `shell` 命令](https://sourceware.org/gdb/current/onlinedocs/gdb.html/Shell-Commands.html)

```gdb
shell grep -aE 'retry (first|second|reaped)|waitretry pass|init check memory pass' /tmp/lab5-hello.8frX0X/gdb-waitretry-serial.log
```

预期三次等待依次输出 `ret=-6`、`ret=0 code=-66436`、`ret=-2`，随后是 `waitretry pass.` 和 `init check memory pass.`。右边保持停在这里，把这段输出发来。

</details>

<a id="b-round-56"></a>

<details>
<summary>第 56 条 · 在 kmonitor 核对本次调试的串口输出</summary>

**张祎然**

> **截图说明**　右侧命中 `kmonitor`，串口日志列出三次等待的返回值，以及 `waitretry pass.` 和 `init check memory pass.`。

**助手（进度）**

串口日志里的三次等待都符合预期，第 10 批的运行验证已通过。我把双 GDB 的观测点和 QEMU 4.1.1 源码对齐，方便你写报告。

**助手回复**

**第 10 批验证通过。** 同一个 PID 3 的首次 `waitpid` 因退出码写回失败返回 `-6`（`-E_FAULT`）。第二次返回 `0`，写回 `-66436` 并回收子进程。第三次返回 `-2`（`-E_BAD_PROC`），确认该子进程已被回收。串口同时输出了 `waitretry pass.` 和 `init check memory pass.`。 [退出码写回与回收代码](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/process/proc.c:424>)

**退出这次调试，先左后右。**

1. **左边**按 `Ctrl+C`。等左边出现 `(gdb)`，输入 `quit`。如果询问 `Quit anyway?`，输入 `y`，结束本次 QEMU。
2. **右边**等左边回到 Shell 后，在右边的 `(gdb)` 输入 `quit`。

### 报告可用的观测记录

- **进入内核**。用户态在 `0x800108` 执行 `ecall`。宿主观察到 `scause=8`、`sepc=0x800108` 和 U 态到 S 态的切换。uCore 把 trapframe 中的 `epc` 加 4，为返回用户态准备好 `0x80010c`。 [uCore 异常处理](<D:/HuaweiMoveData/Users/zhangyiran/Desktop/lab5/code/kern/trap/trap.c:180>)
- **写回并返回**。`copy_to_user` 把 4 字节退出码写到 `0x7fffffdc`。宿主 `helper_sret` 将特权级从 `1` 切到 `0`，来宾随后在 `0x80010c` 命中断点，读到 `a0=0`，用户栈上的退出码为 `-66436`。 [QEMU 4.1.1 的 `helper_sret`](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/op_helper.c#L69-L94)
- **与 Lab 2 对照**。本次 `finish` 从 `helper_sret` 回到 `code_gen_buffer`，观察到了 TCG 生成的宿主代码调用辅助函数。Lab 2 跟踪的是来宾访存的地址转换，软 TLB 未命中时由 `riscv_cpu_tlb_fill` 调用 `get_physical_address` 解析 VA 到 PA。 [指令翻译源码](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/insn_trans/trans_privileged.inc.c#L21-L51) · [TLB 填充源码](https://github.com/qemu/qemu/blob/v4.1.1/target/riscv/cpu_helper.c#L435-L451)

双 GDB 跟踪选的是 `waitretry` 的第二次等待。验证使用了包含 `kmalloc` 指针类型修正和 `sys_fork` 用户栈参数修正的 WSL 临时副本，串口日志位于 `/tmp/lab5-hello.8frX0X/gdb-waitretry-serial.log`。

</details>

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
