# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | 操作系统实验五：用户程序 |
| **小组成员** | 2413669-张懿鸾（A）、2412419—张祎然（B）、2413788-张旗庭（C）|
| **完成日期** | 2026-12-04（小组合版复测） |

### 小组分工

| 成员 | 负责的练习/模块 | 实际完成情况 |
|------|----------------|--------------|
| 2413669-张懿鸾（A） | 历史代码迁移与整合；模块一：用户态系统调用功能；模块四：`do_yield()`；Challenge：COW 缺页异常入口接入、用户态 COW 测试程序及状态转换设计；GDB：`getpid` 或 `putc` 系统调用调试 | 完成 Lab2、Lab3、Lab4 历史代码迁移；实现系统调用分发及相关系统调用适配函数，包括 `sys_getpid()`、`sys_putc()`、`sys_fork()`、`sys_wait()`、`sys_exec()`、`sys_exit()`、`sys_yield()`、`sys_kill()`、`sys_pgdir()`；完成 `do_yield()`、Store Page Fault 异常入口接入及 `cowtest.c` 编写，负责 COW 状态转换设计与报告整理 |
| 2412419-张祎然（B） | 模块二：创建并加载第一个用户进程；模块四：`do_exit()`；Challenge：COW 缺页处理逻辑；GDB：`waitpid` 系统调用调试 | 完成首个用户进程加载、进程退出与等待回收、COW 缺页和内核写回，通过 QEMU 用例及 `waitpid` 双 GDB 调试验证 |
| 2413788-张旗庭（C） | 模块三：复制用户进程；模块四：`do_kill()`；Challenge：fork 阶段的 COW 页面共享；GDB：`fork` 系统调用调试 | 负责进程复制、用户地址空间复制、fork 阶段的 COW 页面共享与页表权限设置，以及进程终止请求处理等功能的实现和测试 |


### 实验报告分工

- **A（2413669-张懿鸾）：**
  - 第一部分：实验目的
  - 第二部分：AI 工具使用情况（本人部分）
  - 第三部分：实验整体逻辑分析
  - 4.1 功能模块一：用户态系统调用功能
  - 4.4.1 模块四：`do_yield()`
  - 4.5.1 COW 缺页异常入口与用户态测试
  - 5.1 GDB 调试：`getpid` 或 `putc` 系统调用
  - 6.1、6.2 本人部分：实验总结与 AI 协作开发经验

- **B（2412419-张祎然）：**
  - 4.2 功能模块二：创建并加载第一个用户进程
  - 4.4.2 模块四：`do_exit()`
  - 4.5.2 COW 缺页处理与页面复制机制
  - 5.2 GDB 调试：`waitpid` 系统调用
  - 6.1、6.2 本人部分：实验总结与 AI 协作开发经验

- **C（2413788-张旗庭）：**
  - 4.3 功能模块三：复制用户进程
  - 4.4.3 模块四：`do_kill()`
  - 4.5.3 fork 阶段的 COW 页面共享与权限设置
  - 5.3 GDB 调试：`fork` 系统调用
  - 6.1、6.2 本人部分：实验总结与 AI 协作开发经验

- **三人共同完成：**
  - 实验基本信息及小组分工
  - 第二部分：实验环境及软硬件配置
  - 第四部分：各模块实现结果的汇总与整体检查
  - 第五部分：GDB 调试结果的汇总与分析
  - 第六部分：实验总结与收获的整体审阅

---
## 一、实验目的

本实验的主要目的是：

1. **了解第一个用户进程的创建过程。** 理解操作系统如何从已有的内核线程出发，创建并装载第一个用户进程，掌握用户程序的加载、地址空间初始化以及从内核态切换到用户态执行的基本过程。

2. **了解系统调用框架的实现机制。** 理解用户程序如何通过 `ecall` 指令进入内核，掌握异常处理入口、系统调用分发、参数传递和返回值处理等关键环节，理解用户态与内核态之间的交互机制。

3. **了解 ucore 如何通过系统调用实现进程管理。** 掌握 `sys_fork`、`sys_exec`、`sys_exit` 和 `sys_wait` 等系统调用的实现原理，理解进程创建、程序执行、进程退出及父子进程等待与回收之间的关系，进一步认识进程生命周期管理机制。

---

## 二、实验环境

### 2.1 软硬件环境

| 项目 | 成员 A 的版本或配置 |
|------|------------|
| 操作系统/WSL 环境 | Windows + WSL2，Ubuntu 24.04.5 LTS |
| RISC-V 交叉编译器 | `riscv64-unknown-elf-gcc` 13.2.0 |
| 常规 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1-install/bin/qemu-system-riscv64` |
| 带调试信息的 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64`；已确认包含 `.debug_info` 等调试信息，且未剥离符号 |
| 普通 GDB | GNU GDB 15.1，x86-64 宿主机调试器，用于附加并调试 QEMU 进程 |
| RISC-V GDB | `riscv64-unknown-elf-gdb` 15.1；通过 QEMU GDB stub 调试模拟 RISC-V CPU，目标架构设置为 `riscv:rv64` |
| 其他工具 | GNU Make 4.3、Git 2.43.0、RISC-V GNU Binutils 2.42、QEMU 源码及 GDB 调试工具 |

成员 B 在 WSL 中使用 QEMU 4.1.1、宿主 GDB 12.1 和 RISC-V GDB `16.3.90.20250610-git`。成员 C 使用本地编译的 QEMU 4.1.1，通过 `make gdb` 调试客体，并用宿主 GDB 附加 QEMU 进程。两套调试环境的命令和符号文件分别见 5.2.1、5.3.1 节。

### 2.2 AI 工具使用情况

| 成员 | AI 编程工具/使用入口 | 底层模型及版本 | 主要用途 |
|------|--------------------|----------------|----------|
| 2413669-张懿鸾 | Codex（VS Code）+ ChatGPT | Codex 使用 DeepSeek 后端（DeepSeek-Flash） | 辅助完成 Lab2、Lab3、Lab4 历史代码迁移与整合；借助 Codex Agent 实现系统调用分发、进程管理系统调用适配、页表信息输出及主动让出 CPU 等功能。 |
| 2412419-张祎然 | ChatGPT | GPT-6.2 | 对照 ELF 装载与退出回收代码，核查 COW 写回和 fork 栈指针接口，设计回归用例，解读双 GDB 断点与串口结果。 |
| 2413788-张旗庭 | Codex（VS Code）+ ChatGPT | GPT-6.2 | 辅助理解实验要求与操作系统相关原理、阅读项目源码与定位、梳理模块间的依赖关系，以及完成代码实现与修改、错误排查等工作 |

---

## 三、实验整体逻辑分析

### 3.1 本章节的逻辑主线

本次实验以**用户进程的创建、运行与管理**为核心主题，主要解决操作系统如何从运行内核线程进一步发展到支持用户程序在用户态执行的问题。

在实验四中，我们已经实现了内核线程的创建、进程调度和上下文切换等基本机制，但此前的程序仍然运行在内核态，无法体现用户程序与操作系统内核之间的权限隔离，也缺少用户程序主动请求内核服务的完整机制。因此，实验五需要在已有进程管理框架的基础上，引入用户态进程和系统调用机制，使用户程序能够在受限的权限级别下运行，并在需要内核服务时通过系统调用进入内核。

从整体上看，本次实验围绕以下四个方面展开：

1. **建立用户态与内核态之间的交互机制。** 通过扩展异常处理流程和实现系统调用分发机制，使用户程序能够使用 `ecall` 指令进入内核，由内核识别系统调用编号、获取参数并执行相应操作，最后将处理结果返回用户态。

2. **实现第一个用户进程的创建与加载。** 在已有内核线程管理机制的基础上，创建用于启动用户程序的内核线程，选择并装载预先链接到内核镜像中的用户程序，建立用户虚拟地址空间、用户栈和初始 TrapFrame，最终通过异常返回机制切换到用户态执行。

3. **实现用户进程的复制。** 通过 `fork` 系统调用创建子进程，复制进程控制块、内核栈、执行上下文以及用户地址空间，使父子进程能够独立运行，并由调度器进行管理。

4. **完善进程生命周期管理。** 实现进程退出、父进程等待、主动让出 CPU 和终止指定进程等功能，使进程能够正确完成状态转换、资源释放和父子进程之间的协作，形成完整的进程管理流程。

此外，本次实验还设置了 COW（Copy-on-Write，写时复制）扩展挑战。在普通进程复制的基础上，通过共享物理页面和写保护机制减少不必要的页面复制，并在进程发生写访问缺页异常时完成页面复制，从而进一步理解进程间内存隔离和虚拟内存管理机制。

本次实验依赖实验二、实验三和实验四中已经完成的物理内存管理、异常处理、上下文切换和进程管理等基础功能。特别是需要扩展原有的 `RESTORE_ALL` 宏，使其支持用户态与内核态之间的双向异常返回。

因此，本章的整体逻辑可以概括为：**建立系统调用入口 → 创建并启动第一个用户进程 → 实现用户进程复制 → 完善进程退出与控制 → 扩展实现 COW 写时复制机制。** 最终使操作系统具备从内核启动、用户程序执行到进程管理与资源回收的基本能力。


### 3.2 功能的逐步实现

本次实验按照用户进程从创建到运行、复制，再到退出和资源回收的过程，逐步完成各项功能。各模块之间具有明确的依赖关系，具体实现顺序如下。

**1. 首先实现功能模块一：用户态系统调用功能。**

首先完善 `exception_handler()` 和 `syscall()`，建立用户态程序进入内核的统一入口。用户程序通过用户态系统调用封装函数，将系统调用编号和参数放入约定的寄存器中，并通过 `ecall` 指令触发异常。内核在异常处理过程中识别系统调用请求，再由 `syscall()` 根据系统调用编号分发到对应的处理函数。

在此基础上，实现 `sys_exit`、`sys_fork`、`sys_wait`、`sys_exec`、`sys_yield`、`sys_kill`、`sys_getpid`、`sys_putc` 和 `sys_pgdir` 等系统调用接口。

首先建立系统调用框架，是因为后续用户程序的执行和进程管理都需要通过系统调用获得内核服务。只有打通用户态与内核态之间的交互路径，才能进一步实现用户进程的完整运行机制。

**2. 接着实现功能模块二：创建并加载第一个用户进程。**

在系统调用框架建立之后，进一步完善 `init_main()`、`alloc_proc()`、`kernel_thread()`、`user_main()`、`kernel_execve()`、`do_execve()` 和 `load_icode()` 等函数。

这一阶段首先建立初始进程及其相关内核线程，再由 `user_main()` 选择需要运行的用户程序，通过 `kernel_execve()` 和 `do_execve()` 完成程序映像替换，最后由 `load_icode()` 解析 ELF 文件，建立用户地址空间、装载程序代码和数据、设置用户栈以及初始 TrapFrame。

由于用户程序不能直接在内核态执行，因此还需要正确构造用户态返回上下文，并通过 `RESTORE_ALL` 和 `sret` 完成从内核态到用户态的切换。

这一阶段解决的是用户程序如何真正运行起来的问题，为后续用户进程的复制和管理提供基础。

**3. 然后实现功能模块三：复制用户进程。**

在第一个用户进程能够正常运行之后，进一步实现 `do_fork()`、`copy_mm()`、`dup_mmap()` 和 `copy_range()` 等函数。

其中，`do_fork()` 负责创建新的进程控制块、分配内核栈、复制执行上下文并建立父子进程关系；`copy_mm()` 负责处理进程地址空间的复制或共享；`dup_mmap()` 按照虚拟内存区域复制父进程的内存布局；`copy_range()` 则负责实际页面内容和页表映射的处理。

完成这些功能后，用户程序便能够通过 `fork()` 创建子进程。父进程获得子进程的 PID，子进程则从返回值 0 开始继续执行，从而实现基本的用户进程复制机制。

这一阶段建立在第一个用户进程已经能够正常运行的基础上，使操作系统从支持单个用户进程进一步发展到支持多个用户进程。

**4. 最后实现功能模块四：其余进程控制功能。**

在进程创建和复制机制完善之后，进一步实现 `do_exit()`、`do_yield()` 和 `do_kill()`，并结合 `do_wait()` 完成进程生命周期管理。

其中，`do_exit()` 负责处理当前进程退出时的资源释放、状态转换以及父进程唤醒；`do_wait()` 负责等待子进程结束，并在子进程进入僵尸状态后完成最终资源回收；`do_yield()` 负责设置重新调度请求，使当前进程主动让出 CPU；`do_kill()` 则负责向指定进程发出终止请求。

这些功能共同保证进程退出、等待、唤醒、调度和资源回收之间能够正确协作，使进程生命周期形成完整闭环。

**5. 最后进行扩展挑战：实现 COW 写时复制机制。**

在基础进程复制功能之上，进一步实现 COW 机制。普通进程复制需要复制父进程的页面，而 COW 允许父子进程暂时共享同一物理页面，并将共享页面设置为只读。当任一进程尝试写入共享页面时，CPU 会触发 Page Fault，内核检查原页的引用计数。如果仍有多个引用，就把内容复制到写入方的私有页。如果只剩一个引用，就在原页恢复写权限。

这一扩展功能能够减少进程复制时不必要的内存开销，同时加深对页表权限、缺页异常、页面引用计数和进程地址空间隔离的理解。COW 状态转换和测试用例见 4.5 节。4.5.4 节结合 Dirty COW 讨论共享页隔离及其验证范围。

此外，本次实验还设置了独立的 GDB 分支任务，通过双重 GDB 调试观察用户态 `ecall` 进入内核以及 `sret` 返回用户态的过程，并结合 QEMU 源码理解相关指令的模拟执行和 TCG 指令翻译机制。



---

## 四、实验内容与实现

### 4.1 功能模块一：用户态系统调用功能

**负责人：张懿鸾（2413669）**

#### 模块功能描述

本模块主要负责建立用户态程序与操作系统内核之间的系统调用接口，使运行在用户态（U Mode）的程序能够通过系统调用请求内核服务。

在 RISC-V 架构下，用户程序通过 `ecall` 指令触发环境调用异常，CPU 随后进入内核态。内核通过异常处理函数识别系统调用请求，再由系统调用分发函数根据系统调用编号执行相应的处理函数，最后将执行结果写回 TrapFrame 中的 `a0` 寄存器，并通过异常返回机制恢复用户程序的执行。

本模块主要完成以下工作：

1. **系统调用异常入口处理：** 在 `exception_handler()` 中识别 `CAUSE_USER_ECALL` 异常，调整异常返回地址，并将系统调用转交给内核处理。
2. **系统调用分发机制：** 在 `syscall()` 中读取当前进程 TrapFrame 保存的系统调用编号及参数，通过系统调用表查找对应处理函数，并将结果写回返回寄存器。
3. **进程管理类系统调用适配：** 实现 `sys_exit`、`sys_fork`、`sys_wait`、`sys_exec`、`sys_yield` 和 `sys_kill`，将用户态请求转换为进程管理层对应的 `do_*` 函数调用。
4. **基础系统调用实现：** 实现 `sys_getpid` 和 `sys_putc`，分别用于获取当前进程 PID 和向控制台输出字符。
5. **页表查看系统调用：** 实现 `sys_pgdir`，通过 `print_pgdir()` 输出当前进程使用的 Sv39 页表结构，辅助观察虚拟内存映射。

此外，已完善用户态系统调用封装，保证系统调用编号、参数传递方式和返回值约定与内核端保持一致。

本模块与其他模块的关系如下：

- 与 `kern/trap/` 交互：通过异常处理入口接收用户态 `ecall` 请求。
- 与 `kern/process/` 交互：调用 `do_exit()`、`do_fork()`、`do_wait()`、`do_execve()`、`do_yield()` 和 `do_kill()` 等进程管理函数。
- 与 `kern/mm/` 交互：通过 `user_mem_check()`、`copy_from_user()` 和 `print_pgdir()` 等接口完成用户内存检查、数据复制和页表查看。
- 与 `user/libs/` 交互：通过用户态系统调用封装函数提供统一的调用接口。

#### 需要实现/修改的函数

**1. 内核态异常处理与系统调用分发**

```c
// kern/trap/trap.c
void exception_handler(struct trapframe *tf);

// kern/syscall/syscall.c
void syscall(void);
```

**2. 内核态系统调用处理函数**

```c
// kern/syscall/syscall.c
static int sys_exit(uint64_t arg[]);
static int sys_fork(uint64_t arg[]);
static int sys_wait(uint64_t arg[]);
static int sys_exec(uint64_t arg[]);
static int sys_yield(uint64_t arg[]);
static int sys_kill(uint64_t arg[]);
static int sys_getpid(uint64_t arg[]);
static int sys_putc(uint64_t arg[]);
static int sys_pgdir(uint64_t arg[]);
```

**3. 配套用户态系统调用封装**

```c
// user/libs/syscall.c
static inline int syscall(int64_t num, uint64_t arg0,
                          uint64_t arg1, uint64_t arg2,
                          uint64_t arg3, uint64_t arg4);

int sys_exit(int64_t error_code);
int sys_fork(void);
int sys_wait(int64_t pid, int *store);
int sys_exec(const char *name, size_t len,
             unsigned char *binary, size_t size);
int sys_yield(void);
int sys_kill(int64_t pid);
int sys_getpid(void);
int sys_putc(int64_t c);
int sys_pgdir(void);
```

**4. 页表查看辅助函数**

```c
// kern/mm/pmm.c
void print_pgdir(void);
```

#### 功能实现说明

**1. 用户态系统调用入口**

在 `exception_handler()` 中增加对 `CAUSE_USER_ECALL` 的处理：

```c
case CAUSE_USER_ECALL:
    tf->epc += 4;
    syscall();
    return;
```

当用户程序执行 `ecall` 指令时，CPU 进入异常处理流程，内核根据异常原因识别出这是一次用户态系统调用。

由于 RISC-V 的 `ecall` 指令长度为 4 字节，因此需要将 `tf->epc` 前移 4 字节，使异常返回后从下一条指令继续执行，避免重复执行同一条 `ecall` 指令。

随后调用 `syscall()` 进入系统调用分发流程。这里直接返回，是为了避免后续通用异常处理逻辑再次修改 `epc`。

**2. 系统调用分发机制**

在 `syscall()` 中，通过当前进程的 `trapframe` 获取系统调用编号和参数。

RISC-V 系统调用约定如下：

| 寄存器 | 含义 |
|---|---|
| a0 | 系统调用编号，调用结束后保存返回值 |
| a1 | 第一个参数 |
| a2 | 第二个参数 |
| a3 | 第三个参数 |
| a4 | 第四个参数 |
| a5 | 第五个参数 |

内核首先检查当前进程及其 TrapFrame 是否有效，然后读取系统调用编号和五个参数。

通过系统调用表 `syscalls[]` 完成函数分发。系统调用表采用数组和指定下标初始化的方式，使系统调用编号与对应处理函数直接关联。

对于超出系统调用表范围的编号，以及表中尚未注册处理函数的编号，统一返回 `-E_INVAL`，避免调用无效函数指针。

处理完成后，将返回值写入：

```c
tf->gpr.a0 = (uint64_t)(int64_t)ret;
```

这样异常返回时，用户程序便能够从 `a0` 寄存器中取得系统调用结果。

**3. 进程管理类系统调用适配**

本模块不重复实现进程管理层的底层功能，而是负责将系统调用请求正确转换为对应的内核函数调用。

| 系统调用 | 内核处理函数 | 主要功能 |
|---|---|---|
| `sys_exit` | `do_exit()` | 结束当前进程 |
| `sys_fork` | `do_fork()` | 创建子进程 |
| `sys_wait` | `do_wait()` | 等待子进程退出 |
| `sys_exec` | `do_execve()` | 替换当前进程的程序映像 |
| `sys_yield` | `do_yield()` | 主动让出 CPU |
| `sys_kill` | `do_kill()` | 请求终止指定进程 |

其中，针对涉及用户态指针的系统调用，增加了必要的参数检查和用户内存访问检查。

