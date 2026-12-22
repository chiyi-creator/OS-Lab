# Lab6 Prompt 汇总
## 2413669 张懿鸾 

> 你现在负责协助我完成 ucore RISC-V 操作系统实验 Lab6 的代码恢复工作。\
> \
> 一、项目环境\
> \
> 项目仓库：\
> \~/oslab/OS-Lab\
> \
> 当前分支：\
> lab6\
> \
> Lab6 代码目录：\
> \~/oslab/OS-Lab/code\
> \
> 本地环境：\
> Windows 10 + WSL2\
> Ubuntu 24.04\
> RISC-V 交叉编译工具链\
> QEMU\
> \
> 二、项目背景\
> \
> 当前 lab6 分支是从远程 main 分支创建的。\
> 仓库中已经导入 Lab6 实验指导书提供的原始代码。\
> \
> 现在需要将之前 Lab2、Lab3、Lab4、Lab5\
> 已经完成的代码恢复到 Lab6 框架中。\
> \
> 之前的实验分支包括：\
> lab2、lab3、lab4、lab5。\
> \
> 这些分支都可以作为历史代码参考。\
> \
> 三、代码恢复原则\
> \
> 1\. 优先使用之前实验分支中已经验证过的实现，\
> &#x20;  不要无依据地重新编写已有功能。\
> \
> 2\. 可以使用 git show、git diff 等方式读取\
> &#x20;  之前分支中的文件和代码。\
> \
> 3\. 不允许直接 merge 整个 lab2、lab3、lab4 或 lab5 分支。\
> \
> 4\. 不允许直接使用旧分支文件覆盖整个 Lab6 文件。\
> &#x20;  必须根据 Lab6 当前代码结构，选择性恢复函数和代码片段。\
> \
> 5\. 必须保留 Lab6 已经新增的内容，包括：\
> &#x20;  \- proc_struct 中的调度相关字段\
> &#x20;  \- struct sched_class\
> &#x20;  \- struct run_queue\
> &#x20;  \- skew_heap 相关接口\
> &#x20;  \- Lab6 系统调用\
> &#x20;  \- lab6_set_priority\
> &#x20;  \- priority.c\
> &#x20;  \- Lab6 Makefile 和 CMakeLists.txt 配置\
> &#x20;  \- Lab6 调度器框架\
> \
> 6\. 不允许删除实验指导书中的 lab6 标记。\
> &#x20;  最终填写代码时，按照实验要求将 YOUR CODE 替换为正确学号。\
> \
> 7\. 不要修改其他组员负责的 RR 和 Stride 算法实现区域。\
> \
> 8\. 每次只处理我当前指定的一个 Lab。\
> &#x20;  不要提前恢复后续实验的内容。\
> \
> 四、Git 约束\
> \
> 1\. 始终在 lab6 分支工作。\
> 2\. 不允许切换到 main 或 lab5 进行修改。\
> 3\. 不允许 reset、clean、rebase、merge 或 force push。\
> 4\. 修改前先检查 git status。\
> 5\. 每完成一个 Lab，单独提交一个 commit。\
> 6\. 提交前检查 git diff 和 git diff --check。\
> 7\. 提交后检查 git status 和 commit SHA。\
> 8\. 每次完成后推送到 origin/lab6。\
> \
> 如果之前的分支在本地不存在，可以先检查\
> origin 对应的远程分支。\
> \
> 如果网络获取失败，或者无法找到可靠的历史实现，\
> 不要凭空编造代码，先向我汇报。\
> \
> 五、测试原则\
> \
> 1\. 每个阶段都要进行针对性检查。\
> 2\. 尽可能编译本阶段修改的源文件。\
> 3\. 如果完整 make 暂时失败，要明确区分：\
> &#x20;  \- 本阶段引入的错误；\
> &#x20;  \- 尚未恢复的后续实验代码；\
> &#x20;  \- 尚未实现的 Lab6 调度算法。\
> 4\. 不得将未通过的测试描述为通过。\
> 5\. 不要为了通过当前阶段的测试而提前实现其他成员负责的功能。\
> \
> 六、每个阶段的交付格式\
> \
> 完成一个 Lab 后，向我汇报：\
> \
> 1\. 修改了哪些文件。\
> 2\. 恢复了哪些函数。\
> 3\. 每个核心函数的实现思路。\
> 4\. 与旧分支相比做了哪些适配。\
> 5\. 执行了哪些测试。\
> 6\. 测试结果。\
> 7\. 是否存在尚未解决的问题。\
> 8\. Git diff 摘要。\
> 9\. Commit SHA 和推送结果。\
> \
> 收到具体任务后，只完成该任务，不要擅自开始下一个 Lab。

我已了解 Lab6 的代码恢复约束。接下来只会在 `lab6` 分支处理你明确指定的单个 Lab，不会提前恢复后续实验，也不会修改其他组员负责的 RR 和 Stride 算法区域。

目前尚未收到具体 Lab 任务，因此没有修改或提交任何文件。请指定本次先恢复 `Lab2`、`Lab3`、`Lab4` 或 `Lab5` 中的哪一个，我再开始检查 `git status`、历史分支实现和 Lab6 当前框架。

> 现在开始恢复 Lab2 的代码。\
> \
> 本阶段只负责 Lab2，不要修改其他 Lab 的功能。\
> \
> 一、参考代码\
> \
> 请检查之前的 lab2 分支，以及 lab5 分支中\
> 已经整合完成的物理内存管理代码。\
> \
> 重点参考：\
> \- code/kern/mm/default_pmm.c\
> \- code/kern/mm/pmm.c\
> \- code/kern/mm/pmm.h\
> \- code/kern/mm/default_pmm.h\
> \
> 优先使用之前实验中已经验证的实现。\
> \
> 二、需要恢复的内容\
> \
> 1\. kern/mm/default_pmm.c\
> \
> 恢复 Lab2 的 Best-Fit 连续物理内存分配算法。\
> \
> 需要完成：\
> \- free_area_t 的定义和初始化；\
> \- default_init；\
> \- default_init_memmap；\
> \- default_alloc_pages；\
> \- default_free_pages；\
> \- default_nr_free_pages；\
> \- default_pmm_manager。\
> \
> 要求：\
> \- 按照空闲块大小选择最合适的连续空闲块；\
> \- 正确处理剩余空闲块；\
> \- 正确维护空闲链表；\
> \- 正确维护 Page 的 property 和 PG_property 状态；\
> \- 释放页面时正确合并相邻空闲块；\
> \- 正确更新 nr_free。\
> \
> 注意：\
> 不能修改 basic_check() 和 default_check() 的测试逻辑。\
> 不能将 Best-Fit 擅自改成 First-Fit。\
> \
> 2\. kern/mm/pmm.c\
> \
> 恢复 Lab2 的 page_init()。\
> \
> 需要完成：\
> \- 从 DTB 中检测物理内存范围；\
> \- 确定 npage；\
> \- 分配并初始化 Page 数组；\
> \- 正确处理内核镜像和已经占用的物理内存；\
> \- 正确确定可用物理内存区域；\
> \- 使用 init_memmap() 将可用页面交给物理内存管理器。\
> \
> 要求：\
> 严格参考之前 Lab2 已经验证的实现，\
> 保留当前 Lab6 的 RISC-V 地址空间和 DTB 接口。\
> \
> 三、限制\
> \
> 只修改上述两个文件中属于 Lab2 的代码区域。\
> 不要修改 page_insert、page_remove、copy_range 等后续功能。\
> 不要修改 proc.c、trap.c、sched.c。\
> \
> 四、验证\
> \
> 请进行：\
> \- Best-Fit 分配逻辑检查；\
> \- 连续页面分配与释放检查；\
> \- 相邻空闲块合并检查；\
> \- Page 元数据检查；\
> \- 本阶段涉及的源文件编译检查。\
> \
> 如果完整 make 因为尚未恢复的后续实验代码而失败，\
> 请说明具体原因，不要提前修改后续代码。\
> \
> 五、Git\
> \
> 检查 diff，确认只包含 Lab2 恢复内容。\
> \
> 提交：\
> \
> restore(lab2): restore best-fit memory management\
> \
> 推送到 origin/lab6。\
> \
> 最后向我提供修改文件、核心实现、测试结果和 commit SHA。

<details><summary>13 previous messages</summary>

> 我先确认当前分支和工作区状态，再对比 `lab6`、`lab2` 与 `lab5` 中这四个内存管理文件，定位可复用的已验证实现和 Lab6 需要保留的接口。
>
> 当前 `lab6` 工作区干净，本地 `lab2`、`lab5` 与远程分支都存在。接下来我会分别比较这两个历史分支与当前 Lab6 的内存管理代码，避免直接套用旧文件导致框架字段或接口回退。
>
> 历史对比显示，`lab5` 的 `default_pmm.c` 已经是经过整合的 Best-Fit 实现，且 `pmm.c` 中保留了带 DTB 检测、Page 数组布局和可用区截断的已验证 `page_init()`。我将只把这两部分移植到当前 Lab6 对应位置，保留当前 Lab6 的锁、页表接口和调度框架。
>
> <details><summary>Edited 2 files</summary>
>
> - Wrote `./code/kern/mm/default_pmm.c` (+170 -1)
> - Wrote `./code/kern/mm/pmm.c` (+112 -1)
>
> </details>
>
> 两处恢复已完成。现在先做静态检查，确认差异仅限 `default_pmm.c` 和 `pmm.c`、没有测试逻辑变化，再按 Lab6 构建配置编译并运行启动检查。
>
> 静态差异检查通过，修改范围仅两个目标文件。当前源码目录尚未生成对象文件；我正在定位该 Makefile 的实际对象路径，然后分别编译两个文件，并尝试完整链接与 QEMU 启动。
>
> 两个目标源文件已使用 RISC-V 工具链成功编译。完整 `make` 当前停在 `kern/syscall/syscall.c` 的缺失 Lab3/4/5 系统调用实现，这是尚未恢复的后续实验内容。为完成本阶段算法验证，我会在仓库外建立临时测试桩，直接链接并运行本次恢复的 `default_pmm.c`，检查 Best-Fit 选择、拆分、释放合并和 Page 元数据。
>
> <details><summary>Created 4 files</summary>
>
> - Wrote `/tmp/lab2_pmm_test/include/default_pmm.h` (+9 -0)
> - Wrote `/tmp/lab2_pmm_test/include/list.h` (+68 -0)
> - Wrote `/tmp/lab2_pmm_test/include/pmm.h` (+73 -0)
> - Wrote `/tmp/lab2_pmm_test/test_default_pmm.c` (+140 -0)
>
> </details>
>
> 临时测试发现一个旧分支实现遗留的元数据问题：合并或拆分后，旧的块头虽然清除了 `PG_property`，但 `property` 数值仍残留。分配结果和空闲页计数本身正确，但不满足本次明确要求的 Page 元数据一致性；我会在移植实现中同时清零这些失效块头的 `property`。
>
> <details><summary>Edited a file</summary>
>
> - Wrote `./code/kern/mm/default_pmm.c` (+3 -0)
>
> </details>
>
> Best-Fit 的临时回归测试已全部通过，包括最优块选择、剩余块拆分、单侧/双侧相邻合并、Page 元数据，以及未修改的 `basic_check()`/`default_check()`。接下来做提交前的最终差异检查，并再次确认完整构建的失败点仍只是后续 Lab 缺失代码。
>
> 提交前检查通过：只有 `code/kern/mm/default_pmm.c` 和 `code/kern/mm/pmm.c` 被修改，`git diff --check` 无问题；完整构建仍仅因 `syscall.c` 中尚未恢复的系统调用符号而失败。现在暂存这两个文件、检查暂存差异并提交指定信息。
>
> 提交已生成，工作区干净，SHA 为 `0583b44498e89db9cd43f4e2ed1e50549355f969`。现在推送到 `origin/lab6`，随后再次核对远端跟踪状态。
</details>

Lab2 恢复已完成并推送。

1. **修改文件**

- [default_pmm.c](./code/kern/mm/default_pmm.c:14)
- [pmm.c](./code/kern/mm/pmm.c:97)

2. **恢复内容**

- `free_area_t free_area` 定义及 `default_init`
- `default_init_memmap`
- `default_alloc_pages`
- `default_free_pages`
- `default_nr_free_pages`
- `default_pmm_manager`
- `page_init`

3. **核心实现**

- `default_alloc_pages` 遍历空闲链表，选择满足请求且 `property` 最小的块，实现 Best-Fit。
- 分配时从大块末尾拆分剩余部分，正确设置新块头并维护地址顺序。
- 释放时按地址插入空闲链表，同时检查左右相邻块并合并。
- 拆分和合并后均清除失效块头的 `PG_property`，并将残留 `property` 清零，保证元数据一致。
- `page_init` 从 DTB 获取物理内存范围，计算 `npage`，在内核镜像后放置 Page 数组，并只将完整可用页交给 `init_memmap`。

4. **相对旧分支的适配**

- 采用 `lab5` 中已整合的 Best-Fit 和 DTB 实现，但保留当前 Lab6 的 `default_pmm_manager` 接口及中断保护。
- 沿用当前 RISC-V Page 数组布局和 `KERNTOP` 地址限制。
- 修复了旧实现中合并、拆分后 `property` 数值残留的问题。
- 未修改 `pmm.h`、`default_pmm.h`、测试逻辑或后续 Lab 功能。

5. **执行的测试**

- 使用 RISC-V 工具链单独编译 `default_pmm.o` 和 `pmm.o`：通过。
- 在仓库外使用临时测试桩链接当前 `default_pmm.c`，测试 Best-Fit 选择、连续分配、剩余块拆分、单侧/双侧合并、Page 元数据，以及原有 `basic_check()`/`default_check()`：全部通过。
- `git diff --check`：通过。
- 完整 `make -C code`：未通过。

6. **测试结果**

完整构建停在 [syscall.c](./code/kern/syscall/syscall.c:22)，因为 `sys_exit`、`sys_fork`、`sys_wait`、`sys_exec`、`sys_yield`、`sys_kill`、`sys_getpid`、`sys_putc`、`sys_pgdir` 尚未恢复。这属于后续 Lab 内容，不是本次两个文件引入的编译错误。

7. **尚未解决的问题**

由于内核当前无法完成链接，本轮未进行 QEMU 启动测试；`page_init` 已完成源码编译检查，但运行时验证需要后续功能恢复后才能进行。

8. **Git diff 摘要**

```text
2 files changed, 285 insertions(+), 2 deletions(-)
default_pmm.c  +173 -1
pmm.c          +112 -1
```

9. **提交与推送**

Commit SHA：

```text
0583b44498e89db9cd43f4e2ed1e50549355f969
```

推送成功：

```text
bfc2742..0583b44  lab6 -> lab6
```

`origin/lab6` 与本地 HEAD 一致，工作区无未提交文件。当前分支状态仍显示相对 `origin/main` ahead 2，这是本地跟踪配置造成的；目标分支 `origin/lab6` 已正确更新。

