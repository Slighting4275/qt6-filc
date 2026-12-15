// Build twice, once with -DCALLEE_TU, then link the two objects together.
#include <stddef.h>
#include <stdfil.h>
#include <stdio.h>

unsigned int dispatch(unsigned char *base, size_t remaining);
unsigned int consume(unsigned char *base, size_t remaining);

#ifdef CALLEE_TU
unsigned int consume(unsigned char *base, size_t remaining)
{
    if (remaining == 0) {
        zgc_request_and_wait();
        return *base;
    }
    [[clang::musttail]] return dispatch(base, remaining);
}
#else
unsigned int dispatch(unsigned char *base, size_t remaining)
{
    // This allocation has no owner outside the tail-call chain.
    unsigned char *next = zgc_alloc(2);
    next[1] = *base + 1;
    [[clang::musttail]] return consume(next + 1, remaining - 1);
}

int main(void)
{
    unsigned char first = 1;
    unsigned int result = dispatch(&first, 100000);
    if (result != (unsigned char)(1 + 100000))
        return 1;
    puts("PASS");
    return 0;
}
#endif
