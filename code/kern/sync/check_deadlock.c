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
    LAB7_C1_THREE_THREAD_DEADLOCK = 7,
    LAB7_C1_ACYCLIC_WAIT_CHAIN = 8,
};

static tracked_mutex_t c1_mutex_r1;
static tracked_mutex_t c1_mutex_r2;
static tracked_mutex_t c1_mutex_r3;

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
c1_reap_two(int first_pid, int second_pid)
{
    int ok = 1;
    if (first_pid > 0 && do_wait(first_pid, NULL) != 0)
    {
        ok = 0;
    }
    if (second_pid > 0 && do_wait(second_pid, NULL) != 0)
    {
        ok = 0;
    }
    return ok ? 0 : -E_INVAL;
}

static int
c1_reap_three(int pid_c, int pid_b, int pid_a)
{
    int ok = 1;
    if (pid_c > 0 && do_wait(pid_c, NULL) != 0)
    {
        ok = 0;
    }
    if (pid_b > 0 && do_wait(pid_b, NULL) != 0)
    {
        ok = 0;
    }
    if (pid_a > 0 && do_wait(pid_a, NULL) != 0)
    {
        ok = 0;
    }
    return ok ? 0 : -E_INVAL;
}

static int
c1_init_three_mutexes(void)
{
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
    ret = tracked_mutex_init(&c1_mutex_r3, "C1_R3");
    if (ret != 0)
    {
        tracked_mutex_destroy(&c1_mutex_r2);
        tracked_mutex_destroy(&c1_mutex_r1);
        return ret;
    }
    return 0;
}

static int
c1_destroy_three_mutexes(void)
{
    int ok = 1;
    if (tracked_mutex_destroy(&c1_mutex_r3) != 0)
    {
        ok = 0;
    }
    if (tracked_mutex_destroy(&c1_mutex_r2) != 0)
    {
        ok = 0;
    }
    if (tracked_mutex_destroy(&c1_mutex_r1) != 0)
    {
        ok = 0;
    }
    return ok ? 0 : -E_BUSY;
}

