#include <defs.h>
#include <error.h>
#include <proc.h>
#include <sem.h>
#include <stdio.h>
#include <sync_probe.h>

enum {
    LAB7_C1_CRITICAL_NORMAL = 4,
    LAB7_C1_CRITICAL_REENTRY = 5,
    LAB7_C1_CRITICAL_OVERLAP = 6,
};

static tracked_mutex_t c1_critical_guard;
static tracked_critical_t c1_critical_section;
static tracked_critical_t c1_duplicate_critical;

static int
c1_wait_for_mutex_waiter(tracked_mutex_t *mutex, struct proc_struct *proc)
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
c1_critical_state(tracked_critical_t *critical, int owner_pid,
                  int active_count, int total_entries)
{
    return tracked_critical_owner_pid(critical) == owner_pid &&
           tracked_critical_active_count(critical) == active_count &&
           tracked_critical_total_entries(critical) == total_entries;
}

/*
 * Mode 4: a real tracked mutex serializes two monitored critical sections.
 */
static semaphore_t c1_cs_a_started;
static semaphore_t c1_cs_a_leave;
static semaphore_t c1_cs_a_done;
static semaphore_t c1_cs_b_start;
static semaphore_t c1_cs_b_entered;
static semaphore_t c1_cs_b_leave;
static semaphore_t c1_cs_b_done;
static volatile int c1_cs_a_lock_ret;
static volatile int c1_cs_a_enter_ret;
static volatile int c1_cs_a_leave_ret;
static volatile int c1_cs_a_unlock_ret;
static volatile int c1_cs_b_lock_ret;
static volatile int c1_cs_b_enter_ret;
static volatile int c1_cs_b_leave_ret;
static volatile int c1_cs_b_unlock_ret;

static int
c1_critical_normal_a(void *arg)
{
    (void)arg;
    c1_cs_a_lock_ret = tracked_mutex_lock(&c1_critical_guard);
    if (c1_cs_a_lock_ret != 0)
    {
        up(&c1_cs_a_started);
        up(&c1_cs_a_done);
        return c1_cs_a_lock_ret;
    }

    c1_cs_a_enter_ret = tracked_critical_enter(&c1_critical_section);
    up(&c1_cs_a_started);
    if (c1_cs_a_enter_ret != 0)
    {
        c1_cs_a_unlock_ret = tracked_mutex_unlock(&c1_critical_guard);
        up(&c1_cs_a_done);
        return c1_cs_a_enter_ret;
    }

    down(&c1_cs_a_leave);
    c1_cs_a_leave_ret = tracked_critical_leave(&c1_critical_section);
    c1_cs_a_unlock_ret = tracked_mutex_unlock(&c1_critical_guard);
    up(&c1_cs_a_done);
    if (c1_cs_a_leave_ret != 0)
    {
        return c1_cs_a_leave_ret;
    }
    return c1_cs_a_unlock_ret;
}

static int
c1_critical_normal_b(void *arg)
{
    (void)arg;
    down(&c1_cs_b_start);
    c1_cs_b_lock_ret = tracked_mutex_lock(&c1_critical_guard);
    if (c1_cs_b_lock_ret != 0)
    {
        up(&c1_cs_b_entered);
        up(&c1_cs_b_done);
        return c1_cs_b_lock_ret;
    }

    c1_cs_b_enter_ret = tracked_critical_enter(&c1_critical_section);
    if (c1_cs_b_enter_ret != 0)
    {
        c1_cs_b_unlock_ret = tracked_mutex_unlock(&c1_critical_guard);
        up(&c1_cs_b_entered);
        up(&c1_cs_b_done);
        return c1_cs_b_enter_ret;
    }

    up(&c1_cs_b_entered);
    down(&c1_cs_b_leave);
    c1_cs_b_leave_ret = tracked_critical_leave(&c1_critical_section);
    c1_cs_b_unlock_ret = tracked_mutex_unlock(&c1_critical_guard);
    up(&c1_cs_b_done);
    if (c1_cs_b_leave_ret != 0)
    {
        return c1_cs_b_leave_ret;
    }
    return c1_cs_b_unlock_ret;
}