例如：

- `sys_wait()` 检查 PID 转换是否合法，并对退出码存储地址进行对齐检查和可写权限检查。
- `sys_exec()` 检查程序名称和二进制数据的用户地址是否合法，分配内核缓冲区，通过 `copy_from_user()` 将用户数据复制到内核空间，再调用 `do_execve()`。执行结束后释放临时缓冲区。
- `sys_fork()` 检查当前进程及其 TrapFrame 是否有效，再将当前进程的执行上下文传递给 `do_fork()`。

这些检查能够避免内核直接信任用户态传入的指针和参数，降低非法地址访问带来的风险。

**4. 基础系统调用**

`sys_getpid()` 直接读取当前进程的 PID 并返回。

`sys_putc()` 获取用户传入的字符，通过 `cons_putc()` 输出到控制台。

这两个系统调用分别验证了系统调用返回值传递和用户态请求内核执行操作的基本能力。

**5. 页表查看系统调用**

为了方便观察进程的虚拟内存映射，本模块还实现了 `sys_pgdir()`，并在 `kern/mm/pmm.c` 中增加 `print_pgdir()`。

`print_pgdir()` 根据当前进程的页目录物理地址，递归遍历 Sv39 的三级页表，输出虚拟地址区间、物理地址、映射大小及页表权限。

实现过程中还增加了以下检查：

- Sv39 虚拟地址的规范化处理。
- 页表物理地址的对齐及有效范围检查。
- 区分叶子页表项与下一级页表项。
- 检查当前进程的页目录与地址空间中的页目录是否一致。

这样可以通过用户态系统调用查看当前进程的页表结构，为后续虚拟内存和 COW 机制的调试提供辅助。

#### 最终提示词

以下是根据实际实现内容整理的最终版本：

```markdown
# ROLE
你是一名熟悉 RISC-V RV64 架构、ucore 操作系统和
系统调用机制的操作系统内核开发工程师。

# TASK
在现有 Lab5 仓库基础上，实现用户态系统调用功能。

主要涉及：
- kern/trap/trap.c
- kern/syscall/syscall.c
- user/libs/syscall.c
- user/libs/syscall.h
- libs/unistd.h

另外，为 SYS_pgdir 提供页表查看功能，
涉及 kern/mm/pmm.c。

# SPECIFICATION

1. 异常处理入口
- 在 exception_handler() 中处理 CAUSE_USER_ECALL。
- 将 tf->epc 前移 4 字节。
- 调用 syscall() 进行系统调用分发。
- 避免通用异常处理逻辑重复修改 epc。

2. 系统调用分发
- 从 current->tf 获取系统调用编号和参数。
- a0 保存系统调用编号。
- a1-a5 保存最多五个参数。
- 使用系统调用表进行分发。
- 对负数、越界编号及未注册的系统调用返回 -E_INVAL。
- 将处理结果写回 TrapFrame 的 a0。

3. 系统调用处理函数
实现以下函数：
sys_exit、sys_fork、sys_wait、sys_exec、
sys_yield、sys_kill、sys_getpid、sys_putc、
sys_pgdir。

其中：
- sys_exit 调用 do_exit。
- sys_fork 调用 do_fork，并传入当前 TrapFrame。
- sys_wait 调用 do_wait。
- sys_exec 调用 do_execve。
- sys_yield 调用 do_yield。
- sys_kill 调用 do_kill。
- sys_getpid 返回 current->pid。
- sys_putc 使用 cons_putc 输出字符。
- sys_pgdir 调用 print_pgdir。

注意：do_exit、do_fork、do_wait、do_execve、
do_yield 和 do_kill 属于进程管理层接口。
不要重复实现这些底层函数，只负责系统调用适配。

4. 用户态系统调用封装
- 保持系统调用编号与 libs/unistd.h 一致。
- 使用 a0-a5 传递系统调用编号和参数。
- 正确处理返回值。
- 不要通过不安全的可变参数读取固定数量的参数。
- 所有系统调用封装应明确传递五个参数槽位，
  不使用的参数置零。
- 为 sys_exec 补充对应的用户态封装和函数声明。

5. 用户指针与参数检查
- sys_wait 对 PID 进行整数范围检查。
- 检查退出码存储地址的对齐和可写权限。
- sys_exec 检查用户地址空间、指针和数据长度。
- 使用 user_mem_check 检查用户内存访问权限。
- 使用 kmalloc 分配临时内核缓冲区。
- 使用 copy_from_user 将用户数据复制到内核空间。
- 正确处理内存分配失败及复制失败。
- 所有临时缓冲区都必须正确释放。
- 保证程序名称缓冲区具有安全的字符串结束符。

6. 页表查看
- 实现 print_pgdir()。
- 按照 Sv39 三级页表结构递归遍历。
- 区分叶子项与下一级页表项。
- 支持不同层级的页映射大小。
- 输出虚拟地址区间、物理地址和权限。
- 检查页表物理地址的对齐及有效范围。
- 检查当前进程页目录与 mm->pgdir 的一致性。
- 不修改原有页表内容。

# RELY

优先复用现有代码中的：
current、current->tf、do_fork、do_wait、
do_execve、do_exit、do_yield、do_kill、
user_mem_check、copy_from_user、kmalloc、
kfree、cons_putc、print_pgdir 等接口。

严格检查现有结构体、宏定义、错误码和函数声明，
不要假设其他模块已经实现了尚不存在的功能。

# CONSTRAINTS

1. 保留已有 Lab2、Lab3、Lab4 代码。
2. 不修改与本任务无关的模块。
3. 保持现有系统调用编号和接口兼容。
4. 不重复实现其他成员负责的进程管理函数。
5. 所有新增代码遵守项目原有代码风格。
6. 保留实验要求的学号注释，使用
   // 2413669(Lab 5-1): ...
   标记本人新增或修改的代码。
7. 对已有 TODO 位置进行实现时，替换 TODO 注释，
   不保留无意义的占位代码。

# OUTPUT

1. 说明修改了哪些文件和函数。
2. 说明每个系统调用的参数传递及返回值。
3. 说明系统调用入口到内核处理函数的完整调用链。
4. 检查用户指针、参数边界和资源释放。
5. 检查代码与其他模块的接口兼容性。
6. 提供必要的针对性编译和静态检查结果。
7. 明确指出尚未完成的依赖和无法验证的功能。
```

#### 实现迭代过程

本模块经历了 **3 轮增量实现**，按照系统调用基础框架、进程管理接口适配和页表查看功能逐步完成。

---

##### 第一次迭代：建立系统调用基础框架

**主要实现内容：**

本轮首先完成 `exception_handler()`、`syscall()`、`sys_getpid()` 和 `sys_putc()`，同时调整用户态系统调用封装。

主要工作包括：

1. 在异常处理函数中识别 `CAUSE_USER_ECALL`，实现用户态系统调用入口。
2. 实现系统调用编号和参数的读取、分发以及返回值写回。
3. 建立系统调用表，先接入 `getpid` 和 `putc` 两个基础系统调用。
4. 调整用户态 `syscall()` 封装，统一使用 RISC-V 的 a0-a5 寄存器传递参数。

**遇到的问题：**

- 问题1：原有用户态系统调用封装使用可变参数，并固定读取五个参数。当调用者实际传入的参数不足五个时，继续读取剩余参数会产生未定义行为。
- 问题2：原有内联汇编的寄存器约束不够明确，参数寄存器和返回值寄存器的关系不够清晰。
- 问题3：异常返回地址需要正确处理。如果 `ecall` 执行后没有推进 `epc`，可能重复执行同一条指令。

**问题解决策略：**

- 针对问题1：将原来的可变参数封装改为固定五参数接口，每个系统调用显式传入五个参数槽位，不使用的参数统一置零。
- 针对问题2：使用绑定到指定寄存器的局部变量，明确 a0-a5 的输入输出关系，并将 a0 声明为读写操作数。
- 针对问题3：在 `CAUSE_USER_ECALL` 分支中将 `tf->epc` 增加 4，并直接返回，避免通用异常处理逻辑再次修改返回地址。

**最终结果：**

本轮完成后：

- 系统调用入口和分发机制实现完成。
- `getpid` 和 `putc` 两个基础系统调用接入成功。
- 用户态系统调用参数传递方式得到统一。
- 完整构建 `make -C code` 通过，存在原有编译警告。
- 独立系统调用分发测试通过。
- 静态检查确认系统调用返回值写回和非法编号处理符合预期。

本轮先验证了系统调用分发框架，合版后的用户态动态验证见 5.1 节的 `putc` 和 5.2 节的 `waitpid`。

**关键改进点总结：**

1. 明确了 RISC-V 系统调用的 a0-a5 寄存器传参约定。
2. 修正了可变参数读取方式带来的未定义行为。
3. 明确了 `ecall` 异常返回地址的处理方式。
4. 为后续进程管理类系统调用建立了统一分发框架。

<text>对应提交：`5496133 feat(lab5): implement syscall dispatch and basic syscalls`</text>

---

##### 第二次迭代：完善进程管理类系统调用适配

**主要实现内容：**

在基础系统调用框架完成后，本轮进一步实现六个进程管理类系统调用：

- `sys_exit`
- `sys_fork`
- `sys_wait`
- `sys_exec`
- `sys_yield`
- `sys_kill`

同时在系统调用表中注册对应处理函数，并为用户态补充 `sys_exec()` 封装和函数声明。

**遇到的问题：**

本轮主要在代码审查过程中发现了两个需要完善的边界问题：

- 问题1：`sys_wait()` 接收用户态传入的退出码存储地址，如果不检查地址对齐情况和写权限，可能导致非法内存访问。
- 问题2：`sys_exec()` 接收的程序名称和二进制数据来自用户地址空间，不能直接将用户指针传递给内核程序装载函数；同时程序名称缓冲区需要保证字符串结束符的安全写入。

**问题解决策略：**

- 针对问题1：增加 PID 整数范围检查、地址对齐检查和 `user_mem_check()` 写权限检查。
- 针对问题2：使用 `user_mem_check()` 检查用户地址范围，通过 `kmalloc()` 分配内核缓冲区，再利用 `copy_from_user()` 将数据复制到内核空间；为程序名称预留额外空间并显式添加字符串结束符。处理结束后释放临时缓冲区。

另外，系统调用处理函数只负责调用相应的 `do_*` 接口，不重复实现其他成员负责的底层进程管理逻辑。

**最终结果：**

本轮完成后：

- 六个进程管理类系统调用适配函数实现完成。
- 用户态 `sys_exec()` 接口补充完成。
- 系统调用表完成相应注册。
- 相关内核态和用户态目标文件针对性编译通过。
- 基于桩函数的适配测试通过。

本轮用桩函数验证了适配接口。合版已接入 `do_wait()`、`do_execve()`、`do_kill()` 和 `do_exit()`，其中退出与等待在 QEMU 上的运行结果见 4.4.2 节。

**关键改进点总结：**

1. 增加用户态 PID 和指针参数的合法性检查。
2. 通过内核缓冲区完成用户数据复制，避免直接信任用户指针。
3. 补充 `sys_exec()` 的内存分配、字符串结束符处理及资源释放。
4. 明确系统调用层与进程管理层之间的职责边界。

<text>对应提交：`e0134b0 feat(lab5): add process management syscall adapters`</text>

---

##### 第三次迭代：补充页表查看系统调用

**主要实现内容：**

在系统调用基础功能完善后，本轮补充 `sys_pgdir()`，使用户程序能够请求内核输出当前进程的页表信息。

同时在 `kern/mm/pmm.c` 中实现 `print_pgdir()`，递归遍历 Sv39 的三级页表结构。

**遇到的问题：**

本轮主要需要考虑 Sv39 页表遍历过程中的地址和页表项合法性：

- 问题1：Sv39 虚拟地址采用规范地址形式，直接使用低 39 位构造地址可能无法正确恢复高位符号扩展。
- 问题2：遍历下一级页表时，需要判断页表物理地址是否对齐且处于有效物理内存范围内。
- 问题3：Sv39 页表项既可能表示叶子映射，也可能指向下一级页表，需要正确区分。
- 问题4：当前进程的页目录物理地址应当与其地址空间中的页目录保持一致。

**问题解决策略：**

- 针对问题1：增加 Sv39 规范地址转换函数，对虚拟地址进行符号扩展。
- 针对问题2：增加物理页表地址合法性检查，验证页对齐及 PPN 范围。
- 针对问题3：根据页表项的读、写、执行权限判断是否为叶子项，并递归遍历非叶子项。
- 针对问题4：检查当前进程 `pgdir` 与 `mm->pgdir` 对应的物理地址是否一致。

此外，输出内容补充了不同页表层级对应的映射大小以及 U/R/W/X 权限信息。

**最终结果：**

本轮完成后：

- `sys_pgdir()` 实现并注册完成。
- `print_pgdir()` 实现完成。
- Sv39 三级页表遍历逻辑完成。
- `pmm.o` 和 `syscall.o` 针对性编译通过，没有新增编译警告。
- 静态代码审查通过。

本轮检查了目标文件编译与页表遍历逻辑。合版后，`cowsingle` 和 `cowwait` 在 QEMU 中输出了写入前后的页表，见 4.5.2 节。

**关键改进点总结：**

1. 完善 Sv39 规范虚拟地址处理。
2. 增加页表物理地址合法性检查。
3. 正确区分叶子页表项和非叶子页表项。
4. 增加页表映射权限和不同页大小的输出。


### 4.2 功能模块二：创建加载第一个用户进程功能

**负责人：张祎然（2412419）**

#### 模块功能描述

内核启动后先有 `idle`（PID 0）和 `init`（PID 1）。`init_main()` 调用 `kernel_thread(user_main, NULL, 0)` 创建 PID 2。这条线程先使用内核页表运行，在装入用户 ELF 后沿用同一个 PID，开始执行用户程序。图 B-1 中的 `kernel_execve: pid = 2, name = "hello".` 和 `I am process 2.` 分别由内核和用户程序打印，正好对应切换前后。

#### 需要实现/修改的函数

| 位置 | 函数或入口 | 在启动过程中的作用 |
|------|------------|--------------------|
| `kern/process/proc.c` | `init_main()`、`user_main()` | 启动装载线程，选择链接进镜像的用户程序。`make build-hello` 选择 `hello`，默认配置选择 `exit`。 |
| `kern/process/proc.c` | `kernel_execve()`、`do_execve()` | 核对内核栈上的 TrapFrame，保存旧地址空间并调用装载器。装载失败时恢复原页表，成功后更新进程名。 |
| `kern/process/proc.c` | `load_icode()` | 检查 ELF，映射程序段和栈，准备首个用户态寄存器现场。 |
| `kern/trap/trapentry.S` | `forkrets`、`__trapret`、`RESTORE_ALL` | 从指定 TrapFrame 恢复寄存器、`sepc` 和 `sstatus`，执行 `sret`。 |

#### 功能实现说明

1. **验证 ELF，再建立映射。** `load_icode()` 检查 ELF64、小端、RISC-V 可执行文件标识和程序头表边界。每个 `PT_LOAD` 段须满足 `p_filesz <= p_memsz`，虚拟地址范围须落在用户空间，入口地址须位于有执行权限的段中。验证后，根据段的读、写、执行标志设置 VMA 与页表权限。
2. **处理文件数据与 BSS。** 新分配的页先整页清零，再按文件偏移复制该段与本页相交的字节。即使文件数据在一页中间结束，`p_memsz` 比 `p_filesz` 多出的部分也从零开始。
3. **准备第一次返回用户态的现场。** 栈顶 `USTACKTOP` 为 `0x80000000`。装载器为栈保留 256 页的虚拟区间，实际先映射并清零栈顶 4 页。新 TrapFrame 中 `sp = USTACKTOP`，`epc = elf.e_entry`，`SPP = 0`、`SPIE = 1`。新映像准备好后才安装页表、刷新 TLB 并替换 TrapFrame。
4. **进入用户程序。** `kernel_execve()` 调用 `forkrets(target_tf)`。`RESTORE_ALL` 为下一次用户态陷入预置内核栈顶，最后恢复用户 `sp`。`sret` 将控制权交给 ELF 入口 `_start`，随后 `umain()` 调用 `main()`，并把它的返回值交给 `exit()`。

**段末尾不足一页时怎样装载。** ELF 给出的是段内文件偏移，页表给出的是当前物理页。`copy_begin - ph.p_va` 定位源文件中的字节，`copy_begin - va` 定位它在目标页中的位置。新页先清零，随后只复制两者相交的部分。两个段共用边界页时，`fresh` 为假，先前写入这一页的数据得以保留。

```c
unsigned char *kva = page2kva(page);
if (fresh)
{
    memset(kva, 0, PGSIZE);
}

uintptr_t copy_begin = va > ph.p_va ? va : ph.p_va;
uintptr_t copy_end = va + PGSIZE < file_end ? va + PGSIZE : file_end;
if (copy_begin < copy_end)
{
    memcpy(kva + (copy_begin - va),
           binary + ph.p_offset + (copy_begin - ph.p_va),
           copy_end - copy_begin);
}
```

**从新页表返回用户态。** 我把切换时需要一起生效的内容放在下面。`next_tf` 先在局部变量中准备好，直到程序段和栈都装载成功，才切换页表并写入内核栈上的目标异常帧。随后，`kernel_execve()` 把同一个异常帧交给 `forkrets`。其中 `epc` 决定从哪条指令开始执行，`sp` 指向用户栈顶，`SPP` 清零使 `sret` 返回 U 态。

```c
struct trapframe next_tf = {0};
next_tf.gpr.sp = stack_top;
next_tf.epc = elf.e_entry;
next_tf.status = (read_csr(sstatus) | SSTATUS_SPIE | SSTATUS_SUM) &
                 ~(SSTATUS_SPP | SSTATUS_SIE);
uintptr_t new_pgdir_pa = PADDR(mm->pgdir);

bool intr_flag;
local_intr_save(intr_flag);
{
    mm_count_inc(mm);
    current->mm = mm;
    current->pgdir = new_pgdir_pa;
    lsatp(new_pgdir_pa);
    flush_tlb();
    *target_tf = next_tf;
    asm volatile("fence.i" ::: "memory");
}
local_intr_restore(intr_flag);
```

#### 实验提示词

