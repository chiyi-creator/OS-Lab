#include <stdio.h>
#include <ulib.h>

static volatile int probe[1024] __attribute__((aligned(4096))) = {100};

int main(void)
{
    int child = fork();
    if (child == 0) {
        assert(probe[0] == 100);
        exit(0);
    }

    assert(child > 0);
    assert(waitpid(child, NULL) == 0);
    assert(probe[0] == 100);

    cprintf("single before: va=0x%016lx value=%d\n",
            (unsigned long)&probe[0], probe[0]);
    print_pgdir();

    probe[0] = 200;
    assert(probe[0] == 200);
    cprintf("single after: value=%d\n", probe[0]);
    print_pgdir();

    cprintf("cowsingle pass.\n");
    return 0;
}
