# Lab7 Challenge 1：同步异常探测

## 1. 实验目标

本实现为内核同步测试增加一个独立的观察层，用于发现三类异常：

1. 受监控互斥资源上的循环等待。
2. 同一线程未退出临界区便再次进入。
3. 不同线程的临界区执行区间发生重叠。

探测器不替代真实同步机制。真正的互斥仍由调用者使用信号量或
`tracked_mutex_t` 保证；探测器只记录实际状态并在发现异常时进入交互式
内核 monitor。

本实现的目标是**探测**死锁，而不是解除死锁。进入 monitor 时会保留当时的
资源持有关系、等待队列和活动临界区状态，以便后续调试。

## 2. 受监控互斥锁

`tracked_mutex_t` 定义在 `code/kern/sync/sync_probe.h`：

```c
typedef struct tracked_mutex {
    const char *name;
    struct proc_struct *owner;
    wait_queue_t wait_queue;
    unsigned int id;
    int registered;
} tracked_mutex_t;
```

每个资源拥有独立名称、注册 ID、当前 owner 和真实等待队列。探测器使用
16 项固定注册表管理显式注册的资源。`tracked_mutex_t` 不是通用计数信号量：
它只表达一个明确的独占 owner，因此可以准确建立等待关系。

普通 `semaphore_t` 允许多个资源计数，也没有统一的 owner 语义，所以没有被
直接纳入 Wait-for Graph。

## 3. Wait-for Graph 的边

等待图中的一个顶点是进程，一条边表示：

```text
进程 A 等待资源 R，而 R 当前由进程 B 持有，则存在 A -> B
```

已经建立的等待边直接扫描各受监控资源的真实 `wait_queue` 得到。线程真正
阻塞时，其 `wait_t` 位于该队列中，并满足 `PROC_SLEEPING` 和
`WT_SYNC_PROBE` 状态；解锁并唤醒时，`wakeup_wait(..., del=true)` 会删除
等待节点，因此不会保留已经解除的边。

线程请求一个已占用资源且尚未阻塞时，新增的 `requester -> owner` 边尚未
进入等待队列，称为 pending 边。探测器会把它与现有等待图中的边共同检查，
并在诊断中明确标为 `(pending wait)`。

## 4. 循环等待检测

请求已占用资源时，`sync_probe_check_cycle_locked()` 在关中断状态下执行：

1. 加入 pending 边 `requester -> requested->owner`。
2. 将当前 owner 作为遍历游标。
3. 搜索游标进程正在等待的受监控资源。
4. 若找到，则沿 `cursor -> waited->owner` 继续。
5. 游标回到 requester 时报告循环。
6. 等待链终止时返回无环。

遍历使用固定长度的 `seen` 数组和路径容量上限，避免探测函数自身陷入无限
循环。容量不足或内部状态不一致会输出 `PROBE ERROR` 并拒绝请求，不会被
伪装成死锁。该算法不针对双线程或三线程写死，模式 2、3、7 分别验证了
双线程环、自环和三线程环。

## 5. 死锁必要条件与实现关系

死锁的四个必要条件为：

1. 互斥：资源在任一时刻只能由一个进程持有。`tracked_mutex_t` 通过明确的
   owner 保持该性质。
2. 持有并等待：进程在持有资源的同时请求另一个资源。模式 2、7、8 通过
   真实信号量握手构造该状态。
3. 不可抢占：资源不会被调度器强制夺走。请求者阻塞后，原 owner 必须显式
   unlock，资源才会被交接。
4. 循环等待：存在闭合等待路径。探测器用 Wait-for Graph 检查新增等待边
   是否闭合成环。

这些条件用于解释测试如何形成死锁。实现本身并不阻止前三项，也不自动
解除循环；它只在放弃阻塞请求之前判断第四项是否成立。

## 6. 原子所有权交接

`tracked_mutex_unlock()` 在同一关中断保护区内完成：

1. 校验当前线程是 owner。
2. 等待队列为空时清除 owner。
3. 等待队列非空时直接把首等待者设置为新 owner。
4. 删除等待节点、写入唤醒原因并调用 `wakeup_proc()`。
5. 恢复调用前的中断状态。

因此 owner 不会出现暂时为空、被第三个线程抢占的窗口。被唤醒线程恢复运行
后还会验证资源仍已注册、实际 owner 是自己且唤醒原因正确。

## 7. 临界区重入与重叠检测

`tracked_critical_t` 使用独立注册表：

```c
typedef struct tracked_critical {
    const char *name;
    unsigned int id;
    struct proc_struct *owner;
    unsigned int active_count;
    unsigned int total_entries;
    int registered;
} tracked_critical_t;
```

正常进入时记录 owner，将 `active_count` 设为 1，并增加累计成功进入次数。
合法 owner 退出时清空 owner 和活动计数，但保留累计次数。

若当前已有活动 owner：

- owner 就是申请线程：报告 `CRITICAL SECTION REENTRY DETECTED`。
- owner 是另一线程：报告 `CRITICAL SECTION OVERLAP DETECTED`。

