#include <sync_probe.h>
#include <error.h>
#include <kmonitor.h>
#include <list.h>
#include <proc.h>
#include <riscv.h>
#include <stdio.h>
#include <string.h>
#include <sync.h>
#include <wait.h>

#define SYNC_PROBE_MAX_PATH (SYNC_PROBE_MAX_RESOURCES + 1)

enum sync_probe_cycle_result {
    SYNC_PROBE_NO_CYCLE = 0,
    SYNC_PROBE_CYCLE_FOUND,
    SYNC_PROBE_PATH_LIMIT,
    SYNC_PROBE_STATE_ERROR,
};

enum sync_probe_wait_lookup {
    SYNC_PROBE_WAIT_NOT_FOUND = 0,
    SYNC_PROBE_WAIT_FOUND,
    SYNC_PROBE_WAIT_STATE_ERROR,
};

typedef struct {
    const char *name;
    unsigned int id;
    int owner_pid;
    unsigned int waiter_count;
    unsigned int waiter_stored;
    int waiter_overflow;
    int waiter_pids[SYNC_PROBE_MAX_RESOURCES];
} sync_probe_resource_report_t;

typedef struct {
    int from_pid;
    int to_pid;
    const char *resource_name;
    int pending;
} sync_probe_edge_report_t;

typedef struct {
    int requester_pid;
    int requested_owner_pid;
    const char *requested_name;
    int self_deadlock;
    unsigned int resource_count;
    sync_probe_resource_report_t resources[SYNC_PROBE_MAX_RESOURCES];
    unsigned int edge_count;
    sync_probe_edge_report_t edges[SYNC_PROBE_MAX_PATH];
    unsigned int path_count;
    int path_pids[SYNC_PROBE_MAX_PATH];
} sync_probe_deadlock_report_t;

typedef struct {
    const char *name;
    unsigned int id;
    int owner_pid;
    int entering_pid;
    unsigned int active_before;
    unsigned int active_if_admitted;
    unsigned int total_entries;
    int reentry;
} sync_probe_critical_report_t;

static tracked_mutex_t *sync_probe_resources[SYNC_PROBE_MAX_RESOURCES];
static tracked_critical_t *
    sync_probe_criticals[SYNC_PROBE_MAX_CRITICAL_SECTIONS];

static int
sync_probe_find_slot_locked(const tracked_mutex_t *mutex)
{
    for (unsigned int i = 0; i < SYNC_PROBE_MAX_RESOURCES; i++)
    {
        if (sync_probe_resources[i] == mutex)
        {
            return (int)i;
        }
    }
    return -1;
}

static int
sync_probe_find_critical_slot_locked(const tracked_critical_t *critical)
{
    for (unsigned int i = 0; i < SYNC_PROBE_MAX_CRITICAL_SECTIONS; i++)
    {
        if (sync_probe_criticals[i] == critical)
        {
            return (int)i;
        }
    }
    return -1;
}

void
sync_probe_init(void)
{
    /*
     * The tracked critical-section registry is intentionally independent and
     * is never bulk-reset here, so an active critical section cannot be
     * silently lost.
     */
    bool intr_flag;
    local_intr_save(intr_flag);
    for (unsigned int i = 0; i < SYNC_PROBE_MAX_RESOURCES; i++)
    {
        sync_probe_resources[i] = NULL;
    }
    local_intr_restore(intr_flag);
}