static int
c1_cleanup_two_deadlock(int pid_a, int pid_b)
{
    int ok = c1_reap_two(pid_b, pid_a) == 0;
    if (tracked_mutex_destroy(&c1_mutex_r2) != 0)
    {
        ok = 0;
    }
    if (tracked_mutex_destroy(&c1_mutex_r1) != 0)
    {
        ok = 0;
    }
    return ok ? 0 : -E_INVAL;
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

    int wait_a = do_wait(pid_a, NULL);
    int wait_b = do_wait(pid_b, NULL);
    if (wait_a != 0 || wait_b != 0 ||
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
static volatile int c1_deadlock_cancel;

static void
c1_cancel_two_deadlock_requests(void)
{
    c1_deadlock_cancel = 1;
    up(&c1_a_go);
    up(&c1_b_go);
}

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
    if (c1_deadlock_cancel)
    {
        int unlock_ret = tracked_mutex_unlock(&c1_mutex_r1);
        return unlock_ret != 0 ? unlock_ret : -E_INVAL;
    }

    int ret = tracked_mutex_lock(&c1_mutex_r2);
    if (ret == 0)
    {
        int unlock_r2 = tracked_mutex_unlock(&c1_mutex_r2);
        int unlock_r1 = tracked_mutex_unlock(&c1_mutex_r1);
        if (!c1_deadlock_cancel)
        {
            cprintf("[Challenge1] Two-thread deadlock was not detected\n");
        }
        if (unlock_r2 != 0)
        {
            return unlock_r2;
        }
        if (unlock_r1 != 0)
        {
            return unlock_r1;
        }
        return -E_INVAL;
    }

    int unlock_ret = tracked_mutex_unlock(&c1_mutex_r1);
    if (unlock_ret != 0)
    {
        return unlock_ret;
    }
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
    if (c1_deadlock_cancel)
    {
        int unlock_ret = tracked_mutex_unlock(&c1_mutex_r2);
        return unlock_ret != 0 ? unlock_ret : -E_INVAL;
    }

    int ret = tracked_mutex_lock(&c1_mutex_r1);
    if (ret == 0)
    {
        int unlock_r1 = tracked_mutex_unlock(&c1_mutex_r1);
        int unlock_r2 = tracked_mutex_unlock(&c1_mutex_r2);
        if (!c1_deadlock_cancel)
        {
            cprintf("[Challenge1] Two-thread deadlock was not detected\n");
        }
        if (unlock_r1 != 0)
        {
            return unlock_r1;
        }
        if (unlock_r2 != 0)
        {
            return unlock_r2;
        }
        return -E_INVAL;
    }

    int unlock_ret = tracked_mutex_unlock(&c1_mutex_r2);
    if (unlock_ret != 0)
    {
        return unlock_ret;
    }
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
    c1_deadlock_cancel = 0;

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
        c1_cancel_two_deadlock_requests();
        c1_cleanup_two_deadlock(pid_a, -1);
        return -E_INVAL;
    }

    int pid_b = kernel_thread(c1_deadlock_b, NULL, 0);
    if (pid_b <= 0)
    {
        c1_cancel_two_deadlock_requests();
        c1_cleanup_two_deadlock(pid_a, -1);
        return -E_NO_FREE_PROC;
    }
    down(&c1_r2_held);
    if (c1_deadlock_b_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        c1_cancel_two_deadlock_requests();
        c1_cleanup_two_deadlock(pid_a, pid_b);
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
        c1_cancel_two_deadlock_requests();
        c1_cleanup_two_deadlock(pid_a, pid_b);
        return -E_INVAL;
    }

    cprintf("[Challenge1] Confirmed PID %d waits for C1_R2 held by PID %d\n",
            pid_a, pid_b);
    cprintf("[Challenge1] PID %d now requests C1_R1 held by PID %d\n",
            pid_b, pid_a);
    up(&c1_b_go);

    int exit_code = 0;
    ret = do_wait(pid_b, &exit_code);
    c1_cancel_two_deadlock_requests();
    int wait_a = do_wait(pid_a, NULL);
    int destroy_r2 = tracked_mutex_destroy(&c1_mutex_r2);
    int destroy_r1 = tracked_mutex_destroy(&c1_mutex_r1);
    if (ret != 0)
    {
        return ret;
    }
    if (wait_a != 0)
    {
        return wait_a;
    }
    if (destroy_r2 != 0)
    {
        return destroy_r2;
    }
    if (destroy_r1 != 0)
    {
        return destroy_r1;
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
    int unlock_ret = tracked_mutex_unlock(&c1_mutex_r1);
    if (c1_self_lock_ret == 0)
    {
        cprintf("[Challenge1] Self-deadlock was not detected\n");
        return unlock_ret != 0 ? unlock_ret : -E_INVAL;
    }
    return unlock_ret != 0 ? unlock_ret : c1_self_lock_ret;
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
    int destroy_ret = tracked_mutex_destroy(&c1_mutex_r1);
    if (ret != 0)
    {
        return ret;
    }
    if (destroy_ret != 0)
    {
        return destroy_ret;
    }
    return exit_code != 0 ? exit_code : -E_INVAL;
}

/*
 * Mode 7: a three-thread wait-for cycle C -> A -> B -> C.
 */
static semaphore_t c1_three_r1_held;
static semaphore_t c1_three_r2_held;
static semaphore_t c1_three_r3_held;
static semaphore_t c1_three_a_go;
static semaphore_t c1_three_b_go;
static semaphore_t c1_three_c_go;
static volatile int c1_three_cancel;
static volatile int c1_three_a_r1_ret;
static volatile int c1_three_a_r2_ret;
static volatile int c1_three_b_r2_ret;
static volatile int c1_three_b_r3_ret;
static volatile int c1_three_c_r3_ret;
static volatile int c1_three_c_r1_ret;

static void
c1_cancel_three_deadlock_requests(void)
{
    c1_three_cancel = 1;
    up(&c1_three_a_go);
    up(&c1_three_b_go);
    up(&c1_three_c_go);
}

static int
c1_three_deadlock_a(void *arg)
{
    (void)arg;
    c1_three_a_r1_ret = tracked_mutex_lock(&c1_mutex_r1);
    up(&c1_three_r1_held);
    if (c1_three_a_r1_ret != 0)
    {
        return c1_three_a_r1_ret;
    }

    down(&c1_three_a_go);
    if (c1_three_cancel)
    {
        int unlock_ret = tracked_mutex_unlock(&c1_mutex_r1);
        return unlock_ret != 0 ? unlock_ret : -E_INVAL;
    }

    c1_three_a_r2_ret = tracked_mutex_lock(&c1_mutex_r2);
    if (c1_three_a_r2_ret == 0)
    {
        int unlock_r2 = tracked_mutex_unlock(&c1_mutex_r2);
        int unlock_r1 = tracked_mutex_unlock(&c1_mutex_r1);
        if (!c1_three_cancel)
        {
            cprintf("[Challenge1] Three-thread deadlock was not detected\n");
        }
        if (unlock_r2 != 0)
        {
            return unlock_r2;
        }
        if (unlock_r1 != 0)
        {
            return unlock_r1;
        }
        return -E_INVAL;
    }

    int unlock_ret = tracked_mutex_unlock(&c1_mutex_r1);
    if (unlock_ret != 0)
    {
        return unlock_ret;
    }
    return c1_three_a_r2_ret;
}

static int
c1_three_deadlock_b(void *arg)
{
    (void)arg;
    c1_three_b_r2_ret = tracked_mutex_lock(&c1_mutex_r2);
    up(&c1_three_r2_held);
    if (c1_three_b_r2_ret != 0)
    {
        return c1_three_b_r2_ret;
    }

    down(&c1_three_b_go);
    if (c1_three_cancel)
    {
        int unlock_ret = tracked_mutex_unlock(&c1_mutex_r2);
        return unlock_ret != 0 ? unlock_ret : -E_INVAL;
    }

    c1_three_b_r3_ret = tracked_mutex_lock(&c1_mutex_r3);
    if (c1_three_b_r3_ret == 0)
    {
        int unlock_r3 = tracked_mutex_unlock(&c1_mutex_r3);
        int unlock_r2 = tracked_mutex_unlock(&c1_mutex_r2);
        if (!c1_three_cancel)
        {
            cprintf("[Challenge1] Three-thread deadlock was not detected\n");
        }
        if (unlock_r3 != 0)
        {
            return unlock_r3;
        }
        if (unlock_r2 != 0)
        {
            return unlock_r2;
        }
        return -E_INVAL;
    }

    int unlock_ret = tracked_mutex_unlock(&c1_mutex_r2);
    if (unlock_ret != 0)
    {
        return unlock_ret;
    }
    return c1_three_b_r3_ret;
}

static int
c1_three_deadlock_c(void *arg)
{
    (void)arg;
    c1_three_c_r3_ret = tracked_mutex_lock(&c1_mutex_r3);
    up(&c1_three_r3_held);
    if (c1_three_c_r3_ret != 0)
    {
        return c1_three_c_r3_ret;
    }

    down(&c1_three_c_go);
    if (c1_three_cancel)
    {
        int unlock_ret = tracked_mutex_unlock(&c1_mutex_r3);
        return unlock_ret != 0 ? unlock_ret : -E_INVAL;
    }

    c1_three_c_r1_ret = tracked_mutex_lock(&c1_mutex_r1);
    if (c1_three_c_r1_ret == 0)
    {
        int unlock_r1 = tracked_mutex_unlock(&c1_mutex_r1);
        int unlock_r3 = tracked_mutex_unlock(&c1_mutex_r3);
        if (!c1_three_cancel)
        {
            cprintf("[Challenge1] Three-thread deadlock was not detected\n");
        }
        if (unlock_r1 != 0)
        {
            return unlock_r1;
        }
        if (unlock_r3 != 0)
        {
            return unlock_r3;
        }
        return -E_INVAL;
    }

    int unlock_ret = tracked_mutex_unlock(&c1_mutex_r3);
    if (unlock_ret != 0)
    {
        return unlock_ret;
    }
    return c1_three_c_r1_ret;
}

static int
c1_finish_three_deadlock(int pid_a, int pid_b, int pid_c)
{
    int wait_ret = c1_reap_three(pid_c, pid_b, pid_a);
    int destroy_ret = c1_destroy_three_mutexes();
    if (wait_ret != 0)
    {
        return wait_ret;
    }
    return destroy_ret;
}

static int
c1_run_three_thread_deadlock(void)
{
    sync_probe_init();
    sem_init(&c1_three_r1_held, 0);
    sem_init(&c1_three_r2_held, 0);
    sem_init(&c1_three_r3_held, 0);
    sem_init(&c1_three_a_go, 0);
    sem_init(&c1_three_b_go, 0);
    sem_init(&c1_three_c_go, 0);
    c1_three_cancel = 0;
    c1_three_a_r1_ret = -E_INVAL;
    c1_three_a_r2_ret = -E_INVAL;
    c1_three_b_r2_ret = -E_INVAL;
    c1_three_b_r3_ret = -E_INVAL;
    c1_three_c_r3_ret = -E_INVAL;
    c1_three_c_r1_ret = -E_INVAL;

    int ret = c1_init_three_mutexes();
    if (ret != 0)
    {
        return ret;
    }

    int pid_a = kernel_thread(c1_three_deadlock_a, NULL, 0);
    if (pid_a <= 0)
    {
        c1_destroy_three_mutexes();
        return -E_NO_FREE_PROC;
    }
    down(&c1_three_r1_held);
    if (c1_three_a_r1_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != pid_a)
    {
        c1_cancel_three_deadlock_requests();
        c1_finish_three_deadlock(pid_a, -1, -1);
        return -E_INVAL;
    }

    int pid_b = kernel_thread(c1_three_deadlock_b, NULL, 0);
    if (pid_b <= 0)
    {
        c1_cancel_three_deadlock_requests();
        c1_finish_three_deadlock(pid_a, -1, -1);
        return -E_NO_FREE_PROC;
    }
    down(&c1_three_r2_held);
    if (c1_three_b_r2_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        c1_cancel_three_deadlock_requests();
        c1_finish_three_deadlock(pid_a, pid_b, -1);
        return -E_INVAL;
    }

    int pid_c = kernel_thread(c1_three_deadlock_c, NULL, 0);
    if (pid_c <= 0)
    {
        c1_cancel_three_deadlock_requests();
        c1_finish_three_deadlock(pid_a, pid_b, -1);
        return -E_NO_FREE_PROC;
    }
    down(&c1_three_r3_held);
    if (c1_three_c_r3_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r3) != pid_c ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != pid_a ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        c1_cancel_three_deadlock_requests();
        c1_finish_three_deadlock(pid_a, pid_b, pid_c);
        return -E_INVAL;
    }

    struct proc_struct *proc_a = find_proc(pid_a);
    up(&c1_three_a_go);
    if (proc_a == NULL ||
        c1_wait_for_waiter(&c1_mutex_r2, proc_a) != 0 ||
        tracked_mutex_wait_count(&c1_mutex_r2) != 1 ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        cprintf("[Challenge1] Failed to establish A waiting on C1_R2\n");
        c1_cancel_three_deadlock_requests();
        c1_finish_three_deadlock(pid_a, pid_b, pid_c);
        return -E_INVAL;
    }
    cprintf("[Challenge1] Confirmed PID %d waits for C1_R2 held by PID %d\n",
            pid_a, pid_b);

    struct proc_struct *proc_b = find_proc(pid_b);
    up(&c1_three_b_go);
    if (proc_b == NULL ||
        c1_wait_for_waiter(&c1_mutex_r3, proc_b) != 0 ||
        tracked_mutex_wait_count(&c1_mutex_r3) != 1 ||
        tracked_mutex_owner_pid(&c1_mutex_r3) != pid_c)
    {
        cprintf("[Challenge1] Failed to establish B waiting on C1_R3\n");
        c1_cancel_three_deadlock_requests();
        c1_finish_three_deadlock(pid_a, pid_b, pid_c);
        return -E_INVAL;
    }
    cprintf("[Challenge1] Confirmed PID %d waits for C1_R3 held by PID %d\n",
            pid_b, pid_c);
    cprintf("[Challenge1] PID %d now requests C1_R1 held by PID %d\n",
            pid_c, pid_a);
    up(&c1_three_c_go);

    int exit_code = 0;
    ret = do_wait(pid_c, &exit_code);
    c1_cancel_three_deadlock_requests();
    int wait_b = do_wait(pid_b, NULL);
    int wait_a = do_wait(pid_a, NULL);
    int destroy_ret = c1_destroy_three_mutexes();
    if (ret != 0)
    {
        return ret;
    }
    if (wait_b != 0)
    {
        return wait_b;
    }
    if (wait_a != 0)
    {
        return wait_a;
    }
    if (destroy_ret != 0)
    {
        return destroy_ret;
    }
    return exit_code != 0 ? exit_code : -E_INVAL;
}