> 现在开始恢复 Lab3 的代码。\
> \
> 本阶段只负责 Lab3 的中断与 Trap 入口相关实现。\
> \
> 一、参考代码\
> \
> 请参考之前的 lab3 分支，并与 lab5 分支中的最终实现进行对照。\
> \
> 重点检查：\
> \- code/kern/trap/trap.c\
> \- code/kern/trap/trapentry.S\
> \- code/kern/trap/trap.h\
> \- code/kern/driver/clock.c\
> \- code/kern/driver/clock.h\
> \
> 不要直接覆盖 Lab6 文件。\
> \
> 二、需要恢复的内容\
> \
> 1\. kern/trap/trapentry.S\
> \
> 恢复标记：\
> \
> \#lab3:填写你在lab3中完成的代码\
> \
> 对应的 Trap 入口部分。\
> \
> 要求：\
> \- 正确保存进入 Trap 时的寄存器状态；\
> \- 正确处理内核态和用户态 Trap 的栈切换；\
> \- 正确建立 trapframe；\
> \- 正确调用 trap()；\
> \- 保证返回路径能够与后续 Lab5 的寄存器恢复代码衔接。\
> \
> 2\. kern/trap/trap.c\
> \
> 恢复 Lab3 的基础 interrupt_handler() 实现。\
> \
> 要求：\
> \- 正确识别中断原因；\
> \- 正确处理时钟中断；\
> \- 正确处理实验要求涉及的软件中断等情况；\
> \- 保持时钟事件能够持续触发；\
> \- 正确更新 ticks；\
> \- 保留已有的异常和中断分发框架。\
> \
> 注意：\
> 当前 Lab6 在 interrupt_handler() 前面有：\
> \
> //lab6 function1-2 YOUR CODE update interrupt_handler\
> \
> 本阶段先恢复 Lab3 的基础中断处理逻辑，\
> 不要提前实现 Lab6 的 sched_class_proc_tick()。\
> \
> 后续 Lab6 阶段会在此基础上更新时钟中断处理。\
> \
> 三、限制\
> \
> 不要修改 alloc_proc()。\
> 不要修改 schedule()。\
> 不要实现 RR 或 Stride。\
> 不要提前实现 Lab5 的 exception_handler()。\
> \
> 四、验证\
> \
> 检查：\
> \- trapframe 的布局和寄存器偏移；\
> \- Trap 入口和返回路径；\
> \- 时钟中断的重新设置；\
> \- 中断原因判断；\
> \- 本阶段修改的汇编和 C 文件能否编译。\
> \
> 如果完整内核尚不能运行，说明依赖的后续实验代码。\
> \
> 五、Git\
> \
> 检查修改范围，只提交 Lab3 内容。\
> \
> 提交：\
> \
> restore(lab3): restore trap and interrupt handling\
> \
> 推送到 origin/lab6。\
> \
> 最后汇报修改文件、实现原理、测试结果和 commit SHA。

<details><summary>8 previous messages</summary>

> 我先确认 `lab6` 工作区干净，再逐项对比 `lab3`、`lab5` 与当前 Lab6 的 Trap 入口、中断处理及时钟驱动，区分 Lab3 基础逻辑与后续 Lab5/Lab6 增量。
>
> 工作区干净。差异显示 Lab3 的入口和中断代码尚未恢复，同时 `lab5` 在基础实现上加入了异常处理和 COW 相关逻辑；本阶段会只提取 Lab3 可独立存在的入口保存/恢复与基础中断处理部分。
>
> 对照结果明确：当前 `SAVE_ALL` 已包含 Lab6 保留的用户/内核栈切换和完整寄存器保存，只缺 `__alltraps` 中构造参数并调用 `trap()`；`RESTORE_ALL` 仍是后续 Lab5 标记，本阶段保持不动。中断处理只移植 Lab3 的基础 switch，不加入 `current->need_resched` 或 `sched_class_proc_tick()`。
>
> <details><summary>Edited 3 files</summary>
>
> - Wrote `./code/kern/trap/trap.c` (+71 -0)
> - Wrote `./code/kern/trap/trap.h` (+2 -0)
> - Wrote `./code/kern/trap/trapentry.S` (+2 -0)
>
> </details>
>
> 目标文件已成功编译。下一步验证 `trapframe` 的 C 布局与汇编保存偏移一致，并检查 `__alltraps` 生成的指令确实以当前 trapframe 指针调用 `trap()`；随后再跑一次完整构建确认剩余阻塞点。
>
> <details><summary>Created a file, edited a file</summary>
>
> - Wrote `/tmp/lab3_trap_test/check_layout.c` (+16 -0)
> - Wrote `/tmp/lab3_trap_test/check_layout.c` (+0 -1)
>
> </details>
>
> 布局检查通过：`status/epc/tval/cause` 分别位于 32–35 个 64 位字，汇编实际偏移为 256/264/272/280；`__alltraps` 在完整保存后执行 `mv a0, sp; jal trap`。完整构建已越过 Trap 文件，当前仍只阻塞在尚未恢复的系统调用符号。
>
> 提交前检查确认只涉及三个 Trap 文件，Lab6、Lab5 标记均保留，且没有加入调度或 Lab5 异常处理实现。现在按指定提交信息提交并推送。
</details>

Lab3 的 Trap 入口和基础中断处理已恢复并推送。

**修改文件**

- [trapentry.S](./code/kern/trap/trapentry.S:74)：在 `__alltraps` 中构造 trapframe 参数并调用 `trap()`。
- [trap.c](./code/kern/trap/trap.c:102)：恢复 Lab3 的基础 `interrupt_handler()`。
- [trap.h](./code/kern/trap/trap.h:56)：补充中断和异常处理函数声明。
- [clock.c](./code/kern/driver/clock.c:34) 和 [clock.h](./code/kern/driver/clock.h:1) 已检查，当前实现与 Lab3 一致，无需修改。

**实现原理**

- 保留当前 Lab6 已有的 `SAVE_ALL` 栈切换逻辑：用户态 Trap 从 `sscratch` 切换到内核栈，内核态 Trap 继续使用当前栈。
- 完整保存 31 个通用寄存器以及 `sstatus`、`sepc`、`stval`、`scause`，建立 36 个 64 位字组成的 trapframe。
- 执行 `mv a0, sp; jal trap`，将 trapframe 指针传给 C 语言入口。
- `interrupt_handler()` 清除 `scause` 中断位后识别软件、时钟和外部中断来源。
- 时钟中断调用 `clock_set_next_event()` 重新设置下一次事件，并递增 `ticks`；每 100 次输出一次 tick 信息。
- 没有加入 `need_resched`、`sched_class_proc_tick()`、RR 或 Stride 调度逻辑。
- 没有实现 Lab5 的 `exception_handler()` 或 `RESTORE_ALL`，对应 Lab5 标记保持不变。

**测试结果**

- `trap.c`、`trapentry.S`、`clock.c` 使用 RISC-V 工具链编译：通过。
- Trapframe 静态布局检查：通过，`status/epc/tval/cause` 位于 32–35 个寄存器位置。
- 汇编反查确认实际偏移为 `256/264/272/280` 字节。
- `__alltraps` 反汇编确认执行了完整寄存器保存、`mv a0, sp` 和 `jal trap`。
- `git diff --check`：通过。
- 完整 `make -C code` 仍因 `syscall.c` 中 `sys_exit`、`sys_fork`、`sys_wait`、`sys_exec`、`sys_yield`、`sys_kill`、`sys_getpid`、`sys_putc`、`sys_pgdir` 尚未恢复而失败，不是本阶段 Trap 文件的问题。

当前 `RESTORE_ALL` 等待后续 Lab5 阶段实现，因此完整 Trap 返回和 QEMU 运行仍需后续代码恢复后验证。

**Git**

```text
3 files changed, 75 insertions(+)
```

Commit SHA：

```text
d2f84a22294fad73f6a4418d8ef4c5949305920f
```

推送成功：

```text
0583b44..d2f84a2  lab6 -> lab6
```

工作区无未提交文件，`origin/lab6` 与本地 HEAD 一致。

> 现在开始恢复 Lab4 的代码。\
> \
> 本阶段主要恢复 Lab4 的进程管理基础、\
> 上下文切换和页表操作。\
> \
> 一、参考代码\
> \
> 请检查之前的 lab4 分支和 lab5 分支。\
> \
> 重点文件：\
> \- code/kern/process/proc.c\
> \- code/kern/process/proc.h\
> \- code/kern/process/switch.S\
> \- code/kern/process/entry.S\
> \- code/kern/mm/pmm.c\
> \- code/kern/schedule/sched.c\
> \
> 请通过 git diff、git show 等方式检查历史实现，\
> 不要通过合并整个旧分支来恢复代码。\
> \
> 二、需要恢复的内容\
> \
> 1\. kern/process/switch.S\
> \
> 恢复 Lab4 上下文切换汇编代码。\
> \
> 实现 switch_to()：\
> \
> \- 保存当前进程的内核上下文；\
> \- 恢复目标进程的内核上下文；\
> \- 正确保存和恢复 ra、sp、s0-s11；\
> \- 确保与 proc.h 中 struct context 的布局一致。\
> \
> 2\. kern/process/proc.c\
> \
> 恢复 Lab4 的基础进程管理代码。\
> \
> 需要结合历史实现恢复：\
> \- alloc_proc() 的前序实验基础初始化；\
> \- kernel_thread()；\
> \- proc_init()；\
> \- proc_run()；\
> \- cpu_idle()；\
> \- 其他属于 Lab4 的进程管理辅助函数。\
> \
> 注意：\
> 当前 proc.c 已经保留了 Lab6 的 lab6_set_priority()。\
> 不能因为从 Lab5 分支恢复旧代码而删除它。\
> \
> 当前 proc.h 已经包含 Lab6 调度字段：\
> rq、run_link、time_slice、\
> lab6_run_pool、lab6_stride、lab6_priority。\
> \
> 必须保留这些字段及其结构定义。\
> \
> 本阶段恢复的 alloc_proc() 只作为前序实验基础版本，\
> Lab6 调度字段的最终初始化留到功能模块一阶段完成。\
> \
> 3\. kern/mm/pmm.c\
> \
> 恢复 Lab4 对应的页表操作实现。\
> \
> 重点检查：\
> \- page_remove()\
> \- page_insert()\
> \
> 根据历史分支和 Lab6 中的标记位置，\
> 准确恢复对应的页表映射、引用计数、\
> 页面释放和 TLB 更新逻辑。\
> \
> 不要修改 Lab2 已经恢复的 page_init()。\
> \
> 4\. 进程调度相关代码\
> \
> 请重点分析 Lab4/Lab5 中的 schedule() 实现。\
> \
> 但是不要直接将旧版 FIFO schedule() 复制到\
> 当前 Lab6 的 kern/schedule/sched.c。\
> \
> Lab6 已经采用 struct sched_class 框架，\
> 通用 schedule() 的实现属于后续 Lab6 功能模块一，\
> 应该通过调度类接口完成入队、出队和进程选择。\
> \
> 因此，本阶段只分析旧版调度流程，\
> 不覆盖 Lab6 的 sched.c。\
> \
> 三、限制\
> \
> 不要修改：\
> \- Lab2 的物理内存分配算法；\
> \- Lab3 的 Trap 入口代码；\
> \- Lab5 的用户进程和系统调用实现；\
> \- Lab6 的调度类接口。\
> \
> 如果某个函数无法明确判断属于 Lab4 还是 Lab5，\
> 请先对照两个历史分支再决定，不要猜测。\
> \
> 四、验证\
> \
> 检查：\
> \- context 结构与 switch.S 的偏移；\
> \- 进程内核栈分配与释放；\
> \- 进程创建和初始化；\
> \- proc_run() 的上下文切换；\
> \- 页表映射与页面引用计数；\
> \- 本阶段修改的文件是否能够编译。\
> \
> 五、Git\
> \
> 检查 diff，确保只包含 Lab4 恢复内容。\
> \
> 提交：\
> \
> restore(lab4): restore process and context switching\
> \
> 推送到 origin/lab6。\
> \
> 最后汇报恢复的函数、关键数据结构、\
> 上下文切换流程、测试结果和 commit SHA。

<details><summary>9 previous messages</summary>

> 我先确认工作区状态，再按 `lab4`、`lab5`、当前 Lab6 三方对比进程管理、上下文切换和页表操作。调度部分只分析流程，不修改 `sched.c`。
>
> 当前工作区干净。历史差异较大：Lab4 包含基础进程实现，Lab5 又叠加了 fork、exec、COW 等用户进程功能，因此我会以 Lab4 分支的函数边界为准，只抽取基础部分，并避开 Lab5/Lab6 增量。
>
> 已确认上下文布局：`struct context` 为 `ra, sp, s0-s11` 共 14 个 64 位字；`entry.S` 与 Lab4 完全一致，无需修改。页表操作将复用当前已有的 `page_remove_pte()`，避免把 Lab5 的 `unmap_range`/`exit_range` 回退成旧代码。
>
> <details><summary>Edited 3 files</summary>
>
> - Wrote `./code/kern/mm/pmm.c` (+35 -1)
> - Wrote `./code/kern/process/switch.S` (+38 -1)
> - Wrote `./code/kern/process/proc.c` (+237 -0)
>
> </details>
>
> Lab4 基础代码已按函数边界恢复：保留了当前 `set_links`、`unhash_proc`、`setup_pgdir` 和 `lab6_set_priority()`，新增的是 Lab4 的 `alloc_proc`、kernel thread 创建链、`proc_run` 与上下文切换。现在进行目标文件编译和差异审查。
>
> <details><summary>Created a file</summary>
>
> - Wrote `/tmp/lab4_process_test/check_context_layout.c` (+13 -0)
>
> </details>
>
> 三个目标文件均已编译通过。接下来检查 `struct context` 与 `switch_to` 的实际偏移、Page 映射函数符号，并执行完整构建以区分本阶段问题与后续实验缺失。
>
> 验证结果：`struct context` 的静态断言通过，`switch_to` 反汇编确认保存/恢复偏移为 `0, 8, 16 ... 104`；`proc_init`、`do_fork`、`kernel_thread`、`proc_run`、`page_remove`、`page_insert` 均生成符号。完整构建仍只阻塞在未恢复的系统调用层。
>
> 提交前检查确认只修改 `proc.c`、`switch.S`、`pmm.c` 三个文件；`proc.h` 的 Lab6 字段、`sched.c`、Lab2 `page_init()` 和 Lab3 Trap 代码均未改动。现在按指定信息提交并推送。
</details>

Lab4 的进程管理基础、上下文切换和页表操作已恢复并推送。

**修改文件**

- [proc.c](./code/kern/process/proc.c:90)
- [switch.S](./code/kern/process/switch.S:8)
- [pmm.c](./code/kern/mm/pmm.c:435)

未修改 `proc.h`、`entry.S`、`sched.c`、Lab2 `page_init()`、Lab3 Trap 代码或 Lab5 用户进程代码。

**恢复的函数**

- `alloc_proc`：基础 Lab4 初始化，只设置进程状态、PID、启动页目录、链表；Lab6 调度字段暂不初始化。
- `do_exit`：恢复 Lab4 阶段的占位实现。
- `init_main`、`copy_mm`、`copy_thread`、`do_fork`
- `kernel_thread`、`proc_init`
- `proc_run`、`cpu_idle`
- `switch_to`
- `page_remove`、`page_insert`

当前已有的 `set_links`、`unhash_proc`、`setup_pgdir`、`lab6_set_priority()` 均保留。

**关键数据结构**

`struct context` 保持 14 个 64 位字：

```text
ra, sp, s0, s1, s2, s3, s4, s5, s6, s7, s8, s9, s10, s11
```

偏移为 `0, 8, 16 ... 104`，结构总大小 112 字节。`proc_struct` 中的 `rq`、`run_link`、`time_slice`、`lab6_run_pool`、`lab6_stride`、`lab6_priority` 均未改动。

**上下文切换流程**

1. `proc_run()` 切换 `current` 并更新 `satp` 指向目标进程页目录。
2. 刷新 TLB 后调用 `switch_to(&prev->context, &proc->context)`。
3. `switch_to` 将当前 `ra/sp/s0-s11` 保存到旧上下文，再从目标上下文恢复。
4. 新内核线程的 `context.ra` 为 `forkret`，`context.sp` 指向其 trapframe。
5. `forkret` 调用 `forkrets(current->tf)`，进入后续 Trap 恢复路径。

内核栈仍通过 `setup_kstack()` 分配 `KSTACKPAGE` 页，通过 `put_kstack()` 释放。

