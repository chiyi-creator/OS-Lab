#include <stdio.h>
#include <ulib.h>

static volatile int result_page[1024] __attribute__((aligned(4096))) = {100};

static void show_page(const char *phase)
{
    cprintf("%s va=0x%016lx value=%d\n",
            phase, (unsigned long)&result_page[0], result_page[0]);
    print_pgdir();
}

int main(void)
{
    const int expected = -0x10384;

    int holder = fork();
    if (holder == 0) {
        show_page("holder page");
        for (;;) {
            assert(result_page[0] == 100);
            cprintf("holder value=%d\n", result_page[0]);
            yield();
        }
    }
    assert(holder > 0);

    int child = fork();
    if (child == 0) {
        exit(expected);
    }
    assert(child > 0);

    assert(result_page[0] == 100);
    show_page("wait before");
    assert(waitpid(child, (int *)&result_page[0]) == 0);
    assert(result_page[0] == expected);
    show_page("wait after");

    yield();
    assert(kill(holder) == 0);
    assert(waitpid(holder, NULL) == 0);

    cprintf("cowwait pass.\n");
    return 0;
}
