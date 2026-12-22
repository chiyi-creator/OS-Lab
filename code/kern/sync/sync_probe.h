#ifndef __KERN_SYNC_SYNC_PROBE_H__
#define __KERN_SYNC_SYNC_PROBE_H__

#include <defs.h>
#include <wait.h>

#define SYNC_PROBE_MAX_RESOURCES 16U
#define SYNC_PROBE_MAX_CRITICAL_SECTIONS 16U
#define SYNC_PROBE_CRITICAL_COUNTER_MAX 0x7FFFFFFFU
#define WT_SYNC_PROBE 0x00000200U

struct proc_struct;

/*
 * A non-recursive mutex tracked by the deadlock probe.
 *
 * Calling and lifetime constraints:
 * - tracked_mutex_lock() is for normal kernel-thread context with interrupts
 *   enabled; contention blocks uninterruptibly on WT_SYNC_PROBE.
 * - An owner must remain alive and unlock before returning or exiting.
 * - A mutex may be destroyed only after unlocking and after all waiters have
 *   received ownership and left the wait queue.
 * - Names must stay valid until tracked_mutex_destroy(), and the mutex storage
 *   must not be reused while it is registered.
 * - sync_probe_init() resets the registry and is only for startup or tests
 *   before any resources are registered.
 */
typedef struct tracked_mutex {
    const char *name;
    struct proc_struct *owner;
    wait_queue_t wait_queue;
    unsigned int id;
    int registered;
} tracked_mutex_t;

/*
 * A non-recursive critical section observed by the reentry/overlap probe.
 *
 * Calling and lifetime constraints:
 * - tracked_critical_enter() is for normal kernel-thread context with
 *   interrupts enabled; a detected violation enters the interactive monitor.
 * - tracked_critical_leave() is non-blocking, uses only a short interrupt mask
 *   for registry/state updates, and must be called by the active owner.
 * - An owner must remain alive and leave before returning or exiting.
 * - Names must stay valid and object storage must not be reused while the
 *   critical section is registered. Reinitializing an active object is
 *   rejected without changing its state.
 * - total_entries saturates at SYNC_PROBE_CRITICAL_COUNTER_MAX instead of
 *   wrapping after long-running repeated entries.
 * - Critical sections use a registry independent from tracked mutexes and
 *   sync_probe_init() does not bulk-reset it.
 */
typedef struct tracked_critical {
    const char *name;
    unsigned int id;
    struct proc_struct *owner;
    unsigned int active_count;
    unsigned int total_entries;
    int registered;
} tracked_critical_t;

void sync_probe_init(void);
int tracked_mutex_init(tracked_mutex_t *mutex, const char *name);
int tracked_mutex_lock(tracked_mutex_t *mutex);
int tracked_mutex_unlock(tracked_mutex_t *mutex);
int tracked_mutex_destroy(tracked_mutex_t *mutex);

int tracked_mutex_owner_pid(const tracked_mutex_t *mutex);
int tracked_mutex_wait_count(const tracked_mutex_t *mutex);
int tracked_mutex_is_waiting(const tracked_mutex_t *mutex,
                             struct proc_struct *proc);

int tracked_critical_init(tracked_critical_t *critical, const char *name);
int tracked_critical_enter(tracked_critical_t *critical);
int tracked_critical_leave(tracked_critical_t *critical);
int tracked_critical_destroy(tracked_critical_t *critical);

int tracked_critical_owner_pid(const tracked_critical_t *critical);
int tracked_critical_active_count(const tracked_critical_t *critical);
int tracked_critical_total_entries(const tracked_critical_t *critical);

int check_deadlock_run(int mode);
int check_critical_run(int mode);

#endif /* !__KERN_SYNC_SYNC_PROBE_H__ */
