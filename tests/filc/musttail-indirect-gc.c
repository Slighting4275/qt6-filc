// Build with filcc -std=c23. The dispatch target is loaded at every hop.
#include <stdint.h>
#include <stdfil.h>
#include <stdio.h>

enum { iterations = 100000, collection_interval = 1024 };

struct payload {
    unsigned value;
};

struct allocation {
    unsigned padding;
    struct payload payload;
};

typedef int (*dispatch_fn)(const struct payload *, unsigned);

static int dispatch(const struct payload *current, unsigned remaining);
static dispatch_fn volatile target = dispatch;
static uintptr_t first_frame;

[[gnu::noinline]] static int dispatch(const struct payload *current, unsigned remaining)
{
    uintptr_t frame = (uintptr_t)__builtin_dwarf_cfa();
    if (remaining == iterations)
        first_frame = frame;
    if (!frame || frame != first_frame)
        return 1;

    if (remaining % collection_interval == 0)
        zgc_request_and_wait();
    if (current->value != iterations - remaining)
        return 2;
    if (!remaining)
        return 0;

    struct allocation *next = zgc_alloc(sizeof(*next));
    next->payload.value = current->value + 1;
    [[clang::musttail]] return target(&next->payload, remaining - 1);
}

int main(void)
{
    const struct payload first = {0};
    int result = dispatch(&first, iterations);
    if (!result)
        puts("PASS");
    return result;
}