我把 ELF 段装载单独作为第 1 批来写，先检查边界、权限和失败清理，再接用户栈。后续两次交接分别记录在[用户栈与 TrapFrame](prompt.md#b-round-07)和[首次返回用户态](prompt.md#b-round-11)的原始对话中。

<details>
<summary>第 1 批 · ELF 校验与段装载（点击展开原文）</summary>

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

</details>

#### 实现迭代过程

我先运行 `hello`，检查用户程序能否正常启动。输出中的 `kernel_execve` 说明内核选中了该程序；由用户 `main()` 打印的 `I am process 2.` 和 `hello pass.` 则说明程序已经进入用户态，入口和用户栈能够正常使用。程序退出后，`init_main()` 比较创建子进程前后的 `nr_free_pages()` 与 `kallocated()`。两项都与创建前一致时，才打印 `init check memory pass.`。

![图 B-1　hello 在 PID 2 运行并通过退出后的内存检查](images/b-01-hello.png)

### 4.3 功能模块三：复制用户进程功能
**负责人：张旗庭 2413788**

#### 4.3.1 实验任务与实现目标

本模块主要负责实现用户进程的复制功能，使已经运行的用户进程能够通过 `fork()` 系统调用创建子进程。在实验四内核线程创建与调度机制的基础上，本次实验进一步引入用户地址空间的复制、用户态执行上下文的保存与恢复，以及父子进程之间的资源管理。

本模块需要实现以下四个核心函数：

| 函数 | 所在文件 | 主要功能 |
|---|---|---|
| `do_fork()` | `kern/process/proc.c` | 创建子进程，完成资源分配、上下文复制、进程登记与唤醒 |
| `copy_mm()` | `kern/process/proc.c` | 根据进程创建标志决定复制或共享地址空间 |
| `dup_mmap()` | `kern/mm/vmm.c` | 复制父进程的虚拟内存区域及相关页面映射 |
| `copy_range()` | `kern/mm/pmm.c` | 完成指定地址范围内的物理页面复制或共享 |

本模块的具体实现目标如下：

- 建立完整的用户进程复制机制，正确分配子进程的进程控制块、内核栈及相关资源。
- 实现用户地址空间与页表映射的复制，保证父子进程之间的内存访问隔离。
- 正确复制进程执行上下文，使父进程获得子进程的 PID，子进程获得返回值 0，并分别继续执行。
- 完善资源分配失败时的清理与回退机制，避免内存泄漏。
- 为后续 COW（Copy-on-Write，写时复制）机制提供页面共享及页表操作基础。

通过本模块的实现，使 uCore 具备由已有用户进程创建新用户进程的能力，并进一步理解进程管理、虚拟内存管理与系统调用机制之间的联系。

#### 4.3.2 用户进程复制的基本原理与整体流程

在实验四中，`do_fork()` 主要用于创建内核线程，不需要考虑独立用户地址空间的复制。而在本次实验中，用户进程拥有自己的虚拟地址空间、用户栈、程序代码和数据，因此创建子进程时，除了分配进程控制块和内核栈，还需要处理用户地址空间、页表映射以及用户态执行上下文。

当用户进程调用 `fork()` 时，通过 `ecall` 指令进入内核，由系统调用分发函数 `syscall()` 调用 `sys_fork()`，进而调用 `do_fork()` 完成子进程的创建。

用户进程复制主要涉及以下三个方面：

- **进程管理信息的建立：** 为子进程分配独立的进程控制块、PID 和内核栈，建立父子进程关系，并将子进程设置为可运行状态。
- **用户地址空间的复制：** 为子进程建立相应的内存管理结构和页表，复制父进程的虚拟内存区域，并处理其中的物理页面映射。
- **执行上下文的复制：** 复制父进程的 TrapFrame，设置子进程的初始执行上下文和系统调用返回值，使父子进程能够从 fork 调用结束的位置分别继续执行。

整个用户进程复制过程的核心调用关系如下：

<p align="center">
  <img src="images/member3/用户进程复制的调用关系.png" alt="fork执行流程" width="400">
</p>
<p align="center">图 1 用户进程复制流程</p>

其中，`do_fork()` 负责整个进程复制过程的组织与协调，而 `copy_mm()`、`dup_mmap()` 和 `copy_range()` 分别从地址空间、虚拟内存区域和物理页面三个层次完成内存管理相关操作。

传统的 fork 实现会为子进程分配新的物理页面，并复制父进程的页面内容。本实验结合 Challenge 中的 COW 机制进行优化，使父子进程在创建阶段暂时共享物理页面，在发生写操作时再进行必要的页面复制。具体的 COW 页面共享与权限设置将在 4.5.3 节中详细说明。

#### 4.3.3 进程创建与执行上下文复制：do_fork()

**（1）函数功能**

`do_fork()` 位于 `code/kern/process/proc.c`，是用户进程复制的核心函数，负责组织子进程创建的完整过程，包括进程控制块分配、内核栈分配、地址空间复制、执行上下文复制、进程登记和唤醒等操作。

该函数接收三个参数：

| 参数 | 含义 |
|---|---|
| `clone_flags` | 进程创建标志，用于决定父子进程之间的资源共享方式 |
| `stack` | 子进程需要使用的栈指针 |
| `tf` | 父进程的 TrapFrame，用于构造子进程的初始执行现场 |

**（2）核心源码**

```c
int
do_fork(uint32_t clone_flags, uintptr_t stack, struct trapframe *tf)
{
    int ret = -E_NO_FREE_PROC;
    struct proc_struct *proc = NULL;
    bool intr_flag;

    assert(current != NULL && tf != NULL);

    if (nr_process >= MAX_PROCESS)
    {
        goto fork_out;
    }

    ret = -E_NO_MEM;
    proc = alloc_proc();
    if (proc == NULL)
    {
        goto fork_out;
    }

    proc->parent = current;

    if ((ret = setup_kstack(proc)) != 0)
    {
        goto bad_fork_cleanup_proc;
    }

    if ((ret = copy_mm(clone_flags, proc)) != 0)
    {
        goto bad_fork_cleanup_kstack;
    }

    copy_thread(proc, stack, tf);

    local_intr_save(intr_flag);
    {
        proc->pid = get_pid();
        hash_proc(proc);
        set_links(proc);

        wakeup_proc(proc);
        ret = proc->pid;
    }
    local_intr_restore(intr_flag);

fork_out:
    return ret;

bad_fork_cleanup_kstack:
    put_kstack(proc);

bad_fork_cleanup_proc:
    kfree(proc);
    goto fork_out;
}
```

**（3）具体实现过程**

1. **检查进程数量并分配进程控制块**

   首先判断当前进程数量是否达到 `MAX_PROCESS` 上限。如果未达到上限，则调用 `alloc_proc()` 为子进程分配并初始化进程控制块，随后将 `proc->parent` 设置为 `current`，建立子进程指向父进程的关系。

2. **分配内核栈**

   调用 `setup_kstack()` 为子进程分配独立的内核栈。即使父子进程共享部分用户空间资源，也必须具有各自独立的内核栈，用于保存异常现场和执行内核函数。

3. **复制用户地址空间**

   调用 `copy_mm(clone_flags, proc)` 处理子进程的地址空间。该函数根据 `clone_flags` 决定是否共享整个地址空间，或者为子进程建立独立的内存管理结构和页表。这是本次实验相较于实验四的重要扩展，具体实现将在下一节介绍。

4. **复制执行上下文**

   调用 `copy_thread()`，将父进程的 TrapFrame 复制到子进程的内核栈中，并将子进程 TrapFrame 中的 `a0` 设置为 0。

   同时，设置子进程的初始上下文，使其第一次被调度时能够通过 `forkret()` 进入异常返回流程，最终恢复用户态执行。

5. **登记并唤醒子进程**

   在关闭本地中断的情况下，依次完成以下操作：

   - `get_pid()`：为子进程分配唯一的 PID。
   - `hash_proc()`：将子进程加入进程哈希表，便于根据 PID 查找进程。
   - `set_links()`：将子进程加入进程链表，维护父子及兄弟进程关系，并更新进程数量。
   - `wakeup_proc()`：将子进程状态设置为 `PROC_RUNNABLE`，使其能够参与后续调度。

   由于上述操作涉及内核共享数据结构，因此使用 `local_intr_save()` 和 `local_intr_restore()` 保护临界区，避免当前单核环境中的中断干扰。

6. **返回子进程 PID**

   子进程创建成功后，将 `proc->pid` 赋值给 `ret` 并返回。该返回值经过系统调用处理函数写入父进程的 TrapFrame，而子进程的返回值已经在 `copy_thread()` 中设置为 0。

**（4）异常处理与资源回收**

进程创建涉及多个资源分配步骤，因此需要考虑中途失败的情况。本函数通过不同的错误处理标签，按照资源分配的逆序完成清理。

| 失败情况 | 处理方式 |
|---|---|
| 进程数量达到上限 | 返回 `-E_NO_FREE_PROC` |
| PCB 分配失败 | 返回 `-E_NO_MEM` |
| 内核栈分配失败 | 释放已经分配的 PCB |
| 地址空间复制失败 | 由 `copy_mm()` 清理自身分配的资源，再释放子进程内核栈和 PCB |

这种分阶段的错误处理方式能够避免子进程创建失败后出现资源泄漏，同时保证尚未完成初始化的子进程不会被加入进程管理结构。

需要注意的是，fork 系统调用具有一次调用、两次返回的特点。父进程通过 do_fork() 获得子进程的 PID，而子进程在copy_thread() 中将 TrapFrame 的 a0 寄存器设置为 0。父子进程具有各自独立的执行上下文，并在被调度后从ecall 的下一条指令继续执行，从而实现不同的程序执行路径。


#### 4.3.4 用户地址空间复制：copy_mm()

**（1）函数位置与功能**

`copy_mm()` 位于 `code/kern/process/proc.c`，负责在创建子进程时处理父子进程之间的用户地址空间复制与共享。

实验四主要实现内核线程的创建，不需要复制用户地址空间，因此原有的 `copy_mm()` 实现较为简单。在本次实验中，需要进一步支持内存管理结构的创建、页表建立、虚拟内存区域复制以及资源共享等功能。

函数接收两个参数：`clone_flags` 表示进程创建时的资源共享标志，`proc` 指向新创建的子进程控制块。

**（2）函数源码**

```c
static int
copy_mm(uint32_t clone_flags, struct proc_struct *proc)
{
    assert(current != NULL && proc != NULL);
    assert(proc->mm == NULL);

    struct mm_struct *parent_mm = current->mm;
    if (parent_mm == NULL)
    {
        return 0;
    }

    struct mm_struct *mm = parent_mm;
    if (!(clone_flags & CLONE_VM))
    {
        mm = mm_create();
        if (mm == NULL)
        {
            return -E_NO_MEM;
        }

        int ret = setup_pgdir(mm);
        if (ret != 0)
        {
            mm_destroy(mm);
            return ret;
        }
        ret = dup_mmap(mm, parent_mm);
        if (ret != 0)
        {
            exit_mmap(mm);
            put_pgdir(mm);
            mm_destroy(mm);
            return ret;
        }
    }

    bool intr_flag;
    local_intr_save(intr_flag);
    mm_count_inc(mm);
    proc->mm = mm;
    proc->pgdir = PADDR(mm->pgdir);
    local_intr_restore(intr_flag);
    return 0;
}
```

**（3）地址空间的三种处理情况**

根据父进程的地址空间和 `clone_flags` 标志，函数将地址空间的处理分为三种情况：

| 条件 | 处理方式 |
|---|---|
| `parent_mm == NULL` | 父进程没有用户地址空间，直接返回 0 |
| `clone_flags & CLONE_VM` | 父子进程共享同一个 `mm_struct` 和页表 |
| 未设置 `CLONE_VM` | 为子进程建立独立的 `mm_struct` 和页表，并复制虚拟内存区域 |

需要注意，共享整个地址空间与 COW 页面共享是两个不同的概念。前者使父子进程直接使用同一个内存管理结构和页表，后者则使父子进程拥有独立的内存管理结构和页表，仅在物理页面层面进行共享。

**（4）具体实现过程**

1. **检查父进程和子进程状态**

   通过 `assert()` 保证当前进程和子进程控制块均有效，并且子进程尚未建立用户地址空间。随后通过 `current->mm` 获取父进程的内存管理结构。如果父进程没有用户地址空间，则无需复制，直接返回 0。

2. **判断是否共享地址空间**

   首先将 `mm` 指向父进程的内存管理结构。如果设置了 `CLONE_VM` 标志，则跳过地址空间复制过程，直接使用父进程的 `mm_struct`。

   对于普通的 `fork()` 系统调用，传入的 `clone_flags` 为 0，因此需要进入独立地址空间的创建流程。

3. **创建内存管理结构与页表**

   调用 `mm_create()` 为子进程创建新的 `mm_struct`，用于管理其虚拟内存区域。随后调用 `setup_pgdir()` 建立独立的根页表，使子进程拥有自己的页表结构。

4. **复制虚拟内存区域**

   调用 `dup_mmap(mm, parent_mm)`，将父进程的虚拟内存区域复制到子进程，并通过下层的 `copy_range()` 处理相应的物理页面与页表映射。

   本实验在这一过程中结合 COW 机制实现页面共享，具体的页面权限设置与共享方式将在后续章节介绍。

5. **更新引用计数并建立进程与地址空间的联系**

   地址空间准备完成后，关闭本地中断，并执行以下操作：

   - `mm_count_inc(mm)`：增加内存管理结构的引用计数，记录使用该地址空间的进程数量。
   - `proc->mm = mm`：将内存管理结构与子进程控制块关联。
   - `proc->pgdir = PADDR(mm->pgdir)`：将根页表的内核虚拟地址转换为物理地址，并保存到子进程控制块中，供后续进程切换时使用。

   最后恢复原有的中断状态并返回 0，表示地址空间处理成功。

**（5）失败处理与资源回收**

地址空间复制涉及多个资源分配步骤，因此函数需要根据失败位置释放已经取得的资源。

| 失败位置 | 资源回收方式 |
|---|---|
| `mm_create()` 失败 | 直接返回 `-E_NO_MEM` |
| `setup_pgdir()` 失败 | 调用 `mm_destroy()` 释放内存管理结构 |
| `dup_mmap()` 失败 | 依次调用 `exit_mmap()`、`put_pgdir()` 和 `mm_destroy()` |

其中，`exit_mmap()` 负责清理已经建立的用户页面映射及相关下级页表，`put_pgdir()` 负责释放根页表，`mm_destroy()` 负责释放虚拟内存区域及内存管理结构。

通过按照资源分配的逆序进行清理，可以避免地址空间复制失败后出现内存泄漏。同时，只有在全部操作成功后，才会更新引用计数并设置子进程的 `mm` 和 `pgdir`。


#### 4.3.5 虚拟内存区域复制：dup_mmap()

**（1）函数位置与功能**

`dup_mmap()` 位于 `code/kern/mm/vmm.c`，负责将父进程的虚拟内存区域复制到子进程，并调用 `copy_range()` 处理对应地址范围内的物理页面与页表映射。

在 uCore 中，`mm_struct` 负责管理进程的整个用户地址空间，而 `vma_struct` 用于描述其中一段连续的虚拟地址区域，包括区域的起始地址、结束地址和访问权限等信息。一个进程可以拥有多个 VMA，并通过 `mmap_list` 链表进行管理。

函数接收两个参数：

- `to`：子进程的内存管理结构，即复制目标。
- `from`：父进程的内存管理结构，即复制来源。

**（2）函数源码**

```c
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
        struct vma_struct *vma = vma_create(src->vm_start, src->vm_end, src->vm_flags);
        if (vma == NULL)
        {
            ret = -E_NO_MEM;
            break;
        }

        insert_vma_struct(to, vma);
        ret = copy_range(to->pgdir, from->pgdir, vma->vm_start, vma->vm_end, 1);
        if (ret != 0)
        {
            break;
        }
    }
    unlock_mm(from);
    return ret;
}
```

**（3）具体实现过程**

1. **检查地址空间的有效性**

   通过 `assert()` 保证源地址空间和目标地址空间均有效，且二者不是同一个 `mm_struct`。同时检查两个地址空间的根页表是否已经建立。

2. **锁定父进程的地址空间**

   调用 `lock_mm(from)` 对父进程的内存管理结构加锁，防止在复制过程中其他执行流修改其虚拟内存区域。

3. **遍历父进程的虚拟内存区域**

   获取父进程的 `mmap_list` 链表，从链表尾部开始，使用 `list_prev()` 逆向遍历所有虚拟内存区域，并通过 `le2vma()` 获得对应的 `vma_struct`。

4. **创建子进程的虚拟内存区域**

   调用 `vma_create()`，根据父进程对应区域的信息创建新的 VMA，主要复制以下三个属性：

   | 属性 | 含义 |
   |---|---|
   | `vm_start` | 虚拟内存区域的起始地址 |
   | `vm_end` | 虚拟内存区域的结束地址 |
   | `vm_flags` | 虚拟内存区域的访问权限等标志 |

   随后调用 `insert_vma_struct()`，将新创建的 VMA 插入子进程的虚拟内存区域链表。这样，父子进程具有相同的虚拟内存区域布局，但分别拥有独立的 VMA 管理结构。

5. **处理物理页面与页表映射**

   调用 `copy_range()`，处理当前 VMA 对应地址范围内的页面映射。

   ```c
   ret = copy_range(to->pgdir, from->pgdir,
                    vma->vm_start, vma->vm_end, 1);
   ```

   最后一个参数为 1，表示采用页面共享方式。本实验结合 COW 机制，使父子进程暂时共享物理页面，而不立即复制所有页面内容。具体的页面共享与权限修改将在 4.5.3 节中详细说明。

6. **释放锁并返回结果**

   所有虚拟内存区域处理完成后，调用 `unlock_mm(from)` 释放锁，并返回处理结果。正常情况下返回 0，发生错误时返回相应的错误码。

**（4）异常处理与资源回收**

如果 `vma_create()` 分配失败，则将返回值设置为 `-E_NO_MEM` 并退出循环；如果 `copy_range()` 执行失败，则保留其错误码并退出循环。无论复制是否成功，函数最终都会释放父进程地址空间的锁。

本实现中特别需要注意的是，先调用 `insert_vma_struct()`，再调用 `copy_range()`。这是因为页面映射可能在复制过程中部分建立，如果此时发生错误，已经插入的 VMA 能够使上层 `copy_mm()` 中的 `exit_mmap()` 找到对应地址范围，并清理已经建立的映射，避免资源泄漏。

#### 4.3.6 物理页面与页表映射处理：copy_range()

**（1）函数位置与功能**

`copy_range()` 位于 `code/kern/mm/pmm.c`，负责处理指定虚拟地址范围内的物理页面及其页表映射，是用户地址空间复制过程中最底层的核心函数。

`copy_range()` 需要进一步查询父进程的页表，获取对应的物理页面，并根据指定的复制方式，在子进程的页表中建立相应的映射关系。

函数接收以下五个参数：

| 参数 | 含义 |
|---|---|
| `to` | 目标进程的根页表 |
| `from` | 源进程的根页表 |
| `start` | 待处理虚拟地址范围的起始地址 |
| `end` | 待处理虚拟地址范围的结束地址，不包含该地址 |
| `share` | 是否采用物理页面共享方式 |

**（2）函数源码**

```c
int copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end, bool share)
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
```

**（3）具体实现过程**

1. **检查地址范围并逐页遍历**

   首先通过 `assert()` 检查起始地址和结束地址是否按照页面大小对齐，并确认待处理范围位于合法的用户地址空间内。

   随后以 `PGSIZE` 为步长遍历 `[start, end)` 范围内的虚拟地址，每次处理一个页面。

2. **查询源进程页表并检查页表项**

   调用 `get_pte(from, va, 0)` 查询父进程中当前虚拟地址对应的页表项。第三个参数为 0，表示只查询已有页表，不创建新的页表。

   如果页表项不存在，则直接跳过当前页面。同时，对已经存在的页表项进行合法性检查：

   | 检查条件 | 作用 |
   |---|---|
   | `PTE_V` | 确认页表项有效 |
   | `PTE_U` | 确认页面允许用户态访问 |
   | `PTE_R` 或 `PTE_X` | 确认页表项属于叶子映射 |
   | 不允许仅设置 `PTE_W` 而未设置 `PTE_R` | 排除 RISC-V 中非法的读写权限组合 |

   通过这些检查，避免复制无效页表项、非用户页面及不合法的页面映射。

3. **获取页面属性与物理页面**

   通过以下代码提取页表项中的低位标志，并获取对应的物理页面：

   ```c
   uint32_t perm = pte & ((1UL << PTE_PPN_SHIFT) - 1);
   struct Page *source = pte2page(pte);
   struct Page *page = source;
   ```

   其中，`perm` 保存页面权限及其他低位标志，`source` 指向父进程原有的物理页面，`page` 指向最终需要映射到子进程中的物理页面。

4. **根据 share 参数选择页面处理方式**

   本函数同时支持普通页面复制和 COW 页面共享两种方式。

   - 当 `share = 0` 时，调用 `alloc_page()` 分配新的物理页面，再通过 `memcpy()` 将原页面的全部内容复制到新页面。如果原页面具有 COW 标记，则清除该标记并恢复写权限，使新页面成为独立的可写页面。
   - 当 `share = 1` 时，不立即分配新的物理页面，而是让子进程映射父进程已有的物理页面。对于原本可写的页面，需要取消写权限并设置 `PTE_COW` 标记。

   本实验中，`dup_mmap()` 调用 `copy_range()` 时传入的 `share` 为 1，因此普通 fork 实际采用 COW 页面共享方式。具体实现原理将在 4.5.3 节中进一步说明。

5. **建立子进程的页表映射**

   调用 `page_insert()`，将选定的物理页面映射到子进程的相同虚拟地址处：

   ```c
   int ret = page_insert(to, page, va, perm);
   ```

   `page_insert()` 负责建立页表映射、维护物理页面引用计数，并处理相关的 TLB 失效操作。

   对于采用 COW 共享方式且原本可写的页面，在子进程映射成功后，还需要修改父进程对应页表项的权限，并刷新相关 TLB，保证父子进程均不能直接写入共享页面。

**（4）异常处理与资源回收**

本函数主要考虑以下两种失败情况：

| 失败情况 | 处理方式 |
|---|---|
| `alloc_page()` 分配失败 | 返回 `-E_NO_MEM` |
| `page_insert()` 建立映射失败 | 如果采用普通复制方式，则释放新分配的物理页面，并返回错误码 |

如果采用共享方式，则不能直接释放原物理页面，因为该页面仍然被父进程使用。

对于此前已经成功建立的子进程页面映射，由上层 `copy_mm()` 调用 `exit_mmap()` 等函数统一清理。

此外，本实现先建立子进程的页面映射，再修改父进程对应页表项的写权限，避免当前页面映射失败时对父进程产生不必要的权限修改。


**（5）两种页面复制方式的比较**

| 比较项目 | 普通页面复制 | COW 页面共享 |
|---|---|---|
| 物理页面 | 分配新的物理页面 | 暂时共享原物理页面 |
| 页面内容 | 创建子进程时立即复制 | 发生写操作时按需复制 |
| 页表结构 | 父子进程各自独立 | 父子进程各自独立 |
| 写权限 | 保留原有权限或恢复 COW 页面的写权限 | 原本可写的共享页面取消写权限 |
| fork 阶段开销 | 较大 | 较小 |

通过 `copy_range()` 的实现，用户进程复制过程最终落实到具体的物理页面和页表映射操作。本函数不仅实现了基础的页面复制功能，还为 COW 写时复制机制提供了物理页面共享与权限控制的基础，使进程复制能够在保证内存隔离的同时减少不必要的内存开销。

#### 4.3.7 AI 辅助实现与代码迭代

**提示词原文：**

```text
现在开始实现进程地址空间复制。

本次任务集中完成以下三个函数：

1. `code/kern/process/proc.c` 中的 `copy_mm()`
2. `code/kern/mm/vmm.c` 中的 `dup_mmap()`
3. `code/kern/mm/pmm.c` 中的 `copy_range()`

### 一、整体目标

实现普通用户进程 fork 时的地址空间复制，让子进程获得与父进程内容一致、但相互独立的用户地址空间。

需要同时正确处理 CLONE_VM 所表示的共享地址空间情况。

### 二、具体实现要求

**1. copy_mm()**

根据 clone_flags 区分两种情况：

- 父进程没有 mm：沿用内核线程的处理方式。
- 设置 CLONE_VM：子进程共享父进程的 mm，正确增加 mm_count，并设置子进程对应的页表信息。
- 普通 fork：创建新的 mm_struct，建立新的页目录，调用 dup_mmap() 复制父进程的 VMA 和页面映射，正确设置引用计数及子进程的 pgdir。

注意：

- proc->mm 和 proc->pgdir 必须保持一致。
- mm_count 不能重复增加或遗漏。
- 失败时必须正确释放已经分配的资源。

**2. dup_mmap()**

遍历父进程的 mmap_list：

- 为每个 VMA 创建对应的新 VMA。
- 正确复制 vm_start、vm_end 和 vm_flags。
- 使用 insert_vma_struct() 插入新 VMA，保持地址区间有序。
- 调用 copy_range() 复制对应 VMA 内的页面映射。
- 遇到内存分配失败时正确返回错误，由上层完成资源回滚。

注意 mm_lock 的使用，结合现有调用关系决定在哪里加锁，避免重复加锁。

**3. copy_range()**

按照 start 和 end 遍历源页表：

- 查找已经存在且有效的用户页面映射。
- 获取源物理页及其权限。
- 当 share 为 false 时，分配新物理页，复制原页面内容，再建立目标页映射。
- 当 share 为 true 时，正确共享原物理页并通过 page_insert() 维护引用计数。
- 跳过不存在的页面，不要错误地创建空映射。
- 处理中途分配失败的情况，保证已建立的映射可以由上层正确回收。

本阶段暂时不实现 COW：

- 不添加 COW 页面标志。
- 不修改父子页面的写权限。
- 不实现写保护缺页处理。
- 不修改 do_pgfault()。

### 三、实现前需要检查的现有接口

请直接阅读项目源码，确认以下接口的实际定义和使用方式：

- mm_create()
- setup_pgdir()
- mm_destroy()
- exit_mmap()
- put_pgdir()
- insert_vma_struct()
- find_vma()
- get_pte()
- page_insert()
- page_remove()
- page_ref_inc()
- page_ref_dec()
- page2kva()
- pte2page()
- lock_mm() / unlock_mm()

尤其注意：

1. mm_count 的初始化、增加和减少时机。
2. 页表的物理地址与内核虚拟地址之间的转换。
3. copy_range() 失败后物理页和页表页的释放。
4. dup_mmap() 部分成功后，如何保证 copy_mm() 能完整回滚。
5. 普通 fork 和 CLONE_VM 两种路径不能混淆。

不要仅仅根据其他版本 uCore 的实现照搬代码，以当前仓库为准。

### 四、修改范围

- 主要修改上述三个函数。
- 如果确实需要修改其他函数，请先判断是否必要，并说明原因。
- 不要重写成员 B 已经完成的 do_fork()、do_wait()、do_execve()、load_icode() 等代码。
- 不要修改成员 A 的 syscall 和 trap 实现。
- 保留教师原有注释，尤其是中文注释。
- 保留现有 Lab5 标记，不要删除教师注释或随意改变代码结构。
- 不要进行无关重构。

### 五、验证要求

完成后：

1. 检查三个函数的接口和调用关系。
2. 编译修改涉及的目标文件。
3. 检查是否存在未定义函数、重复定义和类型不匹配。
4. 检查失败回滚及页面引用计数。
5. 执行 git diff --check。
6. 如果当前工具链允许，尝试完整构建。

如果因缺少 RISC-V 链接器而无法完成完整构建，请明确报告，不要擅自修改其他成员的代码来绕过问题。（合版已链接成员 B 实现的 do_pgfault()。）

暂时不要提交 Git，不要切换分支。

### 六、最终汇报

请给出：

- 三个函数分别实现了什么。
- 每个函数的关键实现逻辑。
- 修改了哪些文件。
- 是否修改了其他函数，以及原因。
- 编译结果。
- 尚存的问题。
- 当前 git diff。

现在直接开始实现，不需要等待其他成员提供额外说明。
```

**实现结果：**

本轮完成了 `copy_mm()`、`dup_mmap()` 和 `copy_range()` 的基础实现，并与已有的 `do_fork()` 建立完整的调用关系。

主要实现成果如下：

- 实现普通 fork 的独立地址空间复制，并支持 `CLONE_VM` 共享整个地址空间。
- 实现父进程 VMA 管理结构的复制、物理页面内容复制以及子进程页表映射的建立。
- 正确处理 `mm_struct` 的引用计数及子进程页表地址。
- 完善内存分配失败时的资源清理与回滚机制。

在本轮代码审查过程中，还发现 `exit_range()` 的页表资源回收逻辑需要进一步完善。随后通过补充提示词，对多个 VMA 共用下级页表的情况进行了专项检查和修正，在释放页表页之前检查相关页表项的有效性，避免提前释放和重复释放页表资源。

本阶段完成的是基础的用户进程复制机制，普通 fork 仍然采用物理页面立即复制的方式，尚未引入 COW 写保护机制。


### 4.4 功能模块四：其余系统调用功能

#### 4.4.1  do_yield()

**负责人：张懿鸾（2413669）**

##### 模块功能描述

`do_yield()` 位于 `kern/process/proc.c`，用于实现当前进程主动让出 CPU 的功能。

在多进程操作系统中，进程不一定需要一直占用 CPU 直到时间片耗尽。当进程执行到某些位置时，可以主动请求调度器重新选择可运行进程，从而提高 CPU 使用效率和进程调度的灵活性。

本函数主要负责设置当前进程的重新调度标志 `need_resched`，通知内核在合适的时机执行调度。

需要注意的是，`do_yield()` 本身不直接调用 `schedule()`。在本实验中，用户程序通过 `sys_yield()` 进入内核后，`do_yield()` 设置重新调度标志；随后在 Trap 返回处理流程中，内核检查 `current->need_resched`，并调用 `schedule()` 完成实际调度。

这种设计将主动让出 CPU 的请求与具体调度执行分离，能够复用已有的异常返回和调度机制。

##### 需要实现/修改的函数

```c
// kern/process/proc.c
int do_yield(void);
```

相关调用接口：

```c
// kern/syscall/syscall.c
static int sys_yield(uint64_t arg[]);

// kern/trap/trap.c
void trap(struct trapframe *tf);

// kern/schedule/sched.c
void schedule(void);
```

##### 功能实现说明

`do_yield()` 的实现如下：

```c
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

具体执行过程如下：

1. 首先检查当前进程指针 `current` 是否为空。如果当前不存在有效进程，则返回 `-E_BAD_PROC`。
2. 如果当前进程有效，则将 `current->need_resched` 设置为 1，表示当前进程请求重新调度。
3. 返回 0，表示让出 CPU 的请求已经成功提交。

随后，系统调用返回路径中的 `trap()` 函数会检查当前进程的 `need_resched` 标志：

```c
if (!in_kernel)
{
    if (current->flags & PF_EXITING)
    {
        do_exit(-E_KILLED);
    }
    if (current->need_resched)
    {
        schedule();
    }
}
```

当检测到 `need_resched` 被设置时，内核调用 `schedule()`，由调度器选择下一个可运行进程，并通过进程切换机制完成 CPU 控制权的转移。

因此，完整调用链为：

```text
用户程序调用 sys_yield()
          |
          v
       ecall
          |
          v
   exception_handler()
          |
          v
      syscall()
          |
          v
      sys_yield()
          |
          v
       do_yield()
          |
          v
 current->need_resched = 1
          |
          v
       trap() 返回处理
          |
          v
    检查 need_resched
          |
          v
       schedule()
          |
          v
    切换到其他进程
```

本函数没有直接调用 `schedule()`，也没有额外修改中断状态，而是利用现有 Trap 返回路径完成调度。这避免了在系统调用处理函数内部重复实现调度逻辑，并保持与原有进程调度框架的一致性。

##### 最终提示词

以下是根据实际实现整理的最终提示词：

```markdown
# ROLE
你是一名熟悉 RISC-V 架构和 ucore 进程管理机制的
操作系统内核开发工程师。

# TASK
在 Lab5 中实现 kern/process/proc.c 中的 do_yield()，
完成当前进程主动让出 CPU 的功能。

# SPECIFICATION

1. 检查 current 是否有效。
   如果 current == NULL，返回 -E_BAD_PROC。

2. 如果当前进程有效：
   将 current->need_resched 设置为 1。

3. 成功设置重新调度标志后返回 0。

4. 不要在 do_yield() 内直接调用 schedule()。

5. 不要额外修改中断状态。

# RELY

检查现有代码中的：
- struct proc_struct
- current
- current->need_resched
- sys_yield()
- trap()
- schedule()

重点分析 trap() 的返回处理流程，
确认 need_resched 是如何被检查并触发调度的。

# CONSTRAINTS

1. 只实现 do_yield()，不修改其他成员负责的函数。
2. 复用现有调度机制。
3. 不重复实现 schedule()。
4. 不改变进程状态及进程树关系。
5. 保留原有代码结构和注释。
6. 新增代码使用学号注释：
   // 2413669(Lab5): ...
7. 不修改无关文件。

# OUTPUT

1. 给出 do_yield() 的实现。
2. 解释 need_resched 的作用。
3. 说明为什么不直接调用 schedule()。
4. 分析 do_yield() 与 trap()、schedule() 的调用关系。
5. 检查实现是否符合现有进程调度机制。
```

##### 实现迭代过程

本模块个人负责的 `do_yield()` 经历 **1 次实现迭代**。

---

**第一次迭代**

**遇到的问题：**

本函数本身逻辑较为简单，主要需要明确主动让出 CPU 的请求与实际进程调度之间的关系。

如果在 `do_yield()` 中直接调用 `schedule()`，就会将调度执行逻辑放入系统调用处理函数内部，与现有的 Trap 返回调度机制重复。

**问题解决策略：**

通过检查 `trap()` 中的异常处理和返回逻辑，明确现有内核已经具有基于 `need_resched` 标志触发调度的机制。

因此，将 `do_yield()` 的职责限定为设置重新调度标志，不直接执行进程切换，将实际调度交给 `trap()` 返回路径完成。

**最终结果：**

本轮完成后：

- `do_yield()` 实现完成。
- 增加 `current == NULL` 的有效性检查。
- 正确设置 `current->need_resched = 1`。
- 成功时返回 0。
- 没有直接调用 `schedule()`。
- 没有额外修改中断状态。
- 静态代码审查和 Diff 检查通过。

本轮先完成了静态代码审查。合版运行 `exit` 时，子进程多次调用 `yield()` 后退出，父进程输出 `waitpid 3 ok.`，见 4.4.2 节。

**关键改进点总结：**

1. 明确了 `need_resched` 在主动让出 CPU 过程中的作用。
2. 将调度请求与实际调度执行分离。
3. 复用了 `trap()` 中已有的调度触发机制，避免重复实现调度逻辑。

#### 4.4.2 `do_exit()` 与 `do_wait()`

**负责人：张祎然（2412419）**

##### 模块功能描述

子进程退出时，父进程可能正在等待，也可能稍后才调用 `waitpid`。内核在终止子进程运行后，需要保留它的 PID 和退出码，供父进程之后读取。父进程成功取得结果后，再释放子进程的内核栈和进程控制块。

##### 需要实现/修改的函数

| 函数 | 在本实验中的职责 |
|------|------------------|
| `do_exit(error_code)` | 脱离地址空间，保存退出码，转为 `PROC_ZOMBIE`，唤醒等待者并将自己的子进程交给 `init`。 |
| `do_wait(pid, code_store)` | 选择本进程的孩子，必要时睡眠。对已退出的孩子先写回退出码，再解除进程链表和 PID 哈希表中的关系。 |
| `copy_to_user(mm, dst, src, len)` | 检查用户目标映射，必要时先处理 COW，再将内核保存的退出码复制到用户内存。 |

##### 功能实现说明

`do_exit()` 先切回启动页表并刷新 TLB。若旧 `mm` 的引用计数降到零，就释放用户映射、页目录和 `mm`。随后记录 `exit_code`，设置 `PROC_ZOMBIE`。若父进程正以 `WT_CHILD` 睡眠，就唤醒父进程。若本进程还有孩子，则逐个交给 `init`，并在移交僵尸子进程时检查是否需要唤醒 `init`。最后调用 `schedule()` 让出 CPU，此时父进程仍能读取该进程的退出码。

`do_wait(0, …)` 可以等待任意一个子进程，正 PID 则只匹配指定的直接子进程。若子进程仍在运行，父进程将自身置为 `PROC_SLEEPING / WT_CHILD`，被唤醒后重新查找。找到僵尸子进程后，若调用者提供了 `code_store`，内核先尝试写回一个 `int`。写回失败时返回 `-E_FAULT`，保留僵尸进程，以便父进程重试。写回成功或调用者传入 `NULL` 时，才执行 `unhash_proc()`、`remove_links()`、`put_kstack()` 和 `kfree()`，返回 0。

**父进程和子进程的执行顺序。** 我按两种顺序检查了唤醒逻辑。父进程先进入 `do_wait` 时，它在关中断期间完成查找并设置 `PROC_SLEEPING / WT_CHILD`，子进程退出后将其唤醒，父进程被再次调度时从头查找。子进程先退出时，退出码已保存在僵尸进程中，父进程可直接进入下面的写回和回收路径。

以下是 `do_wait()` 找到僵尸子进程之后的代码。`exit_code` 是内核中的局部副本。只有向用户地址写回成功，或调用者传入空指针放弃取值，才会执行后面的摘链和释放。这一顺序使图 B-4 中的第二次等待能够取得第一次未能交付的退出码。

```c
int exit_code = zombie->exit_code;
local_intr_restore(intr_flag);
if (code_store != NULL &&
    !copy_to_user(current->mm, code_store, &exit_code, sizeof(exit_code)))
{
    return -E_FAULT;
}

local_intr_save(intr_flag);
assert(zombie->parent == current && zombie->state == PROC_ZOMBIE);
unhash_proc(zombie);
remove_links(zombie);
local_intr_restore(intr_flag);

put_kstack(zombie);
kfree(zombie);
return 0;
```

##### 实验提示词

第 5 批把退出与等待放在一起讨论。我在提示词中要求先分清子进程退出时可释放的资源，以及父进程稍后还要读取的状态，再给出两个函数的待填框架。填完后，我又用[同批代码审查](prompt.md#b-round-15)核对了失败重试的顺序。

<details>
<summary>第 5 批 · do_exit 与 do_wait（点击展开原文）</summary>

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

</details>

##### 实现迭代过程

**先排除用户栈传参错误。** 首次运行 `exit` 时，父进程已经打印 `I am the parent, waiting now..`，子进程却在打印第一句话之前发生写缺页，故障地址为 `0xffffffffc04c2ea8`。检查 `copy_thread()` 发现，`stack == 0` 会令子进程的 `sp` 指向内核栈上的 TrapFrame。联调时把用户态 `sys_fork()` 传给 `do_fork()` 的第二个参数改为 `current->tf->gpr.sp`，内核线程继续使用其原有的零参数约定。再运行 `exit`，子进程打印 `I am the child.`，父进程随后打印 `waitpid 3 ok.` 和 `exit pass.`。

![图 B-2　sys_fork 将父进程保存的用户 sp 传给 do_fork](images/b-02-fork-user-sp.png)

![图 B-3　修正栈指针后，子进程执行，父进程完成等待与回收](images/b-03-exit.png)

**再检查写回失败是否会丢失退出码。** 在本地补充用例 `waitretry` 中，第一次向栈区内尚未映射的 `0x7ff80000` 写回，页表中找不到该页。随后用父进程栈上已映射的变量重试，三次等待均针对 PID 3。

| 等待次序 | 返回值 | 观察结果 |
|----------|--------|----------|
| 第一次 | `-6`（`-E_FAULT`） | 目标地址无法写入，孩子仍可被等待。 |
| 第二次 | `0` | 父进程读到退出码 `-66436`，孩子被回收。 |
| 第三次 | `-2`（`-E_BAD_PROC`） | 同一 PID 已经没有可回收的子进程。 |

![图 B-4　waitretry 的目标地址、页表和三次等待结果](images/b-04-waitretry.png)

#### 4.4.3 do_kill()

**负责人：张旗庭（2413788）**

##### （1）函数功能与实现目标

`do_kill()` 函数定义于 `code/kern/process/proc.c`，其函数声明位于 `code/kern/process/proc.h`：

```c
int do_kill(int pid);
```

该函数根据指定的 PID 向目标进程发送终止请求，是实现用户进程退出管理的重要组成部分。

`do_kill()` 通过设置进程控制块中的 `PF_EXITING` 标志通知目标进程退出。如果目标进程处于可中断的睡眠状态，还需要将其唤醒，使其能够在后续执行过程中响应退出请求。


##### （2）函数源码

文件路径：`code/kern/process/proc.c`

```c
int
do_kill(int pid)
{
    bool intr_flag;
    int ret = -E_INVAL;

    local_intr_save(intr_flag);
    struct proc_struct *proc = find_proc(pid);
    // Keep initproc available to reap orphaned children.
    if (proc == NULL || proc == initproc)
    {
        goto out;
    }
    if (proc->state == PROC_ZOMBIE || (proc->flags & PF_EXITING))
    {
        ret = -E_KILLED;
        goto out;
    }

    proc->flags |= PF_EXITING;
    if (proc->state == PROC_SLEEPING && (proc->wait_state & WT_INTERRUPTED))
    {
        wakeup_proc(proc);
    }
    ret = 0;

out:
    local_intr_restore(intr_flag);
    return ret;
}
```

##### （3）具体实现逻辑

**① 中断保护与目标进程查找**

```c
bool intr_flag;
int ret = -E_INVAL;

local_intr_save(intr_flag);
struct proc_struct *proc = find_proc(pid);
```

首先将返回值初始化为 `-E_INVAL`，随后通过 `local_intr_save()` 保存原有中断状态并关闭本地中断，避免在进程查找和状态修改过程中受到中断的干扰。

调用 `find_proc(pid)` 根据 PID 查找目标进程，获取对应的进程控制块。

**② 检查目标进程的合法性**

```c
if (proc == NULL || proc == initproc)
{
    goto out;
}
if (proc->state == PROC_ZOMBIE || (proc->flags & PF_EXITING))
{
    ret = -E_KILLED;
    goto out;
}
```

这里分别处理两类异常情况：

- 如果目标进程不存在，或者目标进程为 `initproc`，则返回 `-E_INVAL`。其中，禁止终止 `initproc` 是为了保证系统能够正常接管孤儿进程，并回收其退出后的资源。
- 如果目标进程已经处于僵尸状态，或者已经设置了 `PF_EXITING` 标志，则返回 `-E_KILLED`，避免对已经退出或收到退出请求的进程重复执行终止操作。

**③ 设置进程退出标志**

```c
proc->flags |= PF_EXITING;
```

通过按位或运算设置目标进程的 `PF_EXITING` 标志，同时保留进程控制块中的其他标志。

该操作表示目标进程已经收到终止请求，但并不意味着进程立即停止运行。目标进程需要在后续执行过程中检查这一标志，并进入相应的退出处理流程。

**④ 唤醒处于可中断等待状态的进程**

```c
if (proc->state == PROC_SLEEPING && (proc->wait_state & WT_INTERRUPTED))
{
    wakeup_proc(proc);
}
```

如果目标进程正在睡眠，并且其等待状态包含 `WT_INTERRUPTED` 标志，说明该等待过程允许被中断，此时调用 `wakeup_proc()` 将其转换为可运行状态，使其有机会响应退出请求。

对于不可中断的睡眠状态，不强制唤醒目标进程，以避免破坏其正常执行逻辑。

**⑤ 恢复中断状态并返回**

```c
    ret = 0;

out:
    local_intr_restore(intr_flag);
    return ret;
```

成功设置退出请求后，将返回值设置为 0。正常路径和异常路径统一通过 `out` 标签退出，确保函数在返回之前恢复原有的中断状态。

函数的返回值及对应含义如下：

| 返回值 | 含义 |
| --- | --- |
| `0` | 成功设置目标进程的退出请求 |
| `-E_INVAL` | 目标进程不存在，或者目标进程为 `initproc` |
| `-E_KILLED` | 目标进程已经退出或已经收到退出请求 |

综上，`do_kill()` 负责提出进程终止请求，而实际的地址空间释放、进程状态转换以及进程控制块回收等操作，则由后续的 `do_exit()` 和 `do_wait()` 等函数协作完成。

##### （4）AI 辅助实现与结果

在完成项目整体代码盘点和相关源码提取后，首先使用 Codex 实现 `do_kill()` 函数。该任务对应成员 C 整体开发过程中的第三轮 AI 交互。

**提示词原文：**

~~~text
我们现在开始正式实现 Lab5 成员 C 的代码。

本次只实现 `do_kill()`，暂时不要修改其他函数。

### 一、需要实现的功能

文件：`code/kern/process/proc.c`

函数声明已经存在于 `code/kern/process/proc.h`：
```cpp
int do_kill(int pid);
```

目前 `proc.c` 中没有对应的函数实现。

请结合项目现有代码，实现进程终止请求的处理逻辑。

### 二、实现前需要检查的内容

请先阅读以下代码，确保实现符合当前项目的实际设计：

1. `find_proc()`：根据 PID 查找进程。
2. `wakeup_proc()`：唤醒进程。
3. `do_wait()`：了解进程等待和 WT_INTERRUPTED 的使用方式。
4. `do_exit()`：了解进程退出流程。
5. `sys_kill()`：了解系统调用如何调用 do_kill。
6. `PF_EXITING`、`WT_INTERRUPTED` 和错误码的定义及使用位置。

### 三、实现要求

结合现有代码，实现以下语义：

1. PID 不合法或者找不到对应进程时，返回项目规定的无效参数错误。
2. 如果进程已经处于退出过程中，按照项目已有错误码约定返回相应错误。
3. 如果进程尚未退出，则设置 `PF_EXITING` 标志。
4. 如果目标进程处于可以被中断的等待状态，需要正确唤醒它，使其有机会执行退出流程。
5. 注意进程状态，不能对已经处于僵尸状态的进程执行不合适的唤醒操作。
6. 成功设置退出请求后返回成功。

不要直接照搬其他版本 uCore 的实现，必须结合本项目现有的 `do_wait()`、`do_exit()` 和调度逻辑判断。

### 四、代码修改要求

- 只修改 `do_kill()` 所需的代码。
- 不要重写 `do_fork()`、`copy_mm()` 等其他函数。
- 保留所有教师原有注释，包括中文注释。
- 不要删除或随意改写现有的 Lab5 标记。
- 不要顺手重构其他模块。
- 新增注释保持简洁。

### 五、完成后的检查

1. 检查函数声明与定义是否一致。
2. 检查所有使用到的宏和错误码是否已经定义。
3. 检查是否存在重复定义。
4. 查看项目现有 Makefile，执行合适的编译检查。
5. 不要擅自修改测试代码或运行可能影响其他实验数据的操作。

最后向我汇报：

- 修改了哪个文件、哪个函数。
- 实际实现了什么逻辑。
- 修改前后的关键代码差异。
- 编译是否通过。
- 是否还有需要注意的问题。

现在直接开始实现，不需要等待其他成员回复。
~~~

**实现结果：**

本轮通过 Codex 完成了 `code/kern/process/proc.c` 中 `do_kill()` 函数的实现，具体包括目标进程查找、异常状态检查、退出标志设置、可中断等待状态下的进程唤醒以及中断保护。

除提示词中要求的基本功能外，Codex 还增加了对 `initproc` 的保护，避免其被终止后无法正常回收孤儿进程。

团队代码整合并完成相关问题修复后，`make grade` 中涉及进程终止功能的 `spin` 测试成功通过，验证了 `do_kill()` 与进程调度、退出及等待机制之间的协作效果。

### 4.5 Challenge：实现 Copy on Write（COW）机制

#### 4.5.1 COW 缺页异常入口与用户态测试

**负责人：张懿鸾（2413669）**

##### 一、模块功能描述

本部分负责 COW 机制与操作系统异常处理框架的衔接，以及 COW 功能的用户态测试和整体设计说明。具体包括 COW 写缺页异常入口接入、用户态测试程序编写，以及 COW 状态转换过程的整理。

COW（Copy on Write，写时复制）是一种延迟复制内存页面的优化机制。父进程调用 `fork()` 创建子进程时，内核不立即复制所有用户空间页面，而是让父子进程暂时共享原有物理页面，并将原本可写的页面设置为只读，同时标记为 COW。当任意一个进程尝试修改共享页面时，CPU 触发 Store Page Fault，内核再根据页面引用计数决定是否复制页面或直接恢复写权限。

本部分主要完成以下工作：

1. **COW 缺页异常入口接入：** 修改 `exception_handler()`，增加对 `CAUSE_STORE_PAGE_FAULT` 的处理，将用户态写缺页异常转交给虚拟内存管理模块的 `do_pgfault()`。
2. **异常处理安全检查：** 判断缺页异常是否发生在用户态，检查当前进程及其地址空间是否有效，并对缺页处理失败的情况进行错误处理。
3. **用户态 COW 测试程序：** 编写 `cowtest.c`，通过 `fork()` 创建子进程，分别修改全局变量和栈变量，验证父子进程之间的内存修改隔离。
4. **COW 状态转换设计：** 梳理父子进程共享页面、写缺页、页面复制、引用计数变化及恢复写权限的完整过程，绘制 COW 状态转换图。

##### 二、需要实现/修改的函数及文件

**1. 异常处理入口**

```c
// kern/trap/trap.c
void exception_handler(struct trapframe *tf);
```

**2. 缺页处理接口（调用其他成员实现的函数）**

```c
// kern/mm/vmm.h
int do_pgfault(struct mm_struct *mm,
               uint32_t error_code,
               uintptr_t addr);
```

**3. 用户态测试程序**

```c
// user/cowtest.c
int main(void);
```

##### 三、功能实现

**1. COW 写缺页异常入口接入**

在 `kern/trap/trap.c` 的 `exception_handler()` 中增加 `CAUSE_STORE_PAGE_FAULT` 分支：

```c
case CAUSE_STORE_PAGE_FAULT:
    // 2413669(Lab5): enter COW handling without advancing the faulting EPC.
    if (trap_in_kernel(tf))
    {
        cprintf("Store page fault in kernel mode at 0x%016lx\n",
                (unsigned long)tf->epc);
        print_trapframe(tf);
        panic("unhandled kernel store page fault");
    }
    if (current == NULL || current->mm == NULL)
    {
        cprintf("Store page fault without a user address space\n");
        print_trapframe(tf);
        panic("unhandled user store page fault");
    }
    if (do_pgfault(current->mm, (uint32_t)tf->cause, tf->tval) != 0)
    {
        cprintf("do_pgfault failed for address 0x%016lx\n",
                (unsigned long)tf->tval);
        print_trapframe(tf);
        do_exit(-E_FAULT);
        panic("store page fault exit returned");
    }
    return;
```

具体处理过程如下：

- 首先通过 `trap_in_kernel(tf)` 判断异常是否发生在内核态。对于内核态写缺页异常，当前实现将其作为未处理异常进行报错。
- 检查 `current` 和 `current->mm` 是否有效，确保当前进程具有合法的用户地址空间。
- 调用 `do_pgfault()`，将当前进程的地址空间、异常原因和缺页虚拟地址传递给虚拟内存管理模块。
- 对于具有用户地址空间的进程，如果 `do_pgfault()` 返回错误，内核打印故障地址和 TrapFrame，然后调用 `do_exit(-E_FAULT)` 终止该进程。只有 `do_exit()` 意外返回时才会执行下一行 `panic()`。

其中，`tf->cause` 表示异常原因，`tf->tval` 保存触发缺页异常的虚拟地址。

写缺页处理成功时，`tf->epc` 保持为故障写指令的地址。异常返回后，CPU 用修复后的映射重新执行这条指令。

因此，异常入口只负责识别异常、检查上下文和转发请求，实际的 COW 页面处理由 `do_pgfault()` 完成。

**2. 用户态 COW 测试程序**

在 `code/user/cowtest.c` 中编写测试程序，分别使用全局变量和局部栈变量验证父子进程的内存隔离。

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

测试程序主要分为以下几个阶段：

1. **初始化测试数据：** 设置全局变量 `cow_global=100` 和局部栈变量 `cow_stack=200`。
2. **创建子进程：** 调用 `fork()`，使父子进程拥有各自的执行上下文，同时按照 COW 机制共享原有用户空间页面。
3. **子进程修改数据：** 子进程分别将两个变量修改为 300 和 400。在 COW 机制下，写入共享只读页面时应触发 Store Page Fault，由内核完成相应页面处理。
4. **父进程验证数据：** 父进程通过 `wait()` 等待子进程结束，再检查两个变量是否仍然保持原来的值 100 和 200。
5. **输出测试结果：** 如果所有断言均成立，则输出 `cowtest pass!`。

**3. COW 状态转换设计**

为了说明整个 COW 机制的工作过程，可以将单个虚拟页面在父子进程中的状态变化划分为以下几个阶段。

**阶段一：fork 前的独占可写状态**

父进程拥有一个正常的可写物理页面：

- 页表项具有 `PTE_W` 权限。
- 页面引用计数为 1。
- 父进程可以直接读写该页面。

**阶段二：fork 后的共享只读状态**

调用 `fork()` 后，成员 C 负责的页面共享逻辑将父进程原有的可写页面映射到子进程。

此时：

- 父子进程的页表项指向同一个物理页面。
- 两个进程的页面均取消 `PTE_W` 权限。
- 两个进程的页表项均设置 `PTE_COW` 标记。
- 页面引用计数增加，表示两个进程正在共享该页面。

**阶段三：发生写缺页异常**

当父进程或子进程尝试修改共享页面时，由于页面已经被设置为只读，CPU 触发 Store Page Fault。

异常处理程序进入 `exception_handler()`，再调用 `do_pgfault()`。

**阶段四：根据页面引用计数处理**

成员 B 负责的缺页处理逻辑根据原页面的引用计数决定后续操作：

- 当引用计数大于 1 时，说明仍然有其他进程共享该页面。内核分配新的物理页面，将原页面内容复制到新页面，再将当前进程的映射切换到新页面，恢复写权限并清除 COW 标记。
- 当引用计数等于 1 时，说明当前进程已经是该物理页面的唯一使用者，不再需要复制页面。内核可以直接恢复原页面的写权限，并清除 COW 标记。

页面映射更新通过 `page_insert()` 等接口完成，并配合 TLB 失效处理保证后续内存访问使用正确的映射。

**阶段五：恢复正常写入**

缺页处理完成后，异常返回至原来的写指令，CPU 重新执行该指令。

此时当前进程已经拥有可写页面，原来的写操作可以正常完成。

以一次 `fork()` 产生的两个映射为例。一方首次写入并取得私有页后，另一方独占原物理页，但它的页表项仍保留只读权限和 `PTE_COW`。它随后写入时，内核发现原页只剩一个引用，便在同一物理页上恢复写权限。一方先退出并释放映射时，剩余进程也会走这条单引用路径。

下图追踪同一原始物理页在父子进程中的变化。

```mermaid
flowchart TD
    A["fork 前：父进程独占可写页，引用计数 = 1"]
    B["fork 后：父子指向同一物理页，引用计数 = 2<br/>两方 PTE_W = 0，PTE_COW = 1"]
    C["对只读 COW 映射执行写指令"]
    D["Store Page Fault：do_pgfault 检查 VMA 和页表项"]
    F{"原物理页的引用计数"}
    G["写入方取得可写私有页，清除其 PTE_COW<br/>刷新对应 TLB 项，重试写指令"]
    K["另一方独占原页，引用计数 = 1<br/>页表项仍为 PTE_W = 0，PTE_COW = 1"]
    H["在原物理页恢复 PTE_W，清除 PTE_COW<br/>物理页号不变，刷新对应 TLB 项并重试写指令"]

    A --> B
    B -->|"父子均保留映射，一方首次写入"| C
    B -->|"一方先退出并释放映射"| K
    C --> D --> F
    F -->|"大于 1"| G
    G --> K
    K -->|"剩余持有者写入"| C
    F -->|"等于 1"| H
```

通过以上状态转换，可以看出 COW 的核心思想是：**在进程只读共享阶段不进行实际页面复制，只有发生写操作时才根据页面引用计数决定是否复制，从而减少不必要的内存复制开销。**

**4. 用户态测试程序的构建与加载方式**

本实验尚未实现完整的文件系统，因此用户程序并不是像常规操作系统那样在运行时通过文件系统从磁盘读取 ELF 文件。

本实验采用将用户程序预先编译并链接进内核映像的方式。

具体过程如下：

1. 在 `code/Makefile` 中，通过 `USRCDIR := user` 搜集用户程序源文件，并将其编译为独立的用户程序二进制文件。
2. 内核链接阶段通过 `--format=binary` 将用户程序二进制数据嵌入内核映像。
3. 通过 `make build-cowtest` 设置 `TEST=cowtest`、`TESTSTART` 和 `TESTSIZE` 等编译参数，选择需要执行的测试程序。
4. `user_main()` 通过 `KERNEL_EXECVE2()` 获取嵌入内核映像的程序数据，并调用 `kernel_execve()`。
5. 最终由 `do_execve()` 和 `load_icode()` 将 ELF 程序装入用户进程地址空间，建立相应的内存映射和执行环境。
---

#### 4.5.2 COW 缺页处理与页面复制机制

**负责人：张祎然（2412419）**

##### 一、模块功能描述

`fork` 后，原本可写的用户页可以暂时共享。VMA 保留写权限，叶页表项清除 `PTE_W` 并设置 `PTE_COW`。第一次写入时，内核先检查该地址原本是否允许写入，再检查物理页的引用数。只有原本可写的地址才能按 COW 处理；是否需要复制页面，则取决于物理页的引用数。

##### 二、需要实现/修改的函数及文件

| 函数 | 处理内容 |
|------|----------|
| `kern/mm/vmm.c` 中的 `do_pgfault()` | 校验用户写缺页、VMA、页表项和页引用计数，更新当前地址空间的映射。 |
| 同文件的 `copy_to_user()` | 内核向用户缓冲区写数据前，逐页检查权限并处理 COW，随后才复制数据。 |
| `kern/mm/pmm.c` 中的 `page_insert()` | 复用已有接口更新页表。替换物理页时维护引用计数，同页改权限时保留引用数，两条路径均使相应 TLB 项失效。 |

##### 三、功能实现

`do_pgfault()` 核对异常为 `CAUSE_STORE_PAGE_FAULT`，检查 VMA 可写，再沿有效的用户页表找到叶项。叶项必须同时具有 `PTE_V | PTE_U | PTE_R | PTE_COW`、尚无 `PTE_W`，且物理页号有效。代码页等原本只读的映射不按 COW 处理。检查通过后，再根据原页的引用数选择处理方式。

| 原页引用计数 | 写入方的处理 | 其他映射的结果 |
|-------------|--------------|----------------|
| `refs == 1` | 在原物理页上恢复 `PTE_W`、清除 `PTE_COW`。 | 无需分配或复制物理页。 |
| `refs > 1` | 分配一页，复制 `PGSIZE` 字节，仅为写入方安装可写新映射。 | 其余进程继续指向原页，原页引用数减少。 |

用户态写指令触发缺页异常后，内核在完成 COW 处理时保留原 `epc`，让 CPU 重新执行这条指令。`waitpid` 写退出码则由内核发起。`copy_to_user()` 核对当前 `mm`、活动页表和目标区间，逐页处理具有 COW 标记的叶项，并重新读取权限。全部目标页可写后才执行 `memcpy`，避免内核写回退出码时修改其他进程仍在使用的共享页。

**写缺页的核心代码。** 通过 VMA 和页表项检查后，两条路径使用同一组新权限。只有一个引用时，`page_insert()` 更新同一物理页的映射。多个引用时，先复制整页，再替换当前页表项。若安装失败，刚分配的页由当前函数释放。成功安装带执行权限的新页后，还要执行 `fence.i`，使本核后续取指能看到复制后的内容。

```c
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
    asm volatile("fence.i" ::: "memory");
}
```

##### 四、实验提示词

第 7 批先确定成员 C 在 `fork` 时留下的页表标记，再编写 B 侧的写缺页处理。第 8 批沿用这套处理逻辑，让内核写退出码前也能分离共享页。[第 8 批的完整提示词与框架](prompt.md#b-round-25)

<details>
<summary>第 7 批 · COW 写缺页处理（点击展开原文）</summary>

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

</details>

##### 五、实现迭代与测试结果

1. **先检查父子进程的数据是否独立。** A 编写的 `cowtest` 在 `fork` 前把全局量和栈变量设为 100、200。子进程写成 300、400 后，父进程仍读到 100、200，串口输出 `cowtest pass!`。
2. **检查只有一个引用时是否复用原页。** 补充用例 `cowsingle` 中，变量在 `0x801000`，写入前后都映射到 `0x804c6000`。值由 100 变为 200，权限从 `ur--` 变为 `urw-`。物理页号没有变化，与单引用时直接恢复写权限的处理一致。
3. **验证内核写回时的共享页分离。** 在 `cowwait` 中，接收退出码的进程和保留原值的进程起初都把 `0x801000` 映射到 `0x804d2000`。等待返回后，接收方映射变为可写的 `0x804e2000`，值为 `-66436`。另一个进程仍读到 100，说明退出码已成功写回，也没有影响另一个进程的数据。

![图 B-5　cowtest 中父子进程的全局量和栈变量](images/b-05-cowtest.png)

![图 B-6　cowsingle 写入前后的物理页号和写权限](images/b-06-cowsingle.png)

![图 B-7　cowwait 中内核写回退出码后，两方读取各自的数据](images/b-07-cowwait.png)

#### 4.5.3 fork 阶段的 COW 页面共享与权限设置

**负责人：张旗庭（2413788）**

##### （1）实验任务与实现目标

本部分主要负责 COW 机制在 fork 阶段的实现。在前面已经完成的用户进程复制功能基础上，将普通 fork 的物理页面立即复制机制升级为写时复制机制。

原有的普通 fork 在创建子进程时，需要为子进程分配新的物理页面，并将父进程的页面内容复制到新页面中。然而，父子进程在后续执行过程中不一定会修改所有页面，因此这种方式可能产生不必要的内存分配与复制开销。

引入 COW 机制后，普通 fork 仍然为子进程建立独立的 `mm_struct`、VMA 和页表，但不再立即复制物理页面，而是让父子进程的页表暂时指向相同的物理页面。对于原本可写的页面，清除父子双方的写权限并设置 COW 标记，待实际发生写操作时，再由缺页异常处理模块完成相应的页面复制或权限恢复。

本部分主要完成以下任务：

- 定义 `PTE_COW` 软件标记，区分 COW 页面与真正的只读页面。
- 修改 `copy_range()`，实现父子进程的物理页面共享及页表权限设置。
- 修改 `dup_mmap()`，使普通 fork 采用 COW 页面共享机制。
- 正确维护共享物理页面的引用计数。
- 完善 TLB 刷新机制，保证修改后的页表权限及时生效。
- 完善失败处理机制，并明确与缺页异常处理模块之间的接口约定。

##### （2）PTE_COW 标记定义

文件路径：`code/kern/mm/mmu.h`

```c
#define PTE_SOFT 0x300 // Reserved for Software
#define PTE_COW 0x100  // RSW bit 8: formerly writable user leaf with PTE_W clear
```

RISC-V 页表项中包含供操作系统软件使用的保留位。在本项目中，`PTE_SOFT` 的值为 `0x300`，对应页表项中的第 8 位和第 9 位（从第 0 位开始计数）。

本次实验选择其中的第 8 位定义 `PTE_COW`，其值为 `0x100`，用于标记原本具有写权限、但由于 COW 共享而暂时被设置为只读的用户页面。

设置独立的 COW 标记十分重要，因为不能仅根据 `PTE_W` 是否为 0 判断一个页面是否属于 COW 页面。例如，用户程序的代码段本身可能就是只读的，不应该在发生写缺页异常时为其恢复写权限。

不同类型页面的权限状态如下：

| 页面类型 | PTE_W | PTE_COW |
| --- | --- | --- |
| 普通可写页面 | 1 | 0 |
| COW 页面 | 0 | 1 |
| 真正的只读页面 | 0 | 0 |
| 完成 COW 处理后的可写页面 | 1 | 0 |

通过上述设计，缺页异常处理模块能够区分正常的 COW 写缺页异常与非法的只读页面写入操作。

##### （3）copy_range() 的 COW 实现

文件路径：`code/kern/mm/pmm.c`

`copy_range()` 的完整源码已在 4.3.6 节中展示。本节主要分析引入 COW 机制后的关键实现。

**① 获取源物理页面并判断是否需要写保护**

```c
uint32_t perm = pte & ((1UL << PTE_PPN_SHIFT) - 1);
struct Page *source = pte2page(pte);
struct Page *page = source;
bool protect_parent = share && (perm & PTE_W);

