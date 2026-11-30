#include <stdio.h>
#include <stdfil.h>
#include <string.h>

#include "roots.h"

unsigned observe_roots(unsigned char* arena)
{
    size_t offsets[32];
    size_t count = zstack_root_offsets(arena, 128, offsets, 32);
    ZASSERT(count <= 32);
    unsigned mask = 0;
    for (size_t i = 0; i < count; ++i) {
        if (offsets[i] == 17)
            mask |= 1;
        if (offsets[i] == 53)
            mask |= 2;
    }
    return mask;
}

void use_root(const unsigned char* root)
{
    ZASSERT(*root == 7);
}

int main(int argc, char** argv)
{
    unsigned char* arena = zgc_alloc(128);
    arena[17] = 7;
    arena[53] = 7;
    const char* scenario = argc > 1 ? argv[1] : "direct";
    unsigned observed;
    unsigned expected;
    if (!strcmp(scenario, "direct")) {
        observed = hold_direct_root(arena, arena + 17);
        expected = 1;
    } else if (!strcmp(scenario, "pair")) {
        observed = hold_root_pair(arena, (struct root_pair){arena + 17, arena + 53});
        expected = 3;
    } else if (!strcmp(scenario, "variadic")) {
        observed = hold_variadic_root(arena, arena + 53, 9);
        expected = 2;
    } else {
        return 2;
    }
    printf("%s root mask %u, expected %u\n", scenario, observed, expected);
    return observed == expected ? 0 : 1;
}