static int
c1_run_critical_normal(void)
{
    int ok = 1;
    sync_probe_init();
    sem_init(&c1_cs_a_started, 0);
    sem_init(&c1_cs_a_leave, 0);
    sem_init(&c1_cs_a_done, 0);
    sem_init(&c1_cs_b_start, 0);
    sem_init(&c1_cs_b_entered, 0);
    sem_init(&c1_cs_b_leave, 0);
    sem_init(&c1_cs_b_done, 0);
    c1_cs_a_lock_ret = -E_INVAL;
    c1_cs_a_enter_ret = -E_INVAL;
    c1_cs_a_leave_ret = -E_INVAL;
    c1_cs_a_unlock_ret = -E_INVAL;
    c1_cs_b_lock_ret = -E_INVAL;
    c1_cs_b_enter_ret = -E_INVAL;
    c1_cs_b_leave_ret = -E_INVAL;
    c1_cs_b_unlock_ret = -E_INVAL;

    int ret = tracked_mutex_init(&c1_critical_guard, "C1_CS_GUARD");
    if (ret != 0)
    {
        return ret;
    }
    ret = tracked_critical_init(&c1_critical_section, "C1_CS");
    if (ret != 0)
    {
        tracked_mutex_destroy(&c1_critical_guard);
        return ret;
    }

    int leave_inactive_ret =
        tracked_critical_leave(&c1_critical_section);
    int inactive_state_ok =
        c1_critical_state(&c1_critical_section, -1, 0, 0);
    if (leave_inactive_ret != -E_INVAL || !inactive_state_ok)
    {
        ok = 0;
    }

    int pid_a = kernel_thread(c1_critical_normal_a, NULL, 0);
    if (pid_a <= 0)
    {
        tracked_critical_destroy(&c1_critical_section);
        tracked_mutex_destroy(&c1_critical_guard);
        return -E_NO_FREE_PROC;
    }

    down(&c1_cs_a_started);
    if (c1_cs_a_lock_ret != 0 || c1_cs_a_enter_ret != 0 ||
        !c1_critical_state(&c1_critical_section, pid_a, 1, 1))
    {
        ok = 0;
        up(&c1_cs_a_leave);
        down(&c1_cs_a_done);
        do_wait(pid_a, NULL);
        tracked_critical_destroy(&c1_critical_section);
        tracked_mutex_destroy(&c1_critical_guard);
        return -E_INVAL;
    }

    if (tracked_critical_init(&c1_critical_section, "C1_CS_REINIT") !=
        -E_BUSY)
    {
        ok = 0;
    }
    if (tracked_critical_init(&c1_duplicate_critical, "C1_CS") !=
        -E_EXISTS)
    {
        tracked_critical_destroy(&c1_duplicate_critical);
        ok = 0;
    }
    int wrong_leave_ret =
        tracked_critical_leave(&c1_critical_section);
    int active_state_ok =
        c1_critical_state(&c1_critical_section, pid_a, 1, 1);
    if (wrong_leave_ret != -E_INVAL || !active_state_ok)
    {
        ok = 0;
    }
    int destroy_active_ret =
        tracked_critical_destroy(&c1_critical_section);
    int destroy_state_ok =
        c1_critical_state(&c1_critical_section, pid_a, 1, 1);
    if (destroy_active_ret != -E_BUSY || !destroy_state_ok)
    {
        ok = 0;
    }

    int pid_b = kernel_thread(c1_critical_normal_b, NULL, 0);
    if (pid_b <= 0)
    {
        up(&c1_cs_a_leave);
        down(&c1_cs_a_done);
        do_wait(pid_a, NULL);
        tracked_critical_destroy(&c1_critical_section);
        tracked_mutex_destroy(&c1_critical_guard);
        return -E_NO_FREE_PROC;
    }

    struct proc_struct *proc_b = find_proc(pid_b);
    up(&c1_cs_b_start);
    if (proc_b == NULL ||
        c1_wait_for_mutex_waiter(&c1_critical_guard, proc_b) != 0 ||
        tracked_mutex_wait_count(&c1_critical_guard) != 1 ||
        tracked_mutex_owner_pid(&c1_critical_guard) != pid_a ||
        !c1_critical_state(&c1_critical_section, pid_a, 1, 1))
    {
        ok = 0;
    }

    up(&c1_cs_a_leave);
    down(&c1_cs_b_entered);
    if (c1_cs_b_lock_ret != 0 || c1_cs_b_enter_ret != 0)
    {
        ok = 0;
    }
    else
    {
        if (tracked_mutex_owner_pid(&c1_critical_guard) != pid_b ||
            tracked_mutex_wait_count(&c1_critical_guard) != 0 ||
            !c1_critical_state(&c1_critical_section, pid_b, 1, 2))
        {
            ok = 0;
        }
        up(&c1_cs_b_leave);
    }

    down(&c1_cs_b_done);
    down(&c1_cs_a_done);
    int wait_a = do_wait(pid_a, NULL);
    int wait_b = do_wait(pid_b, NULL);
    if (wait_a != 0 || wait_b != 0 ||
        c1_cs_a_leave_ret != 0 || c1_cs_a_unlock_ret != 0 ||
        c1_cs_b_leave_ret != 0 || c1_cs_b_unlock_ret != 0 ||
        tracked_mutex_owner_pid(&c1_critical_guard) != -1 ||
        tracked_mutex_wait_count(&c1_critical_guard) != 0 ||
        !c1_critical_state(&c1_critical_section, -1, 0, 2))
    {
        ok = 0;
    }

    if (tracked_critical_destroy(&c1_critical_section) != 0)
    {
        ok = 0;
    }
    if (tracked_mutex_destroy(&c1_critical_guard) != 0)
    {
        ok = 0;
    }

    if (ok)
    {
        cprintf("[Challenge1] Normal critical section test: PASS "
                "(entries=2, active=0, owner=none)\n");
        return 0;
    }
    cprintf("[Challenge1] Normal critical section test: FAIL\n");
    return -E_INVAL;
}