if (protect_parent)
{
    perm = (perm & ~PTE_W) | PTE_COW;
}
```

首先从源页表项中提取权限及软件标志位，并通过 `pte2page()` 获取对应的物理页面管理结构。

将 `page` 初始化为 `source`，表示默认使用原有的物理页面，而不是重新分配页面。

当 `share` 为真且源页面原本具有写权限时，需要进行 COW 写保护。通过清除 `PTE_W` 并设置 `PTE_COW`，得到用于建立子进程页面映射的权限标志。

对于已经具有 COW 标记的页面，由于其写权限已经被清除，因此可以直接保留原有标记并继续共享。对于真正的只读页面，则保留原有权限，不额外设置 COW 标记。

**② 保留普通物理页面复制机制**

```c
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
```

为了保持 `copy_range()` 接口的通用性，本次修改没有删除原有的物理页面复制功能。

当 `share` 为假时，仍然调用 `alloc_page()` 分配新的物理页面，并使用 `memcpy()` 复制源页面的全部内容。

如果源页面具有 COW 标记，由于目标页面已经是新分配的独立页面，因此可以清除其 COW 标记并恢复写权限。

两种模式的区别如下：

| 对比内容 | share = 0 | share = 1 |
| --- | --- | --- |
| 是否分配新的数据页 | 是 | 否 |
| 是否立即复制页面内容 | 是 | 否 |
| 父子进程是否共享物理页面 | 否 | 是 |
| 是否需要对原本可写的共享页面进行写保护 | 否 | 是 |

**③ 建立子进程的页面映射**

```c
int ret = page_insert(to, page, va, perm);
if (ret != 0)
{
    if (!share)
    {
        free_page(page);
    }
    return ret;
}
```

通过 `page_insert()` 在目标页表中建立虚拟地址到物理页面的映射。

在 COW 模式下，`page` 指向父进程原有的物理页面，因此子进程建立映射后，父子进程将共享同一个物理页面。`page_insert()` 同时负责维护该页面的引用计数，无需在 `copy_range()` 中重复增加引用计数。

如果建立映射失败，在普通复制模式下需要释放刚刚分配的新页面；在共享模式下则不能直接释放源物理页面，因为该页面仍然被父进程使用。

**④ 修改父进程页表权限并刷新 TLB**

```c
if (protect_parent)
{
    *ptep = (*ptep & ~(pte_t)PTE_W) | PTE_COW;
    tlb_invalidate(from, va);
}
```

在成功建立子进程的 COW 映射后，还需要修改父进程对应的页表项，清除其写权限并设置 COW 标记。

这是实现 COW 的关键步骤。如果只修改子进程的页表权限，而父进程仍然能够直接写入共享页面，那么父进程对页面的修改将直接影响子进程，无法保证进程之间的内存隔离。

修改父进程页表后，通过 `tlb_invalidate()` 刷新对应虚拟地址的 TLB 缓存，避免处理器继续使用原有的可写地址映射。

本次实现采用先建立子进程映射、成功后再修改父进程权限的顺序。如果子进程映射建立失败，就不需要对当前源页面进行额外的权限修改。

**⑤ 完善 TLB 刷新函数**

文件路径：`code/kern/mm/pmm.c`

```c
void tlb_invalidate(pde_t *pgdir, uintptr_t la)
{
    asm volatile("sfence.vma %0" : : "r"(la) : "memory");
}
```

`sfence.vma` 是 RISC-V 中用于同步页表修改与后续地址转换的指令。

本次修改为内联汇编增加了 `"memory"` clobber，形成编译器层面的内存屏障，防止编译器将前面的页表写入操作重排到 TLB 刷新指令之后。

通过页表权限修改与 TLB 刷新相配合，保证父进程后续访问 COW 页面时能够使用更新后的权限信息。

##### （4）dup_mmap() 的调用方式调整

文件路径：`code/kern/mm/vmm.c`

在完成 `copy_range()` 的 COW 功能后，需要修改其上层调用函数 `dup_mmap()`，使普通 fork 实际采用 COW 页面共享方式。

关键修改如下：

```c
// Make partial mappings visible to exit_mmap on failure.
insert_vma_struct(to, vma);
ret = copy_range(to->pgdir, from->pgdir,
                 vma->vm_start, vma->vm_end, 1);
