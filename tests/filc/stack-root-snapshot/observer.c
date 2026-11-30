#include "filc_runtime.h"

#include <stdint.h>
#include <string.h>

static unsigned long root_bit(uintptr_t arena, uintptr_t address)
{
    if (address == arena + 17) return 1;
    if (address == arena + 37) return 2;
    if (address == arena + 53) return 4;
    return 0;
}

unsigned long v8_probe_stack_roots(uintptr_t arena, unsigned long has_root_addresses,
                                   unsigned long explicit_only)
{
    unsigned long seen = 0;
    const char* name = explicit_only ? "hold_stack_object" : "hold_roots";
    for (const filc_frame* frame = filc_get_my_thread()->top_frame;
         frame; frame = frame->parent) {
        const filc_function_origin* origin = filc_origin_get_function_origin(frame->origin);
        if (strcmp(origin->base.function, name))
            continue;

        /* Only the fixture's frames use this prototype slot layout. */
        unsigned lowers = origin->base.num_lowers_ish;
        unsigned begin = filc_function_origin_stack_aux_begin_index(origin);
        unsigned end = filc_function_origin_stack_aux_end_index(origin);
        if (explicit_only) {
            if (!has_root_addresses)
                continue;
            for (unsigned i = begin; i < end; ++i) {
                const filc_stack_aux* aux = frame->lowers[i];
                const uintptr_t* payload = frame->lowers[lowers + i];
                if (!aux || !payload)
                    continue;
                for (size_t slot = 0; slot < aux->num_lowers; ++slot) {
                    if ((uintptr_t)aux->lowers[slot] == arena)
                        seen |= root_bit(arena, payload[slot]);
                }
            }
        } else {
            for (unsigned i = 0; i < begin; ++i) {
                if ((uintptr_t)frame->lowers[i] != arena)
                    continue;
                size_t address_slot = has_root_addresses ? lowers + i : i;
                seen |= root_bit(arena, (uintptr_t)frame->lowers[address_slot]);
            }
        }
    }
    return seen;
}
