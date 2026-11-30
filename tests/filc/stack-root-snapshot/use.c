#include <stdint.h>
#include <stdfil.h>

void v8_probe_use_pointer(const unsigned char* p)
{
    ZASSERT(*p == 1 || *p == 2);
}

void v8_probe_use_integer(uintptr_t p)
{
    ZASSERT(p != 0);
}