if (ret != 0)
{
    break;
}
```

将 `copy_range()` 的最后一个参数设置为 1，即启用 COW 共享模式。

`dup_mmap()` 仍然为子进程创建独立的 VMA，并保留父进程对应虚拟内存区域的起始地址、结束地址以及 `vm_flags`。COW 机制改变的是物理页面的复制方式，而不是取消子进程独立的虚拟地址空间。

此外，先通过 `insert_vma_struct()` 将新建的 VMA 插入子进程的地址空间，再建立对应的页面映射。如果页面映射在建立过程中失败，后续的 `exit_mmap()` 可以根据已经插入的 VMA 找到并回收部分建立的映射。

引入 COW 后，普通 fork 的调用关系如下：

```text
do_fork()
    └── copy_mm()
          ├── mm_create()
          ├── setup_pgdir()
          └── dup_mmap()
                ├── vma_create()
                ├── insert_vma_struct()
                └── copy_range(..., 1)
                      ├── page_insert()
                      └── tlb_invalidate()
```

##### （5）引用计数维护

**① 物理页面引用计数维护**

COW 机制允许多个进程的页表项同时指向同一个物理页面，因此必须正确维护 `Page` 结构体中的引用计数。

本次实现复用了项目已有的 `page_insert()` 和页面移除机制：

- fork 前，假设父进程独占某个物理页面，则该页面的引用计数为 1。
- fork 建立子进程的共享映射后，`page_insert()` 将引用计数增加至 2。
- 如果后续继续创建子进程并共享该页面，则引用计数继续增加。
- 当某个进程退出或解除原有页面映射时，通过页面移除机制减少引用计数。
- 只有当引用计数减少至 0 时，才能释放对应的物理页面。

通过已有的页面管理接口维护引用计数，可以避免在 COW 模块中重复实现相关逻辑。

**② 失败处理与资源回收**

文件路径：`code/kern/mm/pmm.h`

```c
// With share set, formerly writable pages become read-only COW mappings.
// On failure, the caller removes partial destination mappings. Source COW entries may remain.
int copy_range(pde_t *to, pde_t *from, uintptr_t start, uintptr_t end, bool share);
```

本次实验在 `copy_range()` 的函数声明处补充了接口约定，明确 COW 共享模式的语义以及失败时的资源回收责任。

如果 fork 过程中某个页面的映射建立失败，`copy_range()` 返回对应错误，由上层的 `dup_mmap()` 和 `copy_mm()` 传递错误并执行资源回滚，回收子进程已经建立的页面映射和相关资源。

对于此前已经被设置为 COW 的父进程页面，不直接恢复其写权限，而是允许保留 COW 标记。这可以避免错误地将仍然存在其他共享引用的页面重新设置为可写。

即使失败回收后某个页面只剩下父进程一个引用，后续写入时也可以由缺页异常处理模块直接恢复其写权限，而不需要重新复制页面。

##### （6）AI 辅助实现与结果

在完成普通 fork 的地址空间复制功能后，进一步使用 Codex 实现 fork 阶段的 COW 页面共享机制。该任务对应成员 C 整体开发过程中的第六轮 AI 交互。

**提示词原文：**

```text
# Lab5 成员 C：实现 fork 阶段的 COW 页面共享

