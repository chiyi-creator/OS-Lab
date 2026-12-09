#include <stdio.h>
#include <ulib.h>

#define SJF_ROUNDS 3
#define SJF_PROCESSES 3
#define TIME_PACK_LIMIT 0xFFFFU

struct sjf_job
{
    const char *name;
    uint32_t burst_ms;
};

static volatile uint32_t cpu_sink;

static uint32_t
sjf_now(void)
{
    return gettime_msec();
}

static void
sjf_busy_wait(uint32_t duration_ms)
{
    uint32_t start = sjf_now();
    do
    {
        for (volatile uint32_t i = 0; i < 4096; i++)
        {
            cpu_sink += i;
        }
    } while (sjf_now() - start < duration_ms);
}

static uint16_t
sjf_pack_time(uint32_t value)
{
    return value > TIME_PACK_LIMIT ? TIME_PACK_LIMIT : (uint16_t)value;
}

static int
sjf_pack_result(uint32_t completion_ms, uint32_t cpu_ms)
{
    return (int)((sjf_pack_time(completion_ms) << 16) |
                 sjf_pack_time(cpu_ms));
}

static void
sjf_unpack_result(int result, uint32_t *completion_ms, uint32_t *cpu_ms)
{
    uint32_t packed = (uint32_t)result;
    *completion_ms = packed >> 16;
    *cpu_ms = packed & TIME_PACK_LIMIT;
}

static void
sjf_child(const struct sjf_job *job)
{
    uint32_t pid = getpid();
    uint32_t total_cpu = 0;

    cprintf("SJF child %s: pid=%u, requested burst=%u ms\n",
            job->name, pid, job->burst_ms);

    for (uint32_t round = 1; round <= SJF_ROUNDS; round++)
    {
        uint32_t start = sjf_now();
        cprintf("SJF child %s pid=%u round=%u start=%u ms\n",
                job->name, pid, round, start);

        sjf_busy_wait(job->burst_ms);

        uint32_t end = sjf_now();
        uint32_t elapsed = end - start;
        total_cpu += elapsed;
        cprintf("SJF child %s pid=%u round=%u end=%u ms burst=%u ms\n",
                job->name, pid, round, end, elapsed);

        if (round < SJF_ROUNDS)
        {
            yield();
        }
    }

    uint32_t completion = sjf_now();
    cprintf("SJF child %s pid=%u total CPU=%u ms completion=%u ms\n",
            job->name, pid, total_cpu, completion);
    exit(sjf_pack_result(completion, total_cpu));
}

int
main(void)
{
    static const struct sjf_job jobs[SJF_PROCESSES] = {
        {"long", 100},
        {"medium", 60},
        {"short", 20},
    };
    int pids[SJF_PROCESSES];
    uint32_t created[SJF_PROCESSES];
    uint32_t completion[SJF_PROCESSES];
    uint32_t cpu[SJF_PROCESSES];
    uint32_t turnaround[SJF_PROCESSES];
    uint32_t waiting[SJF_PROCESSES];
    uint32_t total_turnaround = 0;
    uint32_t total_waiting = 0;

    cprintf("SJF test starts; clock resolution is approximately 10 ms\n");
    for (uint32_t i = 0; i < SJF_PROCESSES; i++)
    {
        created[i] = sjf_now();
        pids[i] = fork();
        if (pids[i] < 0)
        {
            cprintf("SJF fork failed for %s\n", jobs[i].name);
            exit(1);
        }
        if (pids[i] == 0)
        {
            sjf_child(&jobs[i]);
        }
        cprintf("SJF parent created %s child pid=%d at %u ms\n",
                jobs[i].name, pids[i], created[i]);
    }

    for (uint32_t i = 0; i < SJF_PROCESSES; i++)
    {
        int code = 0;
        if (waitpid(pids[i], &code) != 0)
        {
            cprintf("SJF waitpid failed for pid=%d\n", pids[i]);
            exit(1);
        }
        sjf_unpack_result(code, &completion[i], &cpu[i]);
        turnaround[i] = completion[i] - created[i];
        waiting[i] = turnaround[i] > cpu[i]
                         ? turnaround[i] - cpu[i]
                         : 0;
        total_turnaround += turnaround[i];
        total_waiting += waiting[i];

        cprintf("SJF result %s pid=%d CPU=%u ms turnaround=%u ms waiting=%u ms\n",
                jobs[i].name, pids[i], cpu[i],
                turnaround[i], waiting[i]);
    }

    cprintf("SJF average turnaround=%u ms average waiting=%u ms\n",
            total_turnaround / SJF_PROCESSES,
            total_waiting / SJF_PROCESSES);
    cprintf("SJF test finished; all times have approximately 10 ms precision\n");
    return 0;
}
