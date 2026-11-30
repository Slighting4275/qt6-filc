#include <setjmp.h>

unsigned observe_roots(unsigned char* arena);
unsigned observe_passed_root(unsigned char* arena, const unsigned char* root);
void check_root(const unsigned char* root, unsigned char value);

unsigned hold_plain(unsigned char* arena, const unsigned char* root)
{
    unsigned observed = observe_roots(arena);
    check_root(root, 17);
    return observed;
}

unsigned hold_setjmp(unsigned char* arena, const unsigned char* root)
{
    jmp_buf destination;
    if (setjmp(destination))
        return 0;
    unsigned observed = observe_roots(arena);
    check_root(root, 17);
    return observed;
}

unsigned hold_setjmp_at_call(unsigned char* arena, const unsigned char* root)
{
    jmp_buf destination;
    if (setjmp(destination))
        return 0;
    /* Passing the root keeps its address in a frame slot even at -O0. */
    return observe_passed_root(arena, root);
}

static __attribute__((noinline, noreturn)) void jump_from_child(
    sigjmp_buf destination, unsigned char* arena, const unsigned char* child_root,
    volatile unsigned* observations)
{
    unsigned during = observe_roots(arena);
    check_root(child_root, 53);
    *observations |= during << 6;
    siglongjmp(destination, 7);
}

unsigned hold_longjmp(unsigned char* arena, const unsigned char* const* roots)
{
    sigjmp_buf destination;
    volatile unsigned observations = 0;
    const unsigned char* saved = roots[0];
    if (!sigsetjmp(destination, 1)) {
        observations = observe_roots(arena);
        const unsigned char* changed = roots[1];
        unsigned before_jump = observe_roots(arena);
        check_root(changed, 18);
        observations |= before_jump << 3;
        jump_from_child(destination, arena, roots[2], &observations);
    }
    unsigned after_jump = observe_roots(arena);
    check_root(saved, 17);
    return observations | (after_jump << 9);
}