/*
 * Mode 8: an acyclic wait chain A -> B -> C that unwinds normally.
 */
static semaphore_t c1_chain_r1_held;
static semaphore_t c1_chain_r2_held;
static semaphore_t c1_chain_r3_held;
static semaphore_t c1_chain_a_go;
static semaphore_t c1_chain_b_go;
static semaphore_t c1_chain_c_release;
static volatile int c1_chain_cancel;
static volatile int c1_chain_a_r1_ret;
static volatile int c1_chain_a_r2_ret;
static volatile int c1_chain_a_unlock_r2_ret;
static volatile int c1_chain_a_unlock_r1_ret;
static volatile int c1_chain_b_r2_ret;
static volatile int c1_chain_b_r3_ret;
static volatile int c1_chain_b_unlock_r3_ret;
static volatile int c1_chain_b_unlock_r2_ret;
static volatile int c1_chain_c_r3_ret;
static volatile int c1_chain_c_unlock_r3_ret;

static void
c1_cancel_acyclic_requests(void)
{
    c1_chain_cancel = 1;
    up(&c1_chain_a_go);
    up(&c1_chain_b_go);
    up(&c1_chain_c_release);
}

static int
c1_acyclic_chain_a(void *arg)
{
    (void)arg;
    c1_chain_a_r1_ret = tracked_mutex_lock(&c1_mutex_r1);
    up(&c1_chain_r1_held);
    if (c1_chain_a_r1_ret != 0)
    {
        return c1_chain_a_r1_ret;
    }

    down(&c1_chain_a_go);
    if (c1_chain_cancel)
    {
        c1_chain_a_unlock_r1_ret =
            tracked_mutex_unlock(&c1_mutex_r1);
        return c1_chain_a_unlock_r1_ret != 0
                   ? c1_chain_a_unlock_r1_ret
                   : -E_INVAL;
    }

    c1_chain_a_r2_ret = tracked_mutex_lock(&c1_mutex_r2);
    if (c1_chain_a_r2_ret != 0)
    {
        c1_chain_a_unlock_r1_ret =
            tracked_mutex_unlock(&c1_mutex_r1);
        return c1_chain_a_r2_ret;
    }

    c1_chain_a_unlock_r2_ret =
        tracked_mutex_unlock(&c1_mutex_r2);
    c1_chain_a_unlock_r1_ret =
        tracked_mutex_unlock(&c1_mutex_r1);
    if (c1_chain_a_unlock_r2_ret != 0)
    {
        return c1_chain_a_unlock_r2_ret;
    }
    return c1_chain_a_unlock_r1_ret;
}

