# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | 操作系统实验六：进程调度（Lab6） |
| **小组成员** | 2413669-张懿鸾（1号）、2412419-张祎然（2号）、2413788-张旗庭（3号） |
| **完成日期** | 2026-12-13（代码最终修复提交日期） |
| **代码仓库** | [chiyi-creator/OS-Lab](https://github.com/chiyi-creator/OS-Lab/tree/lab6) |
| **验证版本** | [0e418ac](https://github.com/chiyi-creator/OS-Lab/commit/0e418ac0c5677a69ac4e06f52e494821095ef88e)，lab6 分支 |

### 小组分工

| 成员 | 负责的练习/模块 | 实际完成情况 |
|------|----------------|--------------|
| 2413669-张懿鸾（1号） | 功能模块一：调度框架；Challenge 1：非抢占式 SJF；公共问题修复与集成测试；报告整合 | 已实现并推送；历史 QEMU 验证及官方评分通过 |
| 2412419-张祎然（2号） | 功能模块二：Round-Robin（RR）调度算法；FCFS 扩展调度算法 | RR、FCFS 调度类已实现并推送；个人测试与分析待本人补充 |
| 2413788-张旗庭（3号） | 功能模块三：Stride 调度算法；固定优先级扩展调度算法；调度算法对比测试程序 | Stride、固定优先级调度类及测试程序已实现并推送；个人测试与分析待本人补充 |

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
| 2413788-张旗庭 | [待本人填写] | [待本人填写] | [待本人填写] |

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

> 待负责人填写：任务要求与 AI prompt；stride/pass/priority 的关系；斜堆实现及溢出比较；关键函数、问题排查及比例份额验证；与操作系统理论的关联。

### 4.4 扩展调度算法（Challenge）

#### 4.4.1 Challenge 1：非抢占式 SJF 调度算法

**负责人：2413669-张懿鸾**

##### （1）任务要求与算法设计

SJF（Shortest Job First）短作业优先算法在每次选择进程时，优先选择预计下一次 CPU Burst 最短的进程。在所有作业同时就绪且运行时间已知等理想条件下，SJF 能够最小化平均等待时间。实际操作系统无法预先知道进程要执行多少条指令或何时发起阻塞系统调用，因此需要根据过去的运行情况预测下一次 CPU Burst 长度。

本实验实现非抢占式 SJF：一旦进程获得 CPU，时钟节拍本身不会强制剥夺其运行权；只有进程主动让出 CPU、阻塞、退出等情况才会重新进行选择。这不同于抢占式 SRT（Shortest Remaining Time）算法，后者会在新到达作业的剩余运行时间更短时重新选择正在执行的进程。

本部分对应提交 [f147285](https://github.com/chiyi-creator/OS-Lab/commit/f147285ef89042de0e8277a252b64a555cadc50d)。

**本阶段向 AI 提供的任务约束（归纳）：** 基于已有调度框架实现独立的 SJF 调度类，使用整数指数平均预测 CPU Burst，在时钟中断中仅计数而不设置抢占请求；相同预测长度保持 FIFO；提供编译期调度类选择和独立用户态测试，计算平均周转时间和等待时间；验证边界情况；保持 RR、Stride、官方评分脚本和测试程序不变。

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

> 待负责人填写：任务要求与设计、固定优先级和同优先级轮转实现、priority_fixed 测试、sched_benchmark 算法对比实验（如有实际结果）、局限性分析。

### 4.5 公共问题排查与修复

**负责人：2413669-张懿鸾（集成、审查与修复）**

在三位成员的算法完成并集成后，出现两个不局限于具体调度算法的问题：官方评分只得到 30/60，以及部分多进程测试在正常结束后不能通过物理页回收检查。两者涉及此前实验沿用的时钟处理及内核堆分配器，因此在独立提交中修复，未修改官方测试或其他成员负责的调度策略。

#### 4.5.1 官方评分提前终止

初次集成时，RR 和 Stride 的官方测试均已通过，但是 `priority` 用户程序未能在测试窗口内结束，评分仅为 30/60。检查 `IRQ_S_TIMER` 及 `print_ticks()` 发现，原 Lab3 在 `DEBUG_GRADE` 模式下每累计 100 tick 就执行：

```c
cprintf("End of Test.\n");
panic("EOT: kernel seems ok.");
```

根据本实验时钟频率，100 tick 约为 1000 ms，而官方 `user/priority.c` 的子进程循环需要等到 `gettime_msec() > 2000` 才退出。测试还没有运行到结束及内存检查阶段，内核就被提前终止。

本次将周期输出和评分超时逻辑分离，新增独立超时常量：

```c
#define DEBUG_GRADE_TIMEOUT_TICKS 500

#ifdef DEBUG_GRADE
if (ticks >= DEBUG_GRADE_TIMEOUT_TICKS)
{
    cprintf("End of Test.\n");
    panic("EOT: kernel seems ok.");
}
#endif
```

`print_ticks()` 仅输出周期 tick 信息，正常模式保留每 100 tick 输出、累计十次后关闭模拟机的原有逻辑。DEBUG_GRADE 模式下则保留约 5 秒的异常终止时限，为官方用户程序留下完成时间；评分正常结束仍依赖 GDB 断点和实际输出检查，而不是单凭 timeout panic 字符串判定通过。

该修复对应提交 [001521a](https://github.com/chiyi-creator/OS-Lab/commit/001521ae3b927c0c5e525578508a3784af689382)。修复后历史评分达到 60/60。

#### 4.5.2 多进程测试的内存回收问题

使用 RR 和 Stride 运行 `matrix`、`forktest` 时，用户程序自身能够正确结束，但 init 进程的最终空闲物理页数量检查分别少 2 页和 3 页。这表明仅验证用户程序输出还不足以证明内核在进程退出后正确归还全部资源。

诊断定位到 `kern/mm/kmalloc.c` 的 SLOB（Simple List Of Blocks）分配器。小对象从 SLOB 的 arena 空闲块链表中分配，空间不足时 SLOB 向物理内存管理器（PMM）申请新页。当进程退出，内核调用 `kfree()` 释放进程控制块等对象。原有 SLOB 只合并空闲块，即使某个 arena 页面中的全部对象均已释放，也没有将该完整物理页返还 PMM，因此 PMM 的 `nr_free_pages()` 不会恢复。严格来说，这是分配器保留空闲 arena 页的现象，而不是已分配对象必然丢失引用的传统内存泄漏；但它违反了本实验退出时恢复物理页数量的检查约定。

修复方案如下：

1. 新增 `slob_same_page()`，只合并属于同一 arena 页的相邻空闲块。这样完整空闲页可以被准确识别，不会因跨页合并成为更大的空闲块。
2. 新增 `slob_release_empty_pages()`，从 arena 链表中寻找地址页对齐、空闲单元数恰好等于一页容量的空闲块。
3. 在保护链表的临界区中移除目标页，并在 `slobfree` 指向被移除节点时将其调整为前驱。离开临界区后调用 `__slob_free_pages(victim, 0)` 将该页真正归还 PMM。
4. 在普通对象释放、大对象元数据释放和大对象申请失败后的清理路径中执行回收；SLOB 刚向 PMM 申请并插入空闲链表的新页不立即执行回收，防止分配过程出现刚申请即被释放的循环。

完整空闲页的核心判定是：

```c
if (cur->units == page_units &&
    !((uintptr_t)cur & (PAGE_SIZE - 1)))
```

这样只有全部空间已成为空闲块且起始地址确实为页边界时才允许释放物理页，不会释放仍含活动对象的页面。

对应提交 [0410172](https://github.com/chiyi-creator/OS-Lab/commit/0410172ddea5e5a90a36622dc1907120e71c8b46)。

#### 4.5.3 回收链表遍历的临界区审查

在进一步审查回收函数时，发现初版实现中 `cur = arena.next` 发生在 `spin_lock_irqsave()` 之前。如果读取链表首节点与获取保护之间发生中断并引起相关链表变化，就存在读取过时节点的可能。为保证链表读取、判断和删除过程统一受到保护，将初始化链表游标的操作移动至临界区：

```c
slob_t *prev;
slob_t *cur;
slob_t *victim = NULL;
unsigned long flags;

spin_lock_irqsave(&slob_lock, flags);
prev = &arena;
cur = arena.next;
```

其余回收判定和解锁后归还 PMM 的逻辑不变。需要注意，当前代码中的 `spin_lock_irqsave` 宏实际展开为 `local_intr_save`，即单核本地中断保护，并未实现能够在多个 CPU 间互斥的真正自旋锁。

对应提交 [0e418ac](https://github.com/chiyi-creator/OS-Lab/commit/0e418ac0c5677a69ac4e06f52e494821095ef88e)。三个公共问题修复提交均已在远程 lab6 分支中确认存在。

**向 AI 提供的修复约束（归纳）：** 先复现问题并确定根因，再针对时钟逻辑和堆分配器分别修改；不降低测试断言、不修改 grade.sh、inject.py 或官方用户测试；保护运行队列及内存分配器的原有接口；验证 clean build、官方 make grade、多个调度策略下的 matrix 和 forktest 及 SLOB 部分释放与完整页面回收；按独立提交保存。

---

## 五、gdb 调试

### 5.1 1号成员测试与验证

#### 5.1.1 构建及官方评分

在完整集成后的代码目录下执行：

```bash
cd ~/oslab/OS-Lab
git switch lab6
git pull --ff-only origin lab6
make -C code clean
make -C code
make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper
```

GDB wrapper 沿用 Lab5 的设置：

```sh
#!/bin/sh
exec /usr/bin/riscv64-unknown-elf-gdb \
  -ex 'set architecture riscv:rv64' "$@"
```

早期模块一独立完成时，内核链接出现 `undefined reference to default_sched_class`。该错误来自 RR 类尚未实现，与 GDB 架构设置无关；当其他成员完成 RR 并集成后，clean build 成功。后续 30/60 的评分问题则来自 DEBUG_GRADE 超时过早，也不是 GDB 或交叉编译器安装错误。

原官方评分流程由 `Makefile` 将代码复制至临时目录 `/tmp/lab6_grade`，执行 `tools/inject.py` 注入调度算法测试，再由 `tools/grade.sh` 编译和运行 `priority` 程序，通过 QEMU 的 GDB stub 和 `readline` 断点结束正常测试过程，并按照实际输出判分。

| 官方测试项目 | 满分 | 历史修复后结果 |
|--------------|-----:|----------------|
| RR Scheduler | 10 | OK |
| Stride Scheduler | 10 | OK |
| priority 用户程序输出与退出/内存检查 | 30 | OK |
| 内核初始化输出检查 | 10 | OK |
| 总分 | **60** | **60/60** |

此前 0e418ac 提交后的 WSL 验证记录显示，完整 make 编译及链接成功，仅有原本 `user/testbss.c` 故意访问数组边界之外所产生的编译警告。修复后 `kmalloc.c` 中 `kva2page()` 参数类型不匹配的警告已消除。

> 复核说明：上表来自此前 WSL 中的实际测试记录，本次报告整理时已从 GitHub 核对远程提交版本，且和教师提供的 lab6.zip 逐字节比对，`tools/grade.sh`、`tools/inject.py`、`tools/test_lab6.c`、`user/priority.c` 内容一致。本次云端未重新启动 RISC-V QEMU；最新本地自动评分截图待补。

<!-- 截图待补：images/lab6_01_grade_60_60.png。截图从 make -C code grade GDB=/home/win/.local/bin/lab5-gdb-wrapper 命令开始，到 Total Score: 60/60 及 make 退出目录结束；证明实际获得满分（评分文件未修改由版本/文件对比另行确认）。已有历史截图应保留，若能重新获取同一版本的完整截图可替换本节占位；不要提交占位图片。 -->

#### 5.1.2 SJF 非抢占行为与运行顺序

执行命令：

```bash
make -C code clean
make -C code SCHED_POLICY=sjf_sched_class build-sjf
make -C code SCHED_POLICY=sjf_sched_class qemu
```

在此前的 SJF 功能测试记录中，三个进程每轮的运行顺序为：

| 轮次 | 执行顺序 |
|------|----------|
| 第一轮 | long → medium → short |
| 第二轮 | short → medium → long |
| 第三轮 | short → medium → long |

第一轮三个新进程的预测初值相同，按照创建及入队顺序执行。经过第一轮的运行记录，预测值更新后，short、medium、long 的预计 Burst 依次增大，后续两轮的顺序体现了 SJF 对短作业的优先选择。同时 long 的约 100 ms Burst 能够连续运行，未在默认的 5 tick 时间片后被抢占，说明时钟处理仅进行 SJF 的运行时间记账。

历史 QEMU 测试结果如下：

| 进程 | 累计 CPU Burst 时间（ms） | 周转时间（ms） | 等待时间（ms） |
|------|-------------------------:|--------------:|--------------:|
| long | 300 | 540 | 240 |
| medium | 180 | 340 | 160 |
| short | 60 | 220 | 160 |
| 平均值（整数输出） | 180 | **366** | **186** |

平均周转时间为 $(540+340+220)/3\approx366.67$ ms，平均等待时间为 $(240+160+160)/3\approx186.67$ ms。程序采用整数除法，分别输出 366 ms 与 186 ms。实际等待时间不完全按作业长度排序，原因是首次执行时无法预测，进程还经历了多轮主动让出 CPU，计算结果同时受到创建时刻、就绪队列和时钟测量精度的影响。

最终输出包含：

```text
SJF average turnaround=366 ms average waiting=186 ms
all user-mode processes have quit.
init check memory pass.
```

<!-- 截图待补：images/lab6_02_sjf_order.png，从 SJF test starts（或者终端启动后第一条 SJF parent created）开始，到第三轮最后一个子进程输出的 round=3 end 行结束；证明首轮 FIFO、后两轮短作业优先。若整段过长，可分上下两张，命名 lab6_02a_sjf_order_first.png、lab6_02b_sjf_order_later.png，保留原有截图。 -->
<!-- 截图待补：images/lab6_03_sjf_metrics.png，从第一条 SJF result 开始，到 init check memory pass. 结束；证明实际测试指标和内存回收。若复测结果因时间精度产生变化，以截图实测值为准并同步更新表格。 -->

#### 5.1.3 SLOB 回收回归测试

按照同样的 clean/build/qemu 流程，针对 RR、Stride、SJF 分别运行 matrix 与 forktest。以下为空闲物理页基线及回收结果，取自当时临时页数诊断记录（诊断代码在提交之前已删除）。

| 修复前复现程序 | 执行前空闲页 | 执行后空闲页 | 差值 |
|----------------|-------------:|-------------:|-----:|
| matrix | 31532 | 31530 | -2 |
| forktest | 31532 | 31529 | -3 |

| 修复后调度器 | 用户程序 | 执行前空闲页 | 执行后空闲页 | 结果 |
|--------------|----------|-------------:|-------------:|------|
| RR | matrix | 31533 | 31533 | PASS |
| RR | forktest | 31533 | 31533 | PASS |
| Stride | matrix | 31533 | 31533 | PASS |
| Stride | forktest | 31533 | 31533 | PASS |
| SJF | matrix | 31533 | 31533 | PASS |
| SJF | forktest | 31533 | 31533 | PASS |

六组测试均到达 `init check memory pass.`。此前在 WSL 中额外进行的 SLOB 边界测试检查了同页多对象部分释放、完整页释放、相邻 arena 页、再次申请以及 bigblock 数据页和元数据页回收，报告 `SLOB self test PASS: free pages 31536 -> 31536`。

可由以下命令复现 matrix 测试，forktest 只需将 build-matrix 更换为 build-forktest；其他策略只需修改 SCHED_POLICY：

```bash
make -C code clean
make -C code SCHED_POLICY=default_sched_class build-matrix
make -C code SCHED_POLICY=default_sched_class qemu
```

本实验的 PMM 页数检查是有效证据，但 `kallocated()` 目前仍沿用返回 0 的 SLOB 统计占位实现，因此不能把 `init check memory pass.` 理解为对所有堆对象、边界长度和并发情况下的内存正确性进行过完整证明。此次回归重点是实际多进程工作负载和完整空闲页返还 PMM。

<!-- 截图待补：images/lab6_04_matrix_memory_pass.png、images/lab6_05_forktest_memory_pass.png；各从程序最后一组成功输出开始，到 all user-mode processes have quit. 和 init check memory pass. 结束。已有带临时页数诊断的历史截图可作为更直接证据保留；当前普通运行不会输出临时页数，不需要重新修改代码凑截图。 -->

#### 5.1.4 远程版本的补充单元测试

报告整理时，在没有 RISC-V QEMU 和交叉编译器的宿主机上，使用远程 HEAD 0e418ac 对应的原始 C 调度文件、头文件、链表与斜堆实现以及教师提供的官方 `test_lab6.c`，构造最小宿主机测试环境。用原生 GCC 编译运行，仅对中断保护、实际上下文切换和内核输出建立测试替身。该测试不改变仓库代码，也不等同于完整的 QEMU 执行。

结果如下：

```text
[Test RR Scheduler] PASS
[Test Stride Scheduler] PASS
PASS RR_scheduler empty/enqueue/dequeue/count
PASS stride_scheduler empty/enqueue/dequeue/count
PASS FCFS_scheduler empty/enqueue/dequeue/count
PASS SJF_scheduler empty/enqueue/dequeue/count
PASS priority_scheduler empty/enqueue/dequeue/count
PASS SJF stable FIFO, prediction, non-preemptive tick, saturation
PASS FCFS FIFO and non-preemptive tick
PASS fixed priority ordering, equal-priority FIFO, tick
PASS framework wakeup, idle fallback, sleeping/zombie not queued (mock switch)
```

另使用相同版本的原始 `kmalloc.c`，以 32 个连续模拟物理页替代真实 PMM，进行同页部分释放、相邻页回收、大对象元数据页回收与释放后再次申请测试，得到：

```text
PASS SLOB partial free, adjacent arena pages, large block metadata, reuse: 32 -> 32 free mock pages
```

这些检查验证了数据结构与核心算法的基本正确性，并与历史 QEMU 结果相互印证。宿主机测试未模拟真实 RISC-V 中断、地址空间切换、SBI 或真实 PMM 并发执行，因此不能取代在 WSL 中运行的官方评分。

补充边界检查还发现，原始实验模板中继承的 `find_order()` 通过向下移位计算大对象分配阶数，对于 8193 字节的请求实际只返回 8192 字节容量（使用模拟 PMM 读取 `ksize()` 确认，未写越界）。该问题不是本次 SLOB 完整页回收修复所引入，且目前记录的 Lab6 测试没有触发这一边界。本次未修改此逻辑，后续如果继续完善通用堆分配器，应采用向上取整计算所需页数量再求阶数。

#### 5.1.5 GDB 调试观察方案（待补实际断点截图）

通过下列步骤可以在不改变源代码和评分脚本的情况下观察 SJF 与通用调度器的关系。

终端一：选择 SJF 调度器，生成用户程序并让 QEMU 等待 GDB。

```bash
cd ~/oslab/OS-Lab/code
make clean
make SCHED_POLICY=sjf_sched_class build-sjf
make SCHED_POLICY=sjf_sched_class debug
```

终端二：连接 QEMU GDB stub。

```bash
cd ~/oslab/OS-Lab/code
riscv64-unknown-elf-gdb bin/kernel
```

进入 GDB 后：

```gdb
set architecture riscv:rv64
target remote localhost:1234
break sched_init
break schedule
continue
```

在 sched_init 中完成初始化后，通过 `p sched_class->name`、`p *rq` 检查调度类及队列；在 schedule 断点处观察 `p current->pid`、`p current->state`、`p current->need_resched`、`p rq->proc_num`，单步到选出 next 后再观察 `p next->pid` 和 `p next->rq`。这些变量用于验证当前进程是否重新入队以及选中进程是否已出队。

进一步设置 `break sjf_proc_tick`、`break sjf_update_estimate`（若优化使静态函数被内联，可用源代码行断点），观察 `proc->sjf_burst_ticks`、`proc->sjf_burst_estimate` 和 `proc->need_resched`。在正常 CPU Burst 的 tick 前后比较计数及重新调度标志；在进程主动 yield 后观察指数平均预测值发生变化。应在相关函数的栈帧中检查对应局部变量。

> 本节是可复现的 GDB 验证方案，尚未附本阶段真实断点截图，不将预期观察结果写成已经观察到的事实。

<!-- 截图待补：images/lab6_06_gdb_schedule.png，从 GDB 命中 schedule 断点开始，到显示 current/next、队列计数和 next->rq 结束；证明通用调度流程。images/lab6_07_gdb_sjf_burst.png，从命中 sjf_proc_tick 或 sjf_update_estimate 断点开始，到显示 Burst 计数、预测值和 need_resched 结束；证明历史预测和非抢占性。获取真实截图后可补充当时 PID、字段值及现象，不使用示例值伪造记录。 -->

### 5.2 2号成员测试与验证

**负责人：2412419-张祎然**

> 待负责人填写：RR 和 FCFS 构建命令、QEMU 测试、GDB 断点及运行队列/时间片观察、结果证据与解释。

### 5.3 3号成员测试与验证

**负责人：2413788-张旗庭**

> 待负责人填写：Stride 与固定优先级的测试命令、GDB 调试、优先级/stride 与实际运行份额关系、边界情况，以及跨调度器 benchmark 的实测数据与分析。

---

## 六、实验总结与收获：

### 6.1 对操作系统的理解

#### 1号成员：张懿鸾 2413669

之前实验中实现的进程切换主要关注如何保存和恢复寄存器、如何切换页表以及如何让一个新进程开始运行。在本次实验中，我进一步将注意力放在为什么以及何时要执行这些切换操作上。进程的管理与调度虽然紧密相关，但其职责并不相同：全局进程列表负责记录系统中仍需管理的进程，运行队列负责维护具备运行条件、正在等待 CPU 的进程，而 `current` 则代表正在执行的进程。三者不能简单地等同起来。这也是为什么进程在睡眠或退出以后不能被通用调度函数重新入队，而被选中的进程需要先从就绪队列中删除。

时钟中断与调度框架的衔接让我更直观地理解了抢占式调度的实现过程。中断本身不是上下文切换，它首先给操作系统提供更新调度状态的机会，然后由具体算法判断是否产生重新调度请求。通过 `need_resched` 将请求与实际切换分离，使非抢占式 SJF 与抢占式 RR 能够共同使用相同的 Trap 返回和进程切换代码。调度策略与机制分离不仅是软件抽象问题，也是内核保持正确状态、避免重复实现切换流程的重要设计。

在实现 SJF 时，我认识到教材上的短作业优先算法依赖一个实际系统无法直接获得的信息：未来的 CPU Burst 长度。使用历史运行时间做指数平均，使算法可以在不引入额外用户输入的情况下适应不同进程的执行规律。但预测不能保证准确，长期公平性也无法由最短 Burst 这一指标保证。因此调度算法的设计往往是在响应时间、平均等待时间、公平性、切换开销和饥饿风险之间进行选择，而不是简单地寻找一个在所有情况下均最优的算法。

公共问题的排查也说明，操作系统各模块之间具有密切的依赖关系。一个调度实验中的评分失败可能来自之前实验保留的定时中断退出条件；多个进程顺利执行并退出，也不意味着内核资源已经完全回收。需要同时追踪进程生命周期、堆分配器和物理页管理器的行为，而不应只在调度代码中寻找所有问题。本次使用的单核本地关中断机制还不能直接迁移到多处理器系统。如果未来支持多核，需要进一步处理跨 CPU 队列互斥、负载均衡及进程迁移等问题。

#### 2号成员：张祎然 2412419

> 待本人填写。

#### 3号成员：张旗庭 2413788

> 待本人填写。

### 6.2 AI 协作开发的经验

#### 1号成员：张懿鸾 2413669

本次实验采用先由组内确认模块边界和接口、再利用 AI 辅助编码及审查的方式。由于三人分别负责通用调度框架、RR 和 Stride 等策略，最初必须明确每个模块允许修改的文件、接口语义、队列不变量和测试标准，避免 AI 在实现某一个算法时同时改变其他成员的代码。模块一的实现过程中，将 AI 的任务限制为 `alloc_proc()`、时钟中断和 `schedule()`，明确要求不提前入队、不在中断函数内部直接切换进程、不混入具体算法的处理逻辑。

在 SJF 扩展中，AI 辅助完成整数预测公式、稳定插入、计数边界和用户程序测试，但仍需要检查生成代码是否符合内核环境，例如常量定义、用户态库函数和退出码的传递方式。通过对照调用路径和实验原理进行代码审查，比只让 AI 生成一段能够编译的代码更有意义。后续以独立调度类和编译参数实现扩展，也减少了多人开发中的冲突。

在评分和内存回收问题上，AI 可以帮助定位可能的根因、构造诊断用例并提出修复代码，但不能仅凭一次 make grade 通过就断言所有代码完全正确。我们先核对 priority 的真实运行条件，再区分正常测试、评分超时及 GDB 架构问题；对 SLOB 的初版修复进一步检查了链表游标读取是否在临界区以内。三个独立修复提交保留了从问题复现、修正超时、完整页回收，再到临界区保护的演进过程，有利于版本比较及回归验证。官方评分文件及测试程序保持原样，避免通过变更验收条件获得表面上的正确结果。

因此，AI 在本次实验中的主要作用是辅助阅读框架、提出实现与排查思路、生成局部代码和帮助测试分析。实验的正确性仍需要通过实际编译运行、调度逻辑审查、输出检查以及资源回收测试加以确认。本人在正式提交报告前还应根据代码和真实实验记录核对正文，明确区分历史测试、宿主机模拟测试与尚待完成的 GDB 观察，不将未经验证的推测当作实验事实。

#### 2号成员：张祎然 2412419

> 待本人填写。

#### 3号成员：张旗庭 2413788

> 待本人填写。