**页表操作**

- `page_remove()` 复用当前已有的 `page_remove_pte()`：清除有效 PTE、刷新对应 TLB、减少引用计数，并在计数归零时释放页面。
- `page_insert()` 在目标 PTE 已映射同一页面时只更新权限；映射不同页面时先移除旧映射，再增加新页面引用并写入 PTE。
- 没有修改 Lab5 的 `unmap_range()`、`exit_range()` 或后续 COW 逻辑。

**调度分析**

Lab4/Lab5 的 FIFO `schedule()` 会从进程链表选择下一个可运行进程，增加 `runs` 后调用 `proc_run()`。Lab6 当前已有调度类的入队、出队、选择和 tick 接口，因此没有复制旧 `schedule()`，也没有修改 `sched.c`。

**测试结果**

- `proc.o`、`switch.o`、`pmm.o` 使用 RISC-V 工具链编译：通过。
- `struct context` 偏移静态断言：通过。
- `switch_to` 反汇编确认保存和恢复偏移与结构布局一致：通过。
- `page_remove`、`page_insert`、`proc_init`、`do_fork`、`proc_run` 等符号检查：通过。
- `git diff --check`：通过。
- 完整 `make -C code` 仍在 [syscall.c](./code/kern/syscall/syscall.c:22) 失败，缺少后续 Lab5 的 `sys_exit`、`sys_fork`、`sys_wait`、`sys_exec`、`sys_yield`、`sys_kill`、`sys_getpid`、`sys_putc`、`sys_pgdir` 实现。

因此本阶段未进行 QEMU 运行验证。后续运行还依赖 Lab5 的 Trap 寄存器恢复、异常处理和系统调用，以及 Lab6 的 RR/Stride 调度类实现。

**Git**

```text
3 files changed, 310 insertions(+), 2 deletions(-)
```

Commit SHA：

```text
28d09181ec3c3482390b3140dc4a57b99394b7fc
```

推送成功：

```text
d2f84a2..28d0918  lab6 -> lab6
```

工作区无未提交文件，`origin/lab6` 与本地 HEAD 一致。

> 现在开始恢复 Lab5 的代码。\
> \
> 本阶段负责恢复用户进程、系统调用、\
> 虚拟内存复制和 COW 等功能。\
> \
> 一、参考代码\
> \
> 优先检查远程或本地 lab5 分支中的最终实现。\
> \
> 重点文件：\
> \- code/kern/process/proc.c\
> \- code/kern/mm/pmm.c\
> \- code/kern/mm/vmm.c\
> \- code/kern/syscall/syscall.c\
> \- code/kern/syscall/syscall.h\
> \- code/kern/trap/trap.c\
> \- code/kern/trap/trapentry.S\
> \- code/user/libs/\
> \
> 必须选择性恢复代码，不能整体覆盖 Lab6 文件。\
> \
> 二、需要恢复的内容\
> \
> 1\. kern/process/proc.c\
> \
> 恢复 Lab5 的用户进程管理相关实现。\
> \
> 重点检查并恢复：\
> \- do_fork()\
> \- do_exit()\
> \- do_wait()\
> \- do_kill()\
> \- do_yield()\
> \- copy_mm()\
> \- copy_thread()\
> \- kernel_execve()\
> \- load_icode()\
> \- do_execve()\
> \
> 同时检查与上述函数相关的辅助函数。\
> \
> 要求：\
> \- 正确创建用户进程；\
> \- 正确复制进程地址空间；\
> \- 正确设置子进程的 trapframe 和上下文；\
> \- 正确处理进程退出和父子进程关系；\
> \- 正确实现 execve 和 ELF 加载；\
> \- 正确处理等待、唤醒和进程回收。\
> \
> 必须保留 Lab6 的 lab6_set_priority()，\
> 并为后续 alloc_proc() 调度字段更新保留接口。\
> \
> 2\. kern/mm/pmm.c\
> \
> 恢复 Lab5 对应的 copy_range() 等页面复制实现。\
> \
> 重点检查：\
> \- 页面复制；\
> \- 页表项权限；\
> \- 页面引用计数；\
> \- COW 所需的页面映射和保护逻辑。\
> \
> 必须以之前 Lab5 已验证的实现为依据，\
> 不要擅自将原有 COW 机制改为普通深拷贝。\
> \
> 3\. kern/mm/vmm.c\
> \
> 恢复 Lab5 标记区域缺失的实现。\
> \
> 重点检查：\
> \- dup_mmap()\
> \- valid_nonleaf_pte()\
> \- do_pgfault()\
> \- 与 COW 和缺页处理有关的辅助逻辑。\
> \
> 要求：\
> \- 正确复制 VMA；\
> \- 正确处理页表项；\
> \- 正确处理用户态缺页异常；\
> \- 正确处理写时复制；\
> \- 正确维护页面引用计数和访问权限。\
> \
> 保留当前 Lab6 已有的 exit_mmap()、\
> copy_from_user()、copy_to_user() 等代码，\
> 不要重复定义。\
> \
> 4\. kern/syscall/syscall.c\
> \
> 恢复 Lab5 系统调用实现。\
> \
> 重点包括：\
> \- sys_exit()\
> \- sys_fork()\
> \- sys_wait()\
> \- sys_exec()\
> \- sys_yield()\
> \- sys_kill()\
> \- sys_getpid()\
> \- sys_putc()\
> \- sys_pgdir()\
> \- syscall() 分发函数。\
> \
> 要求：\
> \- 正确从 trapframe 获取系统调用号和参数；\
> \- 正确调用对应内核功能；\
> \- 正确设置系统调用返回值；\
> \- 保留原有的系统调用编号。\
> \
> 特别注意：\
> 当前 Lab6 已经新增：\
> \- sys_gettime()\
> \- sys_lab6_set_priority()\
> \
> 以及相应的系统调用分发表项。\
> \
> 恢复 Lab5 代码时不能覆盖或删除这两个 Lab6 接口。\
> \
> 5\. kern/trap/trap.c\
> \
> 恢复 Lab5 的异常处理实现。\
> \
> 重点恢复：\
> \- exception_handler()\
> \- kernel_execve_ret() 等 Lab5 对应实现。\
> \
> 不要使用 Lab5 的旧版 interrupt_handler()\
> 覆盖已经恢复的 Lab3 版本。\
> \
> Lab6 的 interrupt_handler() 更新留到下一阶段。\
> \
> 6\. kern/trap/trapentry.S\
> \
> 恢复：\
> \
> \#lab5:填写你在lab5中实现的代码\
> \
> 对应的 RESTORE_ALL 汇编逻辑。\
> \
> 要求：\
> \- 正确恢复 trapframe 中的寄存器；\
> \- 正确恢复 sstatus 和 sepc；\
> \- 正确恢复用户栈；\
> \- 与 SAVE_ALL 的保存布局完全匹配；\
> \- 正确执行 sret 返回。\
> \
> 三、特别保护 Lab6 新增内容\
> \
> 不要覆盖：\
> \- proc.h 中的 Lab6 调度字段；\
> \- lab6_set_priority()；\
> \- sys_gettime()；\
> \- sys_lab6_set_priority()；\
> \- user/priority.c；\
> \- Lab6 调度框架；\
> \- Lab6 Makefile 配置。\
> \
> 四、验证\
> \
> 恢复完成后重点验证：\
> \
> 1\. 内核能否完成编译和链接。\
> 2\. 用户进程能否创建。\
> 3\. fork/wait/exit 是否正常。\
> 4\. execve 是否能够加载用户程序。\
> 5\. 系统调用分发是否正确。\
> 6\. COW 是否正确处理写时复制。\
> 7\. 是否出现页面引用计数错误。\
> \
> 可以参考历史 Lab5 测试程序和 make grade。\
> \
> 注意：当前 Lab6 的调度框架和 RR 调度类尚未完成，\
> 如果完整内核运行受到这些未完成模块影响，\
> 需要明确报告，不能擅自替其他成员实现。\
> \
> 五、Git\
> \
> 检查 diff，确认只包含 Lab5 恢复内容。\
> \
> 提交：\
> \
> restore(lab5): restore user process and syscall support\
> \
> 推送到 origin/lab6。\
> \
> 最后汇报修改文件、恢复函数、\
> 系统调用实现、COW 机制、测试结果和 commit SHA。

<details><summary>14 previous messages</summary>

> 我先确认工作区干净，并整理 Lab5 最终版相对当前 Lab6 的差异。重点先定位保留区域（Lab6 调度字段、优先级/时间系统调用）与 Lab5 增量边界，再分模块恢复并编译。
>
> Lab5 与当前的差异主要是缺失实现，同时 `user/libs` 也有接口回退。接下来先建立函数级映射，确认哪些 Lab5 函数可整体恢复、哪些需要与当前 Lab6 的调度/系统调用增量合并。
>
> 模块边界已确认：`vmm.c` 当前已保留退出映射和用户拷贝函数，因此只补 `dup_mmap`、叶/非叶 PTE 校验和 COW 缺页处理；`user/libs` 当前已包含完整的 Lab5 接口及 Lab6 时间/优先级接口，不会回退到旧版不安全参数传递。
>
> <details><summary>Edited 6 files</summary>
>
> - Wrote `./code/kern/trap/trapentry.S` (+54 -0)
> - Wrote `./code/kern/mm/pmm.c` (+61 -0)
> - Wrote `./code/kern/mm/vmm.c` (+120 -0)
> - Wrote `./code/kern/trap/trap.c` (+73 -0)
> - Wrote `./code/kern/syscall/syscall.c` (+193 -1)
> - Wrote `./code/kern/process/proc.c` (+3 -0)
> - Wrote `./code/kern/process/proc.c` (+193 -1)
> - Wrote `./code/kern/process/proc.c` (+51 -1)
> - Wrote `./code/kern/process/proc.c` (+37 -3)
> - Wrote `./code/kern/process/proc.c` (+1 -2)
> - Wrote `./code/kern/process/proc.c` (+388 -0)
>
> </details>
>
> Lab5 主体已恢复：用户进程生命周期、ELF 加载、execve、COW 复制/缺页、系统调用分发和 Trap 恢复路径均已接入。现在先编译各模块，优先解决接口合并问题，再检查是否需要完整链接桩或仍有后续调度依赖。
>
> RISC-V 工具链未启用 `zifencei` 扩展，历史实现中的 `fence.i` 助记符因此被拒绝。为保持原指令语义且不改 Lab6 构建配置，我会改为该指令的 32 位编码 `.word 0x0000100f`，不改变 COW/ELF 行为。
>
> <details><summary>Edited 2 files</summary>
>
> - Wrote `./code/kern/mm/vmm.c` (+2 -1)
> - Wrote `./code/kern/process/proc.c` (+2 -1)
>
> </details>
>
> COW 编译还暴露了 Lab5 的 `PTE_COW` 软件位定义未恢复。该位是 Lab5 COW 映射协议的一部分，不属于 Lab6 调度内容；我会只恢复这一宏定义。
>
> <details><summary>Edited 2 files</summary>
>
> - Wrote `./code/kern/mm/mmu.h` (+1 -0)
> - Wrote `./code/kern/mm/vmm.h` (+1 -0)
>
> </details>
>
> 完整构建已通过所有源码编译，链接阶段只剩两类缺失：Lab6 尚未实现的 `schedule`/`default_sched_class`，以及当前 `pmm.c` 缺少 `sys_pgdir()` 所需的 `print_pgdir()`。后者属于 Lab5 页表功能，我会恢复；调度类相关符号按限制保留给下一阶段。
>
> <details><summary>Edited a file</summary>
>
> - Wrote `./code/kern/mm/pmm.c` (+127 -4)
> - Wrote `./code/kern/mm/pmm.c` (+1 -0)
>
> </details>
>
> 核心代码、用户态库和全部用户程序现已成功编译；最终链接只剩 Lab6 调度模块的 `schedule` 和 `default_sched_class` 未实现。接下来做最后的指令/符号与差异检查，明确 COW 与系统调用保留项，再提交。
>
> 最终检查确认 Lab6 调度字段、`lab6_set_priority()`、`gettime`/优先级系统调用、`priority.c`、调度框架及用户库现有实现均未回退。当前链接失败仅来自尚未完成的 Lab6 `schedule` 与 `default_sched_class`，符合本阶段限制。
>
> 验证补充完成：Trapframe 与 context 布局静态检查通过，RESTORE_ALL 反汇编确认恢复 `sepc/sstatus/sp` 后执行 `sret`，全部内核和用户源码均完成编译。现在按指定信息提交并推送。
</details>

Lab5 用户进程、系统调用、虚拟内存和 COW 支持已恢复并推送。

**修改文件**

- [proc.c](./code/kern/process/proc.c:332)
- [pmm.c](./code/kern/mm/pmm.c:472)
- [vmm.c](./code/kern/mm/vmm.c:207)
- [vmm.h](./code/kern/mm/vmm.h:51)
- [mmu.h](./code/kern/mm/mmu.h:82)
- [syscall.c](./code/kern/syscall/syscall.c:201)
- [trap.c](./code/kern/trap/trap.c:176)
- [trapentry.S](./code/kern/trap/trapentry.S:68)

`syscall.h`、`user/libs`、`proc.h`、Lab6 调度框架和 `priority.c` 经检查已有完整实现，因此未修改、未回退。

**恢复的核心函数**

- 进程管理：`do_fork`、`do_exit`、`do_wait`、`do_kill`、`do_yield`
- 地址空间：`copy_mm`、`copy_thread`
- 用户程序：`kernel_execve`、`load_icode`、`do_execve`
- 页表与 COW：`copy_range`、`dup_mmap`、`valid_nonleaf_pte`、`do_pgfault`
- 页表输出：`print_pgdir`
- Trap：`exception_handler`、`RESTORE_ALL`

`kernel_execve_ret()` 在所有历史分支和提交中只有 Lab6 初始代码中的声明，没有可靠实现，因此没有凭空编写。该声明当前未被引用，不影响本阶段链接。

**系统调用**

已恢复：

- `sys_exit`
- `sys_fork`
- `sys_wait`
- `sys_exec`
- `sys_yield`
- `sys_kill`
- `sys_getpid`
- `sys_putc`
- `sys_pgdir`
- `syscall()` 分发函数

现有 Lab6 接口保持不变：

- `sys_gettime()`
- `sys_lab6_set_priority()`
- `lab6_set_priority()`

系统调用从 `tf->gpr.a0` 获取编号，从 `a1-a5` 获取参数，返回值写回 `a0`。

**COW 机制**

- `fork` 时 `copy_mm()` 创建新 mm 和页目录，`dup_mmap()` 复制 VMA。
- `copy_range(..., share=1)` 让父子进程共享物理页，并增加页面引用计数。
- 原本可写的 PTE 清除 `PTE_W`，设置 `PTE_COW`；父进程原有 PTE 同样进入 COW 状态。
- 写缺页进入 `do_pgfault()`，验证非叶页表项和 COW PTE。
- 引用计数为 1 时直接恢复写权限。
- 引用计数大于 1 时分配新页、复制内容并重新建立私有映射。
- `page_insert()` 和 `page_remove()` 正确维护页面引用计数。
- 执行页修改后发出 I-cache fence。当前工具链未启用 `zifencei`，使用等价编码 `.word 0x0000100f`。

**测试结果**

- 所有内核源码编译：通过。
- 所有用户程序及 `user/libs` 编译：通过。
- Trapframe/context 布局静态检查：通过。
- `RESTORE_ALL` 反汇编确认恢复 `sscratch`、`sepc`、`sstatus`、`sp` 后执行 `sret`：通过。
- COW、系统调用、进程管理相关符号检查：通过。
- `git diff --check`：通过。
- 完整 `make -C code` 已完成全部源码编译，但链接失败，仅缺少：

