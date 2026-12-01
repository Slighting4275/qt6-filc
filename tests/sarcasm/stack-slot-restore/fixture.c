#include <stdio.h>

double restore_xmm(double value, void (*callback)(void));

static unsigned int calls;

static void observe_call(void)
{
    ++calls;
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
}
