#include <assert.h>
#include <proc.h>
#include <sched.h>
#include <sjf_sched.h>

// 2413669: non-preemptive SJF with an exponential CPU-burst predictor.

#define SJF_ALPHA_NUM 1
#define SJF_ALPHA_DEN 2
#define SJF_UINT32_MAX ((uint32_t)-1)

static void
sjf_update_estimate(struct proc_struct *proc)
{
    uint64_t actual = proc->sjf_burst_ticks;
    uint64_t old = proc->sjf_burst_estimate;
    uint64_t estimate =
        (SJF_ALPHA_NUM * actual +
         (SJF_ALPHA_DEN - SJF_ALPHA_NUM) * old +
         SJF_ALPHA_DEN / 2) /
        SJF_ALPHA_DEN;

    if (estimate == 0)
    {
        estimate = 1;
    }
    if (estimate > SJF_UINT32_MAX)
    {
        estimate = SJF_UINT32_MAX;
    }

    proc->sjf_burst_estimate = (uint32_t)estimate;
    proc->sjf_burst_active = 0;
    proc->sjf_burst_ticks = 0;
}

static void
sjf_init(struct run_queue *rq)
{
    assert(rq != NULL);
    list_init(&rq->run_list);
    rq->proc_num = 0;
    rq->lab6_run_pool = NULL;
}

static void
sjf_enqueue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL && proc != idleproc);
    assert(proc->rq == NULL);
    assert(list_empty(&proc->run_link));

    if (proc->sjf_burst_active)
    {
        sjf_update_estimate(proc);
    }

    list_entry_t *le = &rq->run_list;
    while ((le = list_next(le)) != &rq->run_list)
    {
        struct proc_struct *queued = le2proc(le, run_link);
        if (proc->sjf_burst_estimate < queued->sjf_burst_estimate)
        {
            break;
        }
    }

    list_add_before(le, &proc->run_link);
    proc->rq = rq;
    rq->proc_num++;
}

static void
sjf_dequeue(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL && proc != idleproc);
    assert(proc->rq == rq);
    assert(!list_empty(&proc->run_link));
    assert(rq->proc_num > 0);

    list_del_init(&proc->run_link);
    proc->rq = NULL;
    rq->proc_num--;

    proc->sjf_burst_active = 1;
    proc->sjf_burst_ticks = 0;
}

static struct proc_struct *
sjf_pick_next(struct run_queue *rq)
{
    assert(rq != NULL);
    if (list_empty(&rq->run_list))
    {
        return NULL;
    }
    return le2proc(list_next(&rq->run_list), run_link);
}

static void
sjf_proc_tick(struct run_queue *rq, struct proc_struct *proc)
{
    assert(rq != NULL && proc != NULL);
    if (proc->sjf_burst_active &&
        proc->sjf_burst_ticks != SJF_UINT32_MAX)
    {
        proc->sjf_burst_ticks++;
    }
}

struct sched_class sjf_sched_class = {
    .name = "SJF_scheduler",
    .init = sjf_init,
    .enqueue = sjf_enqueue,
    .dequeue = sjf_dequeue,
    .pick_next = sjf_pick_next,
    .proc_tick = sjf_proc_tick,
};
