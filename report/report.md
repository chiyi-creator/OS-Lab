# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | 操作系统实验六：进程调度（Lab6） |
| **小组成员** | 2413669-张懿鸾（1号）、2412419-张祎然（2号）、2413788-张旗庭（3号） |
| **代码仓库** | [chiyi-creator/OS-Lab](https://github.com/chiyi-creator/OS-Lab/tree/lab6) |
| **验证版本** | lab6 分支 |

### 小组分工

| 成员 | 负责的练习/模块 | 实际完成情况 |
|------|----------------|--------------|
| 2413669-张懿鸾（1号） | 功能模块一：调度框架；Challenge 1：非抢占式 SJF；公共问题修复与集成测试；报告整合 | 已实现并推送；历史 QEMU 验证及官方评分通过 |
| 2412419-张祎然（2号） | 功能模块二：Round-Robin（RR）调度算法；FCFS 扩展调度算法 | RR、FCFS 调度类已实现并推送；个人测试与分析待本人补充 |
| 2413788-张旗庭（3号） | 功能模块三：Stride 调度算法；固定优先级扩展调度算法；调度算法对比测试程序 | Stride、固定优先级调度类及测试程序已实现并推送；个人测试与分析已经补充并推送 |

### 实验报告分工

- **1号（2413669-张懿鸾）：** 实验整体逻辑分析、4.1 调度框架、4.4.1 SJF、4.5 公共问题排查与修复、5.1 个人测试与验证、个人实验总结，以及全组报告整合。
- **2号（2412419-张祎然）：** 4.2 RR、4.4.2 FCFS、5.2 个人测试与验证、个人实验总结。
- **3号（2413788-张旗庭）：** 4.3 Stride、4.4.3 固定优先级、5.3 个人测试与验证、个人实验总结。
- **三人共同完成：** 确认实验环境与 AI 使用情况、综合验证不同调度算法、检查报告与代码的一致性。

---

## 一、实验目的

1. 理解操作系统进程调度的基本机制，掌握进程在运行、就绪、等待、退出等情况下的状态变化及调度时机。
2. 在 Lab4 进程管理、Lab5 用户进程与系统调用机制的基础上，实现统一的进程调度框架，理解进程管理、调度策略与上下文切换之间的区别和联系。
3. 掌握 Round-Robin 时间片轮转以及 Stride 按权重分配 CPU 时间的基本原理，学习使用链表、斜堆等结构维护运行队列。
4. 扩展实现非抢占式 SJF、FCFS 和固定优先级等调度策略，比较不同策略在响应时间、等待时间、周转时间、公平性及饥饿风险方面的差异。
5. 使用 QEMU、GDB 和官方 make grade 进行功能验证，通过实际调度及内存回收问题加深对时钟中断、运行队列和内核资源管理的认识。

---

## 二、实验环境

### 2.1 软硬件环境

| 项目 | 版本或配置 |
|------|------------|
| 操作系统/WSL 环境 | Windows + WSL2，Ubuntu 24.04.5 LTS |
| RISC-V 交叉编译器 | `riscv64-unknown-elf-gcc` 13.2.0 |
| 常规 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1-install/bin/qemu-system-riscv64` |
| 带调试信息的 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64`；沿用此前实验中带调试符号的构建 |
| 普通 GDB | GNU GDB 15.1，x86-64 宿主机调试器，用于附加并调试 QEMU 进程 |
| RISC-V GDB | `riscv64-unknown-elf-gdb` 15.1；通过 QEMU GDB stub 调试模拟 RISC-V CPU，目标架构设置为 `riscv:rv64` |
| 其他工具 | GNU Make 4.3、Git 2.43.0、RISC-V GNU Binutils 2.42、Python 3、bc |

以上配置沿用本组前序实验环境。Lab6 官方评分继续使用此前的 GDB wrapper 显式指定 RISC-V 64 位架构，避免调试器采用错误架构。

### 2.2 AI 工具使用情况

| 成员 | AI 编程工具/使用入口 | 底层模型及版本 | 主要用途 |
|------|--------------------|----------------|----------|
| 2413669-张懿鸾 | Codex（VS Code）+ ChatGPT | Codex 使用 DeepSeek 后端（Deepseek-Flash）；ChatGPT 参与需求分析、代码审查及报告整理 | 分析实验框架及接口；辅助实现调度框架与 SJF；定位评分超时及 SLOB 回收问题；构建与测试分析、代码审查和实验报告整理 |
| 2412419-张祎然 | [待本人填写] | [待本人填写] | [待本人填写] |
| 2413788-张旗庭 | ChatGPT + Codex（VS Code 扩展） | GPT-6.2 Sol | 实验需求分析、项目结构与依赖关系梳理、Stride 与固定优先级调度算法实现、功能与边界测试、五种调度算法定量比较、问题排查等 |

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

前几次实验逐步解决了物理内存管理、虚拟内存管理、异常与中断处理、进程创建和上下文切换，以及用户程序装载与系统调用等问题。Lab6 在这些机制已经能够工作的基础上，进一步解决多个可运行进程如何共享同一个 CPU 的问题。

Lab5 的调度函数直接遍历全局进程链表 `proc_list`，在其中寻找可运行进程。其逻辑同时承担进程选择和调度流程管理的职责。Lab6 保留 `proc_list` 的进程生命周期管理作用，同时引入专门的运行队列 `run_queue` 和调度类 `sched_class`。运行队列负责保存等待获得 CPU 的进程，调度类决定这些进程的组织和选择方式，通用调度函数负责完成重新入队、选择、出队及上下文切换。

本实验的核心是将“什么时候需要重新调度”“选择哪个进程运行”“如何真正切换到目标进程”这三个问题分离：

- **调度时机：** 时钟中断更新节拍并调用当前调度类的 `proc_tick()`；系统调用、主动让出 CPU、进程阻塞、进程退出等路径也可以产生调度请求或直接进入调度函数。
- **调度策略：** 具体调度类根据运行队列中的进程状态、剩余时间片、累计 stride、优先级或预测 CPU Burst 等信息选择下一个进程。
- **调度机制：** `schedule()` 组织统一的调度过程，由 `proc_run()` 及底层 `switch_to()` 完成进程地址空间和寄存器上下文的切换。

整体关系如下：

```mermaid
flowchart TD
    A["时钟中断 / yield / 进程阻塞或退出"] --> B["调度请求或进入 schedule"]
    B --> C["通用调度框架 sched.c"]
    C --> D["运行队列 run_queue"]
    C --> E["调度类 sched_class"]
    E --> F["RR / Stride / SJF / FCFS / 固定优先级"]
    E --> D
    C --> G["选择 next；必要时调用 proc_run"]
    G --> H["切换 satp、刷新 TLB、switch_to"]
    H --> I["目标进程继续运行"]
```

### 3.2 功能的逐步实现

| 阶段 | 主要文件 | 实现内容 |
|------|----------|----------|
| 调度框架 | `kern/process/proc.c`、`kern/trap/trap.c`、`kern/schedule/sched.c` | 初始化进程调度字段，连接时钟中断和调度类，实现通用调度流程 |
| RR | `kern/schedule/default_sched.c` | 使用双向链表实现 FIFO 入队、时间片轮转，在时间片耗尽时申请重新调度 |
| Stride | `kern/schedule/default_sched_stride.c` | 使用斜堆维护最小 stride，按优先级权重更新 stride，实现比例份额调度 |
| SJF | `kern/schedule/sjf_sched.c`、`user/sjf.c` | 通过历史 CPU Burst 预测对就绪队列排序，验证非抢占式短作业优先策略 |
| FCFS | `kern/schedule/fcfs_sched.c` | 按进程入队顺序选择进程，不因时钟节拍产生抢占 |
| 固定优先级 | `kern/schedule/priority_sched.c`、`user/priority_fixed.c` | 优先调度高优先级进程，同优先级按时间片轮转；高优先级就绪时请求重新调度 |
| 集成及回归 | `Makefile`、`kern/trap/trap.c`、`kern/mm/kmalloc.c` | 编译期选择调度器；修正评分超时、SLOB 空闲页归还及链表遍历保护问题 |

所有算法共用同一套调度类接口。修改 `SCHED_POLICY` 并重新编译即可使用不同的算法，无需修改通用 `schedule()` 的流程。本实验仅使用单 CPU 运行队列，未实现多核间的负载均衡和进程迁移。

---

## 四、实验内容与实现

### 4.1 功能模块一：完善进程调度框架

**负责人：2413669-张懿鸾**

#### 4.1.1 任务要求与设计思路

该部分负责补充 Lab6 中已有的通用调度框架，为后续 RR、Stride 和各种扩展调度算法提供一致的调用环境，具体包括：

1. 在 `alloc_proc()` 中初始化 Lab6 新增的进程调度字段。
2. 在 Supervisor Timer Interrupt（`IRQ_S_TIMER`）处理中连接时钟节拍和调度类。
3. 完善 `schedule()`，将原先依赖全局进程链表的进程选择改为调用调度类接口。
4. 保持此前实验中已完成的进程创建、地址空间切换、系统调用及中断返回逻辑，避免在通用框架中写入具体调度算法。

本部分对应提交 [12a0eb4](https://github.com/chiyi-creator/OS-Lab/commit/12a0eb4)，主要修改 `code/kern/process/proc.c`、`code/kern/trap/trap.c` 和 `code/kern/schedule/sched.c`。

**本阶段向 AI 提供的任务约束（按实际开发过程归纳，非逐字对话）：** 阅读 Lab5 与 Lab6 的差异，只完成通用调度机制相关的三个函数；保留已有进程状态字段及生命周期逻辑；新进程分配时只初始化运行队列成员而不提前入队；时钟中断不直接调用 `schedule()`，由各调度类分别决定是否设置 `need_resched`；不修改另外两名成员负责的 RR 和 Stride 实现，也不更改官方测试。

#### 4.1.2 Lab5 与 Lab6 的数据结构变化

在 Lab5 中，`proc_struct` 已包含进程状态、PID、内核栈、父进程、虚拟内存管理结构、上下文、Trapframe 等信息。Lab6 在这些字段之外增加了调度所需的成员：

| 字段 | 含义 |
|------|------|
| `rq` | 当前进程所属运行队列；未入队时为 NULL |
| `run_link` | 进程在链表运行队列中的连接节点 |
| `time_slice` | 进程剩余的时间片，供抢占式调度算法维护 |
| `lab6_run_pool` | Stride 斜堆中的节点 |
| `lab6_stride` | Stride 算法的累计虚拟进度 |
| `lab6_priority` | 进程的调度权重或优先级，大于零 |

需要区分 `list_link` 与 `run_link`。前者连接全局进程链表，即使进程正在等待也需要被内核管理；后者连接调度器的运行队列，表示进程正在等待获得 CPU。正在执行的普通进程通常已从运行队列中移除，尽管其状态仍为 `PROC_RUNNABLE`。

运行队列的定义如下（`kern/schedule/sched.h`）：

```c
struct run_queue
{
    list_entry_t run_list;
    unsigned int proc_num;
    int max_time_slice;
    skew_heap_entry_t *lab6_run_pool;
};
```

其中 `run_list` 用于链表型算法，`lab6_run_pool` 用于 Stride 的斜堆；`proc_num` 记录当前排队进程数，`max_time_slice` 指定时间片上限，本实验默认值 `MAX_TIME_SLICE` 为 5 个 tick，约为 50 ms。

调度类 `struct sched_class` 使用函数指针提供五个统一接口：

| 接口 | 职责 | 调用位置 |
|------|------|----------|
| `init(rq)` | 初始化运行队列和算法相关状态 | `sched_init()` |
| `enqueue(rq, proc)` | 将可运行进程加入队列 | `wakeup_proc()`、`schedule()` |
| `dequeue(rq, proc)` | 从运行队列移除指定进程 | `schedule()` |
| `pick_next(rq)` | 根据具体算法选择下一个进程 | `schedule()` |
| `proc_tick(rq, proc)` | 处理一个时钟节拍，例如更新剩余时间片或记录运行时间 | `sched_class_proc_tick()` |

该结构体现了机制与策略分离的思想。通用调度器只了解接口约定，而不需要知道运行队列内部采用链表还是斜堆，也不需要参与各调度算法的权重计算。

#### 4.1.3 alloc_proc()：初始化调度状态

在 `alloc_proc()` 中完成基本进程控制块的初始化后，增加下列代码：

```c
proc->rq = NULL;
list_init(&proc->run_link);
proc->time_slice = 0;
skew_heap_init(&proc->lab6_run_pool);
proc->lab6_stride = 0;
proc->lab6_priority = 1;
```

`rq = NULL` 表示该进程尚未加入运行队列。虽然原有 `memset()` 已清零结构体，但双向链表的空节点需要将前驱和后继指针指向其自身，因此仍须调用 `list_init()`。斜堆节点利用 `skew_heap_init()` 建立独立节点状态，避免继承无效的父子指针。

时间片初始值为 0，实际时间片由相应调度类在入队时设置；stride 初值为 0，默认 priority 为 1，避免出现权重为 0 导致的除零问题。初始化过程中不调用 `enqueue()`，因为新分配的进程此时仍为 `PROC_UNINIT`。只有在内核完成进程其他资源的创建，并通过 `wakeup_proc()` 将其置为 `PROC_RUNNABLE` 后，才能进入调度系统。

#### 4.1.4 IRQ_S_TIMER：与调度时钟衔接

在 `kern/trap/trap.c` 的 `interrupt_handler()` 中，保留 Lab3 的下一次定时事件设置与 tick 累计逻辑，增加：

```c
clock_set_next_event();
ticks++;
if (current != NULL)
{
    sched_class_proc_tick(current);
}
```

时钟中断为调度器提供周期性的执行机会。RR 和 Stride 在自己的 `proc_tick()` 中减少时间片，并在时间片用完时将 `need_resched` 设置为 1；SJF 则只记录本轮 CPU Burst 经历的节拍；FCFS 不因时钟节拍发起抢占。

`sched_class_proc_tick()` 区分普通进程与 idle 进程：

```c
void sched_class_proc_tick(struct proc_struct *proc)
{
    if (proc != idleproc)
    {
        sched_class->proc_tick(rq, proc);
    }
    else
    {
        proc->need_resched = 1;
    }
}
```

当 CPU 正在运行 idle 进程时，设置重新调度标志，使其能够及时检查是否出现新的可运行进程。对于普通进程，是否请求重新调度由当前调度算法决定。

这里没有在 `interrupt_handler()` 中直接调用 `schedule()`。现有 `trap()` 在完成分发并恢复 `current->tf` 后，会在返回用户态的路径检查 `current->need_resched`；若此次 trap 来自内核态，则不会在该通用返回检查中抢占内核执行。内核线程仍可在主动调度点进行切换。这种设计将时钟记账与实际上下文切换分开，避免不适当的中断嵌套和内核临界区状态破坏。

#### 4.1.5 schedule()：统一的调度过程

当前通用调度函数的完整核心逻辑如下：

```c
void schedule(void)
{
    bool intr_flag;
    struct proc_struct *next;

    local_intr_save(intr_flag);
    current->need_resched = 0;

    if (current->state == PROC_RUNNABLE)
    {
        sched_class_enqueue(current);
    }

    next = sched_class_pick_next();
    if (next != NULL)
    {
        sched_class_dequeue(next);
    }
    else
    {
        next = idleproc;
    }

    next->runs++;
    if (next != current)
    {
        proc_run(next);
    }

    local_intr_restore(intr_flag);
}
```

执行过程可以分为以下几个阶段：

1. 保存并关闭本地中断，保护运行队列和当前进程状态的更新；清除本轮已经处理的重新调度请求。
2. 如果 `current` 仍处于 `PROC_RUNNABLE` 状态，则调用 `sched_class_enqueue()` 重新入队。该封装函数会排除 idle 进程。若当前进程正在睡眠或已经退出，则不重新入队。
3. 调用调度类的 `pick_next()` 选择下一个进程。调度器选中普通进程后，要先通过 `dequeue()` 将它移出等待队列，否则该进程在本轮结束再次入队时会造成重复节点或错误的队列计数。
4. 如果不存在可运行的普通进程，则选择 `idleproc`，保证 CPU 始终具有可执行的上下文。
5. 增加目标进程的 `runs` 计数。这里统计的是被调度选中的次数，不等同于执行过的时钟 tick 数，也不保证每次都发生实际上下文切换。
6. 只有当目标进程不同于 `current` 时才调用 `proc_run()`，避免不必要的切换。最后恢复此调度调用所保存的中断状态。

```mermaid
flowchart TD
    A["schedule()"] --> B["保存并关闭本地中断；清除 need_resched"]
    B --> C{"current 为 PROC_RUNNABLE？"}
    C -- 是 --> D["enqueue(current)，忽略 idle"]
    C -- 否 --> E["pick_next()"]
    D --> E
    E --> F{"next 非空？"}
    F -- 是 --> G["dequeue(next)"]
    F -- 否 --> H["next = idleproc"]
    G --> I["next->runs++"]
    H --> I
    I --> J{"next != current？"}
    J -- 是 --> K["proc_run(next)"]
    J -- 否 --> L["恢复调度调用的中断状态"]
    K --> L
```

`proc_run()` 沿用 Lab4 的上下文切换机制：记录原进程指针，更改 `current`，写入目标进程的 `satp` 并刷新 TLB，调用 `switch_to(&prev->context, &proc->context)` 保存原进程的内核上下文、恢复目标进程的内核上下文。恢复旧进程执行时，会从它此前的切换位置继续，而不是重新执行该进程的入口函数。用户态寄存器的恢复则由 Trap 返回路径完成。

#### 4.1.6 调度器初始化及进程生命周期

根据实际的 `kern_init()`，关键初始化顺序如下：

```text
dtb_init -> pmm_init -> pic_init -> idt_init -> vmm_init
        -> sched_init -> proc_init -> clock_init -> intr_enable -> cpu_idle
```

`sched_init()` 先选定调度类、设置全局运行队列和时间片上限并调用其 `init()`；`proc_init()` 随后创建 idle 进程和 PID 为 1 的 init 进程。init 进程通过内核线程创建流程中的 `wakeup_proc()` 进入运行队列，然后由 idle 中的第一次 `schedule()` 选中。

```mermaid
stateDiagram-v2
    [*] --> PROC_UNINIT: alloc_proc
    PROC_UNINIT --> PROC_RUNNABLE: wakeup_proc
    PROC_RUNNABLE --> PROC_RUNNABLE: schedule / proc_run
    PROC_RUNNABLE --> PROC_SLEEPING: wait 等阻塞操作
    PROC_SLEEPING --> PROC_RUNNABLE: wakeup_proc
    PROC_RUNNABLE --> PROC_ZOMBIE: do_exit
    PROC_ZOMBIE --> [*]: 父进程 do_wait 回收
```

本实验中 `PROC_RUNNABLE` 同时包含正在运行和处于就绪队列等待的进程，并没有额外的 `PROC_RUNNING` 枚举值。判断具体是正在运行还是等待运行，可以查看该进程是否等于 `current`，以及其 `rq` 字段是否为空。

#### 4.1.7 与操作系统理论的关系

通用调度框架对应操作系统课程中的短程调度。它负责从已具备运行条件的进程中选择执行对象，而进程能否进入就绪状态则由进程管理机制决定。代码中还体现了调度器的可扩展性：若要新增一种算法，只需实现 `sched_class` 的五个接口、维护相应的进程及队列字段，并将该调度类接入编译配置。

实际通用函数中没有针对 RR 或 Stride 的条件分支，因此新增算法不需要重复实现地址空间切换、寄存器恢复等相同机制。与实际操作系统相比，本实验没有多核运行队列、CPU 亲和性、负载均衡或复杂的交互式进程调度机制，本地关中断只保护当前单核上的临界区，不能直接替代 SMP 环境中的跨 CPU 锁。

### 4.2 功能模块二：Round-Robin（RR）调度算法

**负责人：2412419-张祎然**

> 待负责人填写：任务要求与 AI prompt；运行队列及时间片设计；RR 的 init/enqueue/dequeue/pick_next/proc_tick 实现；遇到的问题与修复；与操作系统理论的关联。

### 4.3 功能模块三：Stride 调度算法

**负责人：2413788-张旗庭**

#### 4.3.1 任务要求与 Spec、Prompt 设计

**（1）任务要求**

本模块要求在已有的 ucore 通用调度框架基础上，实现 Stride Scheduling 调度算法，使不同优先级的进程能够按照权重比例获得 CPU 时间。具体任务包括：

- 在 `kern/schedule/default_sched_stride.c` 中实现六个核心函数，完成 stride 比较、运行队列初始化、进程入队与出队、下一进程选择以及时钟节拍处理。
- 使用实验提供的斜堆数据结构维护运行队列，选取 stride 最小的进程进行调度，并根据进程优先级更新其 stride。
- 正确处理整数溢出、优先级异常、时间片耗尽以及运行队列状态一致性等问题。
- 定义 `stride_sched_class`，将 Stride 调度算法接入通用调度框架。
- 通过 `make grade`、QEMU 和 `priority.c` 等测试验证算法的正确性及 CPU 时间的比例分配效果。

**（2）Spec 设计**

根据实验指导书及项目现有代码，制定调度算法的实现规范（Spec），明确各函数的职责、输入输出、运行队列维护规则、边界情况及测试要求。实现过程中复用已有调度框架和斜堆接口，保持各模块之间的接口一致性，不随意修改其他成员负责的代码，保留教师原有注释及实验任务标记。

**（3）Prompt 设计与 AI 辅助开发流程**

为保证代码实现的正确性及开发过程的可控性，本人采用分轮设计 Prompt 的方式，借助 ChatGPT 进行需求分析、提示词设计与结果审查，并使用 VS Code 中的 Codex 完成代码分析、实现及测试。整个个人开发过程划分为以下五轮：

| 开发轮次 | 主要任务 |
|----------|----------|
| 第一轮 | 只读分析项目现状、调度框架、斜堆接口及现有测试机制，明确开发范围和实现约束。 |
| 第二轮 | 根据 Spec 实现 Stride 调度算法的六个核心函数及调度类，并进行基本编译验证。 |
| 第三轮 | 对 Stride 进行全面功能测试、边界验证及代码审查，分析实验结果并定位存在的问题。 |
| 第四轮 | 实现 Challenge 1 中的固定优先级调度算法，完成相关功能测试及回归验证。 |
| 第五轮 | 对五种调度算法进行统一的定量比较，完成性能分析及最终代码审查。 |

通过上述分轮开发方式，将需求分析、代码实现、功能验证和性能分析分别进行，避免一次性生成大量未经验证的代码，并根据每轮的实际结果确定后续开发任务。各轮使用的完整 Prompt 及相关开发记录见 `report/prompt.md`。

#### 4.3.2 Stride 调度算法基本原理

**（1）算法设计思想**

Round-Robin（RR）调度算法通过时间片轮转，使各个持续处于可运行状态的进程获得相对均等的 CPU 使用机会，但无法根据不同进程的优先级分配不同份额的 CPU 时间。

Stride Scheduling 是一种确定性的比例份额调度算法，其核心思想是根据进程的优先级权重分配 CPU 时间，使优先级较高的进程获得更多调度机会。与固定优先级调度算法不同，Stride 并非始终选择优先级最高的进程，而是通过维护各进程的累计虚拟调度进度，实现长期的比例公平性。

**（2）核心参数与调度规则**

Stride 调度算法涉及以下四个核心参数：

| 参数 | 含义 |
|------|------|
| `priority` | 进程的优先级权重，决定其应获得的 CPU 时间份额 |
| `stride` | 进程当前累计的虚拟调度进度 |
| `pass` | 进程每次被选中后 stride 的增加量，即步长 |
| `BIG_STRIDE` | 用于计算步长的预先定义的大常数 |

对于进程 $P_i$，其步长计算公式为：

$$
pass_i = \frac{BIG\_STRIDE}{priority_i}
$$

每次进行调度时，按照以下步骤执行：

1. 从当前可运行进程中选择 stride 最小的进程。
2. 更新被选中进程的 stride：

   $$
   stride_i \leftarrow stride_i + pass_i
   $$

3. 将 CPU 分配给该进程，使其执行相应的时间片。
4. 当需要重新调度时，再次选择 stride 最小的进程，重复上述过程。

由于优先级越高的进程对应的 pass 越小，其每次被调度后的 stride 增长速度就越慢，因此更容易在后续调度中再次被选中，从而获得更多 CPU 时间。

**（3）调度过程示例**

假设存在三个始终处于可运行状态的进程 A、B、C，其优先级分别为 1、2、3。为便于演算，假设 `BIG_STRIDE = 60`，各进程的初始 stride 均为 0。

| 进程 | 优先级 priority | 步长 pass | 初始 stride |
|------|----------------|-----------|-------------|
| A | 1 | 60 | 0 |
| B | 2 | 30 | 0 |
| C | 3 | 20 | 0 |

假设 stride 相同时按照 A、B、C 的顺序选择，则前六次调度过程如下表所示：

| 调度次数 | 被选中进程 | A 的 stride | B 的 stride | C 的 stride |
|----------|------------|-------------|-------------|-------------|
| 初始状态 | — | 0 | 0 | 0 |
| 第1次 | A | 60 | 0 | 0 |
| 第2次 | B | 60 | 30 | 0 |
| 第3次 | C | 60 | 30 | 20 |
| 第4次 | C | 60 | 30 | 40 |
| 第5次 | B | 60 | 60 | 40 |
| 第6次 | C | 60 | 60 | 60 |

经过六次调度后，三个进程的 stride 均达到 60，而 A、B、C 分别获得了 1、2、3 次调度机会，恰好与其优先级比例一致。

由此可以直观地看出，在各进程持续可运行且使用等长时间片的条件下，Stride 调度算法能够通过控制累计 stride 的增长速度，实现按优先级权重分配 CPU 时间的目标。其一般情况下的正确性将在后续小节中进一步分析。

#### 4.3.3 斜堆结构与 stride 溢出处理

**（1）基于斜堆的运行队列设计**

如果使用普通链表组织可运行进程，每次调度时都需要遍历整个运行队列才能找到 stride 最小的进程，时间复杂度为 O(n)。当可运行进程数量较多时，这种方式会增加调度开销。

因此，本实验采用 `libs/skew_heap.h` 中提供的斜堆（Skew Heap）实现优先队列。斜堆是一种具有自调整能力的二叉堆，通过合并操作维护堆序，不需要额外记录节点的高度或平衡因子。在 Stride 调度算法中，以 stride 作为比较依据构建最小堆，使堆顶始终对应当前应当优先选择的进程。

斜堆节点包含三个指针：

| 字段 | 含义 |
|------|------|
| `parent` | 指向父节点 |
| `left` | 指向左子节点 |
| `right` | 指向右子节点 |

Lab6 已经在进程控制块和运行队列中预留了相应字段：

- `proc->lab6_run_pool`：嵌入进程控制块中的斜堆节点。
- `rq->lab6_run_pool`：指向运行队列斜堆的根节点，空堆时为 `NULL`。
- `proc->lab6_stride`：进程的累计 stride，作为斜堆的排序依据。
- `rq->proc_num`：记录运行队列中的进程数量。

本实验主要使用以下斜堆接口：

| 接口 | 功能 |
|------|------|
| `skew_heap_init()` | 初始化节点，清空其父节点和左右子节点指针 |
| `skew_heap_insert()` | 将指定节点插入斜堆，返回更新后的堆根 |
| `skew_heap_remove()` | 从斜堆中删除指定节点，返回更新后的堆根 |
| `le2proc()` | 根据内嵌的斜堆节点获取其所属的进程控制块 |

斜堆通过自调整的合并操作维护节点之间的顺序，插入和删除堆顶的摊还时间复杂度为 O(log n)，而获取堆顶进程的时间复杂度仅为 O(1)。相比每次遍历整个链表，该结构能够提高 Stride 调度算法选择进程的效率。

**（2）stride 整数溢出问题**

在 ucore 中，进程的 `lab6_stride` 使用 `uint32_t` 类型存储，其取值范围为：

$$
0 \leq stride \leq 2^{32}-1
$$

由于进程每次获得调度后都会增加 stride，因此经过多次调度后，该数值可能超过无符号 32 位整数的最大表示范围并发生回绕。

例如，假设两个进程的 stride 分别为：

| 进程 | 未截断的逻辑 stride | 实际存储值 |
|------|-------------------|------------|
| A | $2^{32}-16$ | `0xFFFFFFF0` |
| B | $2^{32}+16$ | `0x00000010` |

从逻辑调度进度来看，A 的 stride 小于 B，应当优先选择 A。但如果直接比较两个无符号整数的实际存储值，则会错误地认为 B 的 stride 更小。

因此，不能直接通过普通的无符号整数大小比较确定进程的调度顺序。

**（3）基于模差的溢出比较方法**

为解决上述问题，本实验采用无符号整数模差进行比较。设两个进程的实际 stride 存储值分别为 $s_a$ 和 $s_b$，计算：

$$
d=(s_a-s_b)\bmod 2^{32}
$$

在两个进程的逻辑 stride 差值绝对值严格小于 $2^{31}$ 的前提下，可以根据模差的最高位判断二者的相对大小。

比较函数的核心判断逻辑可表示为：

```c
uint32_t diff = stride_a - stride_b;

if (diff == 0)
    return 0;

return (diff & 0x80000000U) ? -1 : 1;
```

#### 4.3.4 核心函数的设计与实现

本模块的具体实现位于 `kern/schedule/default_sched_stride.c`，共包含六个核心函数及一个调度类对象。在已有调度框架和斜堆接口的基础上，分别实现进程比较、运行队列初始化、进程入队与出队、下一进程选择及时钟节拍处理。

**（1）stride 比较函数——proc_stride_comp_f()**

该函数用于比较两个斜堆节点所对应进程的 stride，决定斜堆中节点的排列顺序。

```c
static int
proc_stride_comp_f(void *a, void *b)
{
    struct proc_struct *proc_a = le2proc(a, lab6_run_pool);
    struct proc_struct *proc_b = le2proc(b, lab6_run_pool);

    uint32_t diff = proc_a->lab6_stride - proc_b->lab6_stride;
    if (diff == 0)
    {
        return 0;
    }
    return (diff & 0x80000000U) ? -1 : 1;
}
```

函数首先通过 `le2proc()`，根据斜堆节点在进程控制块中的成员偏移获取对应的 `proc_struct`，随后采用上一节介绍的无符号模差比较方法判断两个进程的逻辑 stride 大小。

比较结果严格返回 `-1`、`0` 或 `1`，满足 `skew_heap_merge()` 对比较函数的返回值要求，使斜堆按照 stride 的逻辑大小组织进程。

**（2）运行队列初始化——stride_init()**

该函数负责建立 Stride 调度器的初始运行队列，为后续进程入队和调度操作提供有效的初始状态。

```c
static void
stride_init(struct run_queue *rq)
{
    assert(rq != NULL);
    list_init(&rq->run_list);
    rq->lab6_run_pool = NULL;
    rq->proc_num = 0;

    if (rq->max_time_slice <= 0)
    {
        rq->max_time_slice = MAX_TIME_SLICE;
    }
}
```

其中，`run_list` 为公共调度框架中的链表头，虽然 Stride 实际使用斜堆组织进程，但仍对该字段进行初始化。将 `lab6_run_pool` 置为 `NULL` 表示当前斜堆为空，并将队列中的进程数量清零。

对于最大时间片，若公共框架已经设置有效值，则直接保留；否则使用 `MAX_TIME_SLICE` 作为默认值。本实验默认最大时间片为 5 个 tick，即约 50 ms。

**（3）进程入队与出队——stride_enqueue() 和 stride_dequeue()**

入队函数负责将可运行进程加入斜堆，同时维护进程的时间片、队列归属及运行队列中的进程数量。

`stride_enqueue()` 的核心代码如下：

```c
assert(rq != NULL && proc != NULL && proc != idleproc);
assert(rq->max_time_slice > 0);
assert(proc->rq == NULL);

if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
{
    proc->time_slice = rq->max_time_slice;
}

rq->lab6_run_pool = skew_heap_insert(rq->lab6_run_pool,
                                    &proc->lab6_run_pool,
                                    proc_stride_comp_f);
proc->rq = rq;
rq->proc_num++;
```

入队过程主要包含以下操作：

1. 使用断言检查队列和进程的有效性，禁止 idle 进程加入普通运行队列，并通过 `proc->rq == NULL` 防止重复入队。
2. 检查进程的剩余时间片。若时间片已经耗尽、尚未初始化或超过最大值，则重新分配完整时间片；否则保留原有的剩余时间片。
3. 调用 `skew_heap_insert()` 将进程节点插入斜堆，并将返回值保存为新的堆根。
4. 设置进程所属的运行队列，并增加队列中的进程数量。

需要注意的是，入队时不会重新初始化进程的 `lab6_stride`。新进程的 stride 已在 `alloc_proc()` 中初始化为 0，而已经运行过的进程需要保留累计 stride，才能维持长期的比例份额调度效果。

`stride_dequeue()` 的核心代码如下：

```c
assert(rq != NULL && proc != NULL);
assert(proc->rq == rq);
assert(rq->proc_num > 0);

rq->lab6_run_pool = skew_heap_remove(rq->lab6_run_pool,
                                    &proc->lab6_run_pool,
                                    proc_stride_comp_f);

skew_heap_init(&proc->lab6_run_pool);
proc->rq = NULL;
rq->proc_num--;
```

出队时首先检查进程是否确实属于当前运行队列，再调用 `skew_heap_remove()` 删除对应节点。

由于斜堆的删除函数不会主动清空被删除节点自身的连接指针，因此需要额外调用 `skew_heap_init()`，清除节点的父指针及左右子节点指针，避免残留的连接关系影响后续重新入队。

最后清空进程的 `rq` 字段并减少队列计数，使斜堆结构、队列归属和进程数量始终保持一致。

**（4）下一进程选择——stride_pick_next()**

该函数是 Stride 调度算法的核心，负责选择当前逻辑 stride 最小的进程，并根据其优先级更新累计 stride。

```c
static struct proc_struct *
stride_pick_next(struct run_queue *rq)
{
    assert(rq != NULL);
    if (rq->lab6_run_pool == NULL)
    {
        return NULL;
    }

    struct proc_struct *proc = le2proc(rq->lab6_run_pool, lab6_run_pool);
    uint32_t priority = proc->lab6_priority == 0 ? 1 : proc->lab6_priority;
    uint32_t pass = BIG_STRIDE / priority;

    if (pass == 0)
    {
        pass = 1;
    }

    proc->lab6_stride += pass;
    return proc;
}
```

由于斜堆按照 stride 的逻辑大小维护最小堆，因此无需遍历整个运行队列，只需获取堆顶对应的进程即可完成选择。若斜堆为空，则返回 `NULL`，由公共调度框架选择 idle 进程。

在计算步长时，针对优先级的边界情况进行了两项处理：

- 当优先级为 0 时，将其按照优先级 1 处理，避免发生除零错误。
- 当优先级大于 `BIG_STRIDE`，导致整数除法结果为 0 时，将步长设置为 1，保证进程的 stride 能够继续增长，避免因 stride 始终不变而持续占用 CPU。

随后将 pass 累加到进程的 `lab6_stride` 中，并返回选中的进程。

这里需要特别注意 `pick_next()` 与 `dequeue()` 的调用关系。更新堆顶进程的 stride 后，堆顶与子节点之间的堆序可能暂时发生变化，但公共调度函数 `schedule()` 会在同一关中断区间内立即删除该节点：

```c
next = sched_class_pick_next();
if (next != NULL)
{
    sched_class_dequeue(next);
}
else
{
    next = idleproc;
}
```

`skew_heap_remove()` 在删除堆顶时只需要合并其左右子堆，而不需要再次比较被删除节点的 stride，因此先更新 stride、再立即将节点出队的实现方式不会破坏后续斜堆的正确性。

这种设计也保持了调度接口之间的职责分离：`pick_next()` 负责选择进程及更新 stride，`dequeue()` 负责实际移除节点并维护队列状态。

**（5）时钟节拍处理——stride_proc_tick()**

该函数负责处理当前进程的时间片消耗，并在需要时发出重新调度请求。

```c
static void
stride_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);

    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }
    if (proc->time_slice <= 0)
    {
        proc->need_resched = 1;
    }
}
```

每次发生时钟中断时，公共框架通过 `sched_class_proc_tick()` 调用该函数。若当前进程仍有剩余时间片，则将其减一；当时间片耗尽时，将 `need_resched` 设置为 1。

由于只对正数时间片执行递减操作，已经耗尽的时间片不会继续减少。

该函数不直接调用 `schedule()`，而是通过设置重新调度标志，由内核在适当的调度点完成进程切换。同时，stride 的更新发生在 `stride_pick_next()` 中，而不是每次时钟中断时。

**（6）调度类定义与公共框架接入**

完成上述函数后，定义 Stride 调度类对象，将各个调度接口与对应函数建立关联：

```c
struct sched_class stride_sched_class = {
    .name = "stride_scheduler",
    .init = stride_init,
    .enqueue = stride_enqueue,
    .dequeue = stride_dequeue,
    .pick_next = stride_pick_next,
    .proc_tick = stride_proc_tick,
};
```

其中，`proc_stride_comp_f()` 是 Stride 内部使用的斜堆比较函数，其余五个函数通过函数指针接入 `struct sched_class`。

本实验复用组内已有的 `SCHED_POLICY` 编译期选择机制。编译时可以通过以下命令选择 Stride 调度算法：

```bash
make clean
make SCHED_POLICY=stride_sched_class build-priority
make SCHED_POLICY=stride_sched_class qemu
```

内核启动时，`sched_init()` 根据编译期指定的调度类完成绑定和初始化。之后，进程唤醒、时钟中断及通用 `schedule()` 均通过统一的调度接口调用 Stride 的具体实现，无需改变底层的进程切换机制。

综上，本模块在不修改通用调度框架核心逻辑的前提下，完成了基于斜堆的 Stride 调度算法，并对整数回绕、优先级异常、空队列、时间片耗尽及队列状态一致性进行了相应处理，满足前述 Spec 中的主要实现要求。

#### 4.3.5 Stride 调度算法的正确性分析

**（1）stride 差值上界的证明（指导书提问1）**

设 `PASS_MAX` 为当前进程集合中最大的步长，`STRIDE_MAX` 和 `STRIDE_MIN` 分别为当前各进程逻辑 stride 的最大值和最小值。需要证明：

$$
STRIDE_{MAX}-STRIDE_{MIN}\leq PASS_{MAX}
$$

假设进程集合固定，各进程持续处于可运行状态，且优先级保持不变。采用数学归纳法进行证明。

**初始情况：**

各进程的初始 stride 均为 0，因此：

$$
STRIDE_{MAX}-STRIDE_{MIN}=0\leq PASS_{MAX}
$$

**归纳假设：**

假设第 $k$ 次调度前，上述不等式成立。记当前最小 stride 为 $m$，则所有进程的 stride 均满足：

$$
m\leq stride_i\leq m+PASS_{MAX}
$$

**归纳过程：**

根据 Stride 调度规则，第 $k$ 次调度选择当前 stride 最小的进程 $P_j$，并更新其 stride：

$$
stride_j'=m+pass_j
$$

由于任意进程的步长均满足：

$$
0<pass_j\leq PASS_{MAX}
$$

因此有：

$$
m<stride_j'\leq m+PASS_{MAX}
$$

其他进程的 stride 保持不变，仍然处于原来的取值区间内。因此，更新后的所有进程 stride 均位于区间 $[m,m+PASS_{MAX}]$ 内，新的最大值和最小值满足：

$$
STRIDE_{MAX}'\leq m+PASS_{MAX}
$$

$$
STRIDE_{MIN}'\geq m
$$

由此可得：

$$
STRIDE_{MAX}'-STRIDE_{MIN}'
\leq (m+PASS_{MAX})-m
=PASS_{MAX}
$$

根据数学归纳法，该不等式在后续调度过程中始终成立。

这一性质为前述整数溢出处理方法提供了理论依据。由于本实验设置 `BIG_STRIDE = 0x7FFFFFFFU`，且任意进程的实际步长均不超过 `BIG_STRIDE`，因此在上述条件下有：

$$
STRIDE_{MAX}-STRIDE_{MIN}
\leq PASS_{MAX}
\leq BIG\_STRIDE
<2^{31}
$$

从而保证基于 32 位无符号模差的比较方法能够正确判断逻辑 stride 的相对大小。

需要注意的是，上述证明针对固定进程集合。当新进程加入或睡眠进程重新进入运行队列时，还需要保证其 stride 与已有进程满足相应的差值约束。

**（2）调度次数与优先级成正比的证明**

设系统中存在 $n$ 个持续可运行的进程，第 $i$ 个进程的优先级为 $p_i$，经过一段时间后获得的调度次数为 $N_i$。

在理想情况下，暂不考虑整数除法的截断误差，各进程的步长为：

$$
pass_i=\frac{BIG\_STRIDE}{p_i}
$$

由于各进程的初始 stride 均为 0，因此经过 $N_i$ 次调度后，其未截断的逻辑 stride 为：

$$
stride_i=N_i\cdot pass_i
$$

代入步长公式可得：

$$
stride_i=N_i\cdot\frac{BIG\_STRIDE}{p_i}
$$

根据前面证明的 stride 差值上界，对于任意两个进程 $P_i$ 和 $P_j$，有：

$$
|stride_i-stride_j|\leq PASS_{MAX}
$$

代入相应表达式：

$$
BIG\_STRIDE\cdot
\left|\frac{N_i}{p_i}-\frac{N_j}{p_j}\right|
\leq PASS_{MAX}
$$

由于 $PASS_{MAX}\leq BIG\_STRIDE$，因此：

$$
\left|\frac{N_i}{p_i}-\frac{N_j}{p_j}\right|\leq 1
$$

这说明不同进程的调度次数与优先级之比始终保持在一个有限的差值范围内。随着总调度次数不断增加，该有限差值所造成的相对误差逐渐减小，因此有：

$$
\frac{N_i}{N_j}\longrightarrow\frac{p_i}{p_j}
$$

进一步可得，第 $i$ 个进程获得的调度次数占总调度次数的比例趋近于：

$$
\frac{N_i}{\displaystyle\sum_{j=1}^{n}N_j}
\longrightarrow
\frac{p_i}{\displaystyle\sum_{j=1}^{n}p_j}
$$

当各进程持续处于可运行状态，并且每次调度均使用完整、等长的时间片时，调度次数的比例也就是 CPU 时间的分配比例。因此，经过足够多的调度周期后，各进程获得的 CPU 时间将近似与其优先级成正比，实现比例公平调度。

**（3）理论证明与实际实现的差异**

上述推导采用了理想化的数学模型，而实际 ucore 中的 Stride 调度还受到以下因素的影响：

- 步长采用整数除法计算，存在一定的截断误差，因此实际调度份额严格来说趋近于步长倒数的比例，而非完全精确的优先级比例。
- 对于过大的优先级，本实验将最小步长限制为 1，因此极端优先级下的调度份额可能出现饱和。
- 本实验在每次选中进程时更新 stride，而不是根据实际消耗的 CPU tick 更新。因此，进程提前主动让出 CPU 或进入阻塞状态时，实际 CPU 时间比例可能与调度次数比例存在差异。
- 新进程的加入、睡眠进程的唤醒及优先级的动态修改，使实际运行环境比固定进程集合下的理论模型更加复杂。

因此，实验测试中不应要求有限时间内的 CPU 时间分配结果与理论优先级比例完全一致，而应结合实际调度次数、运行时间和进程行为进行分析。

#### 4.3.6 功能测试与实验结果分析

**（1）教师评分测试**

完成 Stride 调度算法的实现及小组代码整合后，在实验代码目录下执行以下命令进行教师评分测试：

```bash
make clean
make SCHED_POLICY=stride_sched_class grade
```

测试结果如下图所示：

![教师 make grade 评分结果](images/member3/全部通过.png)

RR Scheduler 和 Stride Scheduler 的测试结果均为 `OK`，程序运行结果及输出检查均通过，最终得分为 `60/60`。

该结果表明当前调度算法已通过教师提供的测试，并能够与通用调度框架及其他内核功能正常配合。

**（2）Stride 优先级比例测试**

为了进一步验证 Stride 调度算法的比例份额分配效果，使用实验提供的 `user/priority.c` 进行 QEMU 测试。

```bash
make clean
make SCHED_POLICY=stride_sched_class build-priority
make SCHED_POLICY=stride_sched_class qemu
```

该测试程序创建五个子进程，分别将其优先级设置为 1、2、3、4、5。各子进程执行相同类型的计算任务，并统计在有限时间内完成的累计工作量 `acc`，用于观察不同优先级进程获得的 CPU 资源差异。

最终集成后的运行结果如下图所示：

![Stride 优先级比例测试结果](images/member3/优先级比例测试.png)

启动日志中的 `sched class: stride_scheduler` 表明当前内核已经正确使用 Stride 调度算法。

测试所得数据如下：

| 进程 PID | 优先级 | 累计工作量 acc | 结束时间（ms） | 相对工作量 |
|----------|-------:|---------------:|---------------:|-----------:|
| 3 | 1 | 440,000 | 2010 | 1.00 |
| 4 | 2 | 652,000 | 2010 | 1.48 |
| 5 | 3 | 832,000 | 2010 | 1.89 |
| 6 | 4 | 1,064,000 | 2010 | 2.42 |
| 7 | 5 | 1,284,000 | 2010 | 2.92 |

最终程序输出：

```text
sched result: 1 1 2 2 3
all user-mode processes have quit.
init check memory pass.
```

从实验结果可以看出，随着进程优先级的提高，进程完成的累计工作量不断增加，说明 Stride 调度器能够根据优先级为进程分配不同份额的 CPU 资源。同时，所有用户进程均正常退出，内存回收检查通过。

**（3）比例分配结果及偏差分析**

在第三轮开发过程中，本人还对 `priority.c` 进行了三次独立的 QEMU 测试，所得原始数据如下：

| 优先级 | 第一次 acc | 第二次 acc | 第三次 acc | 最终集成测试 acc |
|-------:|-----------:|-----------:|-----------:|----------------:|
| 1 | 420,000 | 412,000 | 412,000 | 440,000 |
| 2 | 620,000 | 616,000 | 628,000 | 652,000 |
| 3 | 832,000 | 844,000 | 824,000 | 832,000 |
| 4 | 1,028,000 | 1,048,000 | 1,064,000 | 1,064,000 |
| 5 | 1,240,000 | 1,268,000 | 1,256,000 | 1,284,000 |

多次测试均表现出优先级越高、累计工作量越大的现象，但实际工作量比例并未严格达到理论上的 1:2:3:4:5。

为进一步分析这一偏差，在第三轮测试中使用独立的临时实验副本增加调度轨迹记录，统计不同时间段内各进程实际被选中的次数，结果如下：

| 调度时间区间 | 优先级1 | 优先级2 | 优先级3 | 优先级4 | 优先级5 |
|--------------|--------:|--------:|--------:|--------:|--------:|
| 第0～24个 tick | 1 | 1 | 1 | 1 | 1 |
| 第25～99个 tick | 1 | 2 | 3 | 4 | 5 |
| 第100～174个 tick | 1 | 2 | 3 | 4 | 5 |
| 第175～199个 tick | 1 | 1 | 1 | 1 | 1 |

通过调度轨迹可以发现，子进程创建时的默认优先级均为 1，只有在首次获得 CPU 并进入用户态后，才会通过系统调用设置自身的目标优先级。因此，在初始阶段，各子进程首先以相同的默认优先级获得一次调度机会。

在所有子进程完成优先级设置后的稳定运行阶段，两个连续的完整调度窗口中，各进程被选中的次数均符合 1:2:3:4:5 的比例。

此外，`priority.c` 使用有限的全局时间作为退出条件，初始阶段和测试结束时尚未完成的比例分配周期也会影响整体结果。程序中的 `acc` 表示累计计算工作量，而非精确的 CPU tick 数，因此还会受到实际运行环境的影响。

综上，整体工作量比例与理论值之间的偏差主要受到初始优先级、有限测试时长及测量方式的影响。稳定阶段的实际调度轨迹进一步验证了 Stride 调度算法的比例份额分配机制。


**（4）其他功能测试与回归验证**

除了教师评分和优先级比例测试，还使用实验提供的其他用户程序验证 Stride 调度算法与进程生命周期管理、时钟中断及资源回收机制的兼容性。

| 测试程序 | 主要验证内容 | 测试结果 |
|----------|--------------|----------|
| `yield` | 进程主动让出 CPU 后的重新入队与调度 | PASS |
| `spin` | 不主动让出 CPU 的进程能够被时钟中断抢占 | PASS |
| `exit` | 进程退出、退出码传递及资源回收 | PASS |
| `waitkill` | 进程等待、唤醒及终止机制 | PASS |
| `matrix` | 多进程计算、调度切换及内存回收 | 最终回归 PASS |
| `forktest` | 多进程创建、等待、退出及资源回收 | 最终回归 PASS |

其中，`matrix` 和 `forktest` 在初期测试中曾出现公共内存回收检查失败的问题。在小组完成公共内存管理模块的修复后，本人重新运行上述两个程序，均成功输出用户程序通过、全部用户进程退出和内存回收检查通过的信息。具体问题及解决过程将在下一节中介绍。

综合教师评分、优先级比例测试、补充边界测试及其他功能回归结果，本实验实现的 Stride 调度算法在规定的实验范围内满足调度规则、队列维护、整数溢出处理及时间片管理等要求，验证了 AI 生成代码与预先制定的 Spec 的一致性。

#### 4.3.7 实现过程中遇到的问题及解决方法

**（1）教师评分提前终止问题**

在第三轮测试中，运行 `make grade` 后，RR 和 Stride 调度器的单元测试均通过，但最终得分仅为 `30/60`。评分程序提示缺少以下两项输出：

```text
all user-mode processes have quit.
init check memory pass.
```

通过检查 `tools/grade.sh`、`kern/trap/trap.c` 和 `user/priority.c`，发现评分脚本在编译时启用了 `DEBUG_GRADE`，使内核在第 100 个 tick，即约 1000 ms 时提前结束测试，而 `priority.c` 中的子进程需要等到全局时间超过 2000 ms 才会退出。

由于两个时间条件存在冲突，评分程序无法检测到正常的进程退出和内存回收结果。进一步使用普通 QEMU 构建进行对照测试，确认 `priority.c` 可以正常运行结束，因此将问题定位到公共评分终止机制，而非 Stride 调度算法本身。

将问题及测试证据反馈给组长后，由组长延长 `DEBUG_GRADE` 对应的测试时间。完成修复和代码整合后，本人重新执行教师评分测试，最终取得 `60/60` 的成绩。

**（2）SLOB 内存回收检查失败问题**

在运行 `matrix` 和 `forktest` 时，两个用户程序均成功完成，但随后触发了内核的内存回收检查失败。

为判断该问题是否由 Stride 调度引起，分别使用 RR 和 Stride 调度算法进行对照测试，结果如下：

| 测试程序 | RR 下空闲物理页变化 | Stride 下空闲物理页变化 |
|----------|--------------------|------------------------|
| `matrix` | 减少 2 页 | 减少 2 页 |
| `forktest` | 减少 3 页 | 减少 3 页 |

两种调度算法下均出现相同的现象。通过在临时实验副本中增加内存分配诊断信息，进一步发现减少的物理页数量与 SLOB 内存池扩张的页数一致。

原有 SLOB 分配器将释放的小块内存归还给自身的内存池，但未及时将完全空闲的页面归还给物理内存管理器，导致 `init_main()` 中要求空闲物理页数量恢复至初始值的检查无法通过。

将诊断结果反馈给组长后，由组长在 `kern/mm/kmalloc.c` 中补充完全空闲页面的回收逻辑，并完善回收过程中链表遍历的保护机制。

修复完成后，本人重新进行了 Stride 下的 `matrix`、`forktest` 测试以及 RR 下的 `forktest` 回归测试，均通过内存回收检查，确认该问题得到解决。

**（3）QEMU 测试结束后持续输出命令提示符**

在手动进行 QEMU 测试时，发现用户程序执行结束后，终端仍不断输出 `K>`，导致前面的实验结果难以查看。

经过分析，确认这是因为内核在完成用户进程回收后进入了内核调试监视器，并非调度算法出现死循环。为方便查看和保存实验结果，采用超时机制及输出重定向保存完整日志：

```bash
timeout 10s make SCHED_POLICY=stride_sched_class qemu > /tmp/lab6-stride.log 2>&1
```

随后通过 `grep` 提取调度类名称、进程运行结果及内存检查等关键信息，从而避免终端刷屏影响实验结果的观察。

上述问题主要集中在公共评分机制、内存管理及测试方式等方面。通过分阶段测试、源码分析和不同调度算法之间的对照验证，最终确认无需进一步修改第二轮生成的 Stride 核心实现，并在公共问题修复后完成了最终回归验证。

#### 4.3.8 与操作系统理论的关系

Stride 调度算法对应操作系统理论中的比例份额调度与抢占式调度。相比 RR 的均等分配方式，Stride 通过优先级权重实现差异化的 CPU 资源分配，体现了调度公平性与资源分配可控性之间的联系。此外，通过时钟中断、时间片和 `need_resched` 实现重新调度，并利用统一的调度类接口将调度策略与进程切换机制分离。


### 4.4 扩展调度算法（Challenge）

#### 4.4.1 Challenge 1：非抢占式 SJF 调度算法

**负责人：2413669-张懿鸾**

##### （1）任务要求与算法设计

SJF（Shortest Job First）短作业优先算法在每次选择进程时，优先选择预计下一次 CPU Burst 最短的进程。在所有作业同时就绪且运行时间已知等理想条件下，SJF 能够最小化平均等待时间。实际操作系统无法预先知道进程要执行多少条指令或何时发起阻塞系统调用，因此需要根据过去的运行情况预测下一次 CPU Burst 长度。

本实验实现非抢占式 SJF：一旦进程获得 CPU，时钟节拍本身不会强制剥夺其运行权；只有进程主动让出 CPU、阻塞、退出等情况才会重新进行选择。这不同于抢占式 SRT（Shortest Remaining Time）算法，后者会在新到达作业的剩余运行时间更短时重新选择正在执行的进程。


##### （2）设计 CPU Burst 预测字段

在 `proc_struct` 中添加：

```c
uint32_t sjf_burst_estimate;
uint32_t sjf_burst_ticks;
bool sjf_burst_active;
```

在 `alloc_proc()` 中设置预测初值为 1 tick、当前 Burst 计数为 0、活动标志为 0。进程第一次获得 CPU 时无法利用历史记录，只能依照初始预测及同值 FIFO 顺序执行。

记实际 Burst 长度为 $t_n$，下一轮的预测值为 $\tau_{n+1}$，使用指数平均公式：

$$
\tau_{n+1}=\alpha t_n+(1-\alpha)\tau_n,\quad \alpha=0.5
$$

考虑到内核中不需要引入浮点数运算，采用整数实现并进行就近舍入：

```c
uint64_t actual = proc->sjf_burst_ticks;
uint64_t old = proc->sjf_burst_estimate;
uint64_t estimate = (actual + old + 1) / 2;
```

实际源码通过 `SJF_ALPHA_NUM`、`SJF_ALPHA_DEN` 表示权重，其计算结果与上式相同。预测值最低为 1，并限制最大值为 `((uint32_t)-1)`；中间计算使用 64 位整数，避免两个 32 位值相加时溢出。预测过程给最近一次 Burst 赋予一半权重，其余一半来自已有预测值，因而可以逐步调整对进程 CPU 使用习惯的估计。

例如，三个进程初始预测均为 1 tick，如果首轮分别实际运行 10、6、2 tick，则更新后的预测值分别为 6、4、2 tick。后续选择时将短进程放在长进程之前。

##### （3）实现调度类接口

新建 `kern/schedule/sjf_sched.c`、`sjf_sched.h`，实现五个接口，并声明独立的调度类：

```c
struct sched_class sjf_sched_class = {
    .name = "SJF_scheduler",
    .init = sjf_init,
    .enqueue = sjf_enqueue,
    .dequeue = sjf_dequeue,
    .pick_next = sjf_pick_next,
    .proc_tick = sjf_proc_tick,
};
```

**sjf_init()** 初始化双向循环链表、将 `proc_num` 清零并置空未使用的斜堆指针。

**sjf_enqueue()** 是算法的核心。若该进程曾处于活动 Burst 中，则先调用 `sjf_update_estimate()`，将已结束 Burst 的实际节拍计数用于下一轮预测。随后在运行队列中按照预测 Burst 升序查找插入位置：

```c
list_entry_t *le = &rq->run_list;
while ((le = list_next(le)) != &rq->run_list)
{
    struct proc_struct *queued = le2proc(le, run_link);
    if (proc->sjf_burst_estimate < queued->sjf_burst_estimate)
    {
        break;
    }
}
list_add_before(le, &proc->run_link);
proc->rq = rq;
rq->proc_num++;
```

比较条件为严格小于而不是小于等于，因此新进程预测值与已有进程相同时，继续查找并插到已有同值进程之后，保证同值 FIFO。入队的时间复杂度为 O(n)，其中 n 为当前就绪进程数。

**sjf_dequeue()** 从链表删除进程并重新初始化节点，清空其 `rq` 并减少 `proc_num`，随后将 `sjf_burst_active` 置为 1、`sjf_burst_ticks` 置为 0，标志该进程即将开启新的 Burst。链表出队为 O(1)。

**sjf_pick_next()** 直接返回有序队列的第一个进程；队列为空返回 NULL，因此选择复杂度为 O(1)。

**sjf_proc_tick()** 检查活动标志并累加 tick：

```c
if (proc->sjf_burst_active &&
    proc->sjf_burst_ticks != SJF_UINT32_MAX)
{
    proc->sjf_burst_ticks++;
}
```

计数最大时不再增长，而这里没有对 `need_resched` 的赋值，保证时钟中断不会主动抢占 SJF 进程。由于 `enqueue()` 承担 Burst 结束时的预测更新，主动 yield 的进程在重新排队时更新预测，睡眠进程则在被唤醒重新入队时更新。退出的进程不再需要进行预测。

##### （4）编译期选择调度算法

在 `Makefile` 中引入：

```makefile
SCHED_POLICY ?= default_sched_class
KCFLAGS += -DSCHED_POLICY=$(SCHED_POLICY)
```

在 `sched.c` 中使用宏选择调度类：

```c
#ifndef SCHED_POLICY
#define SCHED_POLICY default_sched_class
#endif
/* sched_init() 中 */
sched_class = &SCHED_POLICY;
```

默认仍然选用 RR，不影响原有官方评分流程。其他算法可通过命令行传入 `SCHED_POLICY` 选择：

| 调度算法 | 编译配置值 |
|----------|------------|
| RR | `default_sched_class` |
| Stride | `stride_sched_class` |
| SJF | `sjf_sched_class` |
| FCFS | `fcfs_sched_class` |
| 固定优先级 | `priority_sched_class` |

由于编译器宏的变化不一定被 Make 的文件时间戳依赖关系自动识别，每次切换调度策略前执行 `make -C code clean`，以免使用上一次编译产生的目标文件。本实验实现的是**编译期选择**而非运行时切换，后者还需要考虑已存在进程的调度队列和策略私有状态如何迁移。

##### （5）用户态测试及性能指标

新增 `user/sjf.c`，父进程通过 `fork()` 创建三个子进程，每个子进程模拟三轮不同长度的 CPU Burst，前两轮结束后主动调用 `yield()`，最后一轮结束后退出：

| 作业 | 每轮目标运行时间 | 轮数 |
|------|------------------|------|
| long | 100 ms | 3 |
| medium | 60 ms | 3 |
| short | 20 ms | 3 |

子进程使用 `gettime_msec()` 记录开始和结束时刻，通过忙等待模拟计算任务。父进程创建子进程时记录其创建时刻，子进程退出时把完成时间和累计 Burst 时间编码进退出码的高、低 16 位，父进程通过 `waitpid()` 回收并解码。这种方法不要求 fork 后父子进程共享普通全局变量。

所用指标定义为：

$$
T_i=C_i-A_i,\qquad W_i=T_i-B_i
$$

其中 $A_i$ 为创建时刻，$C_i$ 为完成时刻，$B_i$ 为累计 Burst 时间，$T_i$ 为周转时间，$W_i$ 为等待时间。平均值为各进程对应指标之和除以进程数。程序使用整数输出，舍去不足 1 ms 的平均值小数部分。

这里的 CPU 时间是非抢占式 SJF 条件下通过 `gettime_msec()` 测得的连续 Burst 时段长度近似值，并非读取硬件 CPU 时间计数器。时钟分辨率约为 10 ms，计时还会包含少量用户程序输出及系统调用开销，适合验证算法调度顺序和近似指标，不适合作为高精度运行时间测量。对 RR 等抢占式策略，如直接复用该墙钟计时程序，测得的 Burst 时间可能包含被抢占的时间，因此不能用它直接比较不同算法的真实 CPU 用时。

##### （6）实现过程中出现的问题及处理方法

- 内核环境未提供常用的 `UINT32_MAX` 定义，修改为项目类型兼容的 `((uint32_t)-1)`，并使用 64 位预测计算防止中间结果溢出。
- 用户态基础库没有标准 C 库的 `printf()`，改为项目已有的 `cprintf()`。
- 测试程序结束后 QEMU 仍在内核监控循环中运行并输出 `K>`。核对 `all user-mode processes have quit.` 和 `init check memory pass.` 后终止 QEMU，而不是把监控循环误认为测试失败。

##### （7）算法特点与局限

SJF 相较于 FCFS，可以避免短作业长期等待先到达的长作业；相较于 RR，它不需要周期性地通过时间片进行抢占，因此在较长连续 CPU Burst 中能够减少上下文切换。但 SJF 强依赖历史预测准确性，新的进程没有历史记录时只能使用初始估计；若短作业持续到达，长作业可能产生饥饿问题。实际操作系统中可进一步使用 aging、最大等待时间限制或多级反馈队列等策略改进，本文实现未引入这些机制。

Stride 则关注按权重分配长期 CPU 份额，而不是优先执行最短的 Burst。不同策略解决的是不同的优化目标，因此不能仅通过一次实验的平均周转时间判定某一算法在所有工作负载下均更优。

#### 4.4.2 FCFS 调度算法

**负责人：2412419-张祎然**

> 待负责人填写：任务要求与设计、非抢占式 FIFO 实现、测试用例、实验结果及与 RR/SJF 的比较。

#### 4.4.3 固定优先级调度算法

**负责人：2413788-张旗庭**

##### （1）任务要求与算法设计

根据实验指导书中 Challenge 1 的要求，在 ucore 通用调度框架下实现其他基本调度算法，并设计测试用例，定量分析不同调度算法在各项性能指标上的差异及适用范围。

本人负责实现抢占式固定优先级调度算法（Fixed-Priority Scheduling）。该算法与 Stride 调度算法均使用进程优先级，但二者的调度目标不同：Stride 根据优先级权重按比例分配 CPU 时间，而固定优先级调度始终优先选择当前可运行进程中优先级最高的进程。

结合已有调度框架，本实验采用以下设计方案：

| 设计项目 | 实现方案 |
|----------|----------|
| 优先级字段 | 复用进程控制块中的 `lab6_priority` |
| 优先级规则 | 数值越大，调度优先级越高 |
| 运行队列 | 使用双向链表，按照优先级降序排列 |
| 同级调度 | 相同优先级的进程采用 RR 时间片轮转 |
| 抢占机制 | 高优先级进程就绪时请求重新调度 |
| 优先级变化 | 当前进程主动降低优先级后，在下一次时钟节拍检查是否需要抢占 |
| 时间片管理 | 沿用公共调度框架的最大时间片 |
| 饥饿处理 | 不引入 Aging 等动态优先级调整机制，保留严格固定优先级调度的特点 |

在第四轮 AI 辅助开发中，根据上述设计制定实现规范及 Prompt，新增 `kern/schedule/priority_sched.c` 和 `priority_sched.h`，实现独立的固定优先级调度类。同时新增 `user/priority_fixed.c`，用于验证同级轮转、严格优先级、唤醒抢占及主动降级后的抢占行为。

该方案复用已有进程控制块、运行队列和调度类接口，无需修改通用调度框架的核心逻辑。完整 Prompt 及开发记录见 `report/prompt.md`。

##### （2）核心函数的设计与实现

固定优先级调度算法的具体实现位于 `kern/schedule/priority_sched.c`，主要包含五个调度接口函数，并通过独立的调度类接入 ucore 通用调度框架。

**priority_init()：运行队列初始化**

初始化双向链表 `run_list`，将运行队列中的进程数量清零，并将不使用的斜堆根指针置为 `NULL`。若最大时间片未设置为有效值，则使用 `MAX_TIME_SLICE` 作为默认值。

**priority_enqueue()：进程入队**

该函数是固定优先级调度算法的核心，负责按照进程优先级将其插入运行队列。关键代码如下：

```c
list_entry_t *entry = list_next(&rq->run_list);
while (entry != &rq->run_list)
{
    struct proc_struct *queued = le2proc(entry, run_link);
    if (proc->lab6_priority > queued->lab6_priority)
    {
        break;
    }
    entry = list_next(entry);
}

list_add_before(entry, &proc->run_link);
proc->rq = rq;
rq->proc_num++;
```

从链表头开始遍历，找到第一个优先级低于待插入进程的节点，并将新进程插入该节点之前，使运行队列始终按照优先级降序排列。

由于比较条件为严格大于，当两个进程优先级相同时，函数会继续向后查找，使新进程插入同级进程组的末尾，为同优先级进程的时间片轮转提供基础。

此外，该函数通过断言防止重复入队，检查并维护剩余时间片，同时在符合条件时请求抢占当前运行进程。

**priority_dequeue()：进程出队**

通过断言检查进程的队列归属、链表节点及队列计数，然后调用 `list_del_init()` 删除指定进程并重新初始化其链表节点。

```c
list_del_init(&proc->run_link);
proc->rq = NULL;
rq->proc_num--;
```

出队后清空进程所属的运行队列，并减少队列中的进程数量，保证链表结构与队列状态的一致性。

**priority_pick_next()：下一进程选择**

由于运行队列已经按照优先级降序排列，因此只需返回队首进程即可，无需在每次调度时重新遍历整个队列。

```c
static struct proc_struct *
priority_pick_next(struct run_queue *rq)
{
    assert(rq != NULL);
    if (list_empty(&rq->run_list))
    {
        return NULL;
    }
    return le2proc(list_next(&rq->run_list), run_link);
}
```

当运行队列为空时返回 `NULL`；否则通过 `le2proc()` 获取队首节点对应的进程控制块，并由公共调度框架随后完成出队操作。

**priority_proc_tick()：时钟节拍处理**

该函数负责递减当前进程的剩余时间片，并检查运行队列中是否存在优先级更高的等待进程。

```c
if (proc->time_slice > 0)
{
    proc->time_slice--;
}

struct proc_struct *next = priority_pick_next(rq);
if (proc->time_slice <= 0 ||
    (next != NULL && next->lab6_priority > proc->lab6_priority))
{
    proc->need_resched = 1;
}
```

当时间片耗尽或存在优先级更高的就绪进程时，设置 `need_resched`，由公共调度框架在适当的调度点进行重新调度。该机制也能够处理当前进程主动降低自身优先级的情况。

**调度类定义与框架接入**

完成上述五个函数后，定义固定优先级调度类：

```c
struct sched_class priority_sched_class = {
    .name = "priority_scheduler",
    .init = priority_init,
    .enqueue = priority_enqueue,
    .dequeue = priority_dequeue,
    .pick_next = priority_pick_next,
    .proc_tick = priority_proc_tick,
};
```

在 `priority_sched.h` 中声明该调度类，并在 `sched.c` 中引入对应头文件，即可复用已有的 `SCHED_POLICY` 机制选择固定优先级调度算法。

从时间复杂度来看，入队操作需要遍历链表寻找合适的插入位置，复杂度为 O(n)；出队、下一进程选择及时钟节拍处理均为 O(1)。这种实现方式结构简单，能够满足本实验中固定优先级调度的功能要求。

##### （3）同级轮转与抢占机制

**同优先级进程的时间片轮转**

对于优先级相同的进程，本实验采用 RR 时间片轮转的方式进行调度。当当前进程的时间片耗尽时，`priority_proc_tick()` 设置其 `need_resched` 标志，触发重新调度。

若当前进程仍处于可运行状态，公共调度函数 `schedule()` 会将其重新加入运行队列。由于入队时采用严格大于的优先级比较条件，重新入队的进程将被插入同优先级进程组的末尾，从而使其他同级进程获得执行机会。

例如，假设运行队列中存在三个优先级相同的进程 A、B、C，则其调度顺序为：

```text
A -> B -> C -> A -> B -> C -> ...
```

若进程时间片已经耗尽，则重新入队时分配完整时间片；若进程因主动让出 CPU 或被高优先级进程抢占而提前结束本轮运行，则保留有效的剩余时间片。

**高优先级进程唤醒后的抢占**

为了保证高优先级进程能够及时获得 CPU，在 `priority_enqueue()` 中增加以下判断：

```c
if (current != NULL && current != proc && current->state == PROC_RUNNABLE &&
    (current == idleproc || proc->lab6_priority > current->lab6_priority))
{
    current->need_resched = 1;
}
```

当新入队进程的优先级高于当前运行进程，且当前进程仍处于可运行状态时，设置当前进程的重新调度标志，使高优先级进程能够在内核允许的调度时机获得 CPU。

判断过程中排除了当前进程为空、当前进程自身重新入队以及当前进程已经阻塞或退出等情况，避免产生不必要的调度请求。对于 idle 进程，只要有普通进程入队，就可以请求重新调度。

**当前进程主动降低优先级后的抢占**

当运行中的进程通过 `lab6_setpriority()` 主动降低自身优先级时，运行队列中可能已经存在优先级更高的等待进程，而此时并没有发生新的进程入队操作，因此仅依靠入队时的抢占判断无法覆盖这一情况。

为此，在 `priority_proc_tick()` 中增加对队首进程优先级的检查。若队首进程的优先级高于当前进程，则立即设置 `need_resched`，使当前进程在下一次正常时钟节拍检查后的安全调度点交出 CPU，而不必等待其剩余时间片全部耗尽。

上述两种抢占机制均只负责设置重新调度标志，不直接调用 `schedule()`，实际的进程切换仍由通用调度框架完成。这既保证了固定优先级调度的及时性，也避免了调度回调内部发生重入，保持了调度策略与切换机制之间的解耦。

##### （4）功能测试与实验结果分析

为验证固定优先级调度算法的正确性，本人编写了独立的用户态测试程序 `user/priority_fixed.c`，主要验证同优先级轮转、严格优先级调度、高优先级进程唤醒抢占及主动降低优先级后的抢占行为。

执行以下命令进行 QEMU 测试：

```bash
make clean
make SCHED_POLICY=priority_sched_class build-priority_fixed
make SCHED_POLICY=priority_sched_class qemu
```

最终集成后的实际运行结果如下图所示：

![固定优先级调度功能测试结果](images/member3/固定优先级调度测试.png)

启动日志中的 `sched class: priority_scheduler` 表明当前内核已正确启用固定优先级调度算法。

**同优先级轮转测试**

创建两个优先级均为 1 的 CPU 密集型进程，观察其交替运行情况。

| 相对时间（ms） | 运行进程 |
|---------------|----------|
| 0 | PID 3 |
| 50 | PID 4 |
| 100 | PID 3 |
| 150 | PID 4 |
| 200 | PID 3 |
| 250 | PID 4 |
| 300 | PID 3 |
| 350 | PID 4 |

两个进程分别完成 86,338 和 80,807 个计算工作块，占总工作量的 51.65% 和 48.35%。从实际采样结果可以看出，两个进程以约 50 ms 为间隔交替执行，符合相同优先级下的 RR 时间片轮转规则。

**严格优先级调度测试**

设置 PID 5 的优先级为 1，PID 6 的优先级为 3。在 400 ms 时，低优先级进程进入就绪等待阶段，高优先级进程开始执行，并持续优先获得 CPU，直至 600 ms 完成。

低优先级进程累计等待了 200 ms，说明只要更高优先级的进程持续处于可运行状态，低优先级进程便无法获得调度机会。这验证了严格固定优先级调度规则，同时体现了该算法可能导致低优先级进程饥饿的特点。

**高优先级进程唤醒抢占测试**

设置等待中的 PID 7 的优先级为 4，正在运行的 PID 8 的优先级为 1。当 PID 8 在 600 ms 时唤醒 PID 7 后，高优先级进程优先获得执行机会并完成相应的退出处理，随后 PID 8 恢复执行。

关键输出如下：

```text
fixed wake caller pid=8 waking=7 at=600 ms
fixed wake sleeper pid=7 reaped at=600 ms status=-9
fixed wake caller pid=8 resumed at=600 ms
```

从输出顺序可以看出，高优先级进程被唤醒后，在低优先级进程继续执行之前完成了调度和退出处理，验证了入队时请求抢占的机制。

**主动降低优先级后的抢占测试**

设置 PID 9 的优先级为 4，PID 10 的优先级为 5。当 PID 10 唤醒 PID 9 后，由于自身仍具有更高优先级，因此能够继续运行。随后 PID 10 在 600 ms 时将自身优先级降低至 1。

下一次时钟节拍到来时，调度器发现运行队列中存在优先级更高的 PID 9，于 610 ms 触发重新调度。PID 9 优先完成退出处理，随后 PID 10 恢复执行。

实验结果表明，即使没有新的进程入队，时钟节拍中的优先级检查仍能够正确触发抢占。

**补充测试与结果汇总**

在第四轮开发过程中，还进行了 21 项宿主测试及 7 项 QEMU 测试，具体结果如下：

| 测试类别 | 测试内容 | 结果 |
|----------|----------|------|
| 运行队列维护 | 空队列、单节点、有序插入、节点删除及队列计数 | PASS |
| 时间片及优先级 | 同级轮转、异常时间片及优先级边界 | PASS |
| 抢占机制 | 高优先级入队、主动降级及当前进程特殊状态 | PASS |
| 异常操作 | 重复入队、错误出队 | 正确触发预期断言 |
| 固定优先级功能测试 | `priority_fixed`、`exit`、`yield`、`hello`、`spin` | 5/5 |
| 其他算法回归测试 | Stride 的 `priority`、默认 RR 的 `exit` | 2/2 |

21 项宿主测试均符合预期，其中包含 19 项行为及边界测试和 2 项独立断言测试。7 项 QEMU 测试全部通过。

最终集成测试输出：

```text
priority_fixed pass.
all user-mode processes have quit.
init check memory pass.
```

综合上述结果，固定优先级调度算法正确实现了严格优先级选择、同级时间片轮转、高优先级唤醒抢占及主动降低优先级后的抢占机制，并能够与现有调度框架、进程管理及内存管理模块正常配合。

##### （5）五种调度算法的定量比较

为满足 Challenge 1 中关于不同调度算法定量分析的要求，本人在第五轮 AI 辅助开发中新增统一性能测试程序 `user/sched_benchmark.c`，对 RR、Stride、FCFS、SJF 和固定优先级五种调度算法进行对比实验。

**测试负载与实验设计**

为保证不同调度算法之间的可比性，实验采用相同的任务创建顺序、任务数量和计算工作量。每组测试包含三个子进程，通过固定次数的计算操作模拟 CPU 密集型任务，而不是简单地根据全局时钟进行忙等待。

具体测试负载如下：

| 测试负载 | 任务工作量 | 测试目的 |
|----------|------------|----------|
| 等长任务（equal） | 每个任务执行 6500 万次计算 | 比较公平性、响应时间及调度开销 |
| 长短混合任务（mixed） | 分别执行 1.7 亿、3000 万、7000 万次计算 | 分析长任务对后续短任务的影响 |
| 多轮 CPU Burst（history） | 每个任务执行三轮计算，每轮分别为 6800 万、1500 万、3500 万次，轮次之间主动 yield | 验证 SJF 的历史预测机制 |
| 动态设置权重（weighted-live） | 每个任务执行 2.2 亿次计算，首次运行后分别设置优先级为 1、2、3 | 观察实际用户程序设置优先级后的调度行为 |
| 预置权重（weighted-ready） | 每个任务执行 2.2 亿次计算，首次入队前预置优先级为 1、2、3 | 排除默认优先级对初始调度的影响 |

每种调度算法进行三次独立运行，每次包含上述五组负载，共完成 75 组测试，涉及 225 个子进程。所有任务均完成规定的计算工作量，计算结果的校验和全部匹配，各组测试均通过内存回收检查。

各组任务均在第一次选择目标任务之前完成入队，三个任务的到达时间最大差值约为 0.817 ms，可以近似视为同时到达。

**性能指标与测量方法**

为获得较为准确的调度数据，在独立的临时测试副本中加入统一的内核诊断代码，记录进程入队、被选中、时钟节拍及退出等事件，测试结束后再集中输出。该诊断代码未混入最终提交的内核生产代码。

本实验主要采用以下性能指标：

| 指标 | 含义 |
|------|------|
| 首次响应时间 | 进程首次进入就绪队列至首次被调度的时间 |
| 就绪等待时间 | 进程在就绪队列中累计等待的时间 |
| 周转时间 | 进程首次进入就绪队列至退出的总时间 |
| 最长等待时间 | 同组任务中最大的累计就绪等待时间 |
| 总完成时间 | 从组内第一个任务入队至最后一个任务退出的时间 |
| 吞吐量 | 单位时间内完成的任务数量 |
| 获选次数 | 目标任务被调度器选中的次数 |
| 实际切换次数 | 测量期间满足 `next != current` 的实际进程切换次数 |
| CPU tick | 时钟中断发生时目标进程占用 CPU 的计数 |

设进程的到达时间为 $A_i$，首次被调度时间为 $S_i$，完成时间为 $C_i$，则首次响应时间和周转时间分别为：

$$
R_i=S_i-A_i
$$

$$
T_i=C_i-A_i
$$

对于包含多次抢占、主动让出 CPU 等情况的进程，其等待时间通过累加每次入队至被选中的时间间隔获得，避免将全局经过时间直接视为实际 CPU 执行时间。

以下性能数据均来自三次主实验的平均值，时间单位为 ms，吞吐量单位为任务/秒。

**等长 CPU 密集型任务对比**

| 调度算法 | 平均响应时间 | 平均等待时间 | 平均周转时间 | 总完成时间 | 吞吐量 | 实际切换次数 |
|----------|-------------:|-------------:|-------------:|-----------:|-------:|-------------:|
| RR | 49.7 | 337.0 | 520.5 | 551.2 | 5.44 | 12.0 |
| Stride | 49.6 | 335.1 | 517.8 | 548.7 | 5.47 | 9.0 |
| FCFS | 184.5 | 184.5 | 367.7 | 549.8 | 5.46 | 3.0 |
| SJF | 183.4 | 183.4 | 365.7 | 547.4 | 5.48 | 3.0 |
| 固定优先级 | 49.6 | 421.7 | 646.4 | 675.0 | 4.54 | 16.7 |

在等长任务场景下，RR、Stride 和固定优先级的平均首次响应时间均约为 50 ms，明显低于 FCFS 和 SJF。这是因为抢占式调度允许后续进程在前一个进程尚未执行结束时获得 CPU，从而缩短首次响应时间。

FCFS 和 SJF 则采用非抢占式调度，在当前等长且初始预测值相同的任务集合下，进程基本按照到达顺序依次完成。虽然首次响应时间较长，但由于任务能够连续执行，其平均周转时间较短，实际切换次数也更少。

此外，RR 和 Stride 在该场景下均选中目标进程 12 次，但实际切换次数分别为 12 次和 9 次。这说明调度器选中进程并不一定意味着发生上下文切换，同一进程也可能被再次选中。

**长短混合任务对比**

| 调度算法 | 平均响应时间 | 平均等待时间 | 平均周转时间 | 最长等待时间 | 总完成时间 | 实际切换次数 |
|----------|-------------:|-------------:|-------------:|-------------:|-----------:|-------------:|
| RR | 47.5 | 236.8 | 490.4 | 282.9 | 760.9 | 14.0 |
| Stride | 48.8 | 249.7 | 502.0 | 297.9 | 757.5 | 11.7 |
| FCFS | 345.8 | 345.8 | 598.1 | 560.8 | 757.1 | 3.0 |
| SJF | 346.4 | 346.4 | 599.3 | 562.0 | 759.1 | 3.0 |
| 固定优先级 | 47.7 | 289.8 | 592.8 | 352.4 | 909.3 | 15.3 |

在该测试中，工作量最大的任务最先创建。FCFS 必须等待前面的长任务完成后才能执行后续短任务，因此平均响应时间达到 345.8 ms，表现出较明显的队首阻塞现象。

RR 和 Stride 通过时间片轮转，使短任务能够在长任务执行期间获得 CPU，平均响应时间分别为 47.5 ms 和 48.8 ms，平均周转时间也低于 FCFS。

理论上，SJF 应优先执行短任务，但本实验中的 SJF 使用历史 CPU Burst 预测下一次执行长度。由于新进程没有历史运行记录，初始预测值均为 1 个 tick，因此首次调度时无法区分长短任务，实际表现与 FCFS 接近。这体现了理论调度算法与实际预测型实现之间的差异。

**多轮 CPU Burst 任务对比**

| 调度算法 | 平均响应时间 | 平均等待时间 | 平均周转时间 | 最长等待时间 | 总完成时间 | 实际切换次数 |
|----------|-------------:|-------------:|-------------:|-------------:|-----------:|-------------:|
| RR | 45.0 | 417.2 | 749.6 | 474.9 | 997.7 | 25.0 |
| Stride | 46.7 | 410.8 | 743.1 | 423.3 | 997.4 | 19.0 |
| FCFS | 141.4 | 583.7 | 914.9 | 770.6 | 993.9 | 9.0 |
| SJF | 141.3 | 342.3 | 673.3 | 421.0 | 993.4 | 8.0 |
| 固定优先级 | 48.4 | 509.6 | 941.0 | 599.1 | 1294.9 | 28.3 |

为进一步观察 SJF 的预测效果，每个任务执行三轮不同长度的 CPU Burst，并在轮次之间主动调用 `yield()`，使调度器能够根据已有运行记录更新预测值。

实验结果表明，与 FCFS 相比，SJF 的平均等待时间从 583.7 ms 降至 342.3 ms，减少约 41.4%；平均周转时间从 914.9 ms 降至 673.3 ms，减少约 26.4%。

进一步检查调度轨迹可知，SJF 在第一轮仍然按照相同的初始预测值及入队顺序进行选择，但积累历史运行信息后，能够优先选择预测 Burst 较短的任务，从而缩短整体平均等待时间和周转时间。这验证了历史 CPU Burst 预测机制的实际作用。

**不同优先级下的 CPU 资源分配对比**

为排除新进程首次以默认优先级参与调度的影响，在独立诊断副本中预置三个任务的优先级分别为 1、2、3，并统计前 30 个 CPU tick 的分配情况。该时间窗口内所有任务均尚未退出，三次独立运行得到的结果完全一致。

| 调度算法 | 优先级1获得的 tick | 优先级2获得的 tick | 优先级3获得的 tick | 获选次数比例 | CPU 时间份额 |
|----------|-----------------:|-----------------:|-----------------:|--------------|--------------|
| RR | 10 | 10 | 10 | 2:2:2 | 33.3% / 33.3% / 33.3% |
| Stride | 5 | 10 | 15 | 1:2:3 | 16.7% / 33.3% / 50.0% |
| FCFS | 30 | 0 | 0 | 1:0:0 | 100% / 0% / 0% |
| SJF | 30 | 0 | 0 | 1:0:0 | 100% / 0% / 0% |
| 固定优先级 | 0 | 0 | 30 | 0:0:6 | 0% / 0% / 100% |

从上述结果可以看出：

- RR 不考虑不同进程的优先级，为三个进程分配了相同的 CPU 时间。
- Stride 实际分配的 CPU 时间比例为 1:2:3，与进程的优先级权重一致，验证了比例份额调度的特点。
- FCFS 按照到达顺序选择第一个任务，且不会因时间片耗尽而抢占该任务。
- SJF 在初始预测值相同的条件下按照入队顺序选择进程，初始阶段表现与 FCFS 一致。
- 固定优先级始终选择当前优先级最高的任务，整个测量窗口内 CPU 均由优先级为 3 的进程占用。

在预置权重的三次实验中，固定优先级算法下最低优先级任务的首次响应时间分别约为 1600.4 ms、1811.4 ms 和 1745.1 ms，进一步反映了严格优先级调度可能导致低优先级任务长期等待的问题。

此外，在由子进程首次运行后自行设置优先级的测试中，Stride 前 30 个 tick 的分配结果为 10:10:10，而不是立即达到 1:2:3。这与此前 `priority.c` 的测试现象一致，说明分析带权调度时需要区分初始权重和实际设置后的权重。

需要注意的是，各任务最终均完成相同的计算工作量。因此，应在多个进程共同处于可运行状态的时间窗口内比较 CPU 分配比例，而不能仅凭所有任务完成后的累计 CPU 时间判断调度公平性。

**实验结果综合分析与测量局限**

综合不同负载下的实验结果，抢占式调度算法在首次响应时间方面表现较好，而非抢占式调度算法通常具有更少的进程切换次数。SJF 在积累有效历史信息后能够缩短平均等待时间，Stride 能够实现比例份额分配，固定优先级则能够保证高优先级任务优先获得执行机会。

对于总完成时间和吞吐量，部分策略的测试结果存在一定波动。特别是固定优先级在等长任务场景下，三次总完成时间分别为 550.8 ms、690.7 ms 和 783.3 ms。后续交换算法运行顺序的交叉复验中，固定优先级与 RR 的运行时间也发生变化，因此不能简单地将主实验中的吞吐量差异全部归因于调度算法本身。

此外，内核诊断代码会引入少量时间戳读取和事件记录开销，QEMU 的运行速度也会受到宿主机负载影响。本实验对五种调度算法采用相同的测量方式，并保留三次主实验的全部结果，但相关数据主要用于分析当前 ucore 实现的调度行为及相对性能，不应将其视为不同调度算法在任意运行环境下的绝对性能排名。

##### （6）算法优缺点及适用范围

结合上述定量实验结果，对五种调度算法的优缺点及适用范围进行总结：

| 调度算法 | 优点 | 缺点 | 适用范围 |
|----------|------|------|----------|
| RR | 公平性较好，首次响应时间较短 | 上下文切换较频繁，不区分任务优先级 | 通用分时系统、交互式任务 |
| Stride | 能够按优先级权重分配 CPU 时间，具有比例公平性 | 需要维护斜堆及处理 stride 溢出问题 | 需要按权重分配计算资源的系统 |
| FCFS | 实现简单，调度开销较小 | 长任务可能阻塞后续短任务，响应时间较长 | 简单批处理系统 |
| SJF | 预测准确时能够降低平均等待时间和周转时间 | 依赖 CPU Burst 预测，长任务可能发生饥饿 | 运行时间可估计或具有重复执行规律的任务 |
| 固定优先级 | 能够及时响应高优先级任务，同级进程具有轮转公平性 | 低优先级进程可能长期得不到 CPU | 具有明确任务优先级和响应要求的系统 |



---

## 五、实验总结与收获：

### 5.1 对操作系统的理解

#### 1号成员：张懿鸾 2413669

之前实验中实现的进程切换主要关注如何保存和恢复寄存器、如何切换页表以及如何让一个新进程开始运行。在本次实验中，我进一步将注意力放在为什么以及何时要执行这些切换操作上。进程的管理与调度虽然紧密相关，但其职责并不相同：全局进程列表负责记录系统中仍需管理的进程，运行队列负责维护具备运行条件、正在等待 CPU 的进程，而 `current` 则代表正在执行的进程。三者不能简单地等同起来。这也是为什么进程在睡眠或退出以后不能被通用调度函数重新入队，而被选中的进程需要先从就绪队列中删除。

时钟中断与调度框架的衔接让我更直观地理解了抢占式调度的实现过程。中断本身不是上下文切换，它首先给操作系统提供更新调度状态的机会，然后由具体算法判断是否产生重新调度请求。通过 `need_resched` 将请求与实际切换分离，使非抢占式 SJF 与抢占式 RR 能够共同使用相同的 Trap 返回和进程切换代码。调度策略与机制分离不仅是软件抽象问题，也是内核保持正确状态、避免重复实现切换流程的重要设计。

在实现 SJF 时，我认识到教材上的短作业优先算法依赖一个实际系统无法直接获得的信息：未来的 CPU Burst 长度。使用历史运行时间做指数平均，使算法可以在不引入额外用户输入的情况下适应不同进程的执行规律。但预测不能保证准确，长期公平性也无法由最短 Burst 这一指标保证。因此调度算法的设计往往是在响应时间、平均等待时间、公平性、切换开销和饥饿风险之间进行选择，而不是简单地寻找一个在所有情况下均最优的算法。

公共问题的排查也说明，操作系统各模块之间具有密切的依赖关系。一个调度实验中的评分失败可能来自之前实验保留的定时中断退出条件；多个进程顺利执行并退出，也不意味着内核资源已经完全回收。需要同时追踪进程生命周期、堆分配器和物理页管理器的行为，而不应只在调度代码中寻找所有问题。本次使用的单核本地关中断机制还不能直接迁移到多处理器系统。如果未来支持多核，需要进一步处理跨 CPU 队列互斥、负载均衡及进程迁移等问题。

#### 2号成员：张祎然 2412419

> 待本人填写。

#### 3号成员：张旗庭 2413788

虽然本实验尚未涉及多核调度、并发环境下的同步与互斥、文件系统及输入输出设备管理等操作系统中的重要内容，但经过前六次实验，我们已经逐步构建了一个具备基本内存管理、中断处理、进程管理及调度功能的最小化操作系统内核。

进程调度是本学期理论课程中较早学习的内容。当时我主要了解各种调度算法的基本原理和执行规则，并不清楚这些算法在实际操作系统中是如何实现的。经过前几次实验对物理内存、虚拟内存、中断处理、进程创建和上下文切换等功能的逐步实现，直到第六次实验，我们才具备了在 ucore 上实现完整调度算法的基础。这让我更加直观地认识到操作系统各个功能模块之间的依赖关系。

在实现调度算法的过程中，我进一步了解了运行队列的维护、时间片的更新、时钟中断与调度请求的衔接，以及进程切换等底层代码细节。相比单纯学习理论知识，在已有内核机制的基础上进行实际开发，使我对操作系统如何将不同功能模块组织起来，并协同完成各项任务有了更加深入的理解。

通过实现和定量比较五种调度算法，我也认识到每种算法都有各自的优缺点和适用范围，不存在适用于所有场景的最优算法。不同调度策略还可以相互结合，例如本次实现的固定优先级调度算法，在不同优先级之间采用严格优先级策略，而在相同优先级之间采用 RR 时间片轮转，从而兼顾高优先级任务的响应需求与同级任务的公平性。

### 5.2 AI 协作开发的经验

#### 1号成员：张懿鸾 2413669

本次实验采用先由组内确认模块边界和接口、再利用 AI 辅助编码及审查的方式。由于三人分别负责通用调度框架、RR 和 Stride 等策略，最初必须明确每个模块允许修改的文件、接口语义、队列不变量和测试标准，避免 AI 在实现某一个算法时同时改变其他成员的代码。模块一的实现过程中，将 AI 的任务限制为 `alloc_proc()`、时钟中断和 `schedule()`，明确要求不提前入队、不在中断函数内部直接切换进程、不混入具体算法的处理逻辑。

在 SJF 扩展中，AI 辅助完成整数预测公式、稳定插入、计数边界和用户程序测试，但仍需要检查生成代码是否符合内核环境，例如常量定义、用户态库函数和退出码的传递方式。通过对照调用路径和实验原理进行代码审查，比只让 AI 生成一段能够编译的代码更有意义。后续以独立调度类和编译参数实现扩展，也减少了多人开发中的冲突。

#### 2号成员：张祎然 2412419

> 待本人填写。

#### 3号成员：张旗庭 2413788

本学期的操作系统实验基本都是在 Codex 的辅助下完成的，我也从最初对 AI 编程工具的不熟悉，逐渐能够较为熟练地使用它进行项目分析、代码开发及测试验证。在这一过程中，我遇到过 VS Code 扩展网络连接异常、AI 生成代码未达到预期效果等问题。通过不断排查问题、完善提示词和调整开发流程，这些问题逐步得到解决，我也逐渐形成了适合自己的 AI 辅助开发方式。

随着这几个月人工智能技术的快速发展，大模型也在不断更新迭代。在实际使用过程中，我明显感受到近期模型相比学期初所使用的模型，在代码理解、项目分析和任务实现等方面都有了较大的进步。

大模型在项目开发中为我提供了很大的帮助，不仅能够辅助实现具体代码，还能够帮助我快速梳理整个项目的结构、各个模块之间的调用关系及依赖关系。在操作系统这种涉及多个底层模块的复杂项目中，这种辅助能力有效降低了理解和开发的难度，提高了实验效率。

与此同时，我也更加明确了使用大模型的边界。无论 AI 能够多快、多好地完成代码实现，对知识的理解最终仍然需要由自己完成。大模型可以快速分析函数之间的依赖关系并生成代码，但作为学生，我们仍然需要理解为什么这样设计、代码执行过程中发生了什么，以及各个功能在操作系统整体结构中承担着怎样的职责。只有将 AI 作为辅助学习和开发的工具，而不是替代自身思考的手段，才能真正理解实验内容，并达到操作系统课程的学习目的。
