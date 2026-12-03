#include <plarena.h>
#include <utilrename.h>
#include <secport.h>

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static bool check_zero_release(bool multiple_blocks)
{
    PLArenaPool *arena = PORT_NewArena(256);
    if (!arena)
        return false;

    unsigned char *before = PORT_ArenaAlloc(arena, 32);
    void *mark = PORT_ArenaMark(arena);
    unsigned char *after = PORT_ArenaAlloc(arena, 32);
    PLArena *marked_block = arena->current;
    if (!before || !mark || after != mark) {
        PORT_FreeArena(arena, PR_TRUE);
        return false;
    }
    memset(before, 0x45, 32);
    memset(after, 0x6c, 32);
    if (multiple_blocks) {
        unsigned char *later = PORT_ArenaAlloc(arena, 2048);
        if (!later || arena->current == marked_block) {
            PORT_FreeArena(arena, PR_TRUE);
            return false;
        }
        memset(later, 0x37, 2048);
    }

    PORT_ArenaZRelease(arena, mark);
    const unsigned char *reused = PORT_ArenaAlloc(arena, 32);
    bool passed = arena->current == marked_block && reused == after &&
                  memcmp(reused, (unsigned char[32]){0}, 32) == 0;
    for (size_t i = 0; i < 32; ++i)
        passed = passed && before[i] == 0x45;

    PORT_FreeArena(arena, PR_TRUE);
    return passed;
}

int main(void)
{
    if (!check_zero_release(false) || !check_zero_release(true)) {
        fputs("NSS arena release did not preserve the mark and clear its bytes\n", stderr);
        return 1;
    }
    puts("NSS zeroed arena allocations after the mark within and across blocks");
    return 0;
}
