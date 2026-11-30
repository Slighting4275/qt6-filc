#include <stdfil.h>
#include <stdio.h>
#include <string.h>

void HoldAcrossOptionalCall(unsigned char*);
void HoldAcrossTwoArms(unsigned char*);
void HoldAcrossStraightLineCall(unsigned char*);
void UseBaseLoadedAfterSnapshot(unsigned char*);
void UseRootOnOtherPath(unsigned char*);
void UseRootAfterLoop(unsigned char*);

static unsigned found;

unsigned choose_snapshot(void)
{
    return 1;
}

unsigned continue_snapshot_loop(void)
{
    return 0;
}

void collect_snapshot(unsigned char* arena)
{
    size_t offsets[64];
    size_t count = zstack_root_offsets(arena, 128, offsets, 64);
    ZASSERT(count <= 64);
    for (size_t i = 0; i < count; ++i) {
        if (offsets[i] == 17)
            found = 1;
    }
}

void alternate_path(unsigned char* arena)
{
    ZASSERT(arena[17] == 7);
}

void consume_root(const unsigned char* pointer)
{
    ZASSERT(*pointer == 7);
}

unsigned char* reload_arena(unsigned char* arena)
{
    return arena;
}

int main(int argc, char** argv)
{
    unsigned char* arena = zgc_alloc(128);
    arena[17] = 7;
    const char* scenario = argc > 1 ? argv[1] : "optional";
    if (!strcmp(scenario, "optional"))
        HoldAcrossOptionalCall(arena);
    else if (!strcmp(scenario, "two-arms"))
        HoldAcrossTwoArms(arena);
    else if (!strcmp(scenario, "straight"))
        HoldAcrossStraightLineCall(arena);
    else if (!strcmp(scenario, "reload"))
        UseBaseLoadedAfterSnapshot(arena);
    else if (!strcmp(scenario, "other-path"))
        UseRootOnOtherPath(arena);
    else if (!strcmp(scenario, "loop"))
        UseRootAfterLoop(arena);
    else
        return 2;
    puts(found ? "interior root captured" : "interior root missing");
    return found ? 0 : 1;
}
