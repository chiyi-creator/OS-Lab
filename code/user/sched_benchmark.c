#include <stdio.h>
#include <ulib.h>

// 2413788: fixed-work workloads shared by all Lab6 schedulers.

#define JOBS 3
#define CHECKSUM_MASK 0x7fffffffU

struct workload
{
    const char *name;
    uint32_t steps[JOBS];
    uint32_t bursts;
    bool weighted;
};

static const struct workload workloads[] = {
    {"equal", {65000000, 65000000, 65000000}, 1, 0},
    {"mixed", {170000000, 30000000, 70000000}, 1, 0},
    {"history", {68000000, 15000000, 35000000}, 3, 0},
    {"weighted-live", {220000000, 220000000, 220000000}, 1, 1},
    {"weighted-ready", {220000000, 220000000, 220000000}, 1, 1},
};

static uint32_t
run_burst(uint32_t steps, uint32_t seed)
{
    volatile uint32_t value = seed;
    for (uint32_t i = 0; i < steps; i++)
    {
        value = value * 1664525U + 1013904223U;
    }
    return value;
}

static void
run_workload(const struct workload *work)
{
    int pids[JOBS], checksums[JOBS];
    uint32_t started = gettime_msec();

    for (int job = 0; job < JOBS; job++)
    {
        int pid = fork();
        assert(pid >= 0);
        if (pid == 0)
        {
            if (work->weighted)
            {
                lab6_setpriority(job + 1);
            }
            uint32_t value = job + 1;
            for (uint32_t burst = 0; burst < work->bursts; burst++)
            {
                value = run_burst(work->steps[job], value);
                if (burst + 1 < work->bursts)
                {
                    yield();
                }
            }
            exit((int)(value & CHECKSUM_MASK));
        }
        pids[job] = pid;
    }

    for (int job = 0; job < JOBS; job++)
    {
        assert(waitpid(pids[job], &checksums[job]) == 0);
        assert(checksums[job] >= 0);
    }
    uint32_t elapsed = gettime_msec() - started;
    for (int job = 0; job < JOBS; job++)
    {
        cprintf("BENCH TASK phase=%s job=%d pid=%d weight=%u bursts=%u steps=%u checksum=%u\n",
                work->name, job + 1, pids[job], work->weighted ? job + 1U : 1U,
                work->bursts, work->steps[job], (uint32_t)checksums[job]);
    }
    cprintf("BENCH CASE phase=%s elapsed_ms=%u\n", work->name, elapsed);
}

int
main(void)
{
    /* Keep the controller running while it creates the three workers. */
    lab6_setpriority(8);
    for (unsigned i = 0; i < sizeof(workloads) / sizeof(*workloads); i++)
    {
        run_workload(&workloads[i]);
    }
    cprintf("sched_benchmark pass.\n");
    return 0;
}