int
tracked_mutex_init(tracked_mutex_t *mutex, const char *name)
{
    if (mutex == NULL || name == NULL || name[0] == '\0')
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int slot = -1;
    int ret = 0;
    local_intr_save(intr_flag);
    for (unsigned int i = 0; i < SYNC_PROBE_MAX_RESOURCES; i++)
    {
        tracked_mutex_t *resource = sync_probe_resources[i];
        if (resource == mutex)
        {
            ret = -E_BUSY;
            goto out;
        }
        if (resource != NULL && strcmp(resource->name, name) == 0)
        {
            ret = -E_EXISTS;
            goto out;
        }
        if (resource == NULL && slot < 0)
        {
            slot = (int)i;
        }
    }
    if (slot < 0)
    {
        ret = -E_NO_MEM;
        goto out;
    }

    memset(mutex, 0, sizeof(*mutex));
    mutex->name = name;
    wait_queue_init(&(mutex->wait_queue));
    mutex->id = (unsigned int)slot + 1;
    mutex->registered = 1;
    sync_probe_resources[slot] = mutex;

out:
    local_intr_restore(intr_flag);
    return ret;
}

int
tracked_mutex_destroy(tracked_mutex_t *mutex)
{
    if (mutex == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int ret = 0;
    local_intr_save(intr_flag);
    int slot = sync_probe_find_slot_locked(mutex);
    if (slot < 0)
    {
        ret = -E_INVAL;
    }
    else if (mutex->owner != NULL || !wait_queue_empty(&(mutex->wait_queue)))
    {
        ret = -E_BUSY;
    }
    else
    {
        sync_probe_resources[slot] = NULL;
        mutex->name = NULL;
        mutex->owner = NULL;
        mutex->id = 0;
        mutex->registered = 0;
    }
    local_intr_restore(intr_flag);
    return ret;
}

int
tracked_mutex_owner_pid(const tracked_mutex_t *mutex)
{
    if (mutex == NULL)
    {
        return -1;
    }

    bool intr_flag;
    int pid = -1;
    local_intr_save(intr_flag);
    if (sync_probe_find_slot_locked(mutex) >= 0 && mutex->owner != NULL)
    {
        pid = mutex->owner->pid;
    }
    local_intr_restore(intr_flag);
    return pid;
}

int
tracked_mutex_wait_count(const tracked_mutex_t *mutex)
{
    if (mutex == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int count = -E_INVAL;
    local_intr_save(intr_flag);
    if (sync_probe_find_slot_locked(mutex) >= 0)
    {
        count = 0;
        list_entry_t *head =
            (list_entry_t *)&(mutex->wait_queue.wait_head);
        for (list_entry_t *le = list_next(head); le != head;
             le = list_next(le))
        {
            count++;
        }
    }
    local_intr_restore(intr_flag);
    return count;
}

int
tracked_mutex_is_waiting(const tracked_mutex_t *mutex,
                         struct proc_struct *proc)
{
    if (mutex == NULL || proc == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int found = -E_INVAL;
    local_intr_save(intr_flag);
    if (sync_probe_find_slot_locked(mutex) >= 0)
    {
        found = 0;
        list_entry_t *head =
            (list_entry_t *)&(mutex->wait_queue.wait_head);
        for (list_entry_t *le = list_next(head); le != head;
             le = list_next(le))
        {
            wait_t *wait = le2wait(le, wait_link);
            if (wait->proc == proc)
            {
                found = 1;
                break;
            }
        }
    }
    local_intr_restore(intr_flag);
    return found;
}

static int
sync_probe_find_waiting_resource_locked(struct proc_struct *proc,
                                         tracked_mutex_t **resource_store)
{
    tracked_mutex_t *found = NULL;
    *resource_store = NULL;

    for (unsigned int i = 0; i < SYNC_PROBE_MAX_RESOURCES; i++)
    {
        tracked_mutex_t *resource = sync_probe_resources[i];
        if (resource == NULL)
        {
            continue;
        }
        list_entry_t *head = &(resource->wait_queue.wait_head);
        for (list_entry_t *le = list_next(head); le != head;
             le = list_next(le))
        {
            wait_t *wait = le2wait(le, wait_link);
            if (wait->proc == proc)
            {
                if (found != NULL || wait->proc == NULL ||
                    wait->wait_queue != &(resource->wait_queue) ||
                    wait->proc->state != PROC_SLEEPING ||
                    wait->proc->wait_state != WT_SYNC_PROBE)
                {
                    return SYNC_PROBE_WAIT_STATE_ERROR;
                }
                found = resource;
            }
        }
    }

    if (found != NULL)
    {
        *resource_store = found;
        return SYNC_PROBE_WAIT_FOUND;
    }
    return SYNC_PROBE_WAIT_NOT_FOUND;
}

static void
sync_probe_snapshot_resources_locked(sync_probe_deadlock_report_t *report)
{
    report->resource_count = 0;
    for (unsigned int i = 0; i < SYNC_PROBE_MAX_RESOURCES; i++)
    {
        tracked_mutex_t *resource = sync_probe_resources[i];
        if (resource == NULL)
        {
            continue;
        }

        sync_probe_resource_report_t *item =
            &(report->resources[report->resource_count++]);
        item->name = resource->name;
        item->id = resource->id;
        item->owner_pid =
            resource->owner != NULL ? resource->owner->pid : -1;

        list_entry_t *head = &(resource->wait_queue.wait_head);
        for (list_entry_t *le = list_next(head); le != head;
             le = list_next(le))
        {
            wait_t *wait = le2wait(le, wait_link);
            item->waiter_count++;
            if (wait->proc != NULL &&
                item->waiter_stored < SYNC_PROBE_MAX_RESOURCES)
            {
                item->waiter_pids[item->waiter_stored++] =
                    wait->proc->pid;
            }
            else
            {
                item->waiter_overflow = 1;
            }
        }
    }
}

static int
sync_probe_check_cycle_locked(tracked_mutex_t *requested,
                              struct proc_struct *requester,
                              sync_probe_deadlock_report_t *report)
{
    memset(report, 0, sizeof(*report));
    report->requester_pid = requester->pid;
    report->requested_name = requested->name;
    report->requested_owner_pid =
        requested->owner != NULL ? requested->owner->pid : -1;

    report->path_pids[report->path_count++] = requester->pid;
    report->edges[report->edge_count].from_pid = requester->pid;
    report->edges[report->edge_count].to_pid = report->requested_owner_pid;
    report->edges[report->edge_count].resource_name = requested->name;
    report->edges[report->edge_count].pending = 1;
    report->edge_count++;

    if (requested->owner == requester)
    {
        report->self_deadlock = 1;
        report->path_pids[report->path_count++] = requester->pid;
        sync_probe_snapshot_resources_locked(report);
        return SYNC_PROBE_CYCLE_FOUND;
    }

    struct proc_struct *seen[SYNC_PROBE_MAX_PATH];
    seen[0] = requester;
    unsigned int seen_count = 1;
    struct proc_struct *cursor = requested->owner;

    for (;;)
    {
        if (cursor == requester)
        {
            if (report->path_count >= SYNC_PROBE_MAX_PATH)
            {
                return SYNC_PROBE_PATH_LIMIT;
            }
            report->path_pids[report->path_count++] = requester->pid;
            sync_probe_snapshot_resources_locked(report);
            return SYNC_PROBE_CYCLE_FOUND;
        }
        if (cursor == NULL || cursor->state == PROC_UNINIT ||
            cursor->state == PROC_ZOMBIE)
        {
            return SYNC_PROBE_STATE_ERROR;
        }
        for (unsigned int i = 0; i < seen_count; i++)
        {
            if (seen[i] == cursor)
            {
                return SYNC_PROBE_STATE_ERROR;
            }
        }
        if (seen_count >= SYNC_PROBE_MAX_PATH ||
            report->path_count >= SYNC_PROBE_MAX_PATH)
        {
            return SYNC_PROBE_PATH_LIMIT;
        }

        seen[seen_count++] = cursor;
        report->path_pids[report->path_count++] = cursor->pid;

        tracked_mutex_t *waited = NULL;
        int lookup =
            sync_probe_find_waiting_resource_locked(cursor, &waited);
        if (lookup == SYNC_PROBE_WAIT_STATE_ERROR)
        {
            return SYNC_PROBE_STATE_ERROR;
        }
        if (lookup == SYNC_PROBE_WAIT_NOT_FOUND)
        {
            return SYNC_PROBE_NO_CYCLE;
        }
        if (waited->owner == NULL)
        {
            return SYNC_PROBE_STATE_ERROR;
        }
        if (report->edge_count >= SYNC_PROBE_MAX_PATH)
        {
            return SYNC_PROBE_PATH_LIMIT;
        }

        report->edges[report->edge_count].from_pid = cursor->pid;
        report->edges[report->edge_count].to_pid = waited->owner->pid;
        report->edges[report->edge_count].resource_name = waited->name;
        report->edges[report->edge_count].pending = 0;
        report->edge_count++;
        cursor = waited->owner;
    }
}

static void __noreturn
sync_probe_enter_monitor(const sync_probe_deadlock_report_t *report)
{
    cprintf("[Challenge1] DEADLOCK DETECTED\n");
    if (report->self_deadlock)
    {
        cprintf("[Challenge1] Self-deadlock on non-recursive mutex %s\n",
                report->requested_name);
    }

    for (unsigned int i = 0; i < report->resource_count; i++)
    {
        const sync_probe_resource_report_t *item = &(report->resources[i]);
        cprintf("[Challenge1] Resource %s (id=%u): owner PID = %d, "
                "waiting PIDs =",
                item->name, item->id, item->owner_pid);
        if (item->waiter_stored == 0)
        {
            cprintf(" none");
        }
        else
        {
            for (unsigned int j = 0; j < item->waiter_stored; j++)
            {
                cprintf(" %d", item->waiter_pids[j]);
            }
            if (item->waiter_overflow)
            {
                cprintf(" ...");
            }
        }
        cprintf("\n");
    }

    for (unsigned int i = 0; i < report->edge_count; i++)
    {
        const sync_probe_edge_report_t *edge = &(report->edges[i]);
        if (edge->pending)
        {
            cprintf("[Challenge1] PID %d requests %s held by PID %d "
                    "(pending wait)\n",
                    edge->from_pid, edge->resource_name, edge->to_pid);
        }
        else
        {
            cprintf("[Challenge1] PID %d waits for %s held by PID %d\n",
                    edge->from_pid, edge->resource_name, edge->to_pid);
        }
    }

    cprintf("[Challenge1] Cycle:");
    for (unsigned int i = 0; i < report->path_count; i++)
    {
        if (i != 0)
        {
            cprintf(" ->");
        }
        cprintf(" PID %d", report->path_pids[i]);
    }
    cprintf("\n");

    for (;;)
    {
        kmonitor(NULL);
    }
}

int
tracked_mutex_lock(tracked_mutex_t *mutex)
{
    if (mutex == NULL || current == NULL ||
        !(read_csr(sstatus) & SSTATUS_SIE))
    {
        return -E_INVAL;
    }

    bool intr_flag;
    local_intr_save(intr_flag);
    if (sync_probe_find_slot_locked(mutex) < 0)
    {
        local_intr_restore(intr_flag);
        return -E_INVAL;
    }
    if (mutex->owner == NULL)
    {
        mutex->owner = current;
        local_intr_restore(intr_flag);
        return 0;
    }

    sync_probe_deadlock_report_t report;
    int cycle =
        sync_probe_check_cycle_locked(mutex, current, &report);
    if (cycle == SYNC_PROBE_CYCLE_FOUND)
    {
        local_intr_restore(intr_flag);
        sync_probe_enter_monitor(&report);
    }
    if (cycle != SYNC_PROBE_NO_CYCLE)
    {
        local_intr_restore(intr_flag);
        cprintf("[Challenge1] PROBE ERROR: %s; request rejected\n",
                cycle == SYNC_PROBE_PATH_LIMIT
                    ? "wait-for path exceeds probe capacity"
                    : "inconsistent wait-for state");
        return -E_INVAL;
    }

    wait_t wait;
    wait_current_set(&(mutex->wait_queue), &wait, WT_SYNC_PROBE);
    local_intr_restore(intr_flag);

    schedule();

    local_intr_save(intr_flag);
    wait_current_del(&(mutex->wait_queue), &wait);
    int acquired =
        sync_probe_find_slot_locked(mutex) >= 0 &&
        mutex->owner == current && wait.wakeup_flags == WT_SYNC_PROBE;
    local_intr_restore(intr_flag);

    if (!acquired)
    {
        cprintf("[Challenge1] PROBE ERROR: invalid wakeup for PID %d\n",
                current->pid);
        return -E_INVAL;
    }
    return 0;
}

int
tracked_mutex_unlock(tracked_mutex_t *mutex)
{
    if (mutex == NULL || current == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int ret = 0;
    local_intr_save(intr_flag);
    if (sync_probe_find_slot_locked(mutex) < 0 ||
        mutex->owner != current)
    {
        ret = -E_INVAL;
        goto out;
    }

    wait_t *next = wait_queue_first(&(mutex->wait_queue));
    if (next == NULL)
    {
        mutex->owner = NULL;
    }
    else
    {
        struct proc_struct *next_owner = next->proc;
        if (next_owner == NULL || next_owner->state != PROC_SLEEPING ||
            next_owner->wait_state != WT_SYNC_PROBE)
        {
            ret = -E_INVAL;
            goto out;
        }

        mutex->owner = next_owner;
        wakeup_wait(&(mutex->wait_queue), next, WT_SYNC_PROBE, 1);
    }

out:
    local_intr_restore(intr_flag);
    return ret;
}

int
tracked_critical_init(tracked_critical_t *critical, const char *name)
{
    if (critical == NULL || name == NULL || name[0] == '\0')
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int slot = -1;
    int ret = 0;
    local_intr_save(intr_flag);
    for (unsigned int i = 0; i < SYNC_PROBE_MAX_CRITICAL_SECTIONS; i++)
    {
        tracked_critical_t *registered = sync_probe_criticals[i];
        if (registered == critical)
        {
            ret = -E_BUSY;
            goto out;
        }
        if (registered != NULL && strcmp(registered->name, name) == 0)
        {
            ret = -E_EXISTS;
            goto out;
        }
        if (registered == NULL && slot < 0)
        {
            slot = (int)i;
        }
    }
    if (slot < 0)
    {
        ret = -E_NO_MEM;
        goto out;
    }

    memset(critical, 0, sizeof(*critical));
    critical->name = name;
    critical->id = (unsigned int)slot + 1;
    critical->registered = 1;
    sync_probe_criticals[slot] = critical;

out:
    local_intr_restore(intr_flag);
    return ret;
}

int
tracked_critical_destroy(tracked_critical_t *critical)
{
    if (critical == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int ret = 0;
    local_intr_save(intr_flag);
    int slot = sync_probe_find_critical_slot_locked(critical);
    if (slot < 0)
    {
        ret = -E_INVAL;
    }
    else if (critical->owner != NULL || critical->active_count != 0)
    {
        ret = -E_BUSY;
    }
    else
    {
        sync_probe_criticals[slot] = NULL;
        critical->name = NULL;
        critical->id = 0;
        critical->owner = NULL;
        critical->active_count = 0;
        critical->total_entries = 0;
        critical->registered = 0;
    }
    local_intr_restore(intr_flag);
    return ret;
}

int
tracked_critical_owner_pid(const tracked_critical_t *critical)
{
    if (critical == NULL)
    {
        return -1;
    }

    bool intr_flag;
    int pid = -1;
    local_intr_save(intr_flag);
    if (sync_probe_find_critical_slot_locked(critical) >= 0 &&
        critical->owner != NULL)
    {
        pid = critical->owner->pid;
    }
    local_intr_restore(intr_flag);
    return pid;
}

int
tracked_critical_active_count(const tracked_critical_t *critical)
{
    if (critical == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int count = -E_INVAL;
    local_intr_save(intr_flag);
    if (sync_probe_find_critical_slot_locked(critical) >= 0)
    {
        count = critical->active_count > SYNC_PROBE_CRITICAL_COUNTER_MAX
                    ? (int)SYNC_PROBE_CRITICAL_COUNTER_MAX
                    : (int)critical->active_count;
    }
    local_intr_restore(intr_flag);
    return count;
}

int
tracked_critical_total_entries(const tracked_critical_t *critical)
{
    if (critical == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int entries = -E_INVAL;
    local_intr_save(intr_flag);
    if (sync_probe_find_critical_slot_locked(critical) >= 0)
    {
        entries = critical->total_entries > SYNC_PROBE_CRITICAL_COUNTER_MAX
                      ? (int)SYNC_PROBE_CRITICAL_COUNTER_MAX
                      : (int)critical->total_entries;
    }
    local_intr_restore(intr_flag);
    return entries;
}

static void __noreturn
sync_probe_enter_critical_monitor(const sync_probe_critical_report_t *report)
{
    if (report->reentry)
    {
        cprintf("[Challenge1] CRITICAL SECTION REENTRY DETECTED\n");
    }
    else
    {
        cprintf("[Challenge1] CRITICAL SECTION OVERLAP DETECTED\n");
    }
    cprintf("[Challenge1] Critical section: %s (id=%u)\n",
            report->name, report->id);
    cprintf("[Challenge1] Current owner PID = %d\n", report->owner_pid);
    cprintf("[Challenge1] Entering PID = %d\n", report->entering_pid);
    cprintf("[Challenge1] Active before = %u\n", report->active_before);
    cprintf("[Challenge1] Active if admitted = %u\n",
            report->active_if_admitted);
    cprintf("[Challenge1] Successful entries = %u\n",
            report->total_entries);

    for (;;)
    {
        kmonitor(NULL);
    }
}

int
tracked_critical_enter(tracked_critical_t *critical)
{
    if (critical == NULL || current == NULL ||
        !(read_csr(sstatus) & SSTATUS_SIE))
    {
        return -E_INVAL;
    }

    bool intr_flag;
    local_intr_save(intr_flag);
    int slot = sync_probe_find_critical_slot_locked(critical);
    if (slot < 0)
    {
        local_intr_restore(intr_flag);
        return -E_INVAL;
    }

    if (critical->owner == NULL && critical->active_count == 0)
    {
        critical->owner = current;
        critical->active_count = 1;
        if (critical->total_entries < SYNC_PROBE_CRITICAL_COUNTER_MAX)
        {
            critical->total_entries++;
        }
        local_intr_restore(intr_flag);
        return 0;
    }

    if (critical->owner == NULL || critical->active_count != 1)
    {
        local_intr_restore(intr_flag);
        cprintf("[Challenge1] PROBE ERROR: inconsistent critical-section "
                "state; entry rejected\n");
        return -E_INVAL;
    }

    sync_probe_critical_report_t report = {
        .name = critical->name,
        .id = critical->id,
        .owner_pid = critical->owner->pid,
        .entering_pid = current->pid,
        .active_before = critical->active_count,
        .active_if_admitted = critical->active_count + 1,
        .total_entries = critical->total_entries,
        .reentry = critical->owner == current,
    };
    local_intr_restore(intr_flag);
    sync_probe_enter_critical_monitor(&report);
}

int
tracked_critical_leave(tracked_critical_t *critical)
{
    if (critical == NULL || current == NULL)
    {
        return -E_INVAL;
    }

    bool intr_flag;
    int ret = 0;
    local_intr_save(intr_flag);
    if (sync_probe_find_critical_slot_locked(critical) < 0 ||
        critical->owner == NULL || critical->active_count != 1 ||
        critical->owner != current)
    {
        ret = -E_INVAL;
    }
    else
    {
        critical->owner = NULL;
        critical->active_count = 0;
    }
    local_intr_restore(intr_flag);
    return ret;
}
