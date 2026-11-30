#ifndef FILC_STACK_ROOT_INCOMING_ARGUMENTS_H
#define FILC_STACK_ROOT_INCOMING_ARGUMENTS_H

struct root_pair {
    const unsigned char* first;
    const unsigned char* second;
};

unsigned observe_roots(unsigned char* arena);
void use_root(const unsigned char* root);
unsigned hold_direct_root(unsigned char* arena, const unsigned char* root);
unsigned hold_root_pair(unsigned char* arena, struct root_pair pair);
unsigned hold_variadic_root(unsigned char* arena, const unsigned char* root, ...);

#endif