当前项目已经完成普通 fork 的独立地址空间复制，以及 CLONE_VM 的地址空间共享。

现在需要在现有实现基础上，将普通 fork 的页面复制机制升级为 Copy on Write（COW）。

## 一、任务范围

本次只负责 COW 的 fork 阶段，即：

1. 定义 PTE_COW 软件标记。
2. fork 时让父子进程共享物理页面。
3. 对原本可写的页面清除写权限，设置 COW 标记。
4. 正确维护 Page.ref。
5. 修改父进程页表后刷新 TLB。
6. 保证普通只读页面不会被错误标记成 COW。
7. 为成员 B 实现的 do_pgfault() 提供明确、稳定的接口约定。

不负责实现 do_pgfault() 的缺页处理逻辑，不修改 trap 入口，不实现 Dirty COW 测试。

## 二、首先检查当前实现

重点阅读：

- code/kern/mm/mmu.h
- code/libs/riscv.h
- code/kern/mm/pmm.h
- code/kern/mm/pmm.c
- code/kern/mm/vmm.h
- code/kern/mm/vmm.c
- code/kern/process/proc.c
- code/user/cowtest.c

重点检查当前 copy_range()、dup_mmap()、copy_mm() 和 page_insert() 的实现。

搜索 copy_range() 的全部调用位置，确认 share 参数目前的实际用途。

## 三、具体实现要求

### 1. COW 标记

在现有 PTE_SOFT 软件保留位中选择一个未使用的位，定义 PTE_COW。

不要与现有页表标志冲突。

明确记录 PTE_COW 的具体位值，供成员 B 的 do_pgfault() 使用。

### 2. 修改 copy_range()

保留现有函数接口：

int copy_range(pde_t *to, pde_t *from,
uintptr_t start, uintptr_t end, bool share);

要求：

- share == 0：保留原来的普通物理页面复制逻辑。
- share == 1：实现 COW 共享语义。

对于 share == 1：

1. 遍历源地址空间中的有效用户页面。
2. 如果页面原本可写，将源页面和目标页面都映射为只读，并设置 PTE_COW。
3. 如果页面本身就是 COW 页面，继续共享，不要丢失 COW 标记。
4. 如果页面原本是真正的只读页面，则直接共享，但不要设置 PTE_COW。
5. 使用 page_insert() 建立子进程映射，正确增加物理页引用计数。
6. 父进程页表权限修改后，正确刷新对应 TLB。
7. 避免修改普通只读页面的权限。

特别注意：父进程原来的可写 PTE 也必须修改，否则父进程仍然可以直接写共享页面。

### 3. 修改 dup_mmap()

普通 fork 的 VMA 复制应该使用 COW 共享模式。

检查现有 copy_range() 调用，将普通 fork 路径切换到 COW 模式。

保留 VMA 的起止地址、权限和原有遍历逻辑。

CLONE_VM 路径继续共享整个 mm，不应重复复制页面。

### 4. 页面引用计数

确保：

- 父进程原本持有一个页面引用。
- 子进程建立共享映射后，引用计数正确增加。
- 多次 fork 后，引用计数继续正确增加。
- 子进程退出后，通过现有 page_remove() 路径减少引用。
- 不能在 fork 阶段提前释放源物理页面。

### 5. 失败处理

如果创建子进程页面映射时发生内存分配失败：

- 正确返回错误。
- 不产生页面引用计数泄漏。
- 不留下无效页表项。
- 与现有 dup_mmap()、copy_mm() 的失败回收逻辑兼容。

尤其注意：如果 fork 中途失败，父进程已经被设置为 COW 的页面也必须保持安全，不能重新允许对仍被子进程引用的页面进行写入。

## 四、与成员 B 的接口约定

实现结束后，明确提供以下信息：

1. PTE_COW 的宏名称及具体位值。
2. 如何判断一个 PTE 是 COW 页面。
3. COW 页面当前的写权限状态。
4. Page.ref 的含义。
5. do_pgfault() 成功处理 COW 后，需要如何修改 PTE。

不要自行实现 do_pgfault()，避免与成员 B 的工作冲突。

## 五、验证要求

1. 使用项目 Makefile 编译修改涉及的目标文件。
2. 检查 copy_range() 的所有调用位置。
3. 检查父子进程是否映射到同一个物理页面。
4. 检查父子 PTE 是否都具有只读权限和 COW 标记。
5. 检查真正只读页面没有被错误标记。
6. 检查多次 fork 的引用计数变化。
7. 检查 git diff --check。

不要为了通过链接而给 do_pgfault() 添加空实现。

（合版更新）成员 B 的缺页处理已与 fork 阶段的页面共享代码在 QEMU 中完成联调。写入前后的页表对照见 4.5.2 节，缺页处理的断点记录见 5.3.7 节。

## 六、修改约束

- 不要修改 do_pgfault()、trap.c 和 trapentry.S。
- 不要修改 do_kill() 和已经完成的 do_exit()、do_wait()。
- 不要重复实现已经完成的普通 fork。
- 不要擅自修改其他无关模块。
- 保留所有教师原有注释，尤其是中文注释。
- 保留 Lab5 标记，不删除 YOUR CODE 之外的实验标记。
- 不要提交 Git，不要切换分支。

完成后输出实际修改的文件、核心实现、接口约定、编译结果和完整 diff 摘要。
```


#### 4.5.4 Dirty COW 与共享页隔离

Dirty COW（CVE-2016-5195）出现在 Linux 处理私有只读映射的过程中。竞态会让写操作落到原本受保护的共享页上。对写时复制来说，检查权限和实际执行写入必须针对同一份有效映射，否则其他映射也可能看到这次修改。[Ubuntu 安全公告 USN-3105-1](https://ubuntu.com/security/notices/USN-3105-1)

在本实验的 `fork` 路径中，`copy_range()` 对原来可写的共享页撤销写权限并设置 `PTE_COW`，原生只读的代码页保持只读。处理用户写缺页时，`do_pgfault()` 同时检查 VMA 的写权限、叶项的 COW 标记和物理页引用计数。多引用时为写入方建立私有映射，单引用时才在原页恢复写权限。内核代用户写回退出码时，`copy_to_user()` 也会先处理 COW，再重新读取叶项，确认各目标页均可写后才复制数据。[页表共享实现](../code/kern/mm/pmm.c) · [缺页和内核写回实现](../code/kern/mm/vmm.c)

`cowsingle` 显示最后一个持有者写入前后的物理页号相同。`cowwait` 显示内核给等待者写入退出码后，另一进程仍读到原值 100。两个用例验证了单核 QEMU 上的页面归属和写入结果。Lab5 未提供 Linux 的私有文件映射及相应页缓存路径，本次实验没有复现原 Linux 竞态。合版在相关更新期间关闭本核中断。若扩展到多核，还需要让各核共同同步页表更新、引用计数和页的释放，并使受影响的 TLB 项失效，才能保证检查到写入期间映射持续有效。

---

## 五、测试与验证

### 5.1 1号成员测试与验证

**负责人：张懿鸾（2413669）**

本次分支任务主要通过双重 GDB 调试方案，观察 RISC-V 用户程序执行系统调用时，从用户态进入内核态、完成系统调用处理并最终返回用户态的完整过程。同时结合 QEMU 源码，分析 ECALL 和 SRET 指令的处理机制以及 TCG 动态翻译过程。

#### 5.1.1 调试环境

首先使用带调试信息的 QEMU 4.1.1 启动 uCore：

```bash
cd ~/oslab/OS-Lab/code

make debug \
  QEMU=/home/win/opt/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64
