#include <stdint.h>
#include <stdio.h>
#include <stdfil.h>
#include <string.h>

#include "roots.h"

unsigned observe_roots(unsigned char* arena)
{
    size_t offsets[64];
    size_t count = zstack_root_offsets(arena, 128, offsets, 64);
    ZASSERT(count <= 64);
    unsigned mask = 0;
    for (size_t i = 0; i < count; ++i) {
        if (offsets[i] == 17)
            mask |= 1;
        if (offsets[i] == 53)
            mask |= 2;
        if (offsets[i] == 18)
            mask |= 4;
    }
    return mask;
}

void use_root(const unsigned char* root)
{
    ZASSERT(*root == 7);
}

void use_root_slot(const unsigned char* const* slot)
{
    use_root(*slot);
}

void use_modified_root(const unsigned char* root)
{
    ZASSERT(*root == 9);
}

void check_integer_bits(const void* word, unsigned char* arena)
{
    ZASSERT((uintptr_t)word == (uintptr_t)arena + 17);
    ZASSERT(!zhasvalidcap((void*)word));
}

void check_scope_bits(uintptr_t first, uintptr_t second)
{
    ZASSERT(second - first == 36);
}

void write_root(const unsigned char** slot, const unsigned char* const* source)
{
    *slot = *source;
}

void write_atomic_root(_Atomic(const unsigned char*)* slot,
                       const unsigned char* const* source)
{
    __c11_atomic_store(slot, *source, __ATOMIC_SEQ_CST);
}

void write_integer(uintptr_t* slot, const uintptr_t* source)
{
    *slot = *source;
}

int main(int argc, char** argv)
{
    unsigned char* arena = zgc_alloc(128);
    arena[17] = 7;
    arena[18] = 9;
    arena[53] = 7;
    const unsigned char* roots[] = {arena + 17, arena + 53};
    uintptr_t integer = (uintptr_t)roots[0];
    uintptr_t modified = (uintptr_t)(arena + 18);
    const char* scenario = argc > 1 ? argv[1] : "single";
    unsigned observed;
    unsigned expected;
    if (!strcmp(scenario, "single")) {
        observed = hold_single_copy(arena, roots);
        expected = 1;
    } else if (!strcmp(scenario, "pair")) {
        observed = hold_pair_copy(arena, roots);
        expected = 3;
    } else if (!strcmp(scenario, "overlap")) {
        observed = hold_overlapping_move(arena, roots);
        expected = 3;
    } else if (!strcmp(scenario, "integer")) {
        observed = hold_integer_copy(arena, &integer);
        expected = 0;
    } else if (!strcmp(scenario, "partial")) {
        observed = hold_partial_copy(arena, roots, &integer);
        expected = 0;
    } else if (!strcmp(scenario, "byte-store")) {
        /* The source load can leave an earlier address in a separate frame slot. */
        observed = hold_byte_store(arena, roots, &modified) & 4;
        expected = 4;
    } else if (!strcmp(scenario, "word-store")) {
        observed = hold_word_store(arena, roots, &modified) & 4;
        expected = 4;
    } else if (!strcmp(scenario, "capless-store")) {
        observed = hold_capless_store(arena, &integer);
        expected = 0;
    } else if (!strcmp(scenario, "scope")) {
        observed = hold_scoped_roots(arena, roots, arena + 18);
        /* All three roots are live inside. Only the argument survives outside. */
        expected = 7 | (4 << 3);
    } else if (!strcmp(scenario, "promoted")) {
        observed = hold_promoted(arena, roots);
        ZASSERT(observe_roots(arena) == 0);
        expected = 1;
    } else if (!strcmp(scenario, "promoted-scope")) {
        observed = hold_scoped_promoted(arena, roots);
        /* A distinct root is visible in each iteration and absent after its lifetime. */
        expected = 1 | (2 << 6);
    } else if (!strcmp(scenario, "loaded-roots")) {
        observed = hold_loaded_roots(arena, roots, roots[1]);
        expected = 3 | (2 << 3);
    } else if (!strcmp(scenario, "promoted-atomic")) {
        observed = hold_promoted_atomic(arena, roots);
        expected = 1;
    } else if (!strcmp(scenario, "promoted-integer")) {
        observed = hold_promoted_integer(arena, &integer);
        expected = 0;
    } else if (!strcmp(scenario, "ordinary-heap")) {
        const unsigned char** storage = zgc_alloc(sizeof(*storage));
        *storage = roots[0];
        observed = hold_ordinary_heap(arena, storage);
        expected = 0;
    } else if (!strcmp(scenario, "promoted-overlap")) {
        observed = hold_promoted_overlap(arena, roots);
        expected = 3;
    } else {
        return 2;
    }
    printf("%s root mask %u, expected %u\n", scenario, observed, expected);
    return observed == expected ? 0 : 1;
}