```text
schedule
default_sched_class
```

这两个符号属于尚未完成的 Lab6 调度类和通用调度器。按要求没有替其他成员实现 RR/Stride。

因此本轮未进行 QEMU 启动及 fork/wait/exec/COW 运行时测试；这些问题需要 Lab6 调度模块完成后才能继续验证。现有 `kmalloc.c` 类型警告和 `testbss.c` 越界测试警告与本次恢复无关。

**Git**

```text
8 files changed, 1306 insertions(+), 12 deletions(-)
```

Commit SHA：

```text
83c52f6c5b99af5f51f124850663ff73f5018dd6
```

推送成功：

```text
28d0918..83c52f6  lab6 -> lab6
```

工作区无未提交文件，`origin/lab6` 与本地 HEAD 一致。

> \# Lab6 功能模块一：调度器框架更新\
> \
> 现在开始完成操作系统实验 Lab6 的功能模块一：调度器框架准备、代码更新与理解。\
> \
> \## 一、项目环境\
> \
> 项目路径：\
> \
> \`\~/oslab/OS-Lab/code\`\
> \
> Git 仓库：\
> \
> \`https\://github.com/chiyi-creator/OS-Lab.git\`\
> \
> 当前工作分支：\`lab6\`\
> \
> 前序实验 Lab2、Lab3、Lab4、Lab5 已经全部恢复，并分别提交、推送到远程 lab6 分支。\
> \
> 当前最新提交：\
> \
> \`83c52f6 restore(lab5): restore user process and syscall support\`\
> \
> 本阶段需要完成：\
> \
> 1\. 更新 \`alloc_proc()\`。\
> 2\. 更新 \`interrupt_handler()\`。\
> 3\. 实现通用 \`schedule()\`。\
> 4\. 检查调度器初始化与各接口的衔接。\
> 5\. 输出调度框架的实现分析，供实验报告和答辩使用。\
> \
> \## 二、开始修改前的检查\
> \
> 1\. 检查当前路径、Git 分支和工作区。\
> 2\. 确认当前分支是 lab6。\
> 3\. 检查 HEAD 是否为预期的 Lab5 恢复提交，或者是否已经包含后续经过确认的提交。\
> 4\. 当前 Git 状态显示 \`lab6...origin/main [ahead 5]\`，但实际已经推送到 \`origin/lab6\`。请检查分支 upstream 配置，必要时执行：\
> \
> &#x20;  \`git branch --set-upstream-to=origin/lab6 lab6\`\
> \
> 5\. 检查 \`origin/lab6\` 是否与本地 HEAD 一致。\
> 6\. 不允许覆盖未提交的用户修改。\
> \
> \## 三、任务一：更新 alloc_proc()\
> \
> 文件：\
> \
> \`kern/process/proc.c\`\
> \
> 在以下标记处完成：\
> \
> \`//lab6 function1-1 YOUR CODE update alloc_proc\`\
> \
> 当前 alloc_proc() 已经恢复 Lab4/Lab5 的基础实现，包含：\
> \
> \- kmalloc 分配进程控制块；\
> \- memset 清零；\
> \- 初始化 state、pid、pgdir；\
> \- 初始化 list_link 和 hash_link。\
> \
> 必须保留以上初始化逻辑，不得删除或改写前序实验内容。\
> \
> 在此基础上，初始化 Lab6 新增字段：\
> \
> 1\. \`proc->rq = NULL\`\
> 2\. \`list_init(&proc->run_link)\`\
> 3\. \`proc->time_slice = 0\`\
> 4\. \`skew_heap_init(&proc->lab6_run_pool)\`\
> 5\. \`proc->lab6_stride = 0\`\
> 6\. \`proc->lab6_priority = 1\`\
> \
> 要求：\
> \
> \- 初始化方式必须与 proc.h 和 skew_heap.h 的实际定义一致。\
> \- 链表节点必须使用 list_init()。\
> \- 斜堆节点必须使用 skew_heap_init()。\
> \- 不能提前将新进程加入运行队列。\
> \- 不能修改 proc_struct 的字段定义。\
> \- 不能删除 lab6_set_priority()。\
> \- 不能影响已有进程管理和 COW 功能。\
> \
> \## 四、任务二：更新 interrupt_handler()\
> \
> 文件：\
> \
> \`kern/trap/trap.c\`\
> \
> 在以下标记处完成：\
> \
> \`//lab6 function1-2 YOUR CODE update interrupt_handler\`\
> \
> 当前 interrupt_handler() 已经恢复 Lab3 的实现。\
> \
> 特别是 IRQ_S_TIMER 分支已经包含：\
> \
> \- \`clock_set_next_event()\`\
> \- \`ticks++\`\
> \- 周期性 tick 输出；\
> \- 原有测试关机逻辑。\
> \
> 必须保留上述已有功能。\
> \
> 在 IRQ_S_TIMER 分支中增加调度类时钟节拍处理：\
> \
> 当 current 不为 NULL 时，调用：\
> \
> \`sched_class_proc_tick(current)\`\
> \
> 要求：\
> \
> 1\. 每次时钟中断都重新设置下一次时钟事件。\
> 2\. 正确递增 ticks。\
> 3\. current 有效时将时钟节拍交给当前调度类。\
> 4\. 不在 interrupt_handler() 中直接实现 RR 或 Stride。\
> 5\. 不在 interrupt_handler() 中直接调用 schedule()。\
> 6\. 保留其他中断类型的处理逻辑。\
> 7\. 保留原有 Lab3 测试输出及关机行为。\
> 8\. 保留 Lab5 的 exception_handler() 和其他异常处理逻辑。\
> \
> 理解要求：\
> \
> \`proc_tick()\` 负责根据当前调度算法更新进程的时间片和 need_resched 标记。\
> \
> 真正的调度操作在后续 trap 返回路径或者主动调用 schedule() 时完成。\
> \
> \## 五、任务三：实现通用 schedule()\
> \
> 文件：\
> \
> \`kern/schedule/sched.c\`\
> \
> 当前文件已经实现：\
> \
> \- \`sched_class_enqueue()\`\
> \- \`sched_class_dequeue()\`\
> \- \`sched_class_pick_next()\`\
> \- \`sched_class_proc_tick()\`\
> \- \`sched_init()\`\
> \- \`wakeup_proc()\`\
> \
> 但尚未实现 schedule()，这是当前链接缺失的符号之一。\
> \
> 请根据 Lab6 调度框架完成通用 schedule()。\
> \
> 建议在当前文件末尾的 Lab4 旧标记之后补充实现，保留已有代码和标记。\
> \
> 要求实现以下逻辑：\
> \
> 1\. 使用 local_intr_save() 关闭中断，保护运行队列。\
> 2\. 将当前进程的 need_resched 清零。\
> 3\. 如果当前进程仍然处于 PROC_RUNNABLE 状态，则通过 sched_class_enqueue() 将其重新加入运行队列。\
> 4\. 通过 sched_class_pick_next() 获取下一个可运行进程。\
> 5\. 如果选择到了有效进程，通过 sched_class_dequeue() 将它从运行队列移除。\
> 6\. 如果运行队列为空，则选择 idleproc。\
> 7\. 正确更新被选中进程的 runs。\
> 8\. 如果选中的进程不是当前进程，则通过 proc_run() 完成进程切换。\
> 9\. 使用 local_intr_restore() 恢复之前的中断状态。\
> \
> 必须注意：\
> \
> \- 不允许直接遍历 proc_list 寻找下一个进程。\
> \- 不允许在 schedule() 中直接使用 RR 的链表策略。\
> \- 不允许在 schedule() 中直接使用 Stride 的斜堆策略。\
> \- 必须通过现有 sched_class 接口完成调度。\
> \- idleproc 不能进入普通运行队列。\
> \- 当前进程处于 PROC_SLEEPING 或 PROC_ZOMBIE 时不能重新入队。\
> \- 必须正确处理运行队列为空的情况。\
> \- 不能破坏进程的 rq、run_link 和 proc_num 状态。\
> \- 不要修改 proc_run() 的上下文切换实现。\
> \- 不要重复实现现有调度类接口。\
> \
> 可以参考 Lab5 中旧版 schedule() 的中断保护、runs 更新和 proc_run() 调用方式，但不能照搬其直接遍历 proc_list 的调度策略。\
> \
> \## 六、检查 sched_init() 和 wakeup_proc()\
> \
> 请检查但不要无必要地重写这两个函数。\
> \
> 当前 sched_init() 已经执行：\
> \
> \- 初始化 timer_list；\
> \- 绑定 \`default_sched_class\`；\
> \- 设置全局运行队列 rq；\
> \- 设置 \`rq->max_time_slice\`；\
> \- 调用调度类的 init()；\
> \- 输出调度类名称。\
> \
> 当前 wakeup_proc() 已经执行：\
> \
> \- 检查进程不是 PROC_ZOMBIE；\
> \- 关闭中断；\
> \- 将进程状态改为 PROC_RUNNABLE；\
> \- 清除 wait_state；\
> \- 如果唤醒的进程不是 current，则通过 sched_class_enqueue() 加入运行队列；\
> \- 恢复中断。\
> \
> 请确认它们与新的 schedule() 配合正确。\
> \
> 尤其需要注意：sched_init() 在 kern_init() 中先于 proc_init() 执行，proc_init() 后续创建 initproc 时会通过 wakeup_proc() 将其加入运行队列。\
> \
> \## 七、严格保护其他组员的工作\
> \
> 本阶段只负责通用调度框架。\
> \
> 禁止修改：\
> \
> \- \`kern/schedule/default_sched.c\`\
> \- \`kern/schedule/default_sched_stride.c\`\
> \- \`kern/schedule/default_sched.h\`\
> \- \`kern/schedule/sched.h\`\
> \- \`kern/process/proc.h\`\
> \
> 除非发现明确的接口定义错误，否则不要修改上述文件。\
> \
> 特别注意：\
> \
> \`default_sched_class\` 目前尚未实现，它由另一位组员负责 RR 调度模块。\
> \
> 当前 sched_init() 已经引用 default_sched_class，因此后续完整链接可能仍然因为该符号未定义而失败。\
> \
> 不允许为了让链接通过而创建临时 RR 实现、空函数或伪造的 default_sched_class。\
> \
> 也不要提前实现 Stride。\
> \
> \## 八、代码检查与测试\
> \
> 完成代码后进行以下检查：\
> \
> 1\. \`git diff --check\`\
> 2\. 检查修改文件是否只有：\
> &#x20;  \- kern/process/proc.c\
> &#x20;  \- kern/trap/trap.c\
> &#x20;  \- kern/schedule/sched.c\
> 3\. 检查三个文件的 C 语法和编译情况。\
> 4\. 执行 \`make -C code\`，检查全部源码能否编译。\
> 5\. 检查链接结果。\
> \
> 预期情况：\
> \
> \- 本阶段新增的代码应该能够正常编译。\
> \- schedule() 未定义的问题应当消失。\
> \- 如果 default_sched_class 仍未实现，链接阶段允许出现对应的未定义符号错误。\
> \- 不允许把预期的链接错误说成编译错误。\
> \- 不允许为了通过完整链接而修改其他组员的代码。\
> \- 当前 RR 和 Stride 尚未完成，因此暂时不要求 QEMU 完整运行成功。\
> \
> \## 九、调度框架理解分析\
> \
> 请在代码修改完成后，基于实际源码输出以下分析，暂时不需要修改实验报告文件。\
> \
> 1\. struct sched_class 中每个函数指针的作用及调用时机。\
> 2\. 比较 Lab5 和 Lab6 的 struct run_queue 及进程调度数据结构差异。\
> 3\. 分析 sched_init()、wakeup_proc() 和 schedule() 的实现与解耦方式。\
> 4\. 描述 kern_init() 到 sched_init() 完成的初始化流程。\
> 5\. 绘制从时钟中断、proc_tick、need_resched 到 schedule() 和 proc_run() 的完整流程图。\
> 6\. 解释 need_resched 的作用。\
> 7\. 分析如果要添加新的调度算法，需要新增或修改哪些文件。\
> 8\. 对照 Lab5 的旧版 schedule()，解释 Lab6 为什么改用调度类接口。\
> \
> 所有分析必须依据实际源码，不要将 RR 或 Stride 尚未完成的功能描述为已经实现。\
> \
> \## 十、Git 提交\
> \
> 完成全部代码修改、检查和测试后：\
> \
> 1\. 检查 git diff。\
> 2\. 确认没有修改其他组员负责的文件。\
> 3\. 确认所有测试结果真实。\
> 4\. 将本阶段自己的 Lab6 YOUR CODE 标记替换为正确的作者学号；如果无法确认，先询问，不得擅自填写。\
> 5\. 创建提交：\
> \
> \`feat(lab6): complete scheduler framework\`\
> \
> 6\. 推送到：\
> \
> \`origin/lab6\`\
> \
> 不允许 force push。\
> \
> \## 十一、最终汇报\
> \
> 请汇报：\
> \
> 1\. 修改文件。\
> 2\. alloc_proc() 的初始化内容。\
> 3\. interrupt_handler() 的时钟中断更新。\
> 4\. schedule() 的完整调度流程。\
> 5\. 与 Lab5 相比的主要变化。\
> 6\. 调度框架初始化流程。\
> 7\. 调度流程图。\
> 8\. 编译及链接测试结果。\
> 9\. 尚未解决的问题。\
> 10\. Git commit SHA 和远程推送状态。\
> \
> 完成本阶段后停止，不要开始 RR、Stride 或 SJF 的实现。

<details><summary>5 previous messages</summary>

> 我先确认当前分支、HEAD、upstream 和远程 `origin/lab6` 一致性，再检查 Lab6 标记及历史提交中是否存在可确认的学号。之后只修改指定的三个文件。
>
> 当前 HEAD 与 `origin/lab6` 都是 `83c52f6`，工作区干净；upstream 确实错误指向 `origin/main`。我会先按说明将其改为 `origin/lab6`，再实现三个指定文件。
>
> <details><summary>Edited 3 files</summary>
>
> - Wrote `./code/kern/process/proc.c` (+7 -0)
> - Wrote `./code/kern/schedule/sched.c` (+34 -1)
> - Wrote `./code/kern/trap/trap.c` (+5 -0)
>
> </details>
>
> 三个指定修改已完成：进程调度字段初始化、时钟节拍交给 `sched_class_proc_tick()`，以及通过调度类接口实现的通用 `schedule()`。现在编译这三个文件并验证调用链。
>
> 编译结果符合预期：三个文件均编译成功，`schedule` 未定义问题已经消失；完整链接现在只剩 `default_sched_class` 未定义。接下来我会依据当前源码整理初始化、解耦方式和时钟到上下文切换的流程图。
</details>

Lab6 功能模块一的代码和测试已完成，但提交被学号标记阻塞：当前没有可靠信息确认本阶段的作者学号。

现有证据只能确认：

- Lab2、Lab4 的作者标记为 `2413669`
- Lab3 中断处理标记为 `2412419`
- Lab6 的 `function1-1`、`function1-2` 仍明确写着 `YOUR CODE`

我不会自行猜测。请确认 Lab6 作者学号是否使用 `2413669`，还是其他学号。确认后我会替换标记、提交并推送。

**1. 修改文件**

- [proc.c](./code/kern/process/proc.c:93)
- [trap.c](./code/kern/trap/trap.c:131)
- [sched.c](./code/kern/schedule/sched.c:90)

`git diff --name-status` 确认只修改了这三个文件，未改动 `proc.h`、`sched.h`、RR、Stride 或 `priority.c`。

**2. alloc_proc() 初始化**

在保留原有状态、PID、页目录、生命周期链表和哈希链表初始化后，新增：

```c
proc->rq = NULL;
list_init(&proc->run_link);
proc->time_slice = 0;
skew_heap_init(&proc->lab6_run_pool);
proc->lab6_stride = 0;
proc->lab6_priority = 1;
```

这里只初始化调度节点，没有将新进程加入运行队列。

**3. interrupt_handler() 更新**

`IRQ_S_TIMER` 分支现在保持原有顺序：

1. `clock_set_next_event()`
2. `ticks++`
3. 若 `current != NULL`，调用 `sched_class_proc_tick(current)`
4. 保留每 100 tick 输出
5. 保留原有测试关机逻辑

没有在中断处理中直接调用 `schedule()`，也没有实现具体 RR 或 Stride 逻辑。

**4. schedule() 流程**

[schedule()](./code/kern/schedule/sched.c:90) 当前流程为：

1. `local_intr_save()` 保护调度过程。
2. 清除 `current->need_resched`。
3. 仅当 `current->state == PROC_RUNNABLE` 时重新入队。
4. `sched_class_pick_next()` 选择下一个进程。
5. 选中非空进程后调用 `sched_class_dequeue()`。
6. 队列为空时选择 `idleproc`。
7. 增加选中进程的 `runs`。
8. 目标不是当前进程时调用 `proc_run()`。
9. `local_intr_restore()` 恢复中断状态。

`idleproc` 不会进入普通运行队列。睡眠和僵尸进程不会被重新入队。

**5. 与 Lab5 的主要变化**

Lab5：

- `proc_struct` 没有运行队列节点字段。
- `schedule()` 直接遍历 `proc_list`。
- 调度策略和进程管理强耦合。

Lab6：

- 进程增加 `rq`、`run_link`、`time_slice`、`lab6_run_pool`、`lab6_stride`、`lab6_priority`。
- `run_queue` 包含链表、进程数量、时间片上限和 Stride 斜堆指针。
- 通用 `schedule()` 只调用调度类接口，不包含具体策略。
- `proc_list` 继续用于进程生命周期管理，不再作为通用调度器的选择策略来源。

**6. struct sched_class 接口**

- `init`：在 `sched_init()` 中初始化运行队列和算法私有状态。
- `enqueue`：进程变为可运行时加入运行队列，通常在 `wakeup_proc()` 或 `schedule()` 中调用。
- `dequeue`：从运行队列移除被选中进程，在 `schedule()` 选择和切换目标时调用。
- `pick_next`：根据算法选择下一个进程，不负责实际上下文切换。
- `proc_tick`：每次有效时钟节拍更新时间片及 `need_resched`，由 `sched_class_proc_tick()` 转发调用。

**7. 初始化流程**

实际 `kern_init()` 顺序为：

```text
dtb_init
  -> pmm_init
  -> pic_init
  -> idt_init
  -> vmm_init
  -> sched_init
  -> proc_init
  -> clock_init
  -> intr_enable
  -> cpu_idle
