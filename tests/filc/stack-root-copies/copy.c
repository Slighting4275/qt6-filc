#include <stddef.h>

#include "roots.h"

unsigned hold_single_copy(unsigned char* arena, const void* source)
{
    const unsigned char* root;
    __builtin_memcpy(&root, source, sizeof(root));
    unsigned observed = observe_roots(arena);
    use_root(root);
    return observed;
}

unsigned hold_pair_copy(unsigned char* arena, const void* source)
{
    const unsigned char* roots[2];
    __builtin_memcpy(roots, source, sizeof(roots));
    unsigned observed = observe_roots(arena);
    use_root(roots[0]);
    use_root(roots[1]);
    return observed;
}

unsigned hold_overlapping_move(unsigned char* arena, const void* source)
{
    const unsigned char* roots[3];
    __builtin_memcpy(roots, source, 2 * sizeof(*roots));
    __builtin_memmove(roots + 1, roots, 2 * sizeof(*roots));
    roots[0] = NULL;
    unsigned observed = observe_roots(arena);
    use_root(roots[1]);
    use_root(roots[2]);
    return observed;
}

unsigned hold_integer_copy(unsigned char* arena, const void* source)
{
    const void* word;
    __builtin_memcpy(&word, source, sizeof(word));
    unsigned observed = observe_roots(arena);
    check_integer_bits(word, arena);
    return observed;
}

unsigned hold_partial_copy(unsigned char* arena, const void* source,
                           const void* replacement)
{
    const void* word;
    __builtin_memcpy(&word, source, sizeof(word));
    __builtin_memcpy(&word, replacement, 1);
    unsigned observed = observe_roots(arena);
    check_integer_bits(word, arena);
    return observed;
}