两种异常都不会修改 owner、`active_count` 或 `total_entries`，也不会自动
获取新的互斥锁或阻塞申请线程。诊断分别给出当前活动数
`Active before` 和假若允许此次请求进入时的
`Active if admitted`。

`total_entries` 在达到 `0x7FFFFFFF` 后保持饱和，不回绕。实际进入次数超过
该上限后不再增加，查询接口也不返回负数。

## 8. 中断保护与 monitor 流程

注册表、owner、等待关系及计数只在短临界区内通过
`local_intr_save()` / `local_intr_restore()` 保护。enter 和 leave 之间不会
持续关中断，因此观察操作不会隐藏线程重叠。

发生死锁、临界区重入或重叠时：

1. 在关中断区内完成状态判断和诊断快照。
2. 恢复调用前的中断状态。
3. 在正常内核线程上下文打印资源、PID、边、路径或临界区计数。
4. 进入真实 `kmonitor(NULL)`。
5. 不返回已经判定异常的申请路径。

异常路径不调用 `panic()` 或 `sbi_shutdown()`。monitor 中可执行 `help`、
`kerninfo` 和 `backtrace` 等真实命令。

探测接口要求正常内核线程上下文。`tracked_mutex_lock()` 和
`tracked_critical_enter()` 在中断已关闭时返回错误，避免在中断处理函数或
关键保护区内进入交互式 monitor。

## 9. 测试模式与构建运行

`LAB7_C1_TEST` 默认为 0。非零模式必须与非 `DEBUG_GRADE` 构建一起使用。

| 模式 | 内容 | 预期 |
| --- | --- | --- |
| 0 | 正常 Lab7 流程 | 原用户测试与 `check_sync()` |
| 1 | 双线程正常互斥竞争 | 正常交接并回收 |
| 2 | 双线程循环等待 | 输出 `DEADLOCK DETECTED` |
| 3 | 非递归互斥锁自死锁 | 输出 `DEADLOCK DETECTED` |
| 4 | 真实互斥保护下的正常临界区 | 无重入/重叠误报 |
| 5 | 同一线程临界区重入 | 输出 `CRITICAL SECTION REENTRY DETECTED` |
| 6 | 不同线程临界区重叠 | 输出 `CRITICAL SECTION OVERLAP DETECTED` |
| 7 | 三线程循环等待 | 输出三节点闭合路径 |
| 8 | 三线程非循环等待链 | 无死锁告警并正常回收 |

构建并运行单个模式：

```bash
cd code
make clean
make 'DEFS+=-DLAB7_C1_TEST=7'
qemu-system-riscv64 \
  -machine virt -nographic -bios default \
  -device loader,file=bin/ucore.img,addr=0x80200000 \
  -monitor none
```

使用 Stride 调度器时清除旧产物后显式选择调度类：

```bash
make clean
make SCHED_POLICY=stride_sched_class 'DEFS+=-DLAB7_C1_TEST=8'
```

模式 2、3、5、6、7 会停留在 monitor。在 `K>` 提示符下输入 `help` 可以
验证交互式调试状态。

## 10. 回归结果与局限

本机 RR 调度器下的实际回归结果：

| 模式 | 结果 |
| --- | --- |
| 1 | `Normal contention test: PASS`；31541→31541 页，704→704 字节 |
| 2 | `Cycle: PID 3 -> PID 2 -> PID 3`；`help` 可交互 |
| 3 | `Self-deadlock ... C1_R1`；`Cycle: PID 2 -> PID 2`；`help` 可交互 |
| 4 | `Normal critical section test: PASS`；entries=2、active=0 |
| 5 | `CRITICAL SECTION REENTRY DETECTED`；PID 2→2；`help` 可交互 |
| 6 | `CRITICAL SECTION OVERLAP DETECTED`；owner 2、enter 3；`help` 可交互 |
| 7 | `Cycle: PID 4 -> PID 2 -> PID 3 -> PID 4`；`help` 可交互 |
| 8 | `Acyclic wait chain test: PASS`；31541→31541 页，704→704 字节 |

Stride 调度器下：

- 模式 7 同样输出三线程闭合路径，monitor 交互正常。
- 模式 8 正常通过，资源回收为 31540→31540 页、704→704 字节。

不同构建的空闲页初始值可能因内核镜像页占用而变化；资源回收判断的是测试
前后相等。

已知局限：

- 只监控显式注册的 `tracked_mutex_t`，不声称能覆盖所有 ucore 内核资源。
- 普通计数信号量没有唯一 owner，不参与等待图。
- 探测发生在新增阻塞边加入之前，不是后台周期性全图扫描。
- 探测器只报告异常，不释放资源、不打断等待、不恢复调度。
- 互斥锁和临界区注册表各固定为 16 项。
- `tracked_mutex_lock()` 的等待状态不可中断，owner 必须在退出前解锁。
- 临界区观察接口不提供互斥，调用者仍必须使用真实同步原语。
