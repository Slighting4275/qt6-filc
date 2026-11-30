#include <stdio.h>
#include <stdfil.h>
#include <string.h>

unsigned hold_plain(unsigned char* arena, const unsigned char* root);
unsigned hold_setjmp(unsigned char* arena, const unsigned char* root);
unsigned hold_setjmp_at_call(unsigned char* arena, const unsigned char* root);
unsigned hold_longjmp(unsigned char* arena, const unsigned char* const* roots);

unsigned observe_roots(unsigned char* arena)
{
    size_t offsets[32];
    size_t count = zstack_root_offsets(arena, 128, offsets, 32);
    ZASSERT(count <= 32);
    unsigned mask = 0;
    for (size_t i = 0; i < count; ++i) {
        if (offsets[i] == 17)
            mask |= 1;
        if (offsets[i] == 18)
            mask |= 2;
        if (offsets[i] == 53)
            mask |= 4;
    }
    return mask;
}

void check_root(const unsigned char* root, unsigned char value)
{
    ZASSERT(*root == value);
}

unsigned observe_passed_root(unsigned char* arena, const unsigned char* root)
{
    check_root(root, 17);
    return observe_roots(arena);
}

int main(int argc, char** argv)
{
    if (argc != 2)
        return 2;
    unsigned char* arena = zgc_alloc(128);
    arena[17] = 17;
    arena[18] = 18;
    arena[53] = 53;
    const unsigned char* roots[] = {arena + 17, arena + 18, arena + 53};
    if (!strcmp(argv[1], "plain")) {
        printf("plain root mask %u\n", hold_plain(arena, roots[0]));
    } else if (!strcmp(argv[1], "setjmp")) {
        printf("setjmp root mask %u\n", hold_setjmp(arena, roots[0]));
    } else if (!strcmp(argv[1], "setjmp-at-call")) {
        printf("setjmp root mask %u\n", hold_setjmp_at_call(arena, roots[0]));
    } else if (!strcmp(argv[1], "longjmp")) {
        unsigned observations = hold_longjmp(arena, roots);
        printf("saved %u, changed %u, child %u, resumed %u\n",
               observations & 7, (observations >> 3) & 7,
               (observations >> 6) & 7, observations >> 9);
    } else {
        return 2;
    }
}
