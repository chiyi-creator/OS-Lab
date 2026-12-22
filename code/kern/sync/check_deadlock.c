#include <defs.h>
#include <error.h>
#include <proc.h>
#include <sem.h>
#include <stdio.h>
#include <sync_probe.h>

enum {
    LAB7_C1_NORMAL = 1,
    LAB7_C1_TWO_THREAD_DEADLOCK = 2,
    LAB7_C1_SELF_DEADLOCK = 3,
};

static tracked_mutex_t c1_mutex_r1;
static tracked_mutex_t c1_mutex_r2;

/*
 * Mode 1: ordinary contention.
 */
static semaphore_t c1_a_locked;
static semaphore_t c1_a_release;
static semaphore_t c1_a_done;
static semaphore_t c1_b_start;
static semaphore_t c1_b_acquired;
static semaphore_t c1_b_release;
static semaphore_t c1_b_done;
static volatile int c1_a_lock_ret;
static volatile int c1_a_unlock_ret;
static volatile int c1_b_lock_ret;
static volatile int c1_b_unlock_ret;

static int
c1_wait_for_waiter(tracked_mutex_t *mutex, struct proc_struct *proc)
{
    for (unsigned int i = 0; i < 128; i++)
    {
        int result = tracked_mutex_is_waiting(mutex, proc);
        if (result == 1)
        {
            return 0;
        }
        if (result < 0)
        {
            return result;
        }
        do_sleep(1);
    }
    return -E_TIMEOUT;
}

static int
c1_normal_holder(void *arg)
{
    (void)arg;
    c1_a_lock_ret = tracked_mutex_lock(&c1_mutex_r1);
    up(&c1_a_locked);
    if (c1_a_lock_ret != 0)
    {
        up(&c1_a_done);
        return c1_a_lock_ret;
    }

    down(&c1_a_release);
    c1_a_unlock_ret = tracked_mutex_unlock(&c1_mutex_r1);
    up(&c1_a_done);
    return c1_a_unlock_ret;
}

static int
c1_normal_waiter(void *arg)
{
    (void)arg;
    down(&c1_b_start);
    c1_b_lock_ret = tracked_mutex_lock(&c1_mutex_r1);
    up(&c1_b_acquired);
    if (c1_b_lock_ret == 0)
    {
        down(&c1_b_release);
        c1_b_unlock_ret = tracked_mutex_unlock(&c1_mutex_r1);
    }
    up(&c1_b_done);
    return c1_b_lock_ret == 0 ? c1_b_unlock_ret : c1_b_lock_ret;
}