```

`sched_init()` 先建立运行队列并绑定调度类；随后 `proc_init()` 创建 idle 和 init 进程，`wakeup_proc()` 将 init 进程交给调度类入队。

**8. 调度流程图**

```text
时钟中断
  -> interrupt_handler(IRQ_S_TIMER)
  -> clock_set_next_event()
  -> ticks++
  -> sched_class_proc_tick(current)
       -> sched_class->proc_tick()
       -> 更新时间片/need_resched
  -> Trap 返回路径检查 need_resched
  -> schedule()
       -> 可运行 current 重新入队
       -> sched_class->pick_next()
       -> sched_class->dequeue(next)
       -> 队列空则选择 idleproc
       -> next->runs++
       -> proc_run(next)
            -> 更新 current/satp
            -> switch_to()
            -> 恢复目标上下文
```

`need_resched` 表示当前进程已经产生重新调度请求，但调度动作延迟到安全边界执行，避免在中断处理内部直接完成上下文切换。

**9. 添加新调度算法**

通常需要新增一个实现 `struct sched_class` 的源文件，提供 `init/enqueue/dequeue/pick_next/proc_tick`，访问 `run_queue` 和进程中的策略字段，并由调度模块声明和选择对应调度类。通用 `schedule()` 不需要为具体算法增加分支。

当前 `default_sched_class` 和 `stride_sched_class` 均尚未实现，因此本阶段不评价其运行效果。

**10. 测试结果**

- 三个修改文件单独编译：通过。
- `git diff --check`：通过。
- 完整 `make -C code`：所有源码编译通过并进入链接。
- 原先 `schedule` 重定义/未定义或缺失问题：已消失。
- 当前唯一链接错误：

```text
undefined reference to `default_sched_class`
```

这是预期的 RR 模块缺失，不是编译错误。未进行 QEMU 运行测试。

**Git 状态**

- 当前分支：`lab6`
- upstream：已修正为 `origin/lab6`
- HEAD：`83c52f6`
- 修改文件：3 个
- Commit：尚未创建
- Push：尚未执行

请确认学号后，我将继续完成提交：

```text
feat(lab6): complete scheduler framework
```

> \# Lab6 Challenge 1：实现 SJF 调度算法\
> \
> 现在开始实现我的 Lab6 扩展练习 Challenge 1：Shortest Job First（SJF，短作业优先）调度算法。\
> \
> 本任务由我负责，作者学号为 2413669。\
> \
> \## 一、项目现状\
> \
> 仓库：\
> \
> \`\~/oslab/OS-Lab\`\
> \
> 当前分支：\
> \
> \`lab6\`\
> \
> 项目代码：\
> \
> \`code/\`\
> \
> 当前最新的调度框架已经完成并提交：\
> \
> \`12a0eb4 feat(lab6): complete scheduler framework\`\
> \
> 已经完成：\
> \- Lab2-Lab5 代码恢复；\
> \- alloc_proc()；\
> \- interrupt_handler()；\
> \- 通用 schedule()；\
> \- sched_init()；\
> \- wakeup_proc()。\
> \
> 其他组员负责：\
> \- RR：default_sched.c；\
> \- Stride：default_sched_stride.c。\
> \
> 这两个模块目前可能正在由其他组员开发。不得覆盖或擅自修改他们的实现。\
> \
> \## 二、算法设计要求\
> \
> 本次实现非抢占式 SJF，不实现 SRTF。\
> \
> SJF 的核心规则：\
> \
> 1\. 每次 CPU 空闲或当前 CPU Burst 结束时，从可运行进程中选择预测 CPU Burst 最短的进程。\
> 2\. 当前进程开始运行后，不因时钟时间片耗尽而被抢占。\
> 3\. 当前进程主动 yield、阻塞或退出时，结束本次 CPU Burst。\
> 4\. 根据实际 CPU Burst 更新下一次 CPU Burst 的预测值。\
> 5\. 运行队列按预测 Burst 从小到大排列。\
> \
> 由于 ucore 无法提前知道真实 CPU Burst，采用指数平均法：\
> \
> \`estimate_new = alpha \* actual + (1-alpha) \* estimate_old\`\
> \
> 其中 alpha = 0.5。\
> \
> 使用整数计算，合理处理舍入。\
> \
> 初始预测值设置为 1 个时钟节拍。\
> \
> \## 三、进程控制块扩展\
> \
> 修改：\
> \
> \`kern/process/proc.h\`\
> \
> 增加 SJF 专用字段：\
> \
> 1\. \`uint32_t sjf_burst_estimate\`\
> 2\. \`uint32_t sjf_burst_ticks\`\
> 3\. \`bool sjf_burst_active\`\
> \
> 不要复用：\
> \- lab6_stride\
> \- lab6_priority\
> \- time_slice\
> \- lab6_run_pool\
> \
> 这些字段分别属于原有 Lab6 框架、Stride 和 RR。\
> \
> 修改：\
> \
> \`kern/process/proc.c\`\
> \
> 在现有 alloc_proc() 中初始化上述字段。\
> \
> 必须保留已有 Lab2-Lab6 初始化代码。\
> \
> \## 四、实现 SJF 调度模块\
> \
> 新建：\
> \
> \`kern/schedule/sjf_sched.c\`\
> \
> 新建：\
> \
> \`kern/schedule/sjf_sched.h\`\
> \
> 实现调度类：\
> \
> \`struct sched_class sjf_sched_class\`\
> \
> 实现以下接口：\
> \
> 1\. \`sjf_init(struct run_queue \*rq)\`\
> 2\. \`sjf_enqueue(struct run_queue \*rq, struct proc_struct \*proc)\`\
> 3\. \`sjf_dequeue(struct run_queue \*rq, struct proc_struct \*proc)\`\
> 4\. \`sjf_pick_next(struct run_queue \*rq)\`\
> 5\. \`sjf_proc_tick(struct run_queue \*rq, struct proc_struct \*proc)\`\
> \
> \### 1. sjf_init\
> \
> 初始化：\
> \- rq->run_list\
> \- rq->proc_num = 0\
> \- rq->lab6_run_pool = NULL\
> \
> \### 2. sjf_enqueue\
> \
> 进程加入运行队列前：\
> \
> 如果 \`sjf_burst_active\` 为 true，说明进程刚刚结束了一个 CPU Burst。\
> \
> 此时：\
> \- 读取 sjf_burst_ticks；\
> \- 计算实际 CPU Burst；\
> \- 使用指数平均法更新 sjf_burst_estimate；\
> \- 清除 sjf_burst_active；\
> \- 清零 sjf_burst_ticks。\
> \
> 注意：进程可能通过 yield 结束 Burst，也可能先进入 PROC_SLEEPING，之后由 wakeup_proc 唤醒。因此 enqueue 必须同时支持这两种情况。\
> \
> 随后按照 sjf_burst_estimate 从小到大插入 run_list。\
> \
> 相同预测值时保持 FIFO 顺序，确保排序稳定。\
> \
> 正确维护：\
> \- proc->rq\
> \- proc->run_link\
> \- rq->proc_num\
> \
> 必须防止重复入队。\
> \
> \### 3. sjf_dequeue\
> \
> 从运行队列删除进程。\
> \
> 正确维护：\
> \- proc->rq\
> \- proc->run_link\
> \- rq->proc_num\
> \
> 当进程被选中并即将开始执行时：\
> \- 设置 sjf_burst_active = true；\
> \- 设置 sjf_burst_ticks = 0。\
> \
> \### 4. sjf_pick_next\
> \
> 返回 run_list 队首进程。\
> \
> 队列为空时返回 NULL。\
> \
> \### 5. sjf_proc_tick\
> \
> 如果当前进程正在经历 CPU Burst：\
> \
> \- 每次时钟中断增加 sjf_burst_ticks；\
> \- 防止计数器溢出。\
> \
> 重要：\
> \
> 这是非抢占式 SJF。\
> \
> 不要因为时间片耗尽设置 need_resched。\
> \
> 不要直接调用 schedule()。\
> \
> 不要在时钟中断中切换进程。\
> \
> 当前进程只有通过 yield、阻塞、退出等正常调度路径才会结束当前 CPU Burst。\
> \
> \### 6. 边界情况\
> \
> 必须处理：\
> \- 空运行队列；\
> \- 重复入队；\
> \- 非法出队；\
> \- 预测 Burst 为零；\
> \- 实际 Burst 为零；\
> \- 计数器溢出；\
> \- 进程从睡眠状态恢复；\
> \- 预测值相同；\
> \- 单个进程运行；\
> \- idleproc 不进入普通运行队列。\
> \
> 使用 assert()、list_init()、list_add_before()、list_del_init()、list_empty()、list_next() 和 le2proc() 等已有接口。\
> \
> \## 五、调度算法选择机制\
> \
> 当前：\
> \
> \`kern/schedule/sched.c\`\
> \
> 在 sched_init() 中固定使用：\
> \
> \`sched_class = &default_sched_class;\`\
> \
> 请改成编译时可配置的调度类选择方式。\
> \
> 要求：\
> \
> 1\. 默认值为 default_sched_class。\
> 2\. 可以通过 \`SCHED_POLICY\` 编译变量选择其他调度类。\
> 3\. 支持：\
> &#x20;  \- default_sched_class\
> &#x20;  \- stride_sched_class\
> &#x20;  \- sjf_sched_class\
> 4\. 不允许在 schedule() 中写 if/else 判断不同算法。\
> 5\. schedule() 继续只调用 sched_class 的统一接口。\
> \
> 建议：\
> \
> 在 Makefile 中增加：\
> \
> \`SCHED_POLICY ?= default_sched_class\`\
> \
> 通过 KCFLAGS 将其传递给内核编译器。\
> \
> 在 sched.c 中使用宏：\
> \
> \`#ifndef SCHED_POLICY\`\
> \
> \`#define SCHED_POLICY default_sched_class\`\
> \
> 并通过：\
> \
> \`sched_class = &SCHED_POLICY;\`\
> \
> 完成绑定。\
> \
> 创建 sjf_sched.h 声明：\
> \
> \`extern struct sched_class sjf_sched_class;\`\
> \
> 不要为了实现 SJF 而覆盖 default_sched.c 或 default_sched_stride.c。\
> \
> \## 六、测试程序\
> \
> 新建：\
> \
> \`user/sjf.c\`\
> \
> 使用 fork 创建三个子进程：\
> \
> \- 长 CPU Burst：100ms；\
> \- 中 CPU Burst：60ms；\
> \- 短 CPU Burst：20ms。\
> \
> 每个进程重复执行三次相同长度的 CPU Burst。\
> \
> 每次前两次 Burst 结束后主动 yield，最后一次结束后 exit。\
> \
> 使用现有用户态接口：\
> \- fork()\
> \- yield()\
> \- waitpid()\
> \- gettime_msec()\
> \- getpid()\
> \
> 使用 gettime_msec() 测量实际运行时间。\
> \
> 通过 CPU 忙等待产生不同长度的 CPU Burst，不要使用 sleep 模拟 CPU Burst。\
> \
> 测试程序需要：\
> 1\. 输出每个进程的 PID；\
> 2\. 输出每次 Burst 的开始和结束信息；\
> 3\. 统计每个进程的 CPU Burst 总时间；\
> 4\. 统计完成时间；\
> 5\. 计算周转时间；\
> 6\. 估算等待时间；\
> 7\. 汇总平均周转时间和平均等待时间。\
> \
> 所有时间指标说明其测量精度受 10ms 时钟节拍影响。\
> \
> 测试程序中可以先按长、中、短顺序创建进程，以便观察预测值更新后调度顺序的变化。\
> \
> 注意：初始预测值相同，因此第一轮存在稳定 FIFO 平局；不要错误地要求第一次调度就能识别真实的最短作业。\
> \
> \## 七、测试与构建\
> \
> 当前 Makefile 已经自动收集 kern/schedule 和 user 目录中的 C 文件。\
> \
> 请确认新文件能够自动参与构建。\
> \
> 执行：\
> \
> \`make -C code clean\`\
> \
> 然后：\
> \
> \`make -C code SCHED_POLICY=sjf_sched_class build-sjf\`\
> \
> 再执行：\
> \
> \`make -C code SCHED_POLICY=sjf_sched_class qemu\`\
> \
> 观察 SJF 测试程序输出。\
> \
> 重点验证：\
> \
> 1\. SJF 调度类成功初始化；\
> 2\. SJF 运行队列能够正常维护；\
> 3\. 短 CPU Burst 的进程在学习到预测值后优先执行；\
> 4\. 时钟中断不会抢占当前 SJF 进程；\
> 5\. yield 能够正常触发调度；\
> 6\. 进程退出后父进程能正常 wait；\
> 7\. 最终 init check memory pass；\
> 8\. 不发生内存泄漏、链表损坏或断言错误。\
> \
> 如果完整测试失败，必须定位原因，不允许将未通过的测试描述为通过。\
> \
> 由于 RR 和 Stride 可能尚未完成，测试 SJF 时必须使用 SCHED_POLICY=sjf_sched_class，避免依赖尚未实现的 default_sched_class。\
> \
> \## 八、算法分析\
> \
> 完成后说明：\
> \
> 1\. 为什么本实现属于非抢占式 SJF，而不是 SRTF。\
> 2\. 为什么需要预测 CPU Burst。\
> 3\. 指数平均法的意义。\
> 4\. 稳定排序如何处理相同预测值。\
> 5\. 为什么 SJF 的 proc_tick 不设置 need_resched。\
> 6\. SJF 与 RR、Stride、FCFS 的主要区别。\
> 7\. SJF 的优点和缺点。\
> 8\. SJF 的饥饿问题及其可能的改进方法。\
> 9\. 时间片轮转和非抢占式调度在响应时间上的差异。\
> \
> \## 九、代码保护与 Git\
> \
> 开始前检查：\
> \- 当前分支 lab6；\
> \- 工作区状态；\
> \- origin/lab6 最新状态。\
> \
> 如果其他组员已经提交 RR 或 Stride，请保留其提交。\
> \
> 不要修改：\
> \- default_sched.c；\
> \- default_sched_stride.c；\
> \- priority.c；\
> \- 其他组员尚未提交的文件。\
> \
> 本任务允许修改：\
> \
> \- kern/process/proc.h\
> \- kern/process/proc.c\
> \- kern/schedule/sched.c\
> \- kern/schedule/sjf_sched.c\
> \- kern/schedule/sjf_sched.h\
> \- Makefile\
> \- user/sjf.c\
> \
> 如需额外修改其他文件，先说明原因。\
> \
> 完成后检查 git diff 和 git diff --check。\
> \
> 提交：\
> \
> \`feat(lab6): implement SJF scheduler\`\
> \
> 推送到 origin/lab6。\
> \
> 不要 force push，不要 reset，不要覆盖其他组员提交。\
> \
> \## 十、最终交付\
> \
> 请提供：\
> \
> 1\. 修改文件清单；\
> 2\. SJF 算法实现说明；\
> 3\. CPU Burst 预测机制；\
> 4\. 调度类接入过程；\
> 5\. 测试程序设计；\
> 6\. QEMU 运行结果；\
> 7\. 平均等待时间和平均周转时间；\
> 8\. 遇到的 Bug 和修复方式；\
> 9\. Git commit SHA；\
> 10\. 远程推送结果。\
> \
> 完成后停止，不要开始其他算法或学习讲解。

<details><summary>17 previous messages</summary>

> 我先核对 `12a0eb4`、工作区和其他组员的提交，确认当前调度框架已包含作者学号及 upstream 配置，然后只在允许的文件范围内实现 SJF。
>
> `12a0eb4` 已与 `origin/lab6` 一致，工作区干净，且 Lab6 标记已替换为 `2413669`。现在检查现有运行队列接口、Makefile 自动收集规则和构建目标，避免影响 RR/Stride 负责人文件。
>
> 实现方案确定：SJF 使用现有 `run_link` 作为按预测 Burst 稳定排序的运行队列；新增独立 Burst 统计字段，不复用 Stride/RR 字段。`SCHED_POLICY` 只在编译期选择调度类，通用调度路径不变。
>
> <details><summary>Created 3 files, edited 4 files</summary>
>
> - Wrote `./code/Makefile` (+2 -0)
> - Wrote `./code/kern/process/proc.c` (+3 -0)
> - Wrote `./code/kern/process/proc.h` (+3 -0)
> - Wrote `./code/kern/schedule/sched.c` (+6 -1)
> - Wrote `./code/kern/schedule/sjf_sched.c` (+116 -0)
> - Wrote `./code/kern/schedule/sjf_sched.h` (+9 -0)
> - Wrote `./code/user/sjf.c` (+152 -0)
>
> </details>
>
> SJF 调度类和测试程序已加入。现在按指定流程清理构建产物，并用 `SCHED_POLICY=sjf_sched_class` 编译、链接 `sjf` 测试内核；先解决所有编译/链接问题，再启动 QEMU。
>
> 首次构建只发现一个可移植性问题：课程内核没有提供 `UINT32_MAX` 宏。改为显式 `uint32_t` 最大值定义后继续构建。
>
> <details><summary>Edited a file</summary>
>
> - Wrote `./code/kern/schedule/sjf_sched.c` (+5 -3)
>
> </details>
>
> 第二次构建发现用户态没有链接 `printf`，现有用户库实际提供的是 `cprintf`。我会改用项目已有的 `cprintf`，随后继续构建。
>
> <details><summary>Edited a file</summary>
>
> - Wrote `./code/user/sjf.c` (+20 -20)
>
> </details>
>
> `build-sjf` 已成功编译并链接。现在启动 QEMU，观察调度类输出、三次 Burst 的进程顺序、wait/exit、统计结果和最终内存检查。
>
> SJF 测试已在 QEMU 中完整跑到 `init check memory pass`，调度顺序和统计结果正常。QEMU 随后停留在内核监控循环持续输出提示符，我会终止该测试会话，保留已捕获的完整结果。
>
> QEMU 已确认第一轮按创建顺序执行，后续轮次短作业优先，最终内存检查通过。为覆盖空队列、重复/稳定排序、零 Burst 和计数器上限等边界，我会在仓库外用临时测试桩直接运行当前 `sjf_sched.c`。
>
> <details><summary>Created 4 files</summary>
>
> - Wrote `/tmp/lab6_sjf_test/include/list.h` (+59 -0)
> - Wrote `/tmp/lab6_sjf_test/include/proc.h` (+21 -0)
> - Wrote `/tmp/lab6_sjf_test/include/sched.h` (+26 -0)
> - Wrote `/tmp/lab6_sjf_test/test_sjf.c` (+103 -0)
>
> </details>
>
> 临时边界测试全部通过：空队列、相同预测值 FIFO、指数平均、非抢占、零 Burst 与计数器溢出均符合设计。接下来验证默认 `SCHED_POLICY` 构建仍只受未完成的 RR 类影响，并做最终差异审查。
>
> 最终 SJF QEMU 运行再次通过：平均周转时间 366 ms、平均等待时间 186 ms，输出包含 `all user-mode processes have quit` 和 `init check memory pass`。现在检查最终差异，确认没有修改 RR/Stride 负责人文件。
>
> 最终差异只包含允许的 7 个文件，且远程 `origin/lab6` 仍与起始提交一致，没有其他组员新增提交需要保留。现在暂存、检查并提交。
>
> SJF 已提交，SHA 为 `f147285ef89042de0e8277a252b64a555cadc50d`。现在推送到 `origin/lab6` 并核对远端 SHA。
</details>

Lab6 Challenge 1 非抢占式 SJF 已实现、验证、提交并推送。

**1. 修改文件**

- [proc.h](./code/kern/process/proc.h:68)：新增 SJF CPU Burst 字段。
- [proc.c](./code/kern/process/proc.c:115)：初始化 SJF 字段。
- [sched.c](./code/kern/schedule/sched.c:10)：支持编译期选择调度类。
- [sjf_sched.c](./code/kern/schedule/sjf_sched.c:38)：实现 SJF 调度类。
- [sjf_sched.h](./code/kern/schedule/sjf_sched.h:1)：声明 `sjf_sched_class`。
- [Makefile](./code/Makefile:2)：增加 `SCHED_POLICY` 配置。
- [sjf.c](./code/user/sjf.c:1)：SJF 测试程序。

未修改 `default_sched.c`、`default_sched_stride.c`、`priority.c` 或其他组员负责的调度实现。

**2. SJF 实现说明**

新增进程字段：

```c
uint32_t sjf_burst_estimate;
uint32_t sjf_burst_ticks;
bool sjf_burst_active;
```

`alloc_proc()` 将预测值初始化为 1 tick，当前 Burst 计数为 0，Burst 状态为 false，原有 Lab2–Lab6 初始化全部保留。

运行队列按 `sjf_burst_estimate` 升序维护：

- `sjf_enqueue()` 更新已完成 Burst 的预测值，再稳定插入队列。
- 只有预测值严格更小时才插到已有进程之前，因此相同预测值保持 FIFO。
- `sjf_dequeue()` 清除 `proc->rq`、重新初始化 `run_link`、减少 `proc_num`，并将进程标记为开始新 Burst。
- `sjf_pick_next()` 返回队首进程；空队列返回 `NULL`。
- `sjf_proc_tick()` 只累加当前 Burst tick，不设置 `need_resched`。

**3. CPU Burst 预测**

使用：

```text
estimate_new = (actual + estimate_old + 1) / 2
```

这里 `alpha = 0.5`，最后的 `+1` 用于整数除法下的就近舍入。

预测值限制在 `[1, UINT32_MAX]`：

- 实际 Burst 为 0 时，预测值不会降到 0。
- 所有中间计算使用 `uint64_t`，避免乘法或加法溢出。
- `sjf_burst_ticks` 达到 `UINT32_MAX` 后不再递增。

进程主动 `yield` 时会在重新入队时更新预测值；进程阻塞后由 `wakeup_proc()` 唤醒时，同样会在 enqueue 中更新预测值。

**4. 调度类接入**

Makefile 增加：

```make
SCHED_POLICY ?= default_sched_class
KCFLAGS += -DSCHED_POLICY=$(SCHED_POLICY)
```

`sched.c` 使用：

```c
#ifndef SCHED_POLICY
#define SCHED_POLICY default_sched_class
#endif

