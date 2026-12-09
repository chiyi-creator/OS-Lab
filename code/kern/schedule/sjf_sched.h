#ifndef __KERN_SCHEDULE_SJF_SCHED_H__
#define __KERN_SCHEDULE_SJF_SCHED_H__

#include <sched.h>

// 2413669: non-preemptive shortest-job-first scheduler.
extern struct sched_class sjf_sched_class;

#endif /* !__KERN_SCHEDULE_SJF_SCHED_H__ */