```

随后启动 RISC-V GDB，连接 QEMU GDB Stub：

```bash
/home/win/.local/bin/lab5-gdb-wrapper -q bin/kernel
```

在 GDB 中执行：

```gdb
set pagination off
set remotetimeout unlimited
target remote :1234
```

由于用户程序的调试符号没有包含在内核 ELF 文件中，因此还需要手动加载用户程序的符号表：

```gdb
add-symbol-file obj/__user_exit.out
```

本次选择 `exit` 用户程序作为调试对象，通过其输出操作触发 `sys_putc` 系统调用。

内核和用户态均存在名为 `sys_putc` 的函数，因此 GDB 设置断点时会显示两个位置。实际命中的位置为用户态的 `user/libs/syscall.c` 中的 `sys_putc`。

![加载用户程序符号表并设置 sys_putc 断点](images/02-user-syscall-breakpoint.png)

#### 5.1.2 用户态系统调用与 ECALL 指令

用户程序通过用户态系统调用封装函数 `syscall()` 发起系统调用。该函数按照 RISC-V 调用约定，将系统调用号和参数放入指定寄存器，再通过内联汇编执行 `ecall` 指令。

本次调试实际命中了用户态 `sys_putc()`，其传入的字符参数为 73，对应 ASCII 字符 `I`。

通过 GDB 查看当前指令及寄存器：

```gdb
x/7i $pc
info registers pc a0 a1 a2 a3 a4 a5
```

观察到：

```text
pc = 0x800132
a0 = 0x1e       // 系统调用号 30，即 SYS_putc
a1 = 0x49       // 参数 73，即字符 I
a2 = 0
a3 = 0
a4 = 0
a5 = 0
```

其中，`0x800132` 对应用户态 `sys_putc()` 中的 `ecall` 指令，下一条指令地址为 `0x800136`。

这说明系统调用号和参数已经按照约定完成传递，CPU 即将通过 ECALL 从 U-mode 进入更高特权级的内核态。

![用户态 ECALL 指令及参数寄存器](images/03-user-ecall-ready.png)

#### 5.1.3 QEMU 对 ECALL 的处理及异常分发

在宿主机 GDB 中，首先在 QEMU 的异常辅助函数处设置断点：

```gdb
break helper_raise_exception
break riscv_cpu_do_interrupt
continue
```

当用户程序执行 ECALL 后，QEMU 命中：

```c
void helper_raise_exception(CPURISCVState *env,
                            uint32_t exception)
{
    riscv_raise_exception(env, exception, 0);
}
```

实际观察到：

```text
helper_raise_exception
exception = 8
```

其中，异常编号 8 对应 RISC-V 的 User ECALL。

继续阅读 `riscv_raise_exception()`，可以发现其主要工作是记录异常编号，并通过 `cpu_loop_exit_restore()` 退出当前 Translation Block，将控制流交还给 QEMU 的 CPU 异常处理流程。

随后，QEMU 调用 `riscv_cpu_do_interrupt()` 处理该异常。

![QEMU helper_raise_exception 命中及调用栈](images/05-qemu-ecall-raise-exception.png)

通过调用栈可以看到，异常辅助函数是在 `code_gen_buffer()` 中执行的，之后经过 `cpu_tb_exec()`、`cpu_loop_exec_tb()` 和 `cpu_exec()` 等函数进入 CPU 异常处理流程。这也体现了 QEMU TCG 动态翻译代码的执行过程。

在进入异常处理函数时，进一步检查 CPU 状态：

```gdb
p/x cs->exception_index
p/x ((RISCVCPU *)cs)->env.pc
p/x ((RISCVCPU *)cs)->env.priv
```

观察到：

```text
exception_index = 0x8
pc              = 0x800132
priv            = 0x0
```

说明当前异常来自用户态，发生位置正是之前观察到的 ECALL 指令。

![ECALL 异常发生时的 CPU 状态](images/06-qemu-ecall-exception-entry.png)

继续分析 `riscv_cpu_do_interrupt()`，其首先根据异常编号和当前特权级确定异常处理方式。

本次调试观察到：

```text
medeleg = 0xb109
stvec  = 0xffffffffc0200f0c
mstatus = 0x8000000000046002
```

进一步检查：

```gdb
p/x (((RISCVCPU *)cs)->env.medeleg >> 8) & 1
```

结果为：

```text
0x1
```

说明异常编号 8 对应的 User ECALL 已经被委托给 Supervisor Mode 处理。

因此，QEMU 根据 `stvec` 设置新的 PC，并更新相关状态寄存器：

- 将原来的特权级 U-mode 保存到 `mstatus.SPP`。
- 将原来的中断使能状态保存到 `SPIE`。
- 清除当前 `SIE`。
- 将当前异常编号写入 `scause`。
- 将发生异常的指令地址写入 `sepc`。
- 将 PC 设置为 `stvec` 指定的内核异常入口。
- 将当前特权级切换为 S-mode。

![QEMU 异常委托及 stvec 配置](images/07-qemu-ecall-delegation.png)

单步执行异常处理逻辑后，观察到：

```text
scause = 0x8
sepc   = 0x800132
pc     = 0xffffffffc0200f0c
priv   = 0x1
```

这表明 CPU 已经从用户态切换至内核态，并跳转到 uCore 的 Trap 入口。

![QEMU 完成 U-mode 到 S-mode 的切换](images/08-qemu-ecall-privilege-switch.png)

#### 5.1.4 uCore 内核系统调用处理

QEMU 完成异常分发和特权级切换后，开始执行 uCore 的异常处理入口。

本次系统调用的内核处理路径为：

```text
用户态 sys_putc()
    |
    v
ecall
    |
    v
QEMU 异常处理
    |
    v
uCore Trap 入口
    |
    v
trap()
    |
    v
trap_dispatch()
    |
    v
exception_handler()
    |
    v
syscall()
    |
    v
内核态 sys_putc()
    |
    v
cons_putc()
```

`exception_handler()` 识别出用户态 ECALL 后，先执行 `tf->epc += 4`，把 TrapFrame 中的返回地址移到下一条用户指令，再调用 `syscall()` 分发。

随后，系统调用分发表根据系统调用号找到对应的内核处理函数，最终执行内核态 `sys_putc()`，完成字符输出。

`sys_putc()` 返回后，分发器将系统调用返回值写入 `tf->gpr.a0`。异常返回时使用先前已保存的下一条指令地址。

因此，本次系统调用的返回地址由：

```text
0x800132
```

变为：

```text
0x800136
```

#### 5.1.5 QEMU 对 SRET 的处理及返回用户态

系统调用执行结束后，uCore 通过 SRET 指令从内核态返回用户态。

在宿主机 GDB 中设置断点：

```gdb
break helper_sret
continue
```

当执行到 SRET 时，QEMU 命中 `helper_sret()`。

其对应源码位于：

```text
target/riscv/op_helper.c
```

主要处理逻辑如下：

```c
target_ulong helper_sret(CPURISCVState *env,
                         target_ulong cpu_pc_deb)
{
    if (!(env->priv >= PRV_S)) {
        riscv_raise_exception(env, RISCV_EXCP_ILLEGAL_INST, GETPC());
    }

    target_ulong retpc = env->sepc;

    target_ulong mstatus = env->mstatus;
    target_ulong prev_priv = get_field(mstatus, MSTATUS_SPP);

    mstatus = set_field(mstatus, MSTATUS_SIE,
                        get_field(mstatus, MSTATUS_SPIE));
    mstatus = set_field(mstatus, MSTATUS_SPIE, 0);
    mstatus = set_field(mstatus, MSTATUS_SPP, PRV_U);

    riscv_cpu_set_mode(env, prev_priv);
    env->mstatus = mstatus;

    return retpc;
}
```

在函数入口处观察到：

```text
priv   = 0x1
pc     = 0xffffffffc0200fda
sepc   = 0x800136
scause = 0x8
mstatus = 0x8000000000046020
```

说明当前 CPU 仍处于 S-mode，正在执行内核中的 SRET 指令，并且已经准备好返回用户态的下一条指令。

![QEMU 命中 helper_sret 及其调用栈](images/09-qemu-sret-helper-entry.png)

继续执行到 `helper_sret()` 的返回位置，观察 CPU 状态：

```text
priv   = 0x0
mstatus = 0x8000000000046002
sepc   = 0x800136
```

其中，`priv = 0` 表示 CPU 已经恢复到 U-mode。

最后使用 GDB 的 `finish` 命令执行完 `helper_sret()`，观察到函数返回值为：

```text
8388918
```

转换为十六进制：

```text
0x800136
```

与之前保存的 `sepc` 完全一致，证明 QEMU 已经正确恢复用户态返回地址。

至此，完整观察到了系统调用从用户态进入内核态，并最终返回用户态的过程。

![SRET 完成特权级恢复并返回用户态](images/10-qemu-sret-return-to-user.png)

#### 5.1.6 QEMU TCG 指令翻译机制分析

通过本次调试还进一步了解了 QEMU 的 TCG（Tiny Code Generator）动态二进制翻译机制。

QEMU 并不是直接逐条解释执行所有 RISC-V 指令，而是通过 TCG 将 Guest 指令翻译为中间表示（TCG IR），再生成宿主机能够执行的机器代码，并以 Translation Block（TB）为单位执行。

结合本次调试，可以将其过程概括为：

```text
RISC-V Guest 指令
       |
       v
TCG 指令翻译
       |
       v
生成 TCG IR
       |
       v
生成宿主机机器代码
       |
       v
执行 Translation Block
       |
       v
调用对应的 QEMU 辅助函数
       |
       v
模拟 RISC-V 指令的执行效果
```


### 5.2 2号成员测试与验证

**负责人：张祎然（2412419）**

本次调试跟踪 `waitretry` 中第二次 `waitpid(3, &code)`，调用者是 PID 2。我选择这次调用，是为了同时观察系统调用返回值和写入用户内存的退出码。下面的地址均来自同一次调试。

#### 5.2.1 调试环境与断点选择

| 窗口 | 调试对象 | 本次使用的符号 |
|------|----------|----------------|
| 左侧，宿主 GDB 12.1 | 带调试符号的 x86-64 QEMU 4.1.1 进程 | `riscv_cpu_do_interrupt`、`helper_sret` |
| 右侧，RISC-V GDB 16.3.90.20250610-git | QEMU 模拟的 RISC-V CPU | `bin/kernel` 中的内核符号，以及 `obj/__user_waitretry.out` 中的 `waitpid`、`sys_wait` |

右侧连接 `127.0.0.1:1234` 后载入用户 ELF 符号。在 `waitpid` 入口按 PID 和写回指针筛选，跳过第一次使用 `0x7ff80000` 的调用。命中时，`pc = 0x800150`、`a0 = 3`、`a1 = 0x7fffffdc`。将 `a1` 记作 `$wait_store`，该地址中的 4 字节有符号整数初值为 0。

![图 B-8　右侧 GDB 命中第二次 waitpid，记录 PID 和退出码的存放地址](images/b-08-waitpid-entry.png)

#### 5.2.2 用户态参数与 ECALL

用户库的 `waitpid` 直接跳转到 `sys_wait`。在函数入口，`a0` 和 `a1` 是 C 函数的两个参数。执行到 `0x800108` 的 `ecall` 时，寄存器已经按本实验的系统调用约定重新排列。

| 寄存器 | `waitpid` 入口 | `ecall` 执行前 |
|--------|---------------|---------------|
| `a0` | `3`，目标子进程 PID | `3`，系统调用号 `SYS_wait` |
| `a1` | `0x7fffffdc`，退出码指针 | `3`，目标子进程 PID |
| `a2` | 此处不参与用户函数传参 | `0x7fffffdc`，退出码指针 |

本例中 PID 和系统调用号恰好都为 3。结合 `mv a2,a1`、`mv a1,a0` 和 `li a0,3` 的反汇编，才可以确定两个 3 各自的含义。

![图 B-9　右侧停在 ecall，a0、a1、a2 分别保存调用号、PID 和指针](images/b-09-waitpid-ecall.png)

#### 5.2.3 QEMU 从 U 态进入 S 态

右侧单步执行 `ecall` 后，左侧在 `riscv_cpu_do_interrupt` 命中条件断点。函数入口读到 `exception_index = 8`、`priv = 0`、`pc = 0x800108`。在左侧执行 `finish` 后，`priv = 1`、`scause = 8`、`sepc = 0x800108`，模拟 CPU 的 `pc` 变为 `0xffffffffc0200df8`，与此前读到的 `stvec` 一致。异常原因 8 对应来自用户态的环境调用，`sepc` 此时仍指向触发异常的指令。

![图 B-10　左侧记录 QEMU 交付异常前后的特权级、sepc 和入口 PC](images/b-10-waitpid-trap.png)

#### 5.2.4 内核写回退出码并回收子进程

观察内核时，在右侧命中 `do_wait(pid=3, code_store=0x7fffffdc)`。`current->pid = 2`，TrapFrame 中 `cause = 8`，`epc = 0x80010c`。与左侧处理异常时记录的 `sepc` 相比，内核已将返回位置推进 4 字节，跳过这条 `ecall`。

在右侧继续到 `copy_to_user`，`a1` 是目标用户地址，`a2` 是内核源地址，`a3 = 4` 是字节数。执行 `finish` 前后读取同一个目标地址，可以看到退出码写回前后的变化。

| 观察点 | 复制函数和源数据 | 用户目标地址 `0x7fffffdc` |
|--------|------------------|---------------------------|
| 进入 `copy_to_user` | 内核源地址 `0xffffffffc04d7e3c` 存着 `-66436` | `0` |
| `copy_to_user` 返回 | 返回 `1`，表示复制成功 | `-66436` |

复制刚完成时，`current->cptr` 仍指向 PID 3，状态为 `PROC_ZOMBIE`。继续执行 `do_wait` 中的回收代码后，该指针变为 `0x0`。在随后的 `__trapret` 断点，TrapFrame 中 `a0 = 0`。这个 0 表示系统调用成功，用户缓冲区里的 `-66436` 则是子进程的退出码。

我的两个观察点分别设在复制函数入口和返回处。下面这组命令均在**右侧 RISC-V GDB** 输入。`$wait_store` 在用户态 `waitpid` 入口保存，函数返回后仍可用它读取同一个用户地址。

```gdb
x/wd $a2
x/wd $wait_store
finish
p/d $a0
x/wd $wait_store
```

![图 B-11　右侧比较 copy_to_user 前后的 4 字节退出码](images/b-11-waitpid-copyout.png)

![图 B-12　右侧观察僵尸进程被摘链、TrapFrame 返回值和 sret 指令](images/b-12-waitpid-trapret.png)

#### 5.2.5 SRET 返回用户态与串口复核

右侧执行到 `__trapret` 的 `sret` 时，`a0 = 0`，`sp = 0x7fffffc0`。左侧在 `helper_sret` 入口读到 `priv = 1`、`SPP = 0` 和 `sepc = 0x80010c`。左侧执行 `finish` 后，`priv = 0`，宿主寄存器 `rax = 0x80010c`。此时左侧 GDB 所在的 `code_gen_buffer()` 是 QEMU 执行翻译后宿主指令的位置。继续运行左侧，右侧便命中用户地址 `0x80010c`，当前指令是 `sext.w a0,a0`，正好位于 `ecall` 之后。

![图 B-13　左侧从 helper_sret 返回，右侧命中用户指令并读回退出码](images/b-13-waitpid-user-return.png)

最后让右侧继续到 `kmonitor`，读取同一调试会话的串口日志。PID 3 的三次等待依次返回 `-6`、`0`、`-2`，第二次的 `code = -66436`。日志末尾的 `waitretry pass.` 与 `init check memory pass.` 对应前面逐步观察到的重试、回收与内存检查。

![图 B-14　右侧到达 kmonitor 后核对本次调试的串口输出](images/b-14-waitpid-serial.png)

### 5.3 3号成员 GDB 调试：fork 系统调用

**负责人：张旗庭（2413788）**

#### 5.3.1 调试环境与双 GDB 配置

本次实验选择 `cowtest` 用户程序作为调试对象，重点观察 `fork()` 系统调用从用户态进入内核态的过程，以及进程复制和 COW 相关功能的执行情况。

实验采用双 GDB 调试方式，分别从 uCore 操作系统和 QEMU 模拟器两个层面观察系统调用的执行过程。

本次调试共使用三个终端：

| 终端 | 功能 |
| --- | --- |
| 终端一 | 运行 QEMU，显示 uCore 系统运行日志 |
| 终端二 | 使用 RISC-V GDB 调试 uCore 内核及用户程序 |
| 终端三 | 使用宿主机 GDB 调试 QEMU 源码 |

首先在项目的 `code` 目录下构建 COW 测试程序，并启动 QEMU 调试环境：

```bash
make build-cowtest
make debug
```

在终端二中启动 RISC-V GDB：

```bash
make gdb
```

由于用户程序的调试符号没有直接包含在内核符号表中，还需要加载 `cowtest` 对应的符号文件：

```gdb
add-symbol-file obj/__user_cowtest.out
```

随后在终端三中，使用宿主机 GDB 附加到正在运行的 QEMU 进程。本次调试中 QEMU 的进程号为 3754：

```bash
sudo gdb -q /mnt/d/WSL/OS/QEMU/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64 -p 3754
```

至此，建立了同时观察客体 RISC-V 指令执行和宿主机 QEMU 源码执行的调试环境。

#### 5.3.2 用户态 fork 调用与 ECALL 指令定位

首先在终端二的 RISC-V GDB 中对 `fork()` 设置断点，并继续执行用户程序：

```gdb
break fork
continue
```

程序成功命中位于 `user/libs/ulib.c` 第 15 行的断点，函数入口地址为 `0x80013e`。
通过 `step` 命令单步进入 `sys_fork()`，并使用 `list` 查看相关源码。

继续单步进入用户态 `syscall()` 函数，可以看到该函数将系统调用编号绑定到 `a0` 寄存器，将五个参数分别绑定到 `a1` 至 `a5` 寄存器，随后通过内联汇编执行 `ecall` 指令。

为了准确观察用户态进入内核态的位置，执行以下命令：

```gdb
disassemble /m syscall
```

通过混合源码与汇编指令的反汇编结果，可以看到程序首先通过 `li` 指令设置系统调用编号和各个参数寄存器，随后执行 ECALL 指令。

<p align="center">
<img src="images/member3/sys_fork() 的反汇编结果.png" alt="sys_fork() 的反汇编结果" width="500">
</p>

本次调试中定位到的关键指令地址如下：

| 调试对象 | 地址 |
| --- | --- |
| `fork()` 函数入口 | `0x80013e` |
| `sys_fork()` 函数入口 | `0x8000ea` |
| ECALL 指令 | `0x8000f6` |
| ECALL 的下一条指令 | `0x8000fa` |

为了在系统调用真正发生之前观察处理器状态，在 ECALL 指令地址处设置断点：

```gdb
break *0x8000f6
continue
x/3i $pc
info registers a0 a1 a2 a3 a4 a5 pc
```
<p align="center">
<img src="images/member3/命中 ECALL 断点并查看寄存器.png" alt="命中 ECALL 断点并查看寄存器" width="700">
</p>

程序成功停在 ECALL 指令处，此时寄存器数值如下：

| 寄存器 | 数值 | 含义 |
| --- | --- | --- |
| `a0` | `0x2` | 系统调用编号 SYS_fork |
| `a1`～`a5` | `0x0` | fork 不需要额外参数 |
| `pc` | `0x8000f6` | 当前 ECALL 指令地址 |

同时，通过 `x/3i $pc` 可以观察到当前指令及后续两条指令：

```text
0x8000f6: ecall
0x8000fa: sext.w a0,a0
0x8000fc: ret
```

上述结果验证了用户态 fork 系统调用的参数传递方式，并准确定位了即将触发异常的 ECALL 指令。此时 ECALL 尚未执行，为后续使用宿主机 GDB 观察 QEMU 对该指令的 TCG 翻译和异常处理过程做好了准备。

#### 5.3.3 QEMU 中 ECALL 指令的翻译与异常处理

**（1）ECALL 指令的 TCG 翻译**

在宿主机 GDB 中对 `trans_ecall()` 设置断点，该函数位于 QEMU 源码的：

`target/riscv/insn_trans/trans_privileged.inc.c`

当客体执行到 ECALL 指令时，宿主机 GDB 成功命中断点。通过查看函数源码和调用栈，可以观察到 QEMU 对该指令的解码与翻译过程。

`trans_ecall()` 的主要处理逻辑如下：

```c
generate_exception(ctx, RISCV_EXCP_U_ECALL);
exit_tb(ctx);
ctx->base.is_jmp = DISAS_NORETURN;
```

该函数生成与环境调用异常相关的中间代码，并结束当前翻译块，后续异常处理过程将根据客体 CPU 的实际状态进行处理。

通过 GDB 的 `bt` 命令观察调用栈，得到主要翻译路径如下：

```text
tb_gen_code()
    → gen_intermediate_code()
    → translator_loop()
    → riscv_tr_translate_insn()
    → decode_opc()
    → decode_insn32()
    → trans_ecall()
