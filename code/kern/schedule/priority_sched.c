#include <assert.h>
#include <list.h>
#include <proc.h>
#include <priority_sched.h>

// 2413788: strict fixed-priority scheduling with round robin within each level.

static void
priority_init(struct run_queue *rq)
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

static void
priority_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL && proc != idleproc);
    assert(rq->max_time_slice > 0);
    assert(proc->rq == NULL);
    assert(list_empty(&proc->run_link));

    if (proc->time_slice <= 0 || proc->time_slice > rq->max_time_slice)
    {
        proc->time_slice = rq->max_time_slice;
    }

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

    /* Ask the framework to switch at its next safe scheduling point. */
    if (current != NULL && current != proc && current->state == PROC_RUNNABLE &&
        (current == idleproc || proc->lab6_priority > current->lab6_priority))
    {
        current->need_resched = 1;
    }
}

static void
priority_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(!list_empty(&proc->run_link));
    assert(rq->proc_num > 0);

    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;
}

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

static void
priority_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);

    if (proc->time_slice > 0)
    {
        proc->time_slice--;
    }

    /* Recheck the queue in case the running process lowered its priority. */
    struct proc_struct *next = priority_pick_next(rq);
    if (proc->time_slice <= 0 ||
        (next != NULL && next->lab6_priority > proc->lab6_priority))
    {
        proc->need_resched = 1;
    }
}

struct sched_class priority_sched_class = {
    .name = "priority_scheduler",
    .init = priority_init,
    .enqueue = priority_enqueue,
    .dequeue = priority_dequeue,
    .pick_next = priority_pick_next,
    .proc_tick = priority_proc_tick,
};
