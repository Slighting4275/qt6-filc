#ifndef FILC_STACK_ROOT_COPIES_H
#define FILC_STACK_ROOT_COPIES_H

#include <stdint.h>

unsigned observe_roots(unsigned char* arena);
void use_root(const unsigned char* root);
void use_modified_root(const unsigned char* root);
void check_integer_bits(const void* word, unsigned char* arena);
unsigned hold_single_copy(unsigned char* arena, const void* source);
unsigned hold_pair_copy(unsigned char* arena, const void* source);
unsigned hold_overlapping_move(unsigned char* arena, const void* source);
unsigned hold_integer_copy(unsigned char* arena, const void* source);
unsigned hold_partial_copy(unsigned char* arena, const void* source,
                           const void* replacement);
unsigned hold_byte_store(unsigned char* arena, const unsigned char* const* source,
                         const void* replacement);
unsigned hold_word_store(unsigned char* arena, const unsigned char* const* source,
                         const void* replacement);
unsigned hold_capless_store(unsigned char* arena, const void* replacement);
void check_scope_bits(uintptr_t first, uintptr_t second);
unsigned hold_scoped_roots(unsigned char* arena, const void* source,
                           const unsigned char* survivor);

#endif
