#include <plarena.h>
#include <stdint.h>
#include <string.h>

int main(void)
{
    static const char payload[] = "Fil-C arena";
    PLArenaPool pool;
    PL_InitArenaPool(&pool, "Fil-C arena test", 256, 32);

    void* empty = PL_ARENA_MARK(&pool);
    void* first;
    PL_ARENA_ALLOCATE(first, &pool, sizeof payload);
    if (!first || (uintptr_t)first % 32)
        return 1;
    memcpy(first, payload, sizeof payload);

    void* mark = PL_ARENA_MARK(&pool);
    void* second;
    PL_ARENA_ALLOCATE(second, &pool, sizeof payload);
    if (second != mark)
        return 2;
    memcpy(second, first, sizeof payload);
    PL_ARENA_GROW(second, &pool, sizeof payload, 512);
    if (!second || memcmp(second, payload, sizeof payload))
        return 3;

    PL_ARENA_RELEASE(&pool, mark);
    PL_ARENA_ALLOCATE(second, &pool, sizeof payload);
    if (second != mark || memcmp(first, payload, sizeof payload))
        return 4;
    memcpy(second, payload, sizeof payload);

    PL_ARENA_RELEASE(&pool, empty);
    PL_FinishArenaPool(&pool);
    return 0;
}
