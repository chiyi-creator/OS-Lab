#include <error.h>
#include <stdio.h>
#include <ulib.h>

int main(void)
{
    const int expected = -0x10384;
    int *const missing = (int *)0x7ff80000UL;
    int child = fork();

    if (child == 0) {
        exit(expected);
    }
    assert(child > 0);

    cprintf("retry target: pid=%d va=0x%016lx\n",
            child, (unsigned long)missing);
    print_pgdir();

    int first = waitpid(child, missing);
    cprintf("retry first: pid=%d ret=%d\n", child, first);
    assert(first == -E_FAULT);

    int code = 0;
    int second = waitpid(child, &code);
    cprintf("retry second: pid=%d ret=%d code=%d\n", child, second, code);
    assert(second == 0 && code == expected);

    int third = waitpid(child, NULL);
    cprintf("retry reaped: pid=%d ret=%d\n", child, third);
    assert(third == -E_BAD_PROC);

    cprintf("waitretry pass.\n");
    return 0;
}
