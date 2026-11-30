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

unsigned hold_byte_store(unsigned char* arena, const unsigned char* const* source,
                         const void* replacement)
{
    const unsigned char* root = *source;
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    const size_t byte = sizeof(root) - 1;
#else
    const size_t byte = 0;
#endif
    ((unsigned char*)&root)[byte] = ((const unsigned char*)replacement)[byte];
    unsigned observed = observe_roots(arena);
    use_modified_root(root);
    return observed;
}

union RootWord {
    const unsigned char* pointer;
    uintptr_t address;
};

unsigned hold_word_store(unsigned char* arena, const unsigned char* const* source,
                         const void* replacement)
{
    union RootWord root;
    root.pointer = *source;
    root.address = *(const uintptr_t*)replacement;
    unsigned observed = observe_roots(arena);
    use_modified_root(root.pointer);
    return observed;
}

unsigned hold_capless_store(unsigned char* arena, const void* replacement)
{
    union RootWord root;
    root.address = *(const uintptr_t*)replacement;
    unsigned observed = observe_roots(arena);
    check_integer_bits(root.pointer, arena);
    return observed;
}

unsigned hold_scoped_roots(unsigned char* arena, const void* source,
                           const unsigned char* survivor)
{
    unsigned during;
    {
        uintptr_t words[3];
        __builtin_memcpy(words, source, 2 * sizeof(*words));
        __builtin_memmove(words + 1, words, 2 * sizeof(*words));
        during = observe_roots(arena);
        /* Read the payload as integers so no pointer temporaries can supply roots. */
        check_scope_bits(words[1], words[2]);
    }
    unsigned after = observe_roots(arena);
    use_modified_root(survivor);
    return during | (after << 3);
}

unsigned hold_promoted(unsigned char* arena, const unsigned char* const* source)
{
    const unsigned char* slot;
    write_root(&slot, source);
    unsigned observed = observe_roots(arena);
    use_root(slot);
    return observed;
}

unsigned hold_scoped_promoted(unsigned char* arena, const unsigned char* const* source)
{
    unsigned result = 0;
    for (unsigned i = 0; i < 2; ++i) {
        unsigned during;
        {
            const unsigned char* slot;
            write_root(&slot, source + i);
            during = observe_roots(arena);
            // Keep the pointer in the promoted local until the stock callee reads it.
            use_root_slot(&slot);
        }
        unsigned after = observe_roots(arena);
        result |= (during | (after << 3)) << (i * 6);
    }
    return result;
}

unsigned hold_loaded_roots(unsigned char* arena, const unsigned char* const* source,
                          const unsigned char* survivor)
{
    const unsigned char* temporary = *source;
    unsigned before = observe_roots(arena);
    use_root(temporary);
    unsigned after = observe_roots(arena);
    use_root(survivor);
    return before | (after << 3);
}

unsigned hold_promoted_atomic(unsigned char* arena, const unsigned char* const* source)
{
    _Atomic(const unsigned char*) slot;
    write_atomic_root(&slot, source);
    unsigned observed = observe_roots(arena);
    use_root(__c11_atomic_load(&slot, __ATOMIC_SEQ_CST));
    return observed;
}

unsigned hold_promoted_integer(unsigned char* arena, const uintptr_t* source)
{
    union RootWord slot;
    write_integer(&slot.address, source);
    unsigned observed = observe_roots(arena);
    check_integer_bits(slot.pointer, arena);
    return observed;
}

unsigned hold_ordinary_heap(unsigned char* arena, const unsigned char* const* storage)
{
    unsigned observed = observe_roots(arena);
    use_root(*storage);
    return observed;
}

unsigned hold_promoted_overlap(unsigned char* arena, const void* source)
{
    const unsigned char* slots[3] = {NULL};
    __builtin_memcpy(slots, source, 2 * sizeof(*slots));
    __builtin_memmove(slots + 1, slots, 2 * sizeof(*slots));
    slots[0] = NULL;
    unsigned observed = observe_roots(arena);
    use_root(slots[1]);
    use_root(slots[2]);
    return observed;
}
