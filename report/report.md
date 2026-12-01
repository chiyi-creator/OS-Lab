# 操作系统实验报告

## 实验基本信息

| 项目 | 内容 |
|------|------|
| **实验名称** | 操作系统实验五：用户程序 |
| **小组成员** | 2413669-张懿鸾（A）、2412419—张祎然（）、2413788-张旗庭|
| **完成日期** | 2026-11- |

### 小组分工

| 成员 | 负责的练习/模块 | 实际完成情况 |
|------|----------------|--------------|
| 2413669-张懿鸾（A） | 历史代码迁移与整合；模块一：用户态系统调用功能；模块四：`do_yield()`；Challenge：COW 缺页异常入口接入、用户态 COW 测试程序及状态转换设计；GDB：`getpid` 或 `putc` 系统调用调试 | 完成 Lab2、Lab3、Lab4 历史代码迁移；实现系统调用分发及相关系统调用适配函数，包括 `sys_getpid()`、`sys_putc()`、`sys_fork()`、`sys_wait()`、`sys_exec()`、`sys_exit()`、`sys_yield()`、`sys_kill()`、`sys_pgdir()`；完成 `do_yield()`、Store Page Fault 异常入口接入及 `cowtest.c` 编写，负责 COW 状态转换设计与报告整理 |
| 2412419-张祎然（B） | 模块二：创建并加载第一个用户进程；模块四：`do_exit()`；Challenge：COW 缺页处理逻辑；GDB：`waitpid` 系统调用调试 | 负责第一个用户进程的创建与加载、进程退出及等待机制、COW 缺页处理与页面复制等功能的实现和测试 |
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

| 项目 | 版本或配置 |
|------|------------|
| 操作系统/WSL 环境 | Windows + WSL2，Ubuntu 24.04.5 LTS |
| RISC-V 交叉编译器 | `riscv64-unknown-elf-gcc` 13.2.0 |
| 常规 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1-install/bin/qemu-system-riscv64` |
| 带调试信息的 QEMU | QEMU 4.1.1，路径：`/home/win/opt/qemu-4.1.1/riscv64-softmmu/qemu-system-riscv64`；已确认包含 `.debug_info` 等调试信息，且未剥离符号 |
| 普通 GDB | GNU GDB 15.1，x86-64 宿主机调试器，用于附加并调试 QEMU 进程 |
| RISC-V GDB | `riscv64-unknown-elf-gdb` 15.1；通过 QEMU GDB stub 调试模拟 RISC-V CPU，目标架构设置为 `riscv:rv64` |
| 其他工具 | GNU Make 4.3、Git 2.43.0、RISC-V GNU Binutils 2.42、QEMU 源码及 GDB 调试工具 |

### 2.2 AI 工具使用情况

| 成员 | AI 编程工具/使用入口 | 底层模型及版本 | 主要用途 |
|------|--------------------|----------------|----------|
| 2413669-张懿鸾 | Codex（VS Code）+ ChatGPT | Codex 使用 DeepSeek 后端（DeepSeek-Flash） | 辅助完成 Lab2、Lab3、Lab4 历史代码迁移与整合；借助 Codex Agent 实现系统调用分发、进程管理系统调用适配、页表信息输出及主动让出 CPU 等功能。 |
| 学号2-姓名2 | [待填写] | [待填写] | [待填写] |
| 学号3-姓名3 | [待填写] | [待填写] | [待填写] |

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

在基础进程复制功能之上，进一步实现 COW 机制。普通进程复制需要复制父进程的页面，而 COW 允许父子进程暂时共享同一物理页面，并将共享页面设置为只读。当任一进程尝试写入共享页面时，CPU 会触发 Page Fault，内核通过缺页异常处理机制分配新的物理页面、复制原页面内容并更新页表映射，使写入进程获得独立的可写页面。

这一扩展功能能够减少进程复制时不必要的内存开销，同时加深对页表权限、缺页异常、页面引用计数和进程地址空间隔离的理解。按照指导书要求，还需要设计相应测试用例、整理 COW 状态转换过程，并分析 Dirty COW 类错误及其修复方法。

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

此外，还需要完善用户态系统调用封装，保证系统调用编号、参数传递方式和返回值约定与内核端保持一致。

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

由于当时用户程序加载及完整用户态运行链路尚未完成，尚未进行真实 U Mode 下的动态系统调用测试。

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

由于当时其他成员负责的 `do_wait()`、`do_execve()`、`do_kill()` 等底层依赖尚未全部完成，且 `do_exit()` 仍处于未完成状态，因此本轮没有进行完整链接和 QEMU 动态测试。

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

由于进程管理层仍有未完成的底层依赖，本轮尚未完成完整链接及 QEMU 运行验证。

**关键改进点总结：**

1. 完善 Sv39 规范虚拟地址处理。
2. 增加页表物理地址合法性检查。
3. 正确区分叶子页表项和非叶子页表项。
4. 增加页表映射权限和不同页大小的输出。


### 4.2 功能模块二：创建加载第一个用户进程功能
**负责人：** 
### 4.3 功能模块三：复制用户进程功能
**负责人：** 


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

本轮完成了静态代码审查，但尚未单独进行编译和 QEMU 动态运行验证，后续需要结合完整进程调度功能进行联调。

**关键改进点总结：**

1. 明确了 `need_resched` 在主动让出 CPU 过程中的作用。
2. 将调度请求与实际调度执行分离。
3. 复用了 `trap()` 中已有的调度触发机制，避免重复实现调度逻辑。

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
        panic("store page fault handling failed");
    }
    return;
```