static int
c1_acyclic_chain_b(void *arg)
{
    (void)arg;
    c1_chain_b_r2_ret = tracked_mutex_lock(&c1_mutex_r2);
    up(&c1_chain_r2_held);
    if (c1_chain_b_r2_ret != 0)
    {
        return c1_chain_b_r2_ret;
    }

    down(&c1_chain_b_go);
    if (c1_chain_cancel)
    {
        c1_chain_b_unlock_r2_ret =
            tracked_mutex_unlock(&c1_mutex_r2);
        return c1_chain_b_unlock_r2_ret != 0
                   ? c1_chain_b_unlock_r2_ret
                   : -E_INVAL;
    }

    c1_chain_b_r3_ret = tracked_mutex_lock(&c1_mutex_r3);
    if (c1_chain_b_r3_ret != 0)
    {
        c1_chain_b_unlock_r2_ret =
            tracked_mutex_unlock(&c1_mutex_r2);
        return c1_chain_b_r3_ret;
    }

    c1_chain_b_unlock_r3_ret =
        tracked_mutex_unlock(&c1_mutex_r3);
    c1_chain_b_unlock_r2_ret =
        tracked_mutex_unlock(&c1_mutex_r2);
    if (c1_chain_b_unlock_r3_ret != 0)
    {
        return c1_chain_b_unlock_r3_ret;
    }
    return c1_chain_b_unlock_r2_ret;
}

