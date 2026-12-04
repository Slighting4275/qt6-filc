#include <stdint.h>
#include <stdio.h>
#include <x86intrin.h>

#include <stdfil.h>

__attribute__((noinline))
static uint64_t read_native_flags(void)
{
    return __readeflags();
}

int main(void)
{
    const uint64_t fixed_bit = UINT64_C(1) << 1;
    const uint64_t reserved_zero = (UINT64_C(1) << 3) | (UINT64_C(1) << 5) | (UINT64_C(1) << 15);
    const uint64_t flags = read_native_flags();
    if (!(flags & fixed_bit) || (flags & reserved_zero))
        return 1;
    if (zhasvalidcap((void *)(uintptr_t)flags))
        return 2;
    puts("Native RFLAGS reads passed");
}
