# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | 操作系统实验六：进程调度（Lab6） |
| **小组成员** | 2413669-张懿鸾（1号）、2412419-张祎然（2号）、2413788-张旗庭（3号） |
| **代码仓库** | [chiyi-creator/OS-Lab](https://github.com/chiyi-creator/OS-Lab/tree/lab6) |
| **代码版本** | `lab6` 分支，公共修复整合至 [0e418ac](https://github.com/chiyi-creator/OS-Lab/commit/0e418ac) |

本实验在同一套进程管理和时钟中断机制下实现了五种调度策略。小组整合后的教师评分为 **60/60**。我们用 `sjf.c` 观察时间片抢占与主动让出的区别，再用固定工作量的 `sched_benchmark.c` 比较响应时间、等待时间和 CPU 份额。

### 小组分工与报告索引

| 成员 | 实现与验证 | 报告章节 | 开发记录 |
|------|------------|----------|----------|
| 1 号 · 张懿鸾 · 2413669 | 恢复 Lab2～Lab5、完善通用调度框架、实现非抢占式 SJF，负责公共修复、集成回归与报告统筹 | [4.1](#41-功能模块一完善进程调度框架)、[4.4.1](#441-非抢占式-sjf-调度算法)、[4.5](#45-公共问题修复与集成验证) | [成员 A](prompt.md#2413669-张懿鸾) |
| 2 号 · 张祎然 · 2412419 | 实现 RR 和非抢占式 FCFS，完成对象编译、整核链接与三轮调度行为对照 | [4.2](#42-功能模块二round-robinrr调度算法)、[4.4.2](#442-非抢占式-fcfs-调度算法) | [成员 B](prompt.md#2412419-张祎然) |
| 3 号 · 张旗庭 · 2413788 | 实现 Stride 和固定优先级调度，验证权重分配与抢占，编写并运行五种策略的统一测试 | [4.3](#43-功能模块三stride-调度算法)、[4.4.3](#443-抢占式固定优先级调度算法)、[4.6](#46-五种调度算法的定量比较) | [成员 C](prompt.md#2413788-张旗庭) |

第三章说明共同的调用流程。第五章按成员分别记录对操作系统的理解和 AI 协作经验。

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

三人均使用 QEMU 4.1.1 模拟 RISC-V 64 位单核环境。各自的宿主系统和测试方式如下表所示。

| 成员 | 系统及工具 | 验证范围 |
|------|------------|----------|
| 张懿鸾 | Windows + WSL2，Ubuntu 24.04.5 LTS，`riscv64-unknown-elf-gcc` 13.2.0 | 调度框架、SJF、官方评分与内存回收回归 |
| 张祎然 | Windows + WSL，Ubuntu 22.04 | 使用临时补充低地址启动映射的镜像副本对照 RR 和 FCFS，详见 4.2.4 |
| 张旗庭 | WSL，Ubuntu 24.04，SiFive GCC-Metal 10.2.0 | Stride、固定优先级、官方评分和五种策略的统一测试 |

以下是成员 A 进行集成调试和评分时使用的具体配置。

| 项目 | 版本或配置 |
|------|------------|
| 操作系统/WSL 环境 | Windows + WSL2，Ubuntu 24.04.5 LTS |
| RISC-V 交叉编译器 | `riscv64-unknown-elf-gcc` 13.2.0 |
| 常规 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1-install/bin/qemu-system-riscv64` |
| 带调试信息的 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64`；沿用此前实验中带调试符号的构建 |
| 普通 GDB | GNU GDB 15.1，x86-64 宿主机调试器，用于附加并调试 QEMU 进程 |
| RISC-V GDB | `riscv64-unknown-elf-gdb` 15.1；通过 QEMU GDB stub 调试模拟 RISC-V CPU，目标架构设置为 `riscv:rv64` |
| 其他工具 | GNU Make 4.3、Git 2.43.0、RISC-V GNU Binutils 2.42、Python 3、bc |

成员 A 在评分时通过 GDB wrapper 显式指定 RISC-V 64 位架构。下文中的源码路径以 `code/` 为基准，构建命令如未指定 `-C code`，均在该目录执行。

### 2.2 AI 工具使用情况

| 成员 | AI 编程工具/使用入口 | 底层模型及版本 | 主要用途 |
|------|--------------------|----------------|----------|
| 2413669-张懿鸾 | Codex（VS Code）+ ChatGPT | Codex 使用 DeepSeek 后端（Deepseek-Flash）；ChatGPT 参与需求分析、代码审查及报告整理 | 分析实验框架及接口；辅助实现调度框架与 SJF；定位评分超时及 SLOB 回收问题；构建与测试分析、代码审查和实验报告整理 |
| 2412419-张祎然 | OpenAI Codex（桌面端） | GPT-6（报告整理），编码阶段未单独记录模型版本 | 梳理调度接口、提供待填框架、审查本人编写的 RR 和 FCFS 代码，协助分析编译与 QEMU 输出、整理实验记录 |
| 2413788-张旗庭 | ChatGPT + Codex（VS Code 扩展） | GPT-6.2 Sol | 实验需求分析、项目结构与依赖关系梳理、Stride 与固定优先级调度算法实现、功能与边界测试、五种调度算法定量比较、问题排查等 |

---

## 三、实验整体逻辑分析

### 3.1 从调度请求到进程切换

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
| 统一对比 | `user/sched_benchmark.c` | 在五组固定工作量负载下比较五种策略，结合临时内核记录统计响应、等待和切换 |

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

时钟中断为调度器提供周期性的执行机会。RR 和 Stride 逐 tick 扣减时间片，耗尽时请求调度。固定优先级策略还会检查队首是否有优先级更高的进程。SJF 只记录本轮 CPU Burst 的节拍数，FCFS 保留空回调。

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

#### 4.2.1 任务要求与实现规范

在第 4.1 节的通用调度框架中，`schedule()` 已经确定了当前进程何时重新排队、下一个进程何时出队以及何时切换上下文。我负责的 Round Robin（RR，时间片轮转）用先进先出的队列确定就绪进程获得 CPU 的顺序，用每个进程的剩余时间片决定何时提出下一次调度请求。

开始实验时，我在 `f147285` 版本中看到 [default_sched.h](../code/kern/schedule/default_sched.h) 已经声明了 `default_sched_class`，而 [default_sched.c](../code/kern/schedule/default_sched.c) 仅有头文件和课程标记。因此我把五个回调与调度类对象放在原文件中，保留 `//lab6 function2 2412419` 标记。RR 与 FCFS 的实现对应同一次[代码提交 8e9448d](https://github.com/chiyi-creator/OS-Lab/commit/8e9448d848771b4c0584f92591fb6361fcd32fe9)。

**（1）实现前的约定**

| 需要确认的问题 | 本项目采用的规则 | 违反规则的后果 |
|---|---|---|
| 就绪进程的顺序 | 新就绪或重新就绪的进程进入队尾，每次选择队首 | 若每次都插在队首，刚用完时间片的进程可能立即再次被选中 |
| 时间片由谁管理 | 每个进程保存自己的余量，队列给出上限 | 每次入队都重置会让提前让出的进程丢失原有记账信息 |
| 何时摘链 | `pick_next` 只返回候选者，`schedule()` 随后调用 `dequeue` | 两处都摘链会导致重复删除和计数错误 |
| 何时切换 | tick 回调更新余量并提出请求，通用框架决定切换时机 | 直接在回调内调度会绕过已有的中断返回检查 |
| 没有普通进程时怎么办 | 空队列返回 `NULL`，由通用框架选择 `idleproc` | 将 idle 放进普通队列会使它参与轮转并干扰计数 |

**（2）提示词与实现过程**

我先让 AI 只读对照 `sched.c`、`proc.c`、`trap.c` 和测试注入脚本，再要求一次列出五个函数及调度类的待填框架。我完成 TODO 1～24 并保存后，才让 AI 对照工作区源码审查。下面两条要求直接影响了我的实现，完整提示词及阶段记录见[成员 B 的开发记录](prompt.md#2412419-张祎然)。

> 特别结合本项目 list.h 的实际接口，说明哪个接口是队尾插入，避免误用 list_add 造成队首插入。

> 结合实际测试方式，不额外增加 proc == current 等与现有独立测试不兼容的前提。

第一条要求决定了链表插入的位置。第二条要求来自评分程序的调用方式，它用局部构造的 PCB 检查回调。只有把这两种调用场景都读清楚，才能确定哪些条件应该用断言保护。

#### 4.2.2 运行队列、进程状态与时间片

**（1）谁在链表里**

[proc.h](../code/kern/process/proc.h#L57) 为同一个 PCB 提供了不同的链表节点。`list_link` 用于全局进程管理，`run_link` 用于 RR 和 FCFS 的就绪队列。一个进程阻塞后，内核还要能查到它，等待唤醒时却不能把它选出来执行。两个节点可以分别维护这两种关系。

以 P1 正在运行、P2 和 P3 正在等待为例，`rq->run_list` 是哨兵节点。下面用 H 表示哨兵，方括号内只列出真正排队的进程。

```text
current = P1             P1.rq = NULL          P1.run_link 自环
就绪队列 [P2, P3]        P2.rq = P3.rq = rq     rq->proc_num = 2

向后遍历    H.next → P2.run_link → P3.run_link → H
向前遍历    H.prev → P3.run_link → P2.run_link → H
```

P1、P2、P3 的 `state` 都可以是 `PROC_RUNNABLE`。我在检查入队和出队时，额外核对以下三项关系。

- 对于排队的普通进程，`proc->rq` 指向所属队列，`run_link` 接入该队列且只出现一次。
- 对于刚出队的进程，`proc->rq == NULL`，节点的前驱和后继重新指向自身。进程的剩余时间片随 PCB 保留。
- `proc_num` 统计队列中的 PCB 个数，不包含哨兵和已经取出的当前进程。队列为空时，`run_list.next` 和 `run_list.prev` 都指向哨兵自身。

**（2）一个时间片有多长**

[sched.h](../code/kern/schedule/sched.h#L8) 定义 `MAX_TIME_SLICE` 为 5。[clock.c](../code/kern/driver/clock.c#L28) 按每秒约 100 个节拍设置定时器，[sys_gettime()](../code/kern/syscall/syscall.c#L176) 返回 `ticks * 10`。在这组配置下，一个完整时间片约为 $5 \times 10 = 50\ \mathrm{ms}$。代码使用队列中的 `max_time_slice`，因此调度框架可以传入其他正值。

设队列上限为 $Q$，进程入队前还剩 $s$ 个 tick。入队后给它的时间片为

$$
s_{\mathrm{in}} =
\begin{cases}
s, & 0 < s \leq Q,\\
Q, & s \leq 0 \text{ 或 } s > Q.
\end{cases}
$$

当 $Q=5$ 时，新进程初始值为 0，首次入队得到 5。进程运行 2 个 tick 后主动让出 CPU，再次入队仍有 3 个 tick。若恰好用完时间片，下一次入队则重新得到 5。负数和超出上限的值也在入队时统一纠正。

#### 4.2.3 五个核心函数与调度类定义

以下代码取自 [default_sched.c](../code/kern/schedule/default_sched.c)，按调用职责说明各个函数。

##### （1）RR_init() 初始化空队列

```c
static void
RR_init(struct run_queue *rq)
{
    assert(rq != NULL);
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->lab6_run_pool = NULL;

    if (rq->max_time_slice <= 0)
    {
        rq->max_time_slice = MAX_TIME_SLICE;
    }
}
```

正常启动时，[sched_init()](../code/kern/schedule/sched.c#L57) 会先给 `rq->max_time_slice` 赋值，再调用调度类的 `init`。但是 [test_lab6_rr_scheduler()](../code/tools/test_lab6.c#L14) 使用局部变量 `test_rq`，先将其清零再直接调用 `init`。只依赖前一条路径会使独立测试中的时间片上限一直为 0。这里对非正值补充默认配置，同时保留调用者已经设置的正值。

`list_init` 将哨兵设成自环。RR 不使用斜堆，因此清空 `lab6_run_pool`，使同一结构体中的未使用字段也有确定的初值。

##### （2）RR_enqueue() 尾插并处理剩余时间片

```c
static void
RR_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL && proc != idleproc);
    assert(rq->max_time_slice > 0);
    assert(proc->rq == NULL);
    assert(list_empty(&proc->run_link));

    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

    list_add_before(&rq->run_list, &proc->run_link);
    proc->rq = rq;
    rq->proc_num++;
}
```

[libs/list.h](../code/libs/list.h#L54) 中的 `list_add` 调用 `list_add_after`。如果以哨兵为第一个参数，插入位置就在原队首之前。`list_add_before(&rq->run_list, ...)` 则把节点接到原队尾和哨兵之间。假设当前为 [P2, P3]，重新加入 P1 后应为 [P2, P3, P1]。两种接口在空队列上看不出区别，至少需要两个不同的进程才能检验插入方向。

进程已经在其他队列时，`proc->rq == NULL` 不成立。即使归属字段被误清空，只要节点仍挂在正常链表上，`list_empty` 检查也会失败。两项检查都发生在修改时间片、链表和计数之前。通用入队函数已过滤 `idleproc`，这里保留断言用于检查调用是否符合约定。

##### （3）RR_dequeue() 摘链并恢复节点

```c
static void
RR_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(!list_empty(&proc->run_link));
    assert(rq->proc_num > 0);

    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}
```

归属检查用于拒绝从错误的队列中删除节点，非空节点检查用于确认进程仍处于挂链状态。`proc_num` 是无符号整数，在 0 上递减会回绕成一个很大的正数，因此先检查它大于 0。

[list_del_init()](../code/libs/list.h#L103) 先把相邻节点重新连接，再通过 `list_init` 恢复被删除节点的自环。若只调用 `list_del`，旧节点还保留原有指针，下一次入队时就可能无法通过节点检查。出队不改 `time_slice`，因为该进程接下来需要带着这份余量运行。

##### （4）RR_pick_next() 从队首找到 PCB

```c
static struct proc_struct *
RR_pick_next(struct run_queue *rq)
{
    assert(rq != NULL);

    if (list_empty(&rq->run_list))
    {
        return NULL;
    }

    list_entry_t *first = list_next(&rq->run_list);
    return le2proc(first, run_link);
}
```

循环链表为空时，`list_next` 会得到哨兵本身。哨兵嵌在 `run_queue` 中，不能把它当成进程节点，因此先判空。非空时用 `le2proc(first, run_link)` 按 `run_link` 在 PCB 中的偏移恢复结构体地址。这里若误填 `list_link`，计算出的基地址就会偏离真正的 PCB。

[通用调度器](../code/kern/schedule/sched.c#L96) 取得候选者后会调用 `sched_class_dequeue(next)`。在此之前连续执行两次 `RR_pick_next`，只要队列没有变化，两次都应返回相同的指针，计数也应相同。

##### （5）RR_proc_tick() 在最后一个 tick 提出请求

```c
static void
RR_proc_tick(struct run_queue *rq, struct proc_struct *proc)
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

两次判断依次执行。若进入时余量为 1，第一次判断将其减至 0，第二次判断立即置位 `need_resched`。如果把第二个判断改成第一个判断的 `else` 分支，就要再等一次 tick 才能发现余量已经耗尽。

| 进入回调时的余量 | 原有请求 | 返回时的余量 | 返回时的请求 | 检查目的 |
|---:|---:|---:|---:|---|
| 5 | 0 | 4 | 0 | 普通节拍只记账 |
| 2 | 1 | 1 | 1 | 已有调度请求不会被覆盖 |
| 1 | 0 | 0 | 1 | 最后一个 tick 立即提出请求 |
| 0 | 0 | 0 | 1 | 已耗尽时不继续减为负数 |
| −1 | 0 | −1 | 1 | 异常负值不再减少，在下次入队时修正 |

表中是依据实际分支推演的结果。评分程序直接检查其中的 1 → 0 情形，其他行用于说明实现边界。

##### （6）default_sched_class 绑定五个回调

```c
struct sched_class default_sched_class = {
    .name = "RR_scheduler",
    .init = RR_init,
    .enqueue = RR_enqueue,
    .dequeue = RR_dequeue,
    .pick_next = RR_pick_next,
    .proc_tick = RR_proc_tick,
};
```

五个函数均使用 `static`，仅在该文件内可见。通用框架通过具有外部链接的 `default_sched_class` 访问它们。对象名供编译期选择使用，`name` 是启动日志和评分程序读取的字符串。评分程序用 `strcmp` 精确匹配 `RR_scheduler`，同时检查五个函数指针均非空。

#### 4.2.4 编译、启动与实际测试环境

**（1）先检查目标文件，再检查整核链接**

我在 Windows 的 WSL（Ubuntu 22.04）终端下进行验证。第一次在 `lab6` 根目录指定 `obj/kern/schedule/default_sched.o` 时，Make 返回 `No rule to make target`。构建规则在 `code/Makefile` 中，加入 `-C code` 后能够编译目标文件。以下是两批实现分别保存并审查后执行的命令。

```bash
make -C code -B obj/kern/schedule/default_sched.o ALLDEPS=
make -C code -B obj/kern/schedule/fcfs_sched.o ALLDEPS=
```

终端分别打印 `+ cc kern/schedule/default_sched.c` 和 `+ cc kern/schedule/fcfs_sched.c`，随后正常返回。这个步骤验证了两个源文件及其头文件能被编译器接受。调度类的外部符号能否正确解析，需要继续检查整核链接。

**（2）区分编译错误和调度器错误**

清理旧的构建产物后，我先选择 RR 构建 `sjf` 用户程序。第一次整核构建停在当时的 `kern/mm/kmalloc.c:92`。传入 `kva2page()` 的实参为 `long unsigned int`，而 `pmm.h` 中的形参为 `void *`。这是内存管理代码的类型诊断，编译在到达调度模块之前就停了。

当时只在本次构建参数中把 `int-conversion` 诊断降为警告，保留了原来的 Makefile 和内存管理代码。两次成功构建所用的命令分别为

```bash
make -C code build-sjf SCHED_POLICY=default_sched_class 'DEFS+=-Wno-error=int-conversion'
make -C code -B build-sjf SCHED_POLICY=fcfs_sched_class 'DEFS+=-Wno-error=int-conversion'
```

实际操作中，第一条命令完成后先运行 RR 并记录结果，然后才执行第二条。两次都会生成同名镜像。切换策略时使用 `-B` 强制重编，避免编译宏已经改变而旧目标文件仍被复用。两次输出都出现了 `+ ld bin/kernel`。后来小组将 [__slob_free_pages 的地址参数](../code/kern/mm/kmalloc.c#L90) 改成与 `kva2page()` 一致的 `void *`，上述参数只记录当时的实验条件。

**（3）从启动日志定位故障阶段**

我最初直接调用 `PATH` 中的 `qemu-system-riscv64`，版本查询显示为 7.0.0。使用 `-kernel` 加载原始镜像时，OpenSBI 已给出正确的内核入口，但没有出现调度类名称。进一步查看异常日志，关键字段为

```text
Domain0 Next Address : 0x0000000080200000
epc:0x0000000080200038, tval:0x0000000080200038, desc=exec_page_fault
```

[entry.S](../code/kern/init/entry.S#L29) 中先写入 `satp` 启用分页，再跳转到内核高地址。[初始 Sv39 页表](../code/kern/init/entry.S#L58) 只在索引 511 放置了指向物理地址 `0x80000000` 的大页表项。低地址 `0x80200038` 对应的根页表索引为 2，这一项在当时的原始镜像中为空。此处取指缺页发生在 `sched_init()` 之前，无法据此评价 RR 或 FCFS 的运行逻辑。

后续两次采集调度日志时，我显式使用已经核对过的 `$HOME/lab1-tools/qemu-4.1.1-install/bin/qemu-system-riscv64`，版本为 **QEMU 4.1.1**。两次都从当次构建的 `code/bin/ucore.img` 读取副本，按下表核对启动页表。

| 当次镜像中的位置 | 修改前的值 | 临时副本中的处理 |
|---|---|---|
| 根页表索引 511，文件偏移 `0xCFF8` | `0x200000cf` | 保留原高地址映射，读取该项的 8 个字节 |
| 根页表索引 2，文件偏移 `0xC010` | 0 | 复制索引 511 的内容，建立覆盖启动入口的低地址恒等映射 |

这里的偏移来自当次构建的页表布局。脚本先核对两项的原值，条件匹配后才写入临时文件。QEMU 使用 `-machine virt -bios default -kernel` 加载临时文件，调度器实现、原始镜像和仓库中的启动代码均保持不变。**两组个人运行结果验证的是临时启动映射下的调度行为，原始镜像直接启动仍需单独验证。**

**（4）判断程序是否结束**

测试结束后终端曾反复打印 `K>`。核对 [kmonitor.c](../code/kern/debug/kmonitor.c) 后发现，内核调试监视器会循环调用 `readline("K> ")`。为避免提示符淹没测试输出，我让采集脚本在第一次读到该提示符时停止模拟器，同时保留 10 秒超时保护。判断是否完成测试时，仍要检查用户程序结束、所有用户进程退出和内存检查通过这三项输出。

#### 4.2.5 一次时间片轮转的完整过程

在单核环境下，`schedule()` 保存并关闭本地中断后执行入队、选择和出队。以 P1、P2、P3 均可运行，且初始时间片上限为 5 个 tick 为例，可以按代码逐步推演一次完整轮转。

| 步骤 | 队列（队首在左） | `proc_num` | P1 的状态及对应操作 |
|---|---|---:|---|
| 三个进程依次入队 | P1 → P2 → P3 | 3 | P1 归属当前队列，余量为 5 |
| `pick_next()` 选中 P1 | P1 → P2 → P3 | 3 | 只取得 PCB 指针，尚未摘链 |
| `dequeue(P1)` 后开始运行 | P2 → P3 | 2 | P1 的 `rq` 清空，`run_link` 恢复自环 |
| P1 收到第 4 个 tick | P2 → P3 | 2 | P1 的余量为 1 |
| P1 收到第 5 个 tick | P2 → P3 | 2 | 余量变为 0，`need_resched` 置为 1 |
| 返回用户态前进入 `schedule()` | P2 → P3 → P1 | 3 | 调度器处理并清除请求，P1 仍可运行，重新入队并补足时间片 |
| 选中并移除 P2 | P3 → P1 | 2 | `next != current`，调用 `proc_run(P2)` |

```mermaid
flowchart TD
    A["IRQ_S_TIMER 到达"] --> B["设置下一次时钟事件并递增 ticks"]
    B --> C{"当前进程是 idleproc 吗？"}
    C -- 是 --> D["通用框架请求重新调度"]
    C -- 否 --> E["RR_proc_tick 递减正的剩余时间片"]
    E --> F{"时间片已耗尽？"}
    F -- 是 --> G["设置 need_resched"]
    F -- 否 --> H["保留原有请求状态"]
    G --> I{"返回用户态且存在调度请求？"}
    H --> I
    I -- 否 --> J["继续当前执行路径"]
    I -- 是 --> K["schedule 处理请求"]
    D --> L["cpu_idle 检查调度标志"]
    L --> K
    K --> M["仍可运行的普通进程进入队尾"]
    M --> N["选队首并移除，空队列选 idleproc"]
    N --> O{"next 与 current 不同？"}
    O -- 是 --> P["proc_run 完成切换"]
    O -- 否 --> J
```

图中普通进程分支描述没有退出请求的情况。实际 [trap()](../code/kern/trap/trap.c#L297) 先检查是否从用户态进入，同时处理退出标志。内核态中断返回不会在这个位置强制切换进程。这也是 `RR_proc_tick` 只设置标志、不直接修改队列的原因。

**单进程边界。** 如果只有 P1 可运行，时间片耗尽时队列长度仍会经历 0 → 1 → 0。框架重新选中 P1，增加 `runs`，但 `next == current`，因此不执行 `proc_run`。这说明调度次数和实际切换次数可以不同。

#### 4.2.6 评分断言与边界检查

[测试注入脚本](../code/tools/inject.py#L165) 将 RR 与 Stride 的检查都放在 `sched_init()` 末尾。RR 的独立测试直接操作 `default_sched_class`。根据 [test_lab6.c](../code/tools/test_lab6.c#L14)，可以把它的检查分为以下六步。

| 顺序 | 测试操作 | 断言及对应实现 |
|---:|---|---|
| 1 | 读取调度类对象 | `name` 非空且精确匹配 `RR_scheduler`，五个函数指针均非空 |
| 2 | 将局部 `test_rq` 清零后直接初始化 | `proc_num == 0`，上限为 `MAX_TIME_SLICE` |
| 3 | 初始化模拟 PCB 的 `run_link`，令 PID 为 100、余量为 0，随后入队 | 计数为 1，时间片补到上限 |
| 4 | 调用 `pick_next` | 返回值非空，PID 为 100 |
| 5 | 余量设为 1，清除原请求，再调用一次 `proc_tick` | 余量变为 0，`need_resched == 1` |
| 6 | 显式调用 `dequeue` | 队列计数回到 0 |

第 5 步是理解测试接口的关键。模拟进程此时没有真正切换为 `current`，甚至还没有出队。回调只依赖传入的 PCB 就能完成记账。若额外断言 `proc == current` 或 `proc->rq == NULL`，会使独立测试在检查时间片之前就失败。

只有一个模拟进程时，头插和尾插的结果相同。下面这些情况需要结合源码推演或多进程运行进一步确认。

| 补充场景 | 预期表现 | 验证依据 |
|---|---|---|
| 空队列选取 | 直接返回 `NULL`，避免把哨兵转换为 PCB | 读 `RR_pick_next` 的判空分支 |
| 进程重复入队 | 在插入前因归属或节点检查失败 | 读入队断言 |
| 重复出队或队列不匹配 | 在删除前拒绝，避免计数下溢 | 读出队断言 |
| 提前让出 CPU | 重新排队，保留合法余量 | 推演入队条件和 `do_yield()` |
| 多进程持续计算 | 一个任务本轮计算结束前，其他任务已有机会执行 | 第 4.2.7 节的 QEMU 日志 |

上述断言和边界推演与小组实测分别记录。成员 C 的[评分截图](images/member3/全部通过.png)显示 RR 和 Stride 两项均为 `OK`，完整评分为 60/60。个人运行的 `sjf` 用例用来观察真实调度顺序，未计作一次独立的完整评分。

#### 4.2.7 QEMU 实测与时间戳分析

**（1）为什么选择 `sjf.c`**

要判断一个进程在主动让出之前有没有被抢占，至少需要两个同时就绪的进程，还需要知道程序在哪些位置主动让出 CPU。我选用了 [sjf.c](../code/user/sjf.c#L56)，因为它在每一轮计算的前后都打印时间戳，并且明确给出了 `yield()` 的位置。

父进程依次创建 long、medium、short 三个子进程。在这次运行中它们分别获得 PID 3、4、5，创建时刻均显示为 0 ms。每个子进程执行三轮，单轮目标时长依次为 100、60、20 ms。前两轮打印结束时间后调用 `yield()`，第三轮完成后通过 `exit()` 返回结果。子进程在一轮计算内部没有主动让出 CPU 的语句。

| 子进程 | 单轮目标 | 相对本次 RR 时间片的长度 | 要观察的现象 |
|---|---:|---:|---|
| long | 100 ms | 约 2 个时间片 | 一轮尚未结束时，排在后面的进程能否开始运行 |
| medium | 60 ms | 略多于 1 个时间片 | long 被换下后，medium 能否先于 short 获得 CPU |
| short | 20 ms | 少于 1 个完整时间片 | 短任务能否在长任务完成前得到运行机会并主动让出 |

启动时我先核对了日志中的以下三行。

```text
sched class: RR_scheduler
++ setup timer interrupts
kernel_execve: pid = 2, name = "sjf".
```

第一行来自内核的 `sched_init()`，确认正在使用 RR。第三行说明加载的用户程序名为 `sjf`。后面每条用户输出开头的 `SJF` 都由这个程序打印，因此不能用这个前缀判断内核选择了哪种策略。

**（2）根据第一轮日志判断是否发生抢占**

```text
SJF child long pid=3 round=1 start=10 ms
SJF child medium pid=4 round=1 start=50 ms
SJF child short pid=5 round=1 start=100 ms
SJF child short pid=5 round=1 end=120 ms burst=20 ms
SJF child long pid=3 round=1 end=120 ms burst=110 ms
SJF child medium pid=4 round=1 end=120 ms burst=70 ms
```

long 在 10 ms 打印开始标记，到 120 ms 才打印结束标记。此时它尚未执行本轮末尾的 `yield()`，medium 和 short 却已经分别在 50、100 ms 打印了自己的开始标记。单核上这三个进程不能同时执行。结合程序在本轮内的忙等待逻辑，可以判断 long 的执行被中途打断，后面的两个就绪进程都获得了 CPU。

三个结束标记的读数都为 120 ms。实际打印顺序为 short、long、medium。`gettime_msec()` 的读数以约 10 ms 为单位增长，同一读数内可以发生多次短暂的执行和切换。同理，不能用 50 − 10 = 40 ms 推断完整时间片的长度。用户进程读到开始时间时，已经执行过打印任务信息等操作，实际获选时刻可能更早。

**（3）三轮完整记录**

下表单位为 ms。每格的两个端点对应子进程打印的 `start` 和 `end`，括号内为该轮的 `burst`。这些区间包含进程在本轮内被换下的时间。

| 进程 | 第 1 轮 | 第 2 轮 | 第 3 轮 | 日志累计 `CPU` | 完成时刻 | 日志 `waiting` |
|---|---:|---:|---:|---:|---:|---:|
| long（PID 3） | 10–120（110） | 140–250（110） | 260–360（100） | 320 | 360 | 40 |
| medium（PID 4） | 50–120（70） | 190–250（60） | 310–370（60） | 190 | 370 | 180 |
| short（PID 5） | 100–120（20） | 120–140（20） | 240–260（20） | 60 | 260 | 200 |

从 140 ms 开始，日志里有一组间隔接近完整时间片的记录。

```text
SJF child long pid=3 round=2 start=140 ms
SJF child medium pid=4 round=2 start=190 ms
SJF child short pid=5 round=3 start=240 ms
SJF child long pid=3 round=2 end=250 ms burst=110 ms
```

三个开始标记之间相差 50 ms。此时 long 和 medium 正进入各自的第二轮，short 已经进入第三轮。**RR 轮转的是就绪进程，每个进程完成的用户程序轮数可以不同。** short 在 260 ms 先完成全部工作，随后 long 在 360 ms 完成，medium 在 370 ms 完成。

父进程通过 [waitpid 循环](../code/user/sjf.c#L126) 按创建顺序回收子进程，因此最终的 `result` 行始终按 long、medium、short 排列。要恢复完成先后，应读取子进程的 `completion` 或按时间戳排序。

```text
SJF result long pid=3 CPU=320 ms turnaround=360 ms waiting=40 ms
SJF result medium pid=4 CPU=190 ms turnaround=370 ms waiting=180 ms
SJF result short pid=5 CPU=60 ms turnaround=260 ms waiting=200 ms
SJF average turnaround=330 ms average waiting=140 ms
SJF test finished; all times have approximately 10 ms precision
all user-mode processes have quit.
init check memory pass.
```

![RR 调度算法 QEMU 运行结果](images/member2/RR-QEMU.png)

**（4）为什么三个进程的 `CPU` 合计超过了总用时**

三个进程打印的 `CPU` 相加为 $320+190+60=570$ ms，最后一个进程却在 370 ms 就已完成。为了定位这 200 ms 的差异，我对照了[计时循环](../code/user/sjf.c#L23)和[结果统计](../code/user/sjf.c#L135)。

```c
uint32_t elapsed = end - start;
total_cpu += elapsed;
```

子进程累计每轮的起止时间差。设进程 $i$ 的创建时刻为 $a_i$，完成时刻为 $c_i$，第 $r$ 轮开始和结束时刻为 $s_{ir}$ 和 $e_{ir}$。程序使用的三个量可写成

$$
T_i = c_i-a_i,\qquad
B_i = \sum_{r=1}^{3}(e_{ir}-s_{ir}),\qquad
W_i = \max(0,T_i-B_i).
$$

以 long 为例，$B=110+110+100=320$ ms，$T=360-0=360$ ms，所以程序打印 $W=40$ ms。把这 40 ms 放回时间线上，恰好能逐段找出来。

| 等待区间 | 时长 | 对应事件 |
|---|---:|---|
| 0–10 ms | 10 ms | 从创建到第一轮开始 |
| 120–140 ms | 20 ms | 第一轮结束到第二轮开始 |
| 250–260 ms | 10 ms | 第二轮结束到第三轮开始 |

然而，第一轮 10–120 ms 内 medium 和 short 获得 CPU 时，long 的时钟读数仍在增长。这部分时间已经包含在 $B$ 中，计算 $W$ 时也就被扣掉了。其他进程也有类似的区间重叠。由此可以解释总和为什么会大于 370 ms。

本次程序按整数计算得到平均周转时间 $(360+370+260)/3=330$ ms、平均等待时间 $(40+180+200)/3=140$ ms。这两个数可以复核程序输出。要比较调度策略的实际 CPU 占用和就绪等待，还需要把进程被换下的时段单独计量。第 4.6 节的固定工作量测试提供了相应的对照。

#### 4.2.8 时间复杂度与时间片取舍

RR 直接访问哨兵及其相邻节点，删除时也已经持有目标 PCB。初始化、入队、指定节点出队、选择队首和单次 tick 的时间复杂度均为 $O(1)$。队列头只占常量空间，每个进程通过 PCB 中已有的 `run_link` 和 `time_slice` 保存自己的信息，调度过程中无需额外分配链表节点。

假设有 $n$ 个持续就绪的普通进程，全部用满时间片，每个时间片长 $q$，暂时忽略中断和切换开销。一个进程刚运行完回到队尾时，前方恰好有 $n-1$ 个进程，再次轮到它要等约 $(n-1)q$。在三个进程、每片约 50 ms 的情况下，这个等待约为 100 ms。如果其中一个进程提前让出或阻塞，等待会缩短。

缩短时间片能让排在后面的进程更快获得第一次运行机会，但相同工作量下会增加切换次数。时间片足够长时，如果每段计算都能在片内完成，调用 `yield()` 或阻塞便成为主要的调度时机。第 4.4.2 节的 FCFS 实验保留同样的队列顺序，专门观察去掉时间片抢占后的变化。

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

通过上述分轮开发方式，将需求分析、代码实现、功能验证和性能分析分别进行，避免一次性生成大量未经验证的代码，并根据每轮的实际结果确定后续开发任务。各轮使用的完整 Prompt 及相关开发记录见 [成员 C 的开发记录](prompt.md#2413788-张旗庭)。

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

这次评分验证了 RR 和 Stride 的接口行为、`priority` 用户程序退出及内核初始化输出。第 4.5 节汇总了公共修复和回归结果。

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

通过检查 `tools/grade.sh`、`kern/trap/trap.c` 和 `user/priority.c`，发现当时的代码在启用 `DEBUG_GRADE` 后会让内核在第 100 个 tick，即约 1000 ms 时提前结束测试，而 `priority.c` 中的子进程需要等到全局时间超过 2000 ms 才会退出。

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

### 4.4 Challenge 1 扩展调度算法

#### 4.4.1 非抢占式 SJF 调度算法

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

成员 A 的 [SJF 运行记录](prompt.md#7-sjf-调度器与用户程序) 中，首轮按 long → medium → short 的顺序运行。三个进程各完成一次计算并主动让出 CPU 后，调度器已获得各自的实际运行时长，第二、三轮均改为 short → medium → long。long、medium、short 的周转时间分别为 540、340、220 ms，程序输出的平均周转时间为 366 ms，平均等待时间为 186 ms。第 4.4.2 节对照了同一程序在 RR 和 FCFS 下的执行顺序。

##### （6）实现过程中出现的问题及处理方法

- 内核环境未提供常用的 `UINT32_MAX` 定义，修改为项目类型兼容的 `((uint32_t)-1)`，并使用 64 位预测计算防止中间结果溢出。
- 用户态基础库没有标准 C 库的 `printf()`，改为项目已有的 `cprintf()`。
- 测试程序结束后 QEMU 仍在内核监控循环中运行并输出 `K>`。核对 `all user-mode processes have quit.` 和 `init check memory pass.` 后终止 QEMU，而不是把监控循环误认为测试失败。

##### （7）算法特点与局限

SJF 相较于 FCFS，可以避免短作业长期等待先到达的长作业；相较于 RR，它不需要周期性地通过时间片进行抢占，因此在较长连续 CPU Burst 中能够减少上下文切换。但 SJF 强依赖历史预测准确性，新的进程没有历史记录时只能使用初始估计；若短作业持续到达，长作业可能产生饥饿问题。实际操作系统中可进一步使用 aging、最大等待时间限制或多级反馈队列等策略改进，本文实现未引入这些机制。

Stride 则关注按权重分配长期 CPU 份额，而不是优先执行最短的 Burst。不同策略解决的是不同的优化目标，因此不能仅通过一次实验的平均周转时间判定某一算法在所有工作负载下均更优。

#### 4.4.2 非抢占式 FCFS 调度算法

**负责人：2412419-张祎然**

##### （1）设计目标与实现范围

我在 Challenge 1 中实现了 FCFS（First Come, First Served，先来先服务）。为了单独观察时间片抢占的影响，我让它与 RR 使用相同的 FIFO 就绪顺序，并保留通用框架的时钟中断、调度入口和进程切换过程。

这里的“先来”以进程**最近一次进入就绪队列**为准。假设 P1 最先创建，运行后等待子进程，P2 和 P3 先后进入就绪队列。当 P1 被唤醒时，P2 和 P3 都已经排在前面。按创建时间或 PID 排序会让 P1 回到它们之前，破坏这一次的就绪顺序。

我在[第二批提示词](prompt.md#2412419-张祎然)中特别强调了两条要求。

> 不按进程 PID、优先级、预计执行时间或剩余时间片排序。

> 特别说明：FCFS 的非抢占性只是不因时间片主动抢占。进程主动 yield、阻塞、退出或因其他合法原因进入调度器时，仍需正常处理。

第一条决定 `enqueue` 在哪里插入节点。第二条决定 `proc_tick` 可以改动哪些字段。如果只把 RR 的时间片设得很大，运行时间更长的进程最终仍会被抢占。若关闭时钟中断，内核的 `ticks` 又无法正常增长。本实验需要保留时间的推进，同时去掉由时间片到期产生的调度请求。

##### （2）调度类接入与策略选择

我先追踪了编译器怎样找到新增文件，再检查运行时通过哪个对象调用它。这样可以把 FCFS 的改动限定在一个源文件和一条头文件声明中。

| 位置 | 已有条件或本次改动 | 作用 |
|---|---|---|
| [fcfs_sched.c](../code/kern/schedule/fcfs_sched.c) | 新增五个 `static` 回调，定义 `fcfs_sched_class` | 将策略逻辑封装在独立编译单元内 |
| [default_sched.h](../code/kern/schedule/default_sched.h#L8) | 在原有 RR、Stride 声明后增加一个外部声明 | 让已包含此头文件的 `sched.c` 能引用 FCFS |
| [Makefile](../code/Makefile#L148) | `KSRCDIR` 已包含 `kern/schedule`，`listf_cc` 收集源文件 | 新文件自动参与编译和链接，无需增加单独规则 |
| [sched.c](../code/kern/schedule/sched.c#L57) | `sched_init()` 通过 `SCHED_POLICY` 取得调度类对象 | 后续回调都由同一个对象提供 |

公共头文件增加的声明为

```c
extern struct sched_class fcfs_sched_class;
```

这里仅声明对象，定义保留在 `fcfs_sched.c` 末尾。若把含初始化值的对象定义放进公共头文件，多个源文件包含它后可能在链接时产生重复定义。现有头文件已经提供 `struct sched_class` 所需的类型，因此没有再增加 `fcfs_sched.h`。

[Makefile 中的默认值](../code/Makefile#L2)和[传给编译器的参数](../code/Makefile#L161)分别为

```makefile
SCHED_POLICY ?= default_sched_class
KCFLAGS		+= -DSCHED_POLICY=$(SCHED_POLICY)
```

内核初始化时使用 `sched_class = &SCHED_POLICY;`，因此 `SCHED_POLICY=fcfs_sched_class` 会让框架取得 FCFS 对象的地址。未指定该参数时仍选择 RR。这里需要区分三个容易混在一起的名字。

| 名字 | 在哪里使用 | 本次测试的值 |
|---|---|---|
| 用户程序名 | [build-% 规则](../code/Makefile#L253) 中的 `TEST` | `build-sjf` 选择 `user/sjf.c` |
| 调度类的 C 符号 | 编译 `sched.c` 时展开的宏 | `fcfs_sched_class` |
| 调度类的显示名 | `sched_init()` 打印对象的 `name` 成员 | `FCFS_scheduler` |

两次整核构建使用同一个用户程序，只改变调度类。第 4.2.4 节列出了具体命令和镜像处理方式。切换时除了强制重编，我还检查了启动日志中的显示名，避免仅凭 `fcfs_sched.c` 出现在编译输出里就认定 FCFS 已经生效。

##### （3）五个核心函数和调度类对象

以下代码均取自我保存的 [fcfs_sched.c](../code/kern/schedule/fcfs_sched.c)。文件包含 `assert.h`、`list.h`、`proc.h` 和 `default_sched.h`，直接使用现有 PCB 和队列结构。

###### ① FCFS_init() 建立空队列

```c
static void
FCFS_init(struct run_queue *rq)
{
    assert(rq != NULL);
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->lab6_run_pool = NULL;
}
```

初始化后哨兵自环，计数为 0，未使用的斜堆根为空。`sched_init()` 已经设置了 `max_time_slice`，FCFS 保留这个值。即使独立构造一个上限为 0 的空队列，下面的 FCFS 入队和选择逻辑也不会读取该值。这个差异来自两种算法对时间片的依赖程度。

###### ② FCFS_enqueue() 按就绪先后尾插

```c
static void
FCFS_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL && proc != idleproc);
    assert(proc->rq == NULL);
    assert(list_empty(&proc->run_link));

    list_add_before(&rq->run_list, &proc->run_link);
    proc->rq = rq;
    rq->proc_num++;
}
```

这个函数先检查调用参数和节点归属。对于一个等待入队的进程，`proc->rq` 应为空，`run_link` 应是独立节点。尾插成功后归属改为当前队列，计数加一。若对同一 PCB 连续调用两次入队，第二次会在修改指针之前触发断言。

假设当前队列为 [P2, P3]，哨兵为 H。插入 P1 时，`list_add_before` 将 P1 接在 P3 与 H 之间，H 的后继仍然是 P2。无论 P1 的优先级多高、预计计算时间多短，它都排在 P3 后面。这里也没有给 P1 补充剩余时间片，防止把 RR 的记账规则带入 FCFS。

###### ③ FCFS_dequeue() 解除节点归属

```c
static void
FCFS_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(!list_empty(&proc->run_link));
    assert(rq->proc_num > 0);

    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}
```

从 [P2, P3, P1] 中移除 P2 后，哨兵直接指向 P3，P2 的节点恢复自环，`P2.rq` 为空，队列计数由 3 减至 2。此时 P2 可以安全地执行，在未来主动让出或被唤醒时重新排队。若移除的是最后一个节点，哨兵也会恢复自环，下一次选择应返回 `NULL`。

归属、挂链状态和正计数三项检查都在 `list_del_init` 之前。已经出队的进程再次进入此函数时，归属检查会先失败，不会继续递减无符号计数。

###### ④ FCFS_pick_next() 只读取当前队首

```c
static struct proc_struct *
FCFS_pick_next(struct run_queue *rq)
{
    assert(rq != NULL);
    if (list_empty(&rq->run_list))
    {
        return NULL;
    }

    list_entry_t *first = list_next(&rq->run_list);
    return le2proc(first, run_link);
}
```

空队列返回 `NULL`，普通队列的第一个有效节点通过 `le2proc` 转为 PCB。这里的成员名是 `run_link`，对应队列中实际插入的节点。即使执行了两次选择，只要没有修改链表，返回值就应相同。

选择结束后，`schedule()` 才会通过 `sched_class_dequeue(next)` 调用上面的出队函数。保留这一分工后，所有策略都可以共用候选者出队、空队列回退和上下文切换的流程。

###### ⑤ FCFS_proc_tick() 保留时钟中断，不主动触发重新调度

```c
static void
FCFS_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    (void)rq;
    (void)proc;
}
```

两个 `(void)` 表达式明确说明回调保留了统一接口要求的参数。函数不写队列和 PCB，不调用 `schedule()`，也不把 `need_resched` 清零。前一个合法调度入口已经提出的请求，仍应交给通用框架处理。

可以对同一组输入分别代入两种回调。下面仅推演普通进程收到一次 tick 时的字段变化，尚未进入 `schedule()`。

| 进入前 `(time_slice, need_resched)` | RR 返回后 | FCFS 返回后 | 说明 |
|---|---|---|---|
| `(3, 0)` | `(2, 0)` | `(3, 0)` | FCFS 不使用剩余时间片计时 |
| `(1, 0)` | `(0, 1)` | `(1, 0)` | RR 在边界请求轮转，FCFS 继续执行 |
| `(0, 0)` | `(0, 1)` | `(0, 0)` | FCFS 新进程即使余量为零也能继续运行 |
| `(3, 1)` | `(2, 1)` | `(3, 1)` | 两种回调都保留已存在的调度请求 |

[时钟中断入口](../code/kern/trap/trap.c#L128) 仍然重新设置定时器、递增 `ticks` 并调用 `sched_class_proc_tick(current)`。`sjf_busy_wait()` 反复读取时间来决定何时结束计算。如果为了实现 FCFS 而关闭时钟中断，第一轮的结束条件就可能一直无法满足。

###### ⑥ fcfs_sched_class 绑定回调

```c
struct sched_class fcfs_sched_class = {
    .name = "FCFS_scheduler",
    .init = FCFS_init,
    .enqueue = FCFS_enqueue,
    .dequeue = FCFS_dequeue,
    .pick_next = FCFS_pick_next,
    .proc_tick = FCFS_proc_tick,
};
```

通用框架在普通进程收到时钟中断时会直接调用调度类的 `proc_tick`。因此即使 FCFS 无需对时间片记账，也要提供可调用的函数，不能把该位置留成空指针。五个回调只在文件内部可见，其他模块通过对外定义的对象访问它们。

##### （4）非抢占式调度何时仍然会切换进程

为了检查空的 tick 回调是否会影响正常调度，我从 [schedule()](../code/kern/schedule/sched.c#L96) 的调用条件反向查找了主动让出、等待子进程、唤醒和退出四条路径。关键在于当前进程进入调度器时所处的状态。

**主动让出。** 用户进程执行 `yield()` 后，[do_yield()](../code/kern/process/proc.c#L828) 将 `current->need_resched` 置为 1。返回用户态之前，[trap()](../code/kern/trap/trap.c#L297) 检查该标志，进入 `schedule()`。由于当前进程仍为 `PROC_RUNNABLE`，它会被放回队尾。已经在队列中等待的进程便能先运行。

下面用一个具体例子跟踪 P1 跨过时间片边界，然后主动让出 CPU 的过程。表中只考虑 P1、P2、P3 这三个普通进程。

| 事件 | 当前进程或候选者 | 就绪队列（队首在左） | `proc_num` |
|---|---|---|---:|
| P1、P2、P3 依次就绪 | 尚未选择 | [P1, P2, P3] | 3 |
| 选择队首 | 候选者 P1，仍在队列内 | [P1, P2, P3] | 3 |
| P1 出队并运行 | P1 | [P2, P3] | 2 |
| P1 收到第 5 个 tick，无其他调度请求 | P1 | [P2, P3] | 2 |
| P1 收到第 6 个 tick | P1 | [P2, P3] | 2 |
| P1 调用 `yield()`，调度器将其重新入队 | P1 等待重新选择 | [P2, P3, P1] | 3 |
| 调度器取出队首并完成切换 | P2 | [P3, P1] | 2 |

**阻塞与唤醒。** 如果 P1 进入 [do_wait()](../code/kern/process/proc.c#L477)，有匹配的子进程但暂时没有可回收的僵尸进程，内核将 P1 的状态改为 `PROC_SLEEPING`，将等待原因记为 `WT_CHILD`，然后调用 `schedule()`。此时 P1 不再入队。假设原队列为 [P2, P3]，调度器选中 P2 后只剩 [P3]。

当 P1 等待的子进程退出时，内核可以通过 [wakeup_proc()](../code/kern/schedule/sched.c#L70) 把 P1 从睡眠态恢复为 `PROC_RUNNABLE`，清除等待原因，并在它不是当前进程时将其放入队尾。若此时队列中只有 P3，结果就是 [P3, P1]。唤醒动作本身不会使 FCFS 将 P1 插到 P3 前面。

**退出与回收。** [do_exit()](../code/kern/process/proc.c#L374) 记录退出码并把当前进程设为 `PROC_ZOMBIE`。若父进程正在等待子进程，会先将父进程唤醒。随后调用 `schedule()` 时，退出者不再满足重新入队的条件。它的 PCB 暂时保留，供父进程取得退出码并回收相应资源。

**空队列与空闲进程。** 只有当前进程也无法重新入队时，空队列才意味着没有普通进程可运行。这时 `FCFS_pick_next()` 返回 `NULL`，由框架回退到 `idleproc`。[通用 tick 入口](../code/kern/schedule/sched.c#L43) 对空闲进程单独设置 `need_resched`，[cpu_idle()](../code/kern/process/proc.c#L820) 再检查该标志。普通进程的 FCFS 回调不会阻止空闲进程让出 CPU。

以上场景根据源码推演。下面的实测主要观察三轮计算、主动让出和进程退出，未通过额外插桩记录每一次队列变化。

##### （5）测试程序的选择与预期

我先比较了三个已有用户程序，分别检查它们是否包含多个就绪进程、能否主动让出以及是否有明确的退出条件。

| 用户程序 | 进程行为 | 对 FCFS 的验证价值 |
|---|---|---|
| [yield.c](../code/user/yield.c) | 一个测试进程连续五次让出 CPU，每次恢复后打印信息 | 可以检查让出后能否恢复，单独使用时难以观察多个进程的排队次序 |
| [spin.c](../code/user/spin.c) | 子进程进入无限循环，父进程连续三次 `yield()` 后准备执行 `kill(pid)` | 在单核 FCFS 下，子进程一旦占用 CPU 又不主动让出，父进程可能无法恢复执行到 `kill`，不能据此认定队列损坏 |
| [sjf.c](../code/user/sjf.c) | 三个子进程执行有时限的计算，前两轮主动让出，第三轮退出 | 同时观察队首顺序、时间片边界、重新入队以及退出后的选择 |

因此，我选择第三个程序与 RR 对照。以 long、medium、short 分别记作 L、M、S。先忽略父进程的回收操作，只跟踪前三个子进程。第一轮开始前队列为 [L, M, S]，按源码推演会发生以下变化。

```text
当前运行       运行期间等待的进程     本轮结束并主动让出后的队列
L              [M, S]                 [M, S, L]
M              [S, L]                 [S, L, M]
S              [L, M]                 [L, M, S]
```

如果 FCFS 按上述约定运行，第一轮结束时三个子进程在队列中的相对顺序应当恢复到初始状态。只要每次都在轮末主动让出，第二轮仍然应由 L 开始。第三轮不再调用 `yield()`，退出者不会重新排到队尾。

##### （6）QEMU 4.1.1 实测结果

我使用第 4.2.4 节记录的强制重编命令切换到 `fcfs_sched_class`。这次同样只在临时镜像副本中补充低地址启动映射，并用与 RR 相同的 QEMU 4.1.1 运行。以下摘录保留了启动时的调度类、时钟初始化信息、用户程序名和第一轮的关键记录。

```text
sched class: FCFS_scheduler
++ setup timer interrupts
kernel_execve: pid = 2, name = "sjf".
SJF parent created long child pid=3 at 0 ms
SJF parent created medium child pid=4 at 0 ms
SJF parent created short child pid=5 at 0 ms
SJF child long pid=3 round=1 start=0 ms
SJF child long pid=3 round=1 end=100 ms burst=100 ms
SJF child medium pid=4 round=1 start=100 ms
SJF child medium pid=4 round=1 end=160 ms burst=60 ms
SJF child short pid=5 round=1 start=160 ms
SJF child short pid=5 round=1 end=180 ms burst=20 ms
SJF child long pid=3 round=2 start=180 ms
```

**三轮起止时间。** 下表单位为 ms，括号内为程序打印的单轮 `burst`。三个子进程均在 0 ms 创建，因此各自的完成时刻也等于本次周转时间。

| 进程 | 第 1 轮 | 第 2 轮 | 第 3 轮 | 日志累计 `CPU` | 完成时刻 | 日志 `waiting` |
|---|---:|---:|---:|---:|---:|---:|
| long（PID 3） | 0–100（100） | 180–280（100） | 360–460（100） | 300 | 460 | 160 |
| medium（PID 4） | 100–160（60） | 280–340（60） | 460–520（60） | 180 | 520 | 340 |
| short（PID 5） | 160–180（20） | 340–360（20） | 520–540（20） | 60 | 540 | 480 |

下面把三个子进程的区间按时间顺序排在一起。每个字母表示约 20 ms，L、M、S 分别表示 long、medium、short。前两轮的分界来自主动让出，第三轮各进程计算结束后退出。图中省略了内核处理中断和父进程回收等短暂操作。

```text
0         180       360       540 ms
|LLLLLMMMS|LLLLLMMMS|LLLLLMMMS|
```

- **跨过时间片边界。** long 第一轮从 0 ms 运行到 100 ms，期间已经跨过 RR 约 50 ms 的时间片边界。medium 的第一条开始记录出现在 100 ms。第二轮和第三轮 long 也分别持续了 100 ms，三轮中都没有看到 medium 或 short 的开始标记插进 long 的计算区间。
- **让出后重新排队。** long 在 100 ms 结束第一轮，直到 180 ms 才再次开始。期间 medium 执行约 60 ms，short 执行约 20 ms。第二轮 long 从 280 ms 等到 360 ms，也等了 80 ms。这与两次尾插的推演一致。
- **退出以后继续调度。** 第三轮 long、medium、short 分别在 460、520、540 ms 完成。long 退出后没有第四次开始记录，其余两个进程按原来的相对顺序结束。父进程获得三个退出结果，内核随后报告回收检查通过。

```text
SJF result long pid=3 CPU=300 ms turnaround=460 ms waiting=160 ms
SJF result medium pid=4 CPU=180 ms turnaround=520 ms waiting=340 ms
SJF result short pid=5 CPU=60 ms turnaround=540 ms waiting=480 ms
SJF average turnaround=506 ms average waiting=326 ms
SJF test finished; all times have approximately 10 ms precision
all user-mode processes have quit.
init check memory pass.
Welcome to the kernel debug monitor!!
```

![FCFS 调度算法 QEMU 运行结果](images/member2/FCFS-QEMU.png)

**逐个复算等待时间。** 把创建至第一次运行的间隔与两次让出后的间隔相加，能复核程序给出的三个数值。

| 进程 | 首次开始前 | 第一次让出后 | 第二次让出后 | 合计 |
|---|---:|---:|---:|---:|
| long | 0 | 180 − 100 = 80 | 360 − 280 = 80 | 160 ms |
| medium | 100 | 280 − 160 = 120 | 460 − 340 = 120 | 340 ms |
| short | 160 | 340 − 180 = 160 | 520 − 360 = 160 | 480 ms |

三个子进程的周转时间之和为 $460+520+540=1520$ ms，等待时间之和为 $160+340+480=980$ ms。程序用整数除法分别除以 3，得到 506 ms 和 326 ms。short 每轮只需要运行约 20 ms，但每次轮到它之前都要等 long 和 medium 完成合计约 160 ms 的计算。三轮累计等待达到 480 ms，是它累计计算区间长度 60 ms 的 8 倍。

##### （7）同一负载下比较 RR、FCFS 与 SJF

**RR 和 FCFS 的差异发生在什么时候。** 两者都在入队时尾插、调度时选择队首。只看三个子进程的首次启动顺序，两种算法都是 long → medium → short。要分辨它们，需要同时查看前一个进程的结束标记与后一个进程的开始标记。

| 观察项目 | RR | FCFS |
|---|---|---|
| 第一轮 long 的起止时刻 | 10–120 ms | 0–100 ms |
| medium 第一次开始 | 50 ms，在 long 第一轮结束前 | 100 ms，在 long 第一轮结束后 |
| short 第一次开始 | 100 ms | 160 ms |
| 前两轮主动让出 | 回到队尾，合法的时间片余量保留 | 回到队尾，不处理剩余时间片 |
| 最先完成全部三轮的进程 | short，260 ms | long，460 ms |
| 最后完成全部三轮的进程 | medium，370 ms | short，540 ms |
| 程序打印的平均周转时间 | 330 ms | 506 ms |
| 程序打印的平均等待时间 | 140 ms | 326 ms |

同一段 long 计算，RR 允许 medium 在它结束前开始，FCFS 等到它主动让出以后才运行 medium。两次都打印了时钟初始化信息，时间戳也一直增长。这组对照和 `proc_tick` 的实现相符。

**FCFS 和 SJF 的差异发生在重新入队时。** 对照成员 A 在第 4.4.1 节记录的 SJF 结果，新进程没有历史数据时，第一轮两者都按 L → M → S 运行。第一轮之后，[SJF 的入队函数](../code/kern/schedule/sjf_sched.c) 已经可以根据历史执行时长更新预测值并有序插入。FCFS 继续按进程进入队列的先后顺序排队。

| 策略 | 第 1 轮顺序 | 第 2、3 轮顺序 | short 完成时刻 | long 完成时刻 |
|---|---|---|---:|---:|
| FCFS（本人记录） | L → M → S | L → M → S | 540 ms | 460 ms |
| SJF（成员 A 记录） | L → M → S | S → M → L | 220 ms | 540 ms |

两种策略都允许一次计算连续进行到主动让出或退出。第二轮队首发生变化，说明即使没有时间片抢占，入队规则仍会改变各进程的完成顺序。这里比较的是两位成员各自记录的调度次序，统一环境下的性能对照采用第 4.6 节的数据。

##### （8）从行为验证到性能比较

`sjf.c` 中的忙等待会在经过目标时长后结束，进程被换下期间全局时钟也在继续走。RR 下 long 再次得到 CPU 时，可能只需检查一次时钟就接近本轮的结束条件。因此，两次运行虽然指定了相同的毫秒数，实际完成的循环次数却未必相同。不能用 370 ms 和 540 ms 的差值直接估算 RR 的吞吐量优势。

为了检查这一点，我进一步对照了成员 C 在[第 4.6 节](#46-五种调度算法的定量比较)记录的固定工作量实验。每组工作量由循环次数决定，等待时间按每次入队至获选的间隔累计。以下时间单位为 ms，切换次数取三次运行的平均值。

| 负载 | 策略 | 平均首次响应 | 平均就绪等待 | 平均周转 | 整组完成用时 | 实际切换次数 |
|---|---|---:|---:|---:|---:|---:|
| 三个等长任务 | RR | 49.7 | 337.0 | 520.5 | 551.2 | 12.0 |
| 三个等长任务 | FCFS | 184.5 | 184.5 | 367.7 | 549.8 | 3.0 |
| 长任务排在最前 | RR | 47.5 | 236.8 | 490.4 | 760.9 | 14.0 |
| 长任务排在最前 | FCFS | 345.8 | 345.8 | 598.1 | 757.1 | 3.0 |

等长任务下，RR 让后两个进程更早获得 CPU，但它们随后仍需反复排队。FCFS 让第一个和第二个任务依次完成，因此在这组测试中平均周转时间更短。换成长任务排在最前的负载后，FCFS 的短任务需要等待很久，RR 的平均周转时间反而缩短了 $598.1-490.4=107.7$ ms。与此同时，两组策略完成全部混合任务的用时只差 3.8 ms。这个差异说明CPU 的分配方式会直接影响各进程的响应时间和周转时间，即使整组任务结束的时间接近。

##### （9）复杂度、适用场景与局限

FCFS 的入队、选择和指定节点出队均为 $O(1)$，无需遍历队列、按优先级查找或保存历史预测值。普通进程的 tick 回调也只需常数时间。实现简单，适合能够估计执行上限、主动结束或定期阻塞的批处理任务。

长任务排在前面时，后续的短任务可能一起等待，这就是本次 short 每轮等待 160 ms 所表现出的护航效应。如果当前进程陷入无限计算，又没有阻塞、主动让出、退出或其他合法调度请求，FCFS 无法保证后续进程在有限时间内获得 CPU。RR 用周期性的调度机会改善这种情况，代价是同样的计算过程中通常会发生更多次上下文切换。

#### 4.4.3 抢占式固定优先级调度算法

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

该方案复用已有进程控制块、运行队列和调度类接口，无需修改通用调度框架的核心逻辑。完整 Prompt 及开发记录见 [成员 C 的开发记录](prompt.md#2413788-张旗庭)。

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

### 4.5 公共问题修复与集成验证

成员 C 在第 4.3.7 节记录了评分提前终止和物理页回收异常的复现过程。成员 A 结合这些记录修复了时钟终止条件和内核堆分配器，保留了原有评分脚本、断言和调度策略。

| 问题 | 修复措施 | 回归结果 |
|------|----------|----------|
| 评分时两个调度类检查已通过，但 `priority` 来不及退出 | [001521a](https://github.com/chiyi-creator/OS-Lab/commit/001521a) 将 `DEBUG_GRADE` 的超时上限独立设为 500 tick（约 5 s），让运行超过 2 s 的子进程完成退出和回收 | 两位成员的最终评分均为 60/60 |
| `matrix` 和 `forktest` 结束后空闲物理页分别少 2 页和 3 页 | [0410172](https://github.com/chiyi-creator/OS-Lab/commit/0410172) 让 SLOB 归还整页空闲且按页对齐的块。[0e418ac](https://github.com/chiyi-creator/OS-Lab/commit/0e418ac) 将链表起点的读取移入关中断保护范围，摘链后再在临界区外释放物理页 | RR、Stride、SJF 各运行两项测试，六次检查的空闲页数均从 31533 恢复到 31533 |

成员 A 的[集成回归记录](prompt.md#9-slob-链表保护与最终回归)和成员 C 的[评分截图](images/member3/全部通过.png)相互印证。[评分脚本](../code/tools/grade.sh)分别检查 RR、Stride、`priority` 用户程序输出和内核初始化输出。SJF、FCFS 与固定优先级的行为由第 4.4 节的独立用例验证。

### 4.6 五种调度算法的定量比较

**测试程序与数据分析由张旗庭（2413788）完成。**

第 4.4 节用各自的测试程序检查策略是否按预期运行。为比较五种策略下同一批作业的响应和等待时间，这里统一使用[固定工作量测试程序](../code/user/sched_benchmark.c)。`sjf.c` 按时钟经过的时间结束每轮计算，进程被抢占时计时仍会继续。这里的每个作业必须做完指定次数的计算，进程在队列中的等待另行计时。

#### 4.6.1 测试负载与实验设计

每组均由父进程按相同顺序创建三个子进程。子进程完成计算后通过退出码返回校验和，父进程回收后统一输出。

具体测试负载如下：

| 测试负载 | 任务工作量 | 测试目的 |
|----------|------------|----------|
| 等长任务（equal） | 每个任务执行 6500 万次计算 | 比较公平性、响应时间及调度开销 |
| 长短混合任务（mixed） | 分别执行 1.7 亿、3000 万、7000 万次计算 | 分析长任务对后续短任务的影响 |
| 多轮 CPU Burst（history） | 三个任务每轮分别执行 6800 万、1500 万、3500 万次，各运行三轮，前两轮结束后主动 yield | 验证 SJF 的历史预测机制 |
| 动态设置权重（weighted-live） | 每个任务执行 2.2 亿次计算，首次运行后分别设置优先级为 1、2、3 | 观察实际用户程序设置优先级后的调度行为 |
| 预置权重（weighted-ready） | 每个任务执行 2.2 亿次计算，临时诊断内核在首次入队前预置优先级为 1、2、3 | 排除默认优先级对初始调度的影响 |

每种调度算法进行三次独立运行，每次包含上述五组负载，共完成 75 组测试，涉及 225 个子进程。所有任务均完成规定的计算工作量，计算结果的校验和全部匹配，各组测试均通过内存回收检查。

各组任务均在第一次选择目标任务之前完成入队，三个任务的到达时间最大差值约为 0.817 ms，可以近似视为同时到达。

#### 4.6.2 性能指标与测量方法

仓库中的 `sched_benchmark.c` 输出每个任务的工作量、校验和以及每组的总耗时。`weighted-live` 和 `weighted-ready` 在用户程序中都由子进程首次运行后调用 `lab6_setpriority()`。两组的区别来自测试用的临时内核副本，它仅对 `weighted-ready` 在首次入队前预置权重。该副本还记录了入队、获选、时钟节拍和退出事件。仅运行仓库中的用户程序，无法直接得到预置权重的对照结果和下列逐进程统计。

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

#### 4.6.3 等长 CPU 密集型任务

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

#### 4.6.4 长短混合任务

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

#### 4.6.5 多轮 CPU Burst 任务

| 调度算法 | 平均响应时间 | 平均等待时间 | 平均周转时间 | 最长等待时间 | 总完成时间 | 实际切换次数 |
|----------|-------------:|-------------:|-------------:|-------------:|-----------:|-------------:|
| RR | 45.0 | 417.2 | 749.6 | 474.9 | 997.7 | 25.0 |
| Stride | 46.7 | 410.8 | 743.1 | 423.3 | 997.4 | 19.0 |
| FCFS | 141.4 | 583.7 | 914.9 | 770.6 | 993.9 | 9.0 |
| SJF | 141.3 | 342.3 | 673.3 | 421.0 | 993.4 | 8.0 |
| 固定优先级 | 48.4 | 509.6 | 941.0 | 599.1 | 1294.9 | 28.3 |

三个任务各执行三轮，每个任务在各轮的计算量保持不变，任务之间的计算量不同。前两轮结束时主动调用 `yield()`，使调度器能用刚结束的 CPU Burst 更新下一轮预测。

实验结果表明，与 FCFS 相比，SJF 的平均等待时间从 583.7 ms 降至 342.3 ms，减少约 41.4%；平均周转时间从 914.9 ms 降至 673.3 ms，减少约 26.4%。

进一步检查调度轨迹可知，SJF 在第一轮仍然按照相同的初始预测值及入队顺序进行选择，但积累历史运行信息后，能够优先选择预测 Burst 较短的任务，从而缩短整体平均等待时间和周转时间。这验证了历史 CPU Burst 预测机制的实际作用。

#### 4.6.6 不同优先级下的 CPU 资源分配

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

#### 4.6.7 实验结果与测量局限

综合不同负载下的实验结果，抢占式调度算法在首次响应时间方面表现较好，而非抢占式调度算法通常具有更少的进程切换次数。SJF 在积累有效历史信息后能够缩短平均等待时间，Stride 能够实现比例份额分配，固定优先级则能够保证高优先级任务优先获得执行机会。

对于总完成时间和吞吐量，部分策略的测试结果存在一定波动。特别是固定优先级在等长任务场景下，三次总完成时间分别为 550.8 ms、690.7 ms 和 783.3 ms。后续交换算法运行顺序的交叉复验中，固定优先级与 RR 的运行时间也发生变化，因此不能简单地将主实验中的吞吐量差异全部归因于调度算法本身。

此外，内核诊断代码会引入少量时间戳读取和事件记录开销，QEMU 的运行速度也会受到宿主机负载影响。本实验对五种调度算法采用相同的测量方式，并保留三次主实验的全部结果，但相关数据主要用于分析当前 ucore 实现的调度行为及相对性能，不应将其视为不同调度算法在任意运行环境下的绝对性能排名。

#### 4.6.8 算法优缺点及适用范围

结合上述定量实验结果，对五种调度算法的优缺点及适用范围进行总结：

| 调度算法 | 优点 | 缺点 | 适用范围 |
|----------|------|------|----------|
| RR | 公平性较好，首次响应时间较短 | 上下文切换较频繁，不区分任务优先级 | 通用分时系统、交互式任务 |
| Stride | 能够按优先级权重分配 CPU 时间，具有比例公平性 | 需要维护斜堆及处理 stride 溢出问题 | 需要按权重分配计算资源的系统 |
| FCFS | 实现简单，调度开销较小 | 长任务可能阻塞后续短任务，响应时间较长 | 简单批处理系统 |
| SJF | 预测准确时能够降低平均等待时间和周转时间 | 依赖 CPU Burst 预测，长任务可能发生饥饿 | 运行时间可估计或具有重复执行规律的任务 |
| 固定优先级 | 能够及时响应高优先级任务，同级进程具有轮转公平性 | 低优先级进程可能长期得不到 CPU | 具有明确任务优先级和响应要求的系统 |

---

## 五、实验总结与收获

### 5.1 对操作系统的理解

#### 1号成员：张懿鸾 2413669

之前实验中实现的进程切换主要关注如何保存和恢复寄存器、如何切换页表以及如何让一个新进程开始运行。在本次实验中，我进一步将注意力放在为什么以及何时要执行这些切换操作上。进程的管理与调度虽然紧密相关，但其职责并不相同：全局进程列表负责记录系统中仍需管理的进程，运行队列负责维护具备运行条件、正在等待 CPU 的进程，而 `current` 则代表正在执行的进程。三者不能简单地等同起来。这也是为什么进程在睡眠或退出以后不能被通用调度函数重新入队，而被选中的进程需要先从就绪队列中删除。

时钟中断与调度框架的衔接让我更直观地理解了抢占式调度的实现过程。中断本身不是上下文切换，它首先给操作系统提供更新调度状态的机会，然后由具体算法判断是否产生重新调度请求。通过 `need_resched` 将请求与实际切换分离，使非抢占式 SJF 与抢占式 RR 能够共同使用相同的 Trap 返回和进程切换代码。调度策略与机制分离不仅是软件抽象问题，也是内核保持正确状态、避免重复实现切换流程的重要设计。

在实现 SJF 时，我认识到教材上的短作业优先算法依赖一个实际系统无法直接获得的信息：未来的 CPU Burst 长度。使用历史运行时间做指数平均，使算法可以在不引入额外用户输入的情况下适应不同进程的执行规律。但预测不能保证准确，长期公平性也无法由最短 Burst 这一指标保证。因此调度算法的设计往往是在响应时间、平均等待时间、公平性、切换开销和饥饿风险之间进行选择，而不是简单地寻找一个在所有情况下均最优的算法。

公共问题的排查也说明，操作系统各模块之间具有密切的依赖关系。一个调度实验中的评分失败可能来自之前实验保留的定时中断退出条件；多个进程顺利执行并退出，也不意味着内核资源已经完全回收。需要同时追踪进程生命周期、堆分配器和物理页管理器的行为，而不应只在调度代码中寻找所有问题。本次使用的单核本地关中断机制还不能直接迁移到多处理器系统。如果未来支持多核，需要进一步处理跨 CPU 队列互斥、负载均衡及进程迁移等问题。

#### 2号成员：张祎然 2412419

刚开始读 `proc.c` 时，我把 `PROC_RUNNABLE` 理解成“在就绪队列里等着运行”。实际跟踪 P1 的一次轮转后，我发现正在占用 CPU 的 P1 也处于这个状态。要判断它是不是还挂在队列里，还得去看 `run_link` 和 `proc->rq`。尤其是只有 P1 可运行的时候，一次调度前后的 PID 完全一样，中间却要经历重新入队、选中、出队，计数也要从 0 变到 1 再回到 0。这让我理解了为什么 `pick_next()` 必须保留候选进程，交给框架统一摘链。

写完 RR 再写 FCFS 时，最值得比较的是两段 tick 回调。两种策略都选择队首，第一轮都是 long 最先运行。在 RR 下，long 到 120 ms 才结束第一轮，medium 在 50 ms 就已经开始。在 FCFS 下，时钟同样经过 50 ms，medium 直到 long 在 100 ms 主动让出后才开始。结合中断返回路径，我才把时钟到达、提出调度请求、选择候选者和真正切换上下文这四件事区分开来。

另一个收获来自 RR 结果里那组看起来矛盾的数字。单核上三个进程合计打印了 570 ms 的 `CPU`，全部进程却在 370 ms 内完成了。重新按每轮的起止时刻计算，才发现 long 第一轮在等待另外两个进程时，自己的计时也一直在走。后来再看小组按固定循环次数完成的测试，我会先确认测量起点和终点，以及某个进程被换下时计时是否暂停，再决定一组数据能用来回答什么问题。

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

我把自己负责的开发分为：我先让 AI 帮我分析已有代码，之后分别完成 RR 和 FCFS 的实现。只读分析阶段先让 AI 找出每个接口由谁调用、测试怎样构造参数、哪些文件属于其他成员。确定这些条件后，再分别要求它给出 RR 的 TODO 1～24 和 FCFS 的 TODO 25～40。每一批的五个函数和调度类一起看，我可以从同一个 PCB 的入队一直推演到下一次获得 CPU，再填写对应代码。

我发现提示词中写清楚“以项目里的调用者为准”很有必要。比如 `sched_init()` 正常启动时会先配置时间片上限，只看这一处很容易漏掉独立测试。把 `test_lab6.c` 也列进审查范围后，可以看到测试会清零局部队列、直接初始化，还会在模拟 PCB 尚未出队时调用 tick。这两处细节分别影响了 `RR_init()` 的默认值处理和 `RR_proc_tick()` 的参数检查。

保存代码后，我要求 AI 重新读取实际文件，把每个检查结论对应到代码位置。手动验证时一次只执行一条命令，先看对象能否生成，再看整个内核能否链接，最后核对启动名称和进程输出。第一次在仓库根目录找不到 Make 目标，错误来自工作目录。后来的启动取指缺页发生在调度器初始化之前。这两次经历让我学会先找出程序最后正常执行到了哪一步，再决定要检查哪个模块。

整理结果时，我还要核实每次运行用的镜像。两次测试都依赖临时副本中的低地址映射，所以报告保留了映射范围、QEMU 版本和当时的编译参数。小组合并公共修复后的完整评分则引用成员 A、C 的小组测试结果。这样回看实验过程时，能够区分我亲自执行的命令、根据源码作出的推演和其他成员提供的实测结论。

#### 3号成员：张旗庭 2413788

本学期的操作系统实验基本都是在 Codex 的辅助下完成的，我也从最初对 AI 编程工具的不熟悉，逐渐能够较为熟练地使用它进行项目分析、代码开发及测试验证。在这一过程中，我遇到过 VS Code 扩展网络连接异常、AI 生成代码未达到预期效果等问题。通过不断排查问题、完善提示词和调整开发流程，这些问题逐步得到解决，我也逐渐形成了适合自己的 AI 辅助开发方式。

随着这几个月人工智能技术的快速发展，大模型也在不断更新迭代。在实际使用过程中，我明显感受到近期模型相比学期初所使用的模型，在代码理解、项目分析和任务实现等方面都有了较大的进步。

大模型在项目开发中为我提供了很大的帮助，不仅能够辅助实现具体代码，还能够帮助我快速梳理整个项目的结构、各个模块之间的调用关系及依赖关系。在操作系统这种涉及多个底层模块的复杂项目中，这种辅助能力有效降低了理解和开发的难度，提高了实验效率。

与此同时，我也更加明确了使用大模型的边界。无论 AI 能够多快、多好地完成代码实现，对知识的理解最终仍然需要由自己完成。大模型可以快速分析函数之间的依赖关系并生成代码，但作为学生，我们仍然需要理解为什么这样设计、代码执行过程中发生了什么，以及各个功能在操作系统整体结构中承担着怎样的职责。只有将 AI 作为辅助学习和开发的工具，而不是替代自身思考的手段，才能真正理解实验内容，并达到操作系统课程的学习目的。
