#include <defs.h>
#include <list.h>
#include <proc.h>
#include <assert.h>
#include <default_sched.h>

#define BIG_STRIDE 0x7FFFFFFFU

static int
proc_stride_comp_f(void *a, void *b)
{
    struct proc_struct *proc_a = le2proc(a, lab6_run_pool);
    struct proc_struct *proc_b = le2proc(b, lab6_run_pool);

    /*
     * Unsigned subtraction preserves comparison order for logical strides
     * whose pairwise span is less than 2^31.
     */
    uint32_t diff = proc_a->lab6_stride - proc_b->lab6_stride;
    if (diff == 0)
    {
        return 0;
    }
    return (diff & 0x80000000U) ? -1 : 1;
}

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

static void
stride_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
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
}

static void
stride_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    assert(proc->rq == rq);
    assert(rq->proc_num > 0);

    rq->lab6_run_pool = skew_heap_remove(rq->lab6_run_pool,
                                        &proc->lab6_run_pool,
                                        proc_stride_comp_f);
    /* Removal leaves the detached node's links intact. */
    skew_heap_init(&proc->lab6_run_pool);
    proc->rq = NULL;
    rq->proc_num--;
}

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
    /* Keep advancing even when priority exceeds BIG_STRIDE. */
    if (pass == 0)
    {
        pass = 1;
    }

    /* schedule() removes this root immediately with interrupts disabled. */
    proc->lab6_stride += pass;
    return proc;
}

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

struct sched_class stride_sched_class = {
    .name = "stride_scheduler",
    .init = stride_init,
    .enqueue = stride_enqueue,
    .dequeue = stride_dequeue,
    .pick_next = stride_pick_next,
    .proc_tick = stride_proc_tick,
};