sched_class = &SCHED_POLICY;
```

因此支持：

```text
default_sched_class
stride_sched_class
sjf_sched_class
```

通用 `schedule()` 没有任何算法分支，仍统一通过 `sched_class` 的 enqueue、pick_next、dequeue 接口工作。

SJF 构建方式：

```bash
make -C code clean
make -C code SCHED_POLICY=sjf_sched_class build-sjf
make -C code SCHED_POLICY=sjf_sched_class qemu
```

**5. 测试程序设计**

`user/sjf.c` 创建三个子进程：

- `long`：100 ms × 3
- `medium`：60 ms × 3
- `short`：20 ms × 3

每个子进程前两次 Burst 后调用 `yield()`，第三次结束后 `exit()`。父进程使用 `waitpid()` 回收，并从退出码高低 16 位分别取得完成时间和实际 CPU 时间，避免依赖共享内存。

时间由 `gettime_msec()` 测量，精度约为 10 ms。

**6. QEMU 运行结果**

关键运行顺序：

```text
第一轮：long -> medium -> short
第二轮：short -> medium -> long
第三轮：short -> medium -> long
```

短作业在学习到预测值后优先执行，且 100 ms 的 long Burst 没有被时钟中断切分，验证了非抢占行为。

最终输出：

```text
SJF result long   CPU=300 ms turnaround=540 ms waiting=240 ms
SJF result medium CPU=180 ms turnaround=340 ms waiting=160 ms
SJF result short  CPU=60  ms turnaround=220 ms waiting=160 ms