/*
 * Mode 5: the same thread enters an active critical section again.
 */
static semaphore_t c1_reentry_entered;
static semaphore_t c1_reentry_continue;
static volatile int c1_reentry_first_ret;
static volatile int c1_reentry_second_ret;

static int
c1_critical_reentry_thread(void *arg)
{
    (void)arg;
    c1_reentry_first_ret =
        tracked_critical_enter(&c1_critical_section);
    if (c1_reentry_first_ret != 0)
    {
        up(&c1_reentry_entered);
        return c1_reentry_first_ret;
    }

    up(&c1_reentry_entered);
    down(&c1_reentry_continue);
    c1_reentry_second_ret =
        tracked_critical_enter(&c1_critical_section);
    if (c1_reentry_second_ret == 0)
    {
        tracked_critical_leave(&c1_critical_section);
        cprintf("[Challenge1] Critical-section reentry was not detected\n");
        return -E_INVAL;
    }
    return c1_reentry_second_ret;
}

static int
c1_run_critical_reentry(void)
{
    sem_init(&c1_reentry_entered, 0);
    sem_init(&c1_reentry_continue, 0);
    c1_reentry_first_ret = -E_INVAL;
    c1_reentry_second_ret = -E_INVAL;

    int ret = tracked_critical_init(&c1_critical_section, "C1_CS");
    if (ret != 0)
    {
        return ret;
    }

    int pid = kernel_thread(c1_critical_reentry_thread, NULL, 0);
    if (pid <= 0)
    {
        tracked_critical_destroy(&c1_critical_section);
        return -E_NO_FREE_PROC;
    }

    down(&c1_reentry_entered);
    if (c1_reentry_first_ret != 0 ||
        !c1_critical_state(&c1_critical_section, pid, 1, 1))
    {
        up(&c1_reentry_continue);
        do_wait(pid, NULL);
        tracked_critical_destroy(&c1_critical_section);
        return -E_INVAL;
    }

    up(&c1_reentry_continue);
    int exit_code = 0;
    ret = do_wait(pid, &exit_code);
    int destroy_ret = tracked_critical_destroy(&c1_critical_section);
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
 * Mode 6: two threads attempt to occupy the same critical section.
 */
static semaphore_t c1_overlap_a_entered;
static semaphore_t c1_overlap_a_release;
static semaphore_t c1_overlap_b_start;
static volatile int c1_overlap_a_enter_ret;
static volatile int c1_overlap_a_leave_ret;
static volatile int c1_overlap_b_enter_ret;
static volatile int c1_overlap_b_leave_ret;

static int
c1_critical_overlap_a(void *arg)
{
    (void)arg;
    c1_overlap_a_enter_ret =
        tracked_critical_enter(&c1_critical_section);
    up(&c1_overlap_a_entered);
    if (c1_overlap_a_enter_ret != 0)
    {
        return c1_overlap_a_enter_ret;
    }

    down(&c1_overlap_a_release);
    c1_overlap_a_leave_ret =
        tracked_critical_leave(&c1_critical_section);
    return c1_overlap_a_leave_ret;
}

static int
c1_critical_overlap_b(void *arg)
{
    (void)arg;
    down(&c1_overlap_b_start);
    c1_overlap_b_enter_ret =
        tracked_critical_enter(&c1_critical_section);
    if (c1_overlap_b_enter_ret == 0)
    {
        c1_overlap_b_leave_ret =
            tracked_critical_leave(&c1_critical_section);
        cprintf("[Challenge1] Critical-section overlap was not detected\n");
        return -E_INVAL;
    }
    return c1_overlap_b_enter_ret;
}

static int
c1_run_critical_overlap(void)
{
    sem_init(&c1_overlap_a_entered, 0);
    sem_init(&c1_overlap_a_release, 0);
    sem_init(&c1_overlap_b_start, 0);
    c1_overlap_a_enter_ret = -E_INVAL;
    c1_overlap_a_leave_ret = -E_INVAL;
    c1_overlap_b_enter_ret = -E_INVAL;
    c1_overlap_b_leave_ret = -E_INVAL;

    int ret = tracked_critical_init(&c1_critical_section, "C1_CS");
    if (ret != 0)
    {
        return ret;
    }

    int pid_a = kernel_thread(c1_critical_overlap_a, NULL, 0);
    if (pid_a <= 0)
    {
        tracked_critical_destroy(&c1_critical_section);
        return -E_NO_FREE_PROC;
    }

    down(&c1_overlap_a_entered);
    if (c1_overlap_a_enter_ret != 0 ||
        !c1_critical_state(&c1_critical_section, pid_a, 1, 1))
    {
        up(&c1_overlap_a_release);
        do_wait(pid_a, NULL);
        tracked_critical_destroy(&c1_critical_section);
        return -E_INVAL;
    }

    int pid_b = kernel_thread(c1_critical_overlap_b, NULL, 0);
    if (pid_b <= 0)
    {
        up(&c1_overlap_a_release);
        do_wait(pid_a, NULL);
        tracked_critical_destroy(&c1_critical_section);
        return -E_NO_FREE_PROC;
    }

    cprintf("[Challenge1] Confirmed PID %d owns C1_CS while PID %d requests "
            "entry\n", pid_a, pid_b);
    up(&c1_overlap_b_start);

    int exit_code = 0;
    ret = do_wait(pid_b, &exit_code);
    up(&c1_overlap_a_release);
    int wait_a = do_wait(pid_a, NULL);
    int destroy_ret = tracked_critical_destroy(&c1_critical_section);
    if (ret != 0)
    {
        return ret;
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

int
check_critical_run(int mode)
{
    switch (mode)
    {
    case LAB7_C1_CRITICAL_NORMAL:
        return c1_run_critical_normal();
    case LAB7_C1_CRITICAL_REENTRY:
        return c1_run_critical_reentry();
    case LAB7_C1_CRITICAL_OVERLAP:
        return c1_run_critical_overlap();
    default:
        return -E_INVAL;
    }
}