```

调试中还观察到 ECALL 的机器指令编码为 `0x73`，对应十进制数 115。

<p align="center">
<img src="images/member3/命中 trans_ecall() 的断点及 bt 调用栈.png" alt="终端三命中 trans_ecall() 的断点及 bt 调用栈" width="1000">
</p>


这说明 QEMU 并不是直接在宿主机上执行 RISC-V 的 ECALL 指令，而是通过 TCG 对客体指令进行翻译，生成相应的异常处理逻辑。

**（2）ECALL 异常的实际处理**

随后在 QEMU 的 `riscv_cpu_do_interrupt()` 函数中继续进行调试。

文件路径：`target/riscv/cpu_helper.c`

通过检查 CPU 状态及相关 CSR，观察到异常处理前后的变化如下：

| 观察对象 | 调试结果 |
| --- | --- |
| 异常编号 `exception_index` | 8 |
| 异常发生前的特权级 | U Mode（0） |
| `medeleg` | `0xb109` |
| `stvec` | `0xffffffffc0200f5c` |
| 异常处理后的特权级 | S Mode（1） |
| `scause` | 8 |
| `sepc` | `0x8000f6` |
| 异常处理后的 PC | `0xffffffffc0200f5c` |

<p align="center">
<img src="images/member3/异常编号是8.png" alt="异常编号是8" width="300">
</p>

<p align="center">
<img src="images/member3/异常发生前.png" alt="异常发生前" width="300">
</p>

<p align="center">
<img src="images/member3/异常处理后.png" alt="异常处理后" width="700">
</p>

其中，异常编号 8 表示来自用户态的环境调用异常。由于 `medeleg` 中对应的第 8 位已经设置，该异常被委托给 S Mode 处理。

QEMU 将异常发生时的指令地址保存到 `sepc` 中，并将 PC 设置为 `stvec` 指定的异常入口地址，同时将客体 CPU 的特权级由 U Mode 切换为 S Mode。

由此观察到了 ECALL 从指令翻译到实际异常处理的过程。

#### 5.3.4 uCore 异常入口与系统调用分发

完成 QEMU 层面的异常处理观察后，继续使用 RISC-V GDB 跟踪 uCore 内核中的执行过程。

**（1）异常入口与 TrapFrame 保存**

相关文件：`code/kern/trap/trapentry.S`

进入异常入口 `__alltraps` 后，内核通过 `SAVE_ALL` 保存用户程序的通用寄存器及相关 CSR，并构造 TrapFrame，随后调用 `trap()`。

本次调试中观察到的 TrapFrame 相关信息如下：

| 观察对象 | 调试结果 |
| --- | --- |
| TrapFrame 地址 | `0xffffffffc04c5ee0` |
| `cause` | 8 |
| `epc` | `0x8000f6` |
| `gpr.a0` | 2 |
| 用户栈指针 | `0x7fffffc0` |
| 当前进程 PID | 2 |
| 当前进程名称 | `cowtest` |

<p align="center">
<img src="images/member3/tf地址.png" alt="tf地址" width="500">
</p>

<p align="center">
<img src="images/member3/tf里的值.png" alt="tf里的值" width="800">
</p>

上述结果与用户态执行 ECALL 前的寄存器状态相对应，说明用户程序的执行上下文已经被保存到内核栈中。

**（2）系统调用识别与分发**

相关文件：

- `code/kern/trap/trap.c`
- `code/kern/syscall/syscall.c`

在 `exception_handler()` 中，内核根据异常编号识别出用户态 ECALL，并执行以下操作：

```c
tf->epc += 4;
syscall();
```

由于 ECALL 指令长度为 4 字节，将 `epc` 增加 4 可以保证系统调用结束后从下一条指令继续执行，而不是再次执行 ECALL。

进入 `syscall()` 后，内核读取 TrapFrame 中保存的系统调用编号 2，并通过系统调用表找到对应的 `sys_fork()`。

`sys_fork()` 最终调用：

```c
return do_fork(0, current->tf->gpr.sp, current->tf);
```

至此，完成了用户态 fork 请求向内核进程管理函数的传递。

#### 5.3.5 do_fork() 与用户地址空间复制过程

文件路径：`code/kern/process/proc.c`

进入 `do_fork()` 后，通过检查函数参数和调用栈，进一步观察用户进程复制过程。

本次调试中观察到：

```text
clone_flags = 0
stack = 2147483584
tf = 0xffffffffc04c5ee0
```

其中，`clone_flags = 0` 表示本次为普通 fork，而不是通过 `CLONE_VM` 共享整个地址空间。

<p align="center">
<img src="images/member3/dofork和tf.png" alt="dofork和tf" width="700">
</p>


随后观察 `alloc_proc()` 创建新的进程控制块。新进程在初始化时尚未获得正式 PID，处于 `PROC_UNINIT` 状态。

继续进入 `copy_mm()`，跟踪用户地址空间复制过程，并在 `copy_range()` 中设置断点。

本次命中 `copy_range()` 时观察到的参数如下：

| 参数 | 调试结果 |
| --- | --- |
| `to` | `0xffffffffc04d3000` |
| `from` | `0xffffffffc04c6000` |
| `start` | `0x7ff00000` |
| `end` | `0x80000000` |
| `share` | 1 |

<p align="center">
<img src="images/member3/copyrange.png" alt="copyrange" width="700">
</p>

其中，源页表和目标页表地址不同，说明普通 fork 为子进程建立了独立的页表。`share = 1` 则说明当前执行进入了 COW 页面共享路径，而不是普通物理页面立即复制路径。

这一调试结果与本人在模块三和 Challenge 中实现的代码逻辑相对应。

#### 5.3.6 子进程创建结果与返回值验证

继续执行 `do_fork()`，在子进程完成 PID 分配及唤醒操作后，检查新建进程的相关信息。

本次调试结果如下：

| 观察对象 | 调试结果 |
| --- | --- |
| 父进程 PID | 2 |
| 子进程 PID | 3 |
| 子进程状态 | `PROC_RUNNABLE` |
| 子进程 TrapFrame 中的 `a0` | 0 |

<p align="center">
<img src="images/member3/dofork.png" alt="dofork" width="500">
</p>

子进程获得了独立的 PID，并进入可运行状态，说明进程创建及登记过程已经完成。

在 fork 的返回值设计中，父进程通过 `do_fork()` 获得子进程的 PID，而子进程的返回值由 `copy_thread()` 将其 TrapFrame 中的 `a0` 设置为 0。

本次实际观察到了子进程 TrapFrame 中的 `a0 = 0`，与 fork 的父子进程返回值设计相符。

#### 5.3.7 COW 写缺页异常验证

为了进一步检查 fork 阶段的 COW 页面共享是否能够与缺页异常处理模块正常配合，在 RISC-V GDB 中继续设置 `do_pgfault()` 断点。

文件路径：`code/kern/mm/vmm.c`

程序继续执行后，成功命中 `do_pgfault()`，观察到：

```text
error_code = 15
addr = 0x801000
```

其中，异常编号 15 对应 RISC-V 的 Store Page Fault，即写操作引发的页面异常。

<p align="center">
<img src="images/member3/pgfault.png" alt="pgfault" width="700">
</p>

随后使用 `finish` 命令执行至该函数返回，观察到返回值为 0，说明本次缺页异常处理成功。

<p align="center">
<img src="images/member3/finish返回0.png" alt="finish返回0" width="800">
</p>


此外，在独立运行的 `cowtest` 功能测试中，观察到了以下结果：

```text
Child: global=300, stack=400
Parent: global=100, stack=200
cowtest pass!
all user-mode processes have quit.
init check memory pass.
```

测试结果表明，子进程对全局变量和栈变量的修改没有影响父进程，并且系统最终通过了内存资源回收检查。

结合 `copy_range()` 中的共享模式参数和 `do_pgfault()` 的执行结果，可以验证 fork 阶段的 COW 页面共享与后续写缺页处理能够正常协作。

#### 5.3.8 SRET 返回机制与 TCG 原理分析

**（1）SRET 与用户态恢复机制**

根据 `code/kern/trap/trapentry.S` 中的异常返回代码，系统调用处理完成后，内核通过 `RESTORE_ALL` 恢复 TrapFrame 中保存的寄存器和相关 CSR，随后执行 `sret` 指令。

SRET 根据 `sstatus` 中的 SPP 等状态位恢复相应的特权级，并将 `sepc` 中保存的地址作为返回后的执行地址。

对于正常返回原用户进程的 fork 系统调用路径，由于异常处理阶段已经将 `epc` 增加 4，因此返回后可以从 ECALL 的下一条指令继续执行。

**（2）TCG 指令翻译与 Lab2 地址转换的区别**

在 Lab2 中，双 GDB 调试主要用于观察 QEMU 如何模拟 RISC-V 的虚拟地址转换过程，包括页表遍历、物理地址计算以及软件 TLB 填充。

本次实验则通过 `trans_ecall()` 等函数观察 QEMU 如何对客体 RISC-V 指令进行解码和动态翻译，并进一步观察翻译后的异常处理过程。

两者的主要区别如下：

| 对比内容 | Lab2 地址转换 | Lab5 TCG 指令翻译 |
| --- | --- | --- |
| 处理对象 | 客体虚拟地址 | 客体机器指令 |
| 主要目标 | 获得物理地址及访问权限 | 生成宿主机可执行的代码 |
| 相关缓存 | 软件 TLB | Translation Block（TB） |
| 本次关注点 | 页表遍历与地址映射 | ECALL 翻译与异常处理 |

软件 TLB 用于减少重复的地址转换操作，而 TB 用于缓存已经翻译的代码。两者作用不同，但共同支持 QEMU 对客体处理器的模拟执行。

### 5.4 合版测试结果

2026 年 12 月 4 日，使用成员 B 的 WSL 工具链和 QEMU 4.1.1 对合版重新评分。原版 `make grade` 共运行 13 项，每项的 `check result` 和 `check output` 均为 `OK`，总分为 **130/130**。评分在独立临时目录中完成。

![图 5.4-1　合版官方评分的 13 项检查与总分](images/lab5-grade.png)

**逐项运行结果**

在同一份合版源码上依次选择下表的用户程序，分别构建并启动 QEMU。六次串口输出均在程序通过后打印 `init check memory pass.`。

| 用户程序与源码 | 本轮实际观察 | 结果 |
|---|---|---|
| [`hello`](../code/user/hello.c) | 用户进程打印 `I am process 2.` 和 `hello pass.`。 | 通过 |
| [`exit`](../code/user/exit.c) | 父进程打印 `waitpid 3 ok.` 和 `exit pass.`。 | 通过 |
| [`cowtest`](../code/user/cowtest.c) | 子进程写出全局量 300、栈变量 400，父进程仍读到 100、200，最后打印 `cowtest pass!`。 | 通过 |
| [`waitretry`](../code/user/waitretry.c) | 对 PID 3 三次等待依次返回 `-6`、`0`、`-2`。第二次读到退出码 `-66436`，最后打印 `waitretry pass.`。 | 通过 |
| [`cowsingle`](../code/user/cowsingle.c) | 写入后值由 100 变成 200，权限由 `ur--` 变成 `urw-`，物理页地址始终为 `0x804da000`。 | 通过 |
| [`cowwait`](../code/user/cowwait.c) | 两方起初共享 `0x804da000`。写回后等待者映射到 `0x804ea000`，读到 `-66436`，原页持有者仍读到 100。 | 通过 |

4.5.2 节的截图记录了较早一次运行的物理地址。判断是否复制，要对照同一次运行中写入前后的页号、权限和读数。

**复现方法**

在 WSL 中进入仓库的 `code/` 目录，将 `riscv64-unknown-elf-*` 和 `qemu-system-riscv64` 所在目录加入 `PATH`。完整评分使用 `make grade`。单独验证时先选择程序，再启动模拟器。下面以 `waitretry` 为例。

```bash
make build-waitretry
make qemu
```

复现另外两项补充测试时，构建目标分别为 `build-cowsingle` 和 `build-cowwait`，启动命令相同。看到通过标志和内存检查结果后，在 QEMU 终端按 `Ctrl+A`，松开后按 `X` 退出。

---

## 六、实验总结与收获

### 6.1 对操作系统的理解

#### 1号成员：张懿鸾（2413669）

通过本次实验，我对用户态与内核态之间的切换、系统调用机制、进程调度以及虚拟内存管理有了更加深入的理解。主要知识点总结如下：

**（1）进程调度与主动让出 CPU**

进程调度负责决定哪个就绪进程获得 CPU 使用权，以实现多个进程之间的交替执行。通过 `do_yield()` 设置 `need_resched` 标志，在 Trap 返回路径中检查该标志，并在需要时调用 `schedule()`。

实验实现了进程主动让出 CPU 的基本机制，但没有深入实现和比较时间片轮转、优先级调度等复杂调度算法。

**（2）虚拟内存与写时复制（COW）**

虚拟内存通过页表建立虚拟地址与物理地址之间的映射；写时复制则通过共享只读页面，将实际的页面复制推迟到发生写操作时，从而减少不必要的内存复制。在 `fork()` 创建子进程时共享父进程的页面，通过修改页表权限和设置 COW 标记，在发生写缺页异常时由内核完成页面复制或恢复写权限。


**此外，OS 原理中一些重要但本次实验没有深入涉及的知识点包括：**

1. **进程同步与互斥：** 多个进程或线程并发访问共享资源时，需要通过锁、信号量等机制避免数据竞争。
2. **死锁：** 多个进程因竞争资源而相互等待，导致无法继续执行，需要通过预防、避免、检测和解除等机制处理。
3. **文件系统：** 负责文件的组织、存储、目录管理和访问控制，本实验尚未实现完整的文件系统，用户程序主要通过预先链接进内核的方式加载。
4. **I/O 设备管理：** 操作系统通过设备驱动、中断和缓冲等机制管理外部设备，本实验没有深入涉及复杂的设备管理。
5. **页面置换与交换机制：** 当物理内存不足时，操作系统需要通过页面置换算法和交换空间管理内存，本实验主要关注页表映射及 COW，没有实现完整的虚拟内存换页机制。

#### 2号成员：张祎然 2412419

**第一个用户进程的启动过程。** `hello` 中两条带 PID 的输出，让我把创建进程和开始执行用户程序这两个阶段区分开来。PID 2 最初以内核线程的形式运行，准备好页表和用户栈后，再通过 `sret` 跳转到 ELF 入口，开始使用用户 `sp` 执行程序。`exit` 第一次运行失败时，问题出在用户栈指针的传递上。这说明进程即使已经被调度，也可能在第一次写栈时出错。

**退出与回收的顺序。** 调试时，我看到 PID 3 先进入 `PROC_ZOMBIE`，随后 `copy_to_user` 将 `-66436` 写入父进程的变量，最后才从进程链表中移除子进程。退出码写回失败后，子进程仍然保留，父进程可以再次等待；成功回收后，再等待同一个 PID 就会失败。`waitpid` 的返回值和子进程退出码分别通过寄存器和用户内存交给父进程，调试时需要分开查看。

**COW 的验证还需要检查页表。** `cowtest` 中父子进程的变量互不影响，但仅凭这一点，无法判断页面是在 `fork` 时复制，还是在首次写入时复制。继续对照 `cowsingle` 和 `cowwait` 的物理页号，才分别确认了原页恢复写权限和写入方映射到新页这两种情况。内核写回退出码时也需要先检查并处理 COW，避免改动其他进程仍在共享的页面。

#### 3号成员：张旗庭 2413788

通过本次实验，我对操作系统中进程的创建、复制、执行和退出过程有了更加完整的认识，进一步理解了进程控制块、虚拟地址空间和页表之间的关系。通过实现 COW 机制，我认识到操作系统不仅需要保证进程之间的资源隔离，还需要通过合理的资源共享和延迟复制策略，提高内存利用效率。

通过 GDB 调试 fork 系统调用，我更加深入地理解了用户态与内核态的切换、系统调用参数传递、异常处理以及执行上下文的保存与恢复机制。

本次实验仍有一些尚未深入涉及的知识点，例如实际操作系统中基于文件系统的用户程序加载、请求分页与页面置换机制、多核环境下的进程同步与调度，以及更加复杂的进程间通信机制。此外，本次 COW 实现相对简单，实际操作系统还需要考虑并发访问和更复杂的页面共享与回收问题，这些都是后续值得进一步学习的内容。

### 6.2 AI 协作开发的经验

#### 1号成员：张懿鸾（2413669）

本次实验使用 AI 编程工具辅助代码分析、功能实现和问题排查，主要收获如下：

1. **明确任务边界：** 在开始实现前，先梳理实验要求、历史代码和当前代码结构，将整体任务拆分为相对独立的功能模块，明确每个模块需要修改的文件、函数及其与其他模块的关系，能够有效减少重复修改和模块间冲突。

2. **提供充分的上下文：** 使用 AI 编程工具时，不能只给出简单的功能要求，还需要提供相关代码、数据结构、接口定义和实验要求，使 AI 能够结合现有项目实现功能，而不是生成与项目不兼容的代码。

3. **采用迭代式开发：** 不应一次性要求 AI 完成整个模块，而应按照功能拆分任务，逐步实现并检查代码。遇到问题时，通过提供具体的错误信息和运行结果，让 AI 协助定位问题并进行针对性修改。

4. **重视人工审查与测试：** AI 生成的代码不一定完全正确，需要结合操作系统原理检查实现逻辑，并通过编译、运行、测试和 GDB 调试验证实际效果。尤其需要关注异常处理、内存管理和资源释放等容易出现隐蔽错误的部分。

通过本次实验，我认识到 AI 编程工具能够提高代码分析和开发效率，但不能代替开发者对系统原理和代码逻辑的理解。合理拆分任务、提供准确上下文，并对 AI 生成的代码进行人工审查和实际验证，才是有效开展 AI 协作开发的关键。

#### 2号成员：张祎然 2412419

我主要用 AI 辅助分析代码和定位问题，并结合 `hello`、`exit`、`cowtest`、`waitretry` 的运行结果检查各部分是否符合预期。例如，`hello` 已经通过，`exit` 却在子进程第一次使用栈时出错。我把故障地址、保存的 `sp` 和 `copy_thread()` 对零参数的处理一起提供给 AI，检查用户栈指针是怎样传入子进程的，将排查范围缩小到接口传参。调整接口后，再运行同一个 `exit`，才看到 `waitpid 3 ok.`。

双 GDB 调试时，我让 AI 在说明操作步骤时写清楚命令应在哪个窗口输入，以及断点命中后需要检查的值。左侧看 QEMU 的 `priv` 和 `sepc`，右侧看用户 `pc`、`a0` 和 `$wait_store`。源码停在 `return 0` 附近时，寄存器中可能还是中间值，不能直接当作最终返回值。因此，我继续检查 `__trapret` 中保存的 `a0` 和返回用户态后的实际数值，再对照串口中的三次等待结果。

#### 3号成员：张旗庭 2413788

本次实验主要使用 ChatGPT 和 Codex 进行辅助开发。其中，Codex 在项目源码查找、函数调用关系分析和代码实现方面提供了很大的帮助，能够快速定位相关文件和函数，降低阅读大型项目源码的难度，提高开发效率。但 AI 生成代码并不意味着开发者已经掌握了相关知识，仍然需要主动阅读和理解代码，明确每个函数的作用及其实现原理，避免过度依赖 AI。

在问题排查方面，Codex 也表现出了较高的效率。例如，在团队代码整合后的测试过程中，能够结合测试日志和项目源码快速定位可能存在问题的函数，分析错误产生的原因并提出修改方案，减少了人工逐步排查所需的时间。

通过本次实验，我认识到 AI 更适合作为辅助开发和问题分析的工具，而代码的理解、实现方案的判断以及最终结果的验证，仍然需要开发者主动参与。