SJF average turnaround=366 ms average waiting=186 ms
all user-mode processes have quit.
init check memory pass.
```

QEMU 在测试完成后进入内核监控循环，测试会话由超时机制终止；功能测试本身已完整通过。

**7. 平均指标**

```text
平均周转时间：366 ms
平均等待时间：186 ms
```

**8. 遇到的 Bug 与修复**

- 内核环境没有定义 `UINT32_MAX`：改用显式 `((uint32_t)-1)`。
- 用户态库没有 `printf()`：改用项目提供的 `cprintf()`。
- QEMU 完成后内核监控持续输出 `K>`：测试命令在确认最终内存检查后终止 QEMU，不属于功能失败。

额外边界测试通过：

- 空运行队列
- 相同预测值的稳定 FIFO
- 指数平均预测
- 零 Burst
- tick 计数器上限
- 时钟 tick 不设置 `need_resched`
- 重复入队和非法出队由断言保护
- 默认构建仍只缺少 RR 的 `default_sched_class`

**9. 算法分析**

- 本实现是非抢占 SJF：`sjf_proc_tick()` 不设置 `need_resched`，只有 yield、阻塞、退出等路径才触发重新调度。
- 真实 CPU Burst 无法预知，因此使用历史测量预测下一次 Burst。
- 指数平均法让近期 Burst 占 50% 权重，同时保留历史趋势，避免单次异常完全改变预测。
- 稳定排序保证相同预测值不会打乱已有 FIFO 顺序。
- SJF 优点是在 Burst 可预测时降低平均等待时间。
- 缺点是长作业可能饥饿，且预测错误会影响短期效果。
- 改进方法包括 aging、限制连续获胜次数、设置最大等待阈值或将 SJF 作为反馈调度的一部分。
- 与 RR 相比，SJF 减少切换开销但响应时间不稳定；与 Stride 相比，SJF 关注 Burst 长度而非长期 CPU 份额；与 FCFS 相比，SJF 避免长作业阻塞后续短作业。

**10. Git**

Commit SHA：

```text
f147285ef89042de0e8277a252b64a555cadc50d
```

推送成功：

```text
12a0eb4..f147285  lab6 -> lab6
```

工作区干净，`origin/lab6` 与本地 HEAD 一致。

> # Lab6 公共问题修复任务：DEBUG_GRADE 提前终止与 SLOB 页面回收
>
> 你正在操作仓库：
>
>
>
> `/home/win/oslab/OS-Lab`
>
>
>
> 当前分支：`lab6`
>
>
>
> 本次任务基于已经完成的 Lab6 最新代码进行修复。RR、Stride、SJF、FCFS、固定优先级调度器均已有实现，请不要重新实现这些算法。
>
> ## 一、任务目标
>
> 目前 Lab6 存在两个公共问题：
>
> ### 问题 A：make grade 只能获得 30/60
>
> 已知现象：
>
> - RR Scheduler 测试通过，10/10。
> - Stride Scheduler 测试通过，10/10。
> - 基础内存管理与启动检查通过，10/10。
> - priority 用户程序测试失败，损失 30 分。
> - 普通 QEMU 运行 priority 能够正常结束，并通过进程内存回收检查。
> - make grade 使用 DEBUG_GRADE 编译，导致测试提前终止。
>
> 初步定位：
>
>
>
> `kern/trap/trap.c` 中：
> ```cpp
> #define TICK_NUM 100
>
> static void print_ticks()
> {
>     cprintf("%d ticks\n", TICK_NUM);
> #ifdef DEBUG_GRADE
>     cprintf("End of Test.\n");
>     panic("EOT: kernel seems ok.");
> #endif
> }
> ```
>
> 时钟频率为 100Hz，100 tick 对应约 1000ms。
>
>
>
> 但 `user/priority.c` 中：
> ```cpp
> #define MAX_TIME 2000
> ```
>
> 子进程需要运行超过 2000ms 才会正常退出。
>
>
>
> 因此 DEBUG_GRADE 在第 100 个 tick 提前终止，导致 priority 无法完成。
>
>
>
> 要求：
>
> 1. 保留正常运行模式下的时钟中断行为。
> 2. 保留 TICK_NUM=100 的时钟统计周期，不要为了延长测试时间而随意改变普通时钟节拍。
> 3. 单独调整 DEBUG_GRADE 下的提前终止机制。
> 4. 评分模式必须允许 priority 完成超过 2000ms 的运行、所有子进程退出、父进程 wait 和最终内存检查。
> 5. 建议将 DEBUG_GRADE 的失败保护时间调整到至少 5 秒，例如 500 tick，或者采用更合理的独立超时机制。
> 6. 不能简单删除所有超时保护，避免程序真正死循环时评分进程无限运行。
> 7. 保证测试正常完成时仍然能够进入 readline，使 grade.sh 的 GDB 断点机制正常工作。
> 8. 不得通过修改 priority.c、降低 MAX_TIME 或修改评分输出匹配规则来绕过问题。
>
> 请分析 `interrupt_handler()`、`print_ticks()`、`clock_init()` 和 `tools/grade.sh` 的实际执行关系，选择最小且合理的修改方案。
>
> ### 问题 B：matrix 和 forktest 内存回收检查失败
>
> 已知现象：
>
> - matrix 用户程序运行成功，但最后内存回收检查失败。
> - forktest 用户程序运行成功，但最后内存回收检查失败。
> - RR 和 Stride 均可复现。
> - matrix 结束后比初始状态少 2 页。
> - forktest 结束后比初始状态少 3 页。
> - 初步诊断显示问题与 SLOB arena 扩张有关。
> - 进程页表、用户页面、内核栈和进程控制块均需要正确释放。
>
> 重点检查：
>
> - `kern/mm/kmalloc.c`
> - `kern/mm/kmalloc.h`
> - `kern/mm/pmm.c`
> - `kern/mm/pmm.h`
> - `kern/mm/memlayout.h`
> - `kern/process/proc.c`
> - `kern/mm/vmm.c`
>
> 目前 SLOB 的主要实现：
>
> 1. `slob_alloc()` 在空闲链表中寻找空间。
> 2. 没有足够空间时，通过 `__slob_get_free_page()` 向 PMM 申请一个页面。
> 3. 通过 `slob_free(cur, PAGE_SIZE)` 将新页面加入空闲链表。
> 4. `kfree()` 释放小对象时调用 `slob_free()`。
> 5. `slob_free()` 合并相邻空闲块，但目前没有将完全空闲的 arena 页面归还给 PMM。
>
> 请先通过源码分析和适当的临时诊断确认实际页面流向，不要未经验证就认定所有差额都来自 SLOB。
>
>
>
> 要求实现正确的 SLOB arena 页面回收机制：
>
> 1. 当一个 SLOB arena 页面中的所有小对象均已释放，且不存在任何仍在使用的块时，应允许将整个页面归还给 PMM。
> 2. 必须确保不会释放仍包含有效分配对象的页面。
> 3. 必须保证空闲链表不再引用已经归还给 PMM 的页面。
> 4. 必须正确维护 `slobfree` 游标、空闲链表前后关系和锁状态。
> 5. 必须妥善处理相邻页面合并的情况。当前 SLOB 使用地址有序的空闲链表，不能简单认为一个 `units >= PGSIZE / SLOB_UNIT` 的空闲块就一定能直接释放。
> 6. 可以考虑禁止跨页面合并，并在完整页面恢复为空闲块时释放；也可以设计其他具有明确页面归属信息的实现。请结合现有代码选择风险较低的方案。
> 7. 注意区分新申请页面时的 `slob_free(cur, PAGE_SIZE)` 和真正释放对象时的 `slob_free()`，不能导致刚申请的页面立即被释放，否则会出现反复申请、释放甚至死循环。
> 8. 大块分配路径也需要考虑：`bigblock_t` 元数据本身来自 SLOB，释放大块后，若其元数据所在 arena 页面完全空闲，也应该能够正常回收。
> 9. 必须在页面从空闲链表中安全移除后才调用 PMM 的 `free_pages()`。
> 10. 如果需要修改 `struct Page` 或相关数据结构，必须说明必要性，尽量减少对原有内存管理框架的影响。
> 11. 可以顺便修复 `__slob_free_pages()` 中 `kva2page(kva)` 的指针类型编译警告，但不要扩大修改范围。
>
> 特别注意：
>
>
>
> 不能通过以下方式解决问题：
>
> - 修改 `init_main()`，让其忽略 free_pages_before 和 free_pages_after 的差异。
> - 将允许的内存泄漏页数写死为 2 或 3。
> - 修改 `nr_free_pages()` 的返回值。
> - 修改 Best-Fit PMM 统计逻辑来掩盖问题。
> - 通过删除进程、页表或内核栈释放代码来规避检查。
> - 修改 matrix、forktest 或其他用户测试程序来规避检查。
>
> 最终要求：所有进程退出并被回收后，`nr_free_pages()` 必须恢复到运行测试前的数值。
>
> ## 二、修改范围约束
>
> 本次任务只解决上述两个公共问题。
>
>
>
> 允许重点修改：
>
> - `kern/trap/trap.c`
> - `kern/mm/kmalloc.c`
> - 必要时修改与 SLOB 页面管理直接相关的数据结构。
>
> 不得修改：
>
> - `tools/grade.sh`
> - `tools/inject.py`
> - `tools/test_lab6.c`
> - `user/priority.c`
> - `user/matrix.c`
> - `user/forktest.c`
>
> 不要重新实现 RR、Stride、SJF、FCFS 或固定优先级调度器。
>
>
>
> 不要回退或覆盖其他组员的提交。
>
>
>
> 保留现有学号标记及所有 Lab 注释。不要删除 `YOUR CODE` 以外已经完成的实验标记。
>
> ## 三、测试与验收要求
>
> ### 1. 编译测试
>
> 执行完整 clean build：
> ```css
> make -C code clean
> make -C code
> ```
>
> 确认：
>
> - 所有内核源文件编译通过。
> - 所有用户程序编译通过。
> - 内核链接成功。
> - 不产生新的编译错误或链接错误。
>
> ### 2. 官方评分测试
>
> 使用现有 GDB Wrapper：
> ```ruby
> make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper
> ```
>
> 目标：
> ```
> Total Score: 60/60
> ```
>
> 不得修改评分脚本和评分测试代码。
>
> ### 3. 内存回收测试
>
> 分别运行：
>
> - matrix
> - forktest
>
> 至少在以下调度策略下验证：
>
> - default_sched_class（RR）
> - stride_sched_class（Stride）
>
> 另外使用 sjf_sched_class 进行回归测试，确认 SJF 没有受到 SLOB 修改的影响。
>
>
>
> 重点记录：
> ```
> free_pages_before
> free_pages_after
> ```
>
> 要求二者完全相等。
>
>
>
> 必须观察到：
> ```sql
> all user-mode processes have quit.
> init check memory pass.
> ```
>
> ### 4. 额外检查
>
> 检查：
>
> - 连续申请和释放小对象。
> - 同一 arena 页面中存在多个对象时的部分释放。
> - 一个 arena 页面完全空闲时的回收。
> - 多个相邻 arena 页面的释放。
> - bigblock 分配及释放。
> - SLOB 页面回收后再次申请时是否能够正常工作。
> - 空闲链表是否存在悬空指针。
> - 是否出现重复释放、重复插入或 PMM 元数据损坏。
>
> 可以增加临时诊断代码或独立测试，但不要修改正式测试文件，临时诊断完成后必须清理。
>
> ## 四、Git 要求
>
> 建议分成两个独立提交，方便审查和回滚：
>
>
>
> 第一个：
> ```scss
> fix(lab6): extend DEBUG_GRADE timeout
> ```
>
> 第二个：
> ```scss
> fix(mm): reclaim empty SLOB arena pages
> ```
>
> 每个提交都应包含对应测试结果。
>
>
>
> 暂时不要 push，先完成修改、测试和代码审查，并向我报告：
>
> 1. 修改了哪些文件。
> 2. 两个问题的根本原因。
> 3. 采用了什么修复方案。
> 4. 关键代码及其原理。
> 5. 所有测试命令和完整测试结果。
> 6. `git diff --stat`。
> 7. `git status --short --branch`。
> 8. 两个 commit 的 SHA。
>
> 如果某项测试失败，不要声称完成，也不要为了获得满分修改测试标准。先保留现场并报告失败原因。

<details><summary>30 previous messages</summary>

> 我先核对当前 `lab6` 工作区、最新调度器提交和远程基线，然后分别定位 DEBUG_GRADE 的终止路径与 SLOB arena 扩展/回收路径。修复会保持两个问题独立提交，暂不推送。
>
> <details><summary>Ran 4 commands</summary>
>
> - Ran `git status --short --branch`
> - Ran `git branch --show-current`
> - Ran `git log -10 --oneline --decorate --graph`
> - Ran `git rev-parse HEAD origin/lab6 lab6@{upstream}`
>
> </details>
>
> 工作区干净，最新提交 `9ed27f4` 与远程一致。接下来读取实际超时和评分交互代码，并检查其他调度器是否已改动 tick/need_resched 语义，避免公共修复破坏已有算法。
>
> <details><summary>Explored 9 files, 3 searches</summary>
>
> - Read `./code/kern/trap/trap.c`
> - Read `./code/kern/driver/clock.c`
> - Read `./code/kern/driver/clock.h`
> - Searched for `DEBUG_GRADE|End of Test|ticks|panic|break|readline|gdb|GRADE` in `grade.sh`
> - Read `./code/tools/grade.sh`
> - Read `./code/user/priority.c`
> - Read `./code/tools/test_lab6.c`
> - Read `./code/tools/test_lab6.h`
> - Searched for `Test RR Scheduler|Test Stride Scheduler|End of Test|readline|DEBUG_GRADE` in `code`
> - Read `./code/kern/debug/kmonitor.c`
> - Searched for `test_lab6_rr_scheduler|test_lab6_stride_scheduler` in `kern`
> - Read `./code/tools/inject.py`
>
> </details>
>
> 问题 A 的根因已确认：`print_ticks()` 在 DEBUG_GRADE 下每 100 tick 直接 panic，而正常关机保护是 1000 tick。最小修复是把评分失败保护从周期打印函数中移出，改为独立的 500 tick 上限；正常 100 tick 输出和 1000 tick 关机行为保持不变。
>
> <details><summary>Edited a file, explored a list, ran 2 commands</summary>
>
> - Wrote `./code/kern/trap/trap.c` (+9 -4)
>
> <details><summary>Explored a list</summary>
>
> - Listed files in `lab5-gdb-wrapper`
>
> </details>
>
> - Ran `git diff --check`
>
> - Ran `git diff -- code/kern/trap/trap.c`
>
> </details>
>
> 先验证问题 A 独立修复：执行 clean build，再运行官方 GDB 评分。若评分仍有非超时问题，将保留现场，不提前进入 SLOB 修改。
>
> <details><summary>Ran 3 commands</summary>
>
> - Ran `make -C code clean`
> - Ran `make -C code`
> - Ran `make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper`
>
> </details>
>
> 问题 A 验证成功：官方评分已达到 `60/60`，priority 在 DEBUG_GRADE 下完成，GDB 断点机制正常。现在创建第一个独立提交，随后再处理 SLOB 页面回收。
>
> <details><summary>Ran 7 commands</summary>
>
> - Ran `git diff --check`
> - Ran `git diff --stat`
> - Ran `git status --short --branch`
> - Ran `git add code/kern/trap/trap.c`
> - Ran `git diff --cached --check`
> - Ran `git diff --cached --stat`
> - Ran `git commit -m "fix(lab6): extend DEBUG_GRADE timeout"`
>
> </details>
>
> 第一个提交已创建：`001521a`。现在分析 SLOB 的 arena 归属、空闲块合并和大块元数据生命周期，先复现 matrix/forktest 的页差，再做最小改动。
>
> <details><summary>Explored 2 files, a search, ran 3 commands</summary>
>
> <details><summary>Explored 2 files, a search</summary>
>
> - Read `./code/kern/mm/kmalloc.c`
> - Read `./code/kern/mm/kmalloc.h`
> - Searched for `slob|bigblock|SLOB|kallocated|kmalloc_init|__slob` in `kmalloc.c`
>
> </details>
>
> - Ran `git log --oneline --all -- code/kern/mm/kmalloc.c | sed -n '1,80p'`
>
> - Ran `for ref in bfc2742 193690a 56ff72e 1fccbe8 237f9ec; do echo $ref; git show $ref:code/kern/mm/kmalloc.c 2>/dev/null | sha256sum; done`
>
> - Ran `git grep -n 'slob_free_pages\|slobfree\|SLOB_UNITS(PAGE_SIZE)' $(git for-each-ref --format='%(refname)' refs/heads refs/remotes) -- code/kern/mm/kmalloc.c 2>/dev/null | sed -n '1,200p'`
>
> </details>
>
> 发现本地 `lab5` 已有一版 SLOB 页面回收补丁，可作为已验证参考。我会先审查其安全性和边界，再决定是否移植或适配，而不是直接覆盖当前文件。
>
> <details><summary>Ran 3 commands</summary>
>
> - Ran `git show lab5:code/kern/mm/kmalloc.c | nl -ba | sed -n '70,360p'`
> - Ran `git diff lab6..lab5 -- code/kern/mm/kmalloc.c | sed -n '1,340p'`
> - Ran `git show 193690a:code/kern/mm/kmalloc.c | nl -ba | sed -n '80,340p'`
>
> </details>
>
> SLOB 根因还需要精确复现。我先在未修改 `kmalloc.c` 的情况下运行 matrix/forktest，确认页差确实存在；随后移植 Lab5 的安全思路，并补上禁止跨页合并这一必要修正。
>
> <details><summary>Ran 6 commands</summary>
>
> - Ran `make -C code clean`
> - Ran `make -C code build-matrix`
> - Ran `timeout 15s make -C code qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code build-forktest`
> - Ran `timeout 15s make -C code qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
>
> </details>
>
> 复现结果与描述一致：matrix `31532 -> 31530`，forktest `31532 -> 31529`。修复将采用“禁止跨页合并 + 释放后回收完整单页 arena”的方案，页面归属明确，不需要修改 `struct Page`。
>
> <details><summary>Edited a file, ran 3 commands</summary>
>
> - Wrote `./code/kern/mm/kmalloc.c` (+53 -4)
> - Ran `git diff --check`
> - Ran `make -C code obj/kern/mm/kmalloc.o`
> - Ran `git diff --stat`
>
> </details>
>
> SLOB 修复已编译，原 `kva2page` 类型警告也已消除。先验证 RR 下 matrix/forktest 的页数恢复，再跑 Stride 和 SJF 回归。
>
> <details><summary>Ran 6 commands</summary>
>
> - Ran `make -C code clean`
> - Ran `make -C code build-matrix`
> - Ran `timeout 15s make -C code qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code build-forktest`
> - Ran `timeout 15s make -C code qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
>
> </details>
>
> RR 下 matrix 与 forktest 均已恢复为 `init check memory pass`。继续验证 Stride 和 SJF 下的相同回收路径。
>
> <details><summary>Ran 12 commands</summary>
>
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=stride_sched_class build-matrix`
> - Ran `timeout 15s make -C code SCHED_POLICY=stride_sched_class qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=stride_sched_class build-forktest`
> - Ran `timeout 15s make -C code SCHED_POLICY=stride_sched_class qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=sjf_sched_class build-matrix`
> - Ran `timeout 15s make -C code SCHED_POLICY=sjf_sched_class qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=sjf_sched_class build-forktest`
> - Ran `timeout 15s make -C code SCHED_POLICY=sjf_sched_class qemu | awk '/kernel_execve/{show=1} show && (/free pages/ || /init check memory pass/ || /user panic/){print} /free pages/ || /init check memory pass/ || /user panic/{exit}'`
>
> </details>
>
> 为覆盖用户测试未直接触达的边界，我会加入临时 `SLOB_SELF_TEST`：验证单页部分占用时不误释放、整页释放可归还、相邻 arena 页、释放后复用以及 bigblock 元数据页回收。测试后立即移除诊断代码。
>
> <details><summary>Edited a file, ran 3 commands</summary>
>
> - Wrote `./code/kern/mm/kmalloc.c` (+67 -0)
> - Ran `make -C code clean`
> - Ran `make -C code DEFS=-DSLOB_SELF_TEST`
> - Ran `timeout 10s make -C code qemu | awk '/SLOB self test|kernel panic|assert/{print} /SLOB self test/{exit}'`
>
> </details>
>
> 独立 SLOB 边界测试通过：`31536 -> 31536`，覆盖部分占用页、整页释放、相邻 arena、释放后复用和 bigblock 元数据页。现在移除临时测试代码，保留正式修复。
>
> <details><summary>Edited 2 files, ran 21 commands</summary>
>
> - Wrote `./code/kern/mm/kmalloc.c` (+0 -67)
> - Wrote `./code/kern/process/proc.c` (+3 -0)
> - Ran `make -C code clean`
> - Ran `make -C code build-matrix`
> - Ran `timeout 5s make -C code qemu | awk '/init page check|init check memory pass|user panic/{print} /init page check|init check memory pass|user panic/{exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code build-forktest`
> - Ran `timeout 5s make -C code qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=stride_sched_class build-matrix`
> - Ran `timeout 5s make -C code SCHED_POLICY=stride_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=stride_sched_class build-forktest`
> - Ran `timeout 5s make -C code SCHED_POLICY=stride_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=sjf_sched_class build-matrix`
> - Ran `timeout 5s make -C code SCHED_POLICY=sjf_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=sjf_sched_class build-forktest`
> - Ran `timeout 5s make -C code SCHED_POLICY=sjf_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Wrote `./code/kern/process/proc.c` (+0 -3)
> - Ran `git status --short --branch`
> - Ran `git diff --name-status`
> - Ran `git diff --check`
>
> </details>
>
> 三种调度器下 matrix/forktest 均已恢复；记录到的页检查均为 `31533 -> 31533`。临时诊断代码已全部移除，现在重新运行 clean build 和官方 60 分评分验证最终状态。
>
> <details><summary>Ran 3 commands</summary>
>
> - Ran `make -C code clean`
> - Ran `make -C code`
> - Ran `make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper`
>
> </details>
>
> 最终 clean build 无新增警告/错误（仅保留原有 `testbss.c` 越界测试警告），官方评分再次为 `60/60`。现在创建第二个独立提交，不推送。
>
> <details><summary>Ran 13 commands</summary>
>
> - Ran `git diff --check`
> - Ran `git diff --stat`
> - Ran `git status --short --branch`
> - Ran `git diff -- code/kern/mm/kmalloc.c`
> - Ran `git add code/kern/mm/kmalloc.c`
> - Ran `git diff --cached --check`
> - Ran `git diff --cached --stat`
> - Ran `git diff --cached --name-status`
> - Ran `git commit -m "fix(mm): reclaim empty SLOB arena pages"`
> - Ran `git log -2 --format='%H%n%s%n'`
> - Ran `git status --short --branch`
> - Ran `git diff --stat 9ed27f4..HEAD`
> - Ran `git diff --stat HEAD^..HEAD; git diff --stat HEAD^^..HEAD^`
>
> </details>
</details>

两个公共问题已修复，并按两个独立提交保存；按要求暂未推送。

**1. 修改文件**

- [trap.c](./code/kern/trap/trap.c:20)
- [kmalloc.c](./code/kern/mm/kmalloc.c:90)

未修改 `grade.sh`、`inject.py`、评分测试、priority/matrix/forktest 用户程序或任何调度算法。

最终累计差异：

```text
code/kern/mm/kmalloc.c | 57 ++++++++++++++++++++++++++++++++++++++++++++++----
code/kern/trap/trap.c  | 13 ++++++++----
2 files changed, 62 insertions(+), 8 deletions(-)
```

**2. 问题 A 根因与修复**

根因是 `print_ticks()` 在每次 100 tick 周期输出时，DEBUG_GRADE 下立即执行：

```c
panic("EOT: kernel seems ok.");
```

priority 需要运行超过 2000 ms，因此在约 1000 ms 时被提前终止。

修复方式：

- `print_ticks()` 恢复为只输出 `100 ticks`。
- DEBUG_GRADE 的超时独立检查移动到 `IRQ_S_TIMER` 分支。
- 超时设置为 `DEBUG_GRADE_TIMEOUT_TICKS = 500`，约 5 秒。
- 正常模式下的 100 tick 输出、1000 tick `sbi_shutdown` 逻辑不变。
- 测试正常结束后仍进入 `kmonitor -> readline`，GDB 断点机制正常。
- 真正死循环时仍会在 5 秒后 panic，不会无限运行。

**3. 问题 B 根因**

SLOB 向 PMM 申请 arena 页面后，页面会作为空闲块永久留在 `arena` 地址有序链表中。即使所有小对象都被释放，`kfree()` 也只合并空闲块，从未将从 PMM 获得的完整页面归还。

另外，原实现允许相邻物理页跨页合并。跨页合并后，一个完整空闲页面可能变成更大的空闲块，无法仅根据 `units == PAGE_SIZE / SLOB_UNIT` 识别并释放。

**4. SLOB 修复方案**

- 新增 `slob_same_page()`，禁止跨 arena 页面合并。
- 新增 `slob_release_empty_pages()`：
  - 查找页对齐且 `units == PAGE_SIZE / SLOB_UNIT` 的完整空闲页。
  - 在锁内先从 SLOB 空闲链表安全移除。
  - 如果 `slobfree` 指向被移除页面，则回退到前驱节点。
  - 解锁后才调用 PMM `free_pages()`。
  - 循环回收所有可回收 arena 页。
- 普通 `kfree()` 后调用页面回收。
- bigblock 路径先释放大数据页，再释放其 SLOB 元数据，然后回收可能完全空闲的元数据 arena 页。
- bigblock 分配失败后释放元数据时，同样尝试回收 arena 页。
- 新页面申请时的 `slob_free(cur, PAGE_SIZE)` 不会触发页面回收，避免申请后立即释放的死循环。
- 修复 `__slob_free_pages()` 的 `kva2page()` 参数类型警告。
- 未修改 `struct Page`。

**5. 测试结果**

问题 A 官方评分：

```bash
make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper
```

结果：

```text
RR Scheduler:        OK
Stride Scheduler:    OK
check output:        OK
Total Score: 60/60
```

修复前内存基线：

```text
matrix:   31532 -> 31530
forktest: 31532 -> 31529
```

修复后三种调度器结果：

```text
RR matrix:       31533 -> 31533
RR forktest:     31533 -> 31533
Stride matrix:   31533 -> 31533
Stride forktest: 31533 -> 31533
SJF matrix:      31533 -> 31533
SJF forktest:    31533 -> 31533
```

所有运行均到达：

```text
all user-mode processes have quit.
init check memory pass.
```

临时 SLOB 边界测试通过：

```text
SLOB self test PASS: free pages 31536 -> 31536
```

该测试覆盖：

- 同一 arena 页面多个对象的部分释放
- 完整页面释放并归还 PMM
- 相邻 arena 页面
- 页面释放后再次分配
- bigblock 数据页与元数据页回收
- 未错误释放仍含有效对象的页面

临时测试和 `proc.c` 诊断输出均已删除。

**6. Clean build**

```bash
make -C code clean
make -C code
```

结果：

- 所有内核源文件编译成功。
- 所有用户程序编译成功。
- 内核和 `ucore.img` 链接成功。
- `kmalloc.c` 原有指针类型警告已消除。
- 仅剩 `testbss.c` 原有测试数组越界警告，与本次修改无关。

**7. Git 状态**

```text
## lab6...origin/lab6 [ahead 2]
```

工作区干净，尚未推送。

第一个提交：

```text
001521ae3b927c0c5e525578508a3784af689382
fix(lab6): extend DEBUG_GRADE timeout
```

第二个提交：

```text
0410172ddea5e5a90a36622dc1907120e71c8b46
fix(mm): reclaim empty SLOB arena pages
```

**8. 远程状态**

按要求暂未执行 `git push`。本地领先 `origin/lab6` 两个提交，远程仍停留在 `9ed27f4`。

> 请对当前 Lab6 的 SLOB 页面回收实现进行一次小范围并发安全修复。
>
>
>
> 仓库：`/home/win/oslab/OS-Lab`
>
>
>
> 当前分支：`lab6`
>
>
>
> 目前已有两个本地提交：
>
> - `001521a fix(lab6): extend DEBUG_GRADE timeout`
> - `0410172 fix(mm): reclaim empty SLOB arena pages`
>
> 这两个提交已经完成测试，暂时不要修改或重写它们。
>
> ### 发现的问题
>
> 在 `kern/mm/kmalloc.c` 的 `slob_release_empty_pages()` 中：
> ```cpp
> slob_t *prev = &arena;
> slob_t *cur = arena.next;
> slob_t *victim = NULL;
> unsigned long flags;
>
> spin_lock_irqsave(&slob_lock, flags);
> ```
>
> 其中 `arena.next` 在进入临界区之前就被读取。
>
>
>
> 当前项目的 `kern/sync/sync.h` 中：
> ```scss
> #define spin_lock_irqsave(l, f) local_intr_save(f)
> ```
>
> 因此链表读取也必须处于关中断保护的临界区内。
>
> ### 修改要求
>
> 1. 将 `prev`、`cur` 改为先声明，再在 `spin_lock_irqsave()` 之后初始化。
> 2. 每次循环都必须在获得临界区保护后读取 `arena.next`。
> 3. 保持原有完整空闲页面识别条件。
> 4. 保持 `slobfree` 指针更新逻辑。
> 5. 保持先从链表移除、解锁后再调用 `__slob_free_pages()` 的顺序。
> 6. 不要改变跨页合并限制。
> 7. 不要改变 bigblock 释放流程。
> 8. 不要修改 `trap.c`、调度算法、用户测试程序或评分脚本。
>
> ### 测试要求
>
> 完成后执行：
> ```css
> make -C code clean
> make -C code
> ```
>
> 然后执行：
> ```ruby
> make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper
> ```
>
> 继续验证：
>
> - RR matrix
> - RR forktest
> - Stride matrix
> - Stride forktest
> - SJF matrix
> - SJF forktest
>
> 确认所有测试的 `free_pages_before` 和 `free_pages_after` 相等。
>
>
>
> 执行：
> ```css
> git diff --check
> git status --short --branch
> ```
>
> ### Git 要求
>
> 保留之前两个独立提交，不要 amend 或 rebase。
>
>
>
> 本次修复单独创建第三个提交：
> ```scss
> fix(mm): protect SLOB reclaim list traversal
> ```
>
> 暂时不要 push。
>
>
>
> 最后报告修改内容、测试结果、commit SHA 和 Git 状态。

<details><summary>8 previous messages</summary>

> 我先确认当前 `lab6` 工作区及 `0410172` 之后的提交状态，然后只调整 `slob_release_empty_pages()` 的临界区初始化位置，不触碰已有两个提交。
>
> <details><summary>Edited a file, explored a file, ran 2 commands</summary>
>
> - Ran `git status --short --branch`
>
> - Ran `git log -4 --oneline --decorate`
>
> <details><summary>Explored a file</summary>
>
> - Read `./code/kern/mm/kmalloc.c`
>
> </details>
>
> - Wrote `./code/kern/mm/kmalloc.c` (+4 -2)
>
> </details>
>
> 修复已完成：链表头 `arena.next` 现在在持有 `slob_lock` 且中断关闭后读取，页面识别、移除、`slobfree` 更新和释放顺序保持不变。先执行最终 clean build 和官方评分。
>
> <details><summary>Edited a file, ran 3 commands</summary>
>
> - Ran `make -C code clean`
> - Ran `make -C code`
> - Ran `make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper`
> - Wrote `./code/kern/process/proc.c` (+3 -0)
>
> </details>
>
> 官方评分 `60/60`。接下来临时打印 `free_pages_before/after`，依次跑三种调度策略下的 matrix 和 forktest；完成后删除诊断输出。
>
> <details><summary>Edited a file, ran 18 commands</summary>
>
> - Ran `make -C code clean`
> - Ran `make -C code build-matrix`
> - Ran `timeout 5s make -C code qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code build-forktest`
> - Ran `timeout 5s make -C code qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=stride_sched_class build-matrix`
> - Ran `timeout 5s make -C code SCHED_POLICY=stride_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=stride_sched_class build-forktest`
> - Ran `timeout 5s make -C code SCHED_POLICY=stride_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=sjf_sched_class build-matrix`
> - Ran `timeout 5s make -C code SCHED_POLICY=sjf_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Ran `make -C code clean`
> - Ran `make -C code SCHED_POLICY=sjf_sched_class build-forktest`
> - Ran `timeout 5s make -C code SCHED_POLICY=sjf_sched_class qemu | awk '/init page check/{print} /init check memory pass/{print; exit} /user panic/{print; exit}'`
> - Wrote `./code/kern/process/proc.c` (+0 -3)
>
> </details>
>
> 六组回归全部达到 `31533 -> 31533` 并出现 `init check memory pass`。临时诊断已移除；现在做最终代码审查和第三个独立提交。
>
> <details><summary>Ran 13 commands</summary>
>
> - Ran `git status --short --branch`
> - Ran `git diff --check`
> - Ran `git diff -- code/kern/mm/kmalloc.c`
> - Ran `git diff --stat`
> - Ran `git add code/kern/mm/kmalloc.c`
> - Ran `git diff --cached --check`
> - Ran `git diff --cached --stat`
> - Ran `git diff --cached --name-status`
> - Ran `git commit -m "fix(mm): protect SLOB reclaim list traversal"`
> - Ran `git status --short --branch`
> - Ran `git log -3 --format='%H%n%s%n'`
> - Ran `git diff --stat 9ed27f4..HEAD`
> - Ran `git show --stat --oneline --summary HEAD`
>
> </details>
</details>