static int
c1_run_normal(void)
{
    int ok = 1;
    sync_probe_init();
    sem_init(&c1_a_locked, 0);
    sem_init(&c1_a_release, 0);
    sem_init(&c1_a_done, 0);
    sem_init(&c1_b_start, 0);
    sem_init(&c1_b_acquired, 0);
    sem_init(&c1_b_release, 0);
    sem_init(&c1_b_done, 0);
    c1_a_lock_ret = -E_INVAL;
    c1_a_unlock_ret = -E_INVAL;
    c1_b_lock_ret = -E_INVAL;
    c1_b_unlock_ret = -E_INVAL;

    int ret = tracked_mutex_init(&c1_mutex_r1, "C1_R1");
    if (ret != 0)
    {
        return ret;
    }

    int pid_a = kernel_thread(c1_normal_holder, NULL, 0);
    if (pid_a <= 0)
    {
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_NO_FREE_PROC;
    }
    down(&c1_a_locked);
    if (c1_a_lock_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != pid_a)
    {
        up(&c1_a_release);
        down(&c1_a_done);
        do_wait(pid_a, NULL);
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_INVAL;
    }

    int pid_b = kernel_thread(c1_normal_waiter, NULL, 0);
    if (pid_b <= 0)
    {
        up(&c1_a_release);
        down(&c1_a_done);
        do_wait(pid_a, NULL);
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_NO_FREE_PROC;
    }

    struct proc_struct *proc_b = find_proc(pid_b);
    up(&c1_b_start);
    if (proc_b == NULL ||
        c1_wait_for_waiter(&c1_mutex_r1, proc_b) != 0 ||
        tracked_mutex_wait_count(&c1_mutex_r1) != 1 ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != pid_a)
    {
        ok = 0;
    }

    up(&c1_a_release);
    down(&c1_b_acquired);
    if (c1_b_lock_ret != 0)
    {
        ok = 0;
    }
    else
    {
        if (tracked_mutex_owner_pid(&c1_mutex_r1) != pid_b ||
            tracked_mutex_wait_count(&c1_mutex_r1) != 0)
        {
            ok = 0;
        }
        up(&c1_b_release);
    }
    down(&c1_b_done);

    if (do_wait(pid_a, NULL) != 0 || do_wait(pid_b, NULL) != 0 ||
        c1_a_unlock_ret != 0 || c1_b_unlock_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != -1 ||
        tracked_mutex_wait_count(&c1_mutex_r1) != 0)
    {
        ok = 0;
    }
    if (tracked_mutex_destroy(&c1_mutex_r1) != 0)
    {
        ok = 0;
    }

    if (ok)
    {
        cprintf("[Challenge1] Normal contention test: PASS\n");
        return 0;
    }
    cprintf("[Challenge1] Normal contention test: FAIL\n");
    return -E_INVAL;
}

/*
 * Mode 2: two-thread deadlock.
 */
static semaphore_t c1_r1_held;
static semaphore_t c1_r2_held;
static semaphore_t c1_a_go;
static semaphore_t c1_b_go;
static volatile int c1_deadlock_a_ret;
static volatile int c1_deadlock_b_ret;

static int
c1_deadlock_a(void *arg)
{
    (void)arg;
    c1_deadlock_a_ret = tracked_mutex_lock(&c1_mutex_r1);
    up(&c1_r1_held);
    if (c1_deadlock_a_ret != 0)
    {
        return c1_deadlock_a_ret;
    }

    down(&c1_a_go);
    int ret = tracked_mutex_lock(&c1_mutex_r2);
    if (ret == 0)
    {
        tracked_mutex_unlock(&c1_mutex_r2);
        tracked_mutex_unlock(&c1_mutex_r1);
        cprintf("[Challenge1] Two-thread deadlock was not detected\n");
        return -E_INVAL;
    }

    tracked_mutex_unlock(&c1_mutex_r1);
    return ret;
}

static int
c1_deadlock_b(void *arg)
{
    (void)arg;
    c1_deadlock_b_ret = tracked_mutex_lock(&c1_mutex_r2);
    up(&c1_r2_held);
    if (c1_deadlock_b_ret != 0)
    {
        return c1_deadlock_b_ret;
    }

    down(&c1_b_go);
    int ret = tracked_mutex_lock(&c1_mutex_r1);
    if (ret == 0)
    {
        tracked_mutex_unlock(&c1_mutex_r1);
        tracked_mutex_unlock(&c1_mutex_r2);
        cprintf("[Challenge1] Two-thread deadlock was not detected\n");
        return -E_INVAL;
    }

    tracked_mutex_unlock(&c1_mutex_r2);
    return ret;
}