static int
c1_acyclic_chain_c(void *arg)
{
    (void)arg;
    c1_chain_c_r3_ret = tracked_mutex_lock(&c1_mutex_r3);
    up(&c1_chain_r3_held);
    if (c1_chain_c_r3_ret != 0)
    {
        return c1_chain_c_r3_ret;
    }

    down(&c1_chain_c_release);
    c1_chain_c_unlock_r3_ret =
        tracked_mutex_unlock(&c1_mutex_r3);
    return c1_chain_c_unlock_r3_ret;
}

static int
c1_run_acyclic_wait_chain(void)
{
    int ok = 1;
    sync_probe_init();
    sem_init(&c1_chain_r1_held, 0);
    sem_init(&c1_chain_r2_held, 0);
    sem_init(&c1_chain_r3_held, 0);
    sem_init(&c1_chain_a_go, 0);
    sem_init(&c1_chain_b_go, 0);
    sem_init(&c1_chain_c_release, 0);
    c1_chain_cancel = 0;
    c1_chain_a_r1_ret = -E_INVAL;
    c1_chain_a_r2_ret = -E_INVAL;
    c1_chain_a_unlock_r2_ret = -E_INVAL;
    c1_chain_a_unlock_r1_ret = -E_INVAL;
    c1_chain_b_r2_ret = -E_INVAL;
    c1_chain_b_r3_ret = -E_INVAL;
    c1_chain_b_unlock_r3_ret = -E_INVAL;
    c1_chain_b_unlock_r2_ret = -E_INVAL;
    c1_chain_c_r3_ret = -E_INVAL;
    c1_chain_c_unlock_r3_ret = -E_INVAL;

    int ret = c1_init_three_mutexes();
    if (ret != 0)
    {
        return ret;
    }

    int pid_a = kernel_thread(c1_acyclic_chain_a, NULL, 0);
    if (pid_a <= 0)
    {
        c1_destroy_three_mutexes();
        return -E_NO_FREE_PROC;
    }
    down(&c1_chain_r1_held);
    if (c1_chain_a_r1_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != pid_a)
    {
        c1_cancel_acyclic_requests();
        c1_reap_three(-1, -1, pid_a);
        c1_destroy_three_mutexes();
        return -E_INVAL;
    }

    int pid_b = kernel_thread(c1_acyclic_chain_b, NULL, 0);
    if (pid_b <= 0)
    {
        c1_cancel_acyclic_requests();
        c1_reap_three(-1, -1, pid_a);
        c1_destroy_three_mutexes();
        return -E_NO_FREE_PROC;
    }
    down(&c1_chain_r2_held);
    if (c1_chain_b_r2_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        c1_cancel_acyclic_requests();
        c1_reap_three(-1, pid_b, pid_a);
        c1_destroy_three_mutexes();
        return -E_INVAL;
    }

    int pid_c = kernel_thread(c1_acyclic_chain_c, NULL, 0);
    if (pid_c <= 0)
    {
        c1_cancel_acyclic_requests();
        c1_reap_three(-1, pid_b, pid_a);
        c1_destroy_three_mutexes();
        return -E_NO_FREE_PROC;
    }
    down(&c1_chain_r3_held);
    if (c1_chain_c_r3_ret != 0 ||
        tracked_mutex_owner_pid(&c1_mutex_r3) != pid_c ||
        tracked_mutex_owner_pid(&c1_mutex_r1) != pid_a ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        c1_cancel_acyclic_requests();
        c1_reap_three(pid_c, pid_b, pid_a);
        c1_destroy_three_mutexes();
        return -E_INVAL;
    }

    struct proc_struct *proc_a = find_proc(pid_a);
    up(&c1_chain_a_go);
    if (proc_a == NULL ||
        c1_wait_for_waiter(&c1_mutex_r2, proc_a) != 0 ||
        tracked_mutex_wait_count(&c1_mutex_r2) != 1 ||
        tracked_mutex_owner_pid(&c1_mutex_r2) != pid_b)
    {
        cprintf("[Challenge1] Failed to establish A waiting on C1_R2\n");
        c1_cancel_acyclic_requests();
        c1_reap_three(pid_c, pid_b, pid_a);
        c1_destroy_three_mutexes();
        return -E_INVAL;
    }
    cprintf("[Challenge1] Confirmed PID %d waits for C1_R2 held by PID %d\n",
            pid_a, pid_b);

    struct proc_struct *proc_b = find_proc(pid_b);
    up(&c1_chain_b_go);
    if (proc_b == NULL ||
        c1_wait_for_waiter(&c1_mutex_r3, proc_b) != 0 ||
        tracked_mutex_wait_count(&c1_mutex_r3) != 1 ||
        tracked_mutex_owner_pid(&c1_mutex_r3) != pid_c)
    {
        cprintf("[Challenge1] Failed to establish B waiting on C1_R3\n");
        c1_cancel_acyclic_requests();
        c1_reap_three(pid_c, pid_b, pid_a);
        c1_destroy_three_mutexes();
        return -E_INVAL;
    }
    cprintf("[Challenge1] Confirmed PID %d waits for C1_R3 held by PID %d\n",
            pid_b, pid_c);

    up(&c1_chain_c_release);
    int wait_c = do_wait(pid_c, NULL);
    int wait_b = do_wait(pid_b, NULL);
    int wait_a = do_wait(pid_a, NULL);
    int owner_r1 = tracked_mutex_owner_pid(&c1_mutex_r1);
    int owner_r2 = tracked_mutex_owner_pid(&c1_mutex_r2);
    int owner_r3 = tracked_mutex_owner_pid(&c1_mutex_r3);
    int waiters_r1 = tracked_mutex_wait_count(&c1_mutex_r1);
    int waiters_r2 = tracked_mutex_wait_count(&c1_mutex_r2);
    int waiters_r3 = tracked_mutex_wait_count(&c1_mutex_r3);
    int queues_empty = owner_r1 == -1 && owner_r2 == -1 && owner_r3 == -1 &&
                       waiters_r1 == 0 && waiters_r2 == 0 &&
                       waiters_r3 == 0;
    int destroy_ret = c1_destroy_three_mutexes();

    if (wait_c != 0 || wait_b != 0 || wait_a != 0 ||
        c1_chain_a_r1_ret != 0 || c1_chain_a_r2_ret != 0 ||
        c1_chain_a_unlock_r2_ret != 0 ||
        c1_chain_a_unlock_r1_ret != 0 ||
        c1_chain_b_r2_ret != 0 || c1_chain_b_r3_ret != 0 ||
        c1_chain_b_unlock_r3_ret != 0 ||
        c1_chain_b_unlock_r2_ret != 0 ||
        c1_chain_c_r3_ret != 0 || c1_chain_c_unlock_r3_ret != 0 ||
        !queues_empty || destroy_ret != 0)
    {
        ok = 0;
    }

    if (ok)
    {
        cprintf("[Challenge1] Acyclic wait chain test: PASS\n");
        return 0;
    }
    cprintf("[Challenge1] Acyclic wait chain test: FAIL\n");
    return -E_INVAL;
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
    case LAB7_C1_THREE_THREAD_DEADLOCK:
        return c1_run_three_thread_deadlock();
    case LAB7_C1_ACYCLIC_WAIT_CHAIN:
        return c1_run_acyclic_wait_chain();
    default:
        return -E_INVAL;
    }
}