SLOB 页面回收链表遍历的并发安全修复已完成，并创建了第三个独立提交。之前的 `001521a`、`0410172` 未修改、未 amend、未 rebase。

**修改内容**

只修改了 [kmalloc.c](./code/kern/mm/kmalloc.c:204)：

```c
slob_t *prev;
slob_t *cur;
slob_t *victim = NULL;
unsigned long flags;

spin_lock_irqsave(&slob_lock, flags);
prev = &arena;
cur = arena.next;
```

现在 `arena.next` 在获取 `slob_lock`、关闭中断后才读取。原有逻辑保持不变：

- 完整空闲页识别条件不变
- `slobfree` 更新逻辑不变
- 先从链表移除，解锁后才调用 `__slob_free_pages()`
- 跨页合并限制不变
- bigblock 释放流程不变

**构建与评分**

```bash
make -C code clean
make -C code
```

结果：所有内核和用户程序编译、链接成功。仅存在原有 `testbss.c` 数组越界测试警告。

```bash
make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper
```

结果：

```text
RR Scheduler:      OK
Stride Scheduler:  OK
check output:      OK
Total Score: 60/60
```

**内存回收回归**

| 调度器 | 程序 | free_pages_before | free_pages_after | 结果 |
|---|---|---:|---:|---|
| RR | matrix | 31533 | 31533 | PASS |
| RR | forktest | 31533 | 31533 | PASS |
| Stride | matrix | 31533 | 31533 | PASS |
| Stride | forktest | 31533 | 31533 | PASS |
| SJF | matrix | 31533 | 31533 | PASS |
| SJF | forktest | 31533 | 31533 | PASS |

六组运行均到达：

```text
init check memory pass.
```

测试完成后 QEMU 停留在内核监控循环，因此由超时机制终止；所有功能检查和内存检查均在此之前完成。临时页数诊断代码已删除。

**Git 检查**

```text
git diff --check
```

通过。

```text
## lab6...origin/lab6 [ahead 3]
```

工作区干净。

第三个提交：

```text
0e418ac0c5677a69ac4e06f52e494821095ef88e
fix(mm): protect SLOB reclaim list traversal
```

本地提交序列：

```text
0e418ac fix(mm): protect SLOB reclaim list traversal
0410172 fix(mm): reclaim empty SLOB arena pages
001521a fix(lab6): extend DEBUG_GRADE timeout
```

按要求暂未推送，`origin/lab6` 仍停留在 `9ed27f4`。
