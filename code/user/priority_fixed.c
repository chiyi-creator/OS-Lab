#include <error.h>
#include <stdio.h>
#include <ulib.h>

// 2413788: user-mode tests for the fixed-priority scheduler.

#define ROTATION_MS 400U
#define SAMPLE_MS 50U
#define STRICT_MS 200U

static volatile uint32_t work_sink;

static void
work_chunk(void)
{
    for (uint32_t i = 0; i < 1024; i++)
    {
        work_sink += i;
    }
}

static void
test_rotation(void)
{
    int pids[2], work[2];
    lab6_setpriority(2);
    uint32_t start = gettime_msec();

    for (int worker = 0; worker < 2; worker++)
    {
        pids[worker] = fork();
        assert(pids[worker] >= 0);
        if (pids[worker] == 0)
        {
            lab6_setpriority(1);
            uint32_t last_slot = (uint32_t)-1;
            uint32_t elapsed;
            int chunks = 0;
            while ((elapsed = gettime_msec() - start) < ROTATION_MS)
            {
                uint32_t slot = elapsed / SAMPLE_MS;
                if (slot != last_slot)
                {
                    cprintf("fixed RR worker=%d pid=%d elapsed=%u ms\n",
                            worker, getpid(), elapsed);
                    last_slot = slot;
                }
                work_chunk();
                chunks++;
            }
            exit(chunks);
        }
    }

    for (int worker = 0; worker < 2; worker++)
    {
        assert(waitpid(pids[worker], &work[worker]) == 0 && work[worker] > 0);
        cprintf("fixed RR worker=%d pid=%d chunks=%d\n",
                worker, pids[worker], work[worker]);
    }
}

static void
test_strict_priority(void)
{
    lab6_setpriority(2);

    int low = fork();
    assert(low >= 0);
    if (low == 0)
    {
        lab6_setpriority(1);
        uint32_t ready = gettime_msec();
        cprintf("fixed strict low pid=%d ready=%u ms\n", getpid(), ready);
        yield();
        uint32_t waited = gettime_msec() - ready;
        cprintf("fixed strict low pid=%d waited=%u ms\n", getpid(), waited);
        assert(waited >= STRICT_MS);
        exit(0);
    }

    int high = fork();
    assert(high >= 0);
    if (high == 0)
    {
        lab6_setpriority(3);
        uint32_t start = gettime_msec();
        cprintf("fixed strict high pid=%d start=%u ms\n", getpid(), start);
        for (uint32_t elapsed = SAMPLE_MS; elapsed <= STRICT_MS; elapsed += SAMPLE_MS)
        {
            while (gettime_msec() - start < elapsed)
            {
                work_chunk();
            }
            yield();
        }
        cprintf("fixed strict high pid=%d finish=%u ms\n", getpid(), gettime_msec());
        exit(0);
    }

    /* Let the older low-priority child announce readiness before the high one. */
    lab6_setpriority(1);
    yield();
    int status;
    assert(waitpid(high, &status) == 0 && status == 0);
    assert(waitpid(low, &status) == 0 && status == 0);
}

static void
test_wakeup(bool demote)
{
    const char *name = demote ? "demote" : "wake";
    lab6_setpriority(2);
    int sleeper = fork();
    assert(sleeper >= 0);
    if (sleeper == 0)
    {
        lab6_setpriority(4);
        int parent = getpid();
        int caller = fork();
        assert(caller >= 0);
        if (caller == 0)
        {
            lab6_setpriority(demote ? 5 : 1);
            cprintf("fixed %s caller pid=%d waking=%d at=%u ms\n",
                    name, getpid(), parent, gettime_msec());
            assert(kill(parent) == 0);

            if (demote)
            {
                assert(kill(parent) == -E_KILLED);
                cprintf("fixed demote caller pid=%d lowering at=%u ms\n",
                        getpid(), gettime_msec());
                lab6_setpriority(1);
                uint32_t start = gettime_msec();
                while (gettime_msec() == start)
                {
                    work_chunk();
                }
            }

            /* The observer must have already reaped the interrupted waiter. */
            assert(kill(parent) == -E_INVAL);
            cprintf("fixed %s caller pid=%d resumed at=%u ms\n",
                    name, getpid(), gettime_msec());
            exit(0);
        }

        cprintf("fixed %s sleeper pid=%d waiting for=%d\n", name, parent, caller);
        waitpid(caller, NULL);
        panic("fixed %s sleeper returned from wait", name);
    }

    int status;
    assert(waitpid(sleeper, &status) == 0 && status == -E_KILLED);
    cprintf("fixed %s sleeper pid=%d reaped at=%u ms status=%d\n",
            name, sleeper, gettime_msec(), status);
}

int
main(void)
{
    test_rotation();
    test_strict_priority();
    test_wakeup(0);
    test_wakeup(1);
    cprintf("priority_fixed pass.\n");
    return 0;
}