static int
c1_run_two_thread_deadlock(void)
{
    sync_probe_init();
    sem_init(&c1_r1_held, 0);
    sem_init(&c1_r2_held, 0);
    sem_init(&c1_a_go, 0);
    sem_init(&c1_b_go, 0);
    c1_deadlock_a_ret = -E_INVAL;
    c1_deadlock_b_ret = -E_INVAL;

    int ret = tracked_mutex_init(&c1_mutex_r1, "C1_R1");
    if (ret != 0)
    {
        return ret;
    }
    ret = tracked_mutex_init(&c1_mutex_r2, "C1_R2");
    if (ret != 0)
    {
        tracked_mutex_destroy(&c1_mutex_r1);
        return ret;
    }

    int pid_a = kernel_thread(c1_deadlock_a, NULL, 0);
    if (pid_a <= 0)
    {
        tracked_mutex_destroy(&c1_mutex_r2);
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_NO_FREE_PROC;
    }
    down(&c1_r1_held);
    if (c1_deadlock_a_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != pid_a)
    {
        do_wait(pid_a, NULL);
        tracked_mutex_destroy(&c1_mutex_r2);
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_INVAL;
    }

    int pid_b = kernel_thread(c1_deadlock_b, NULL, 0);
    if (pid_b <= 0)
    {
        up(&c1_a_go);
        do_wait(pid_a, NULL);
        tracked_mutex_destroy(&c1_mutex_r2);
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_NO_FREE_PROC;
    }
    down(&c1_r2_held);
    if (c1_deadlock_b_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        up(&c1_a_go);
        up(&c1_b_go);
        do_wait(pid_a, NULL);
        do_wait(pid_b, NULL);
        tracked_mutex_destroy(&c1_mutex_r2);
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_INVAL;
    }

    struct proc_struct *proc_a = find_proc(pid_a);
    up(&c1_a_go);
    if (proc_a == NULL ||
        c1_wait_for_waiter(&c1_mutex_r2, proc_a) != 0 ||
        tracked_mutex_wait_count(&c1_mutex_r2) != 1 ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        cprintf("[Challenge1] Failed to establish A waiting on C1_R2\n");
        return -E_INVAL;
    }

    cprintf("[Challenge1] Confirmed PID %d waits for C1_R2 held by PID %d\n",
            pid_a, pid_b);
    cprintf("[Challenge1] PID %d now requests C1_R1 held by PID %d\n",
            pid_b, pid_a);
    up(&c1_b_go);

    int exit_code = 0;
    ret = do_wait(pid_b, &exit_code);
    if (ret != 0)
    {
        return ret;
    }
    return exit_code != 0 ? exit_code : -E_INVAL;
}

/*
 * Mode 3: non-recursive self-deadlock.
 */
static volatile int c1_self_lock_ret;

static int
c1_self_deadlock_thread(void *arg)
{
    (void)arg;
    c1_self_lock_ret = tracked_mutex_lock(&c1_mutex_r1);
    if (c1_self_lock_ret != 0)
    {
        return c1_self_lock_ret;
    }

    c1_self_lock_ret = tracked_mutex_lock(&c1_mutex_r1);
    tracked_mutex_unlock(&c1_mutex_r1);
    cprintf("[Challenge1] Self-deadlock was not detected\n");
    return c1_self_lock_ret != 0 ? c1_self_lock_ret : -E_INVAL;
}

static int
c1_run_self_deadlock(void)
{
    sync_probe_init();
    c1_self_lock_ret = -E_INVAL;
    int ret = tracked_mutex_init(&c1_mutex_r1, "C1_R1");
    if (ret != 0)
    {
        return ret;
    }

    int pid = kernel_thread(c1_self_deadlock_thread, NULL, 0);
    if (pid <= 0)
    {
        tracked_mutex_destroy(&c1_mutex_r1);
        return -E_NO_FREE_PROC;
    }

    int exit_code = 0;
    ret = do_wait(pid, &exit_code);
    if (ret != 0)
    {
        return ret;
    }
    return exit_code != 0 ? exit_code : -E_INVAL;
}

int
check_deadlock_run(int mode)
{
    switch (mode)
    {
    case LAB7_C1_NORMAL:
        return c1_run_normal();
    case LAB7_C1_TWO_THREAD_DEADLOCK:
        return c1_run_two_thread_deadlock();
    case LAB7_C1_SELF_DEADLOCK:
        return c1_run_self_deadlock();
    default:
        return -E_INVAL;
    }
}