具体处理过程如下：

- 首先通过 `trap_in_kernel(tf)` 判断异常是否发生在内核态。对于内核态写缺页异常，当前实现将其作为未处理异常进行报错。
- 检查 `current` 和 `current->mm` 是否有效，确保当前进程具有合法的用户地址空间。
- 调用 `do_pgfault()`，将当前进程的地址空间、异常原因和缺页虚拟地址传递给虚拟内存管理模块。
- 如果缺页处理失败，则输出错误地址及 TrapFrame 信息，并触发内核异常处理。

其中，`tf->cause` 表示异常原因，`tf->tval` 保存触发缺页异常的虚拟地址。

 写缺页异常处理成功后，原来的写指令仍然需要重新执行。只有在页面映射和权限修复完成后，CPU 才能重新执行该指令，所以此处保存`tf->epc`，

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

如果另一个进程之后也尝试修改原共享页面，此时原页面引用计数可能已经下降到 1，内核便可以直接恢复其写权限，而不必再次复制页面。

整体状态转换如下：

```mermaid
flowchart TD
    A["fork 前：父进程独占可写页面<br/>PTE_W = 1，PTE_COW = 0<br/>引用计数 = 1"]
    B["fork：父子进程共享物理页面<br/>双方取消 PTE_W，设置 PTE_COW<br/>引用计数 = 2"]
    C["父进程或子进程尝试写入"]
    D["触发 Store Page Fault"]
    E["exception_handler()<br/>调用 do_pgfault()"]
    F{"原页面引用计数"}
    G["分配新物理页面<br/>复制原页面内容<br/>更新当前进程页表映射"]
    H["复用原物理页面<br/>恢复 PTE_W，清除 PTE_COW"]
    I["恢复写权限<br/>更新映射并刷新 TLB"]
    J["返回并重新执行原写指令"]
    K["另一个进程仍然共享原页面<br/>其后续写入继续触发缺页处理"]
    L["父子进程拥有独立可写页面"]

    A --> B --> C --> D --> E --> F
    F -->|"引用计数 > 1"| G
    F -->|"引用计数 = 1"| H
    G --> I
    H --> I
    I --> J
    J --> K
    K -->|"另一个进程写入并完成处理"| L
    J --> L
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

**负责人：成员 B**

#### 4.5.3 fork 阶段的 COW 页面共享与权限设置

**负责人：成员 C**

## 五、GDB 调试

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

在 uCore 的系统调用处理过程中，`exception_handler()` 根据异常类型识别用户态系统调用，并调用 `syscall()` 进行分发。

随后，系统调用分发表根据系统调用号找到对应的内核处理函数，最终执行内核态 `sys_putc()`，完成字符输出。

同时，系统调用处理结束后，uCore 将保存的异常返回地址 `tf->epc` 增加 4，使其指向 ECALL 后面的下一条用户指令。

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

### 5.3 3号成员测试与验证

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

#### 3号成员：张旗庭 2413788

### 6.2 AI 协作开发的经验

#### 1号成员：张懿鸾（2413669）

本次实验使用 AI 编程工具辅助代码分析、功能实现和问题排查，主要收获如下：

1. **明确任务边界：** 在开始实现前，先梳理实验要求、历史代码和当前代码结构，将整体任务拆分为相对独立的功能模块，明确每个模块需要修改的文件、函数及其与其他模块的关系，能够有效减少重复修改和模块间冲突。

2. **提供充分的上下文：** 使用 AI 编程工具时，不能只给出简单的功能要求，还需要提供相关代码、数据结构、接口定义和实验要求，使 AI 能够结合现有项目实现功能，而不是生成与项目不兼容的代码。

3. **采用迭代式开发：** 不应一次性要求 AI 完成整个模块，而应按照功能拆分任务，逐步实现并检查代码。遇到问题时，通过提供具体的错误信息和运行结果，让 AI 协助定位问题并进行针对性修改。

4. **重视人工审查与测试：** AI 生成的代码不一定完全正确，需要结合操作系统原理检查实现逻辑，并通过编译、运行、测试和 GDB 调试验证实际效果。尤其需要关注异常处理、内存管理和资源释放等容易出现隐蔽错误的部分。

通过本次实验，我认识到 AI 编程工具能够提高代码分析和开发效率，但不能代替开发者对系统原理和代码逻辑的理解。合理拆分任务、提供准确上下文，并对 AI 生成的代码进行人工审查和实际验证，才是有效开展 AI 协作开发的关键。

#### 2号成员：张祎然 2412419

#### 3号成员：张旗庭 2413788
