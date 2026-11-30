extern unsigned choose_snapshot(void);
extern unsigned continue_snapshot_loop(void);
extern void collect_snapshot(unsigned char*);
extern void alternate_path(unsigned char*);
extern void consume_root(const unsigned char*);
extern unsigned char* reload_arena(unsigned char*);

void HoldAcrossOptionalCall(unsigned char* arena)
{
    const unsigned char* root = arena + 17;
    if (choose_snapshot())
        collect_snapshot(arena);
    consume_root(root);
}

void HoldAcrossTwoArms(unsigned char* arena)
{
    const unsigned char* root = arena + 17;
    if (choose_snapshot())
        collect_snapshot(arena);
    else
        alternate_path(arena);
    consume_root(root);
}

void HoldAcrossStraightLineCall(unsigned char* arena)
{
    const unsigned char* root = arena + 17;
    collect_snapshot(arena);
    consume_root(root);
}

void UseBaseLoadedAfterSnapshot(unsigned char* arena)
{
    if (choose_snapshot())
        collect_snapshot(arena);
    consume_root(reload_arena(arena) + 17);
}

void UseRootOnOtherPath(unsigned char* arena)
{
    if (choose_snapshot()) {
        collect_snapshot(arena);
        return;
    }
    consume_root(arena + 17);
}

void UseRootAfterLoop(unsigned char* arena)
{
    if (choose_snapshot()) {
        do {
            collect_snapshot(arena);
        } while (continue_snapshot_loop());
    }
    consume_root(arena + 17);
}
