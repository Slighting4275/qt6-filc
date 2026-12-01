#include <stdio.h>

double restore_xmm(double value, void (*callback)(void));
int restore_reused(int value, int (*callback)(int));

static unsigned int calls;

static void observe_call(void)
{
    ++calls;
}

static int increment(int value)
{
    return value + 1;
}

int main(void)
{
    const double value = 42.5;
    const double restored = restore_xmm(value, observe_call);
    if (restored != value || calls != 1) {
        fprintf(stderr, "Expected one call and a restored value of %g, got %u and %g\n",
                value, calls, restored);
        return 1;
    }
    puts("Saved stack slot restored the XMM spill after a checked call");
    if (restore_reused(41, increment) != 42) {
        fputs("Reallocated stack slot did not preserve the checked call result\n", stderr);
        return 1;
    }
    puts("Reallocated stack slot restored the checked call result");
}
