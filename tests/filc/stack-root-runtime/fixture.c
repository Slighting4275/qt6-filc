#include <pthread.h>
#include <setjmp.h>
#include <stdint.h>
#include <stdio.h>
#include <stdfil.h>
#include <string.h>

void visit_from_legacy_frame(unsigned char*, void (*)(unsigned char*));
void v8_probe_use_pointer(const unsigned char*);
void v8_probe_use_integer(uintptr_t);
uintptr_t address_bits(const void*);
void initialize_pointees(unsigned char*);

unsigned char read_legacy_root(const unsigned char* pointer)
{
    return *pointer;
}

static void check_root_records(unsigned char* arena)
{
    zstack_root_record records[128];
    const uintptr_t stack_bottom = (uintptr_t)zstack_pointer();
    const uintptr_t stack_top = (uintptr_t)zstack_top();
    size_t count = zstack_root_records(arena, 128, records, 128);
    ZASSERT(count <= 128);
    unsigned found = 0;
    for (size_t i = 0; i < count; ++i) {
        ZASSERT(records[i].offset < 128);
        ZASSERT(records[i].frame_address >= stack_bottom);
        ZASSERT(records[i].frame_address < stack_top);
        ZASSERT(!zhasvalidcap((void*)records[i].frame_address));
        if (records[i].offset == 17) found |= 1;
        if (records[i].offset == 37) found |= 2;
    }
    ZASSERT(found == 3);
    ZASSERT(zstack_root_records(arena, 128, NULL, 0) >= 2);

    union record_slot {
        zstack_root_record record;
        void* pointers[2];
    };
    union record_slot* slots = zgc_alloc(2 * sizeof(*slots));
    slots[0].pointers[0] = slots[0].pointers[1] = arena;
    slots[1].pointers[0] = slots[1].pointers[1] = arena;
    ZASSERT(zstack_root_records(arena, 128, &slots[0].record, 1) >= 2);
    ZASSERT(!zhasvalidcap(slots[0].pointers[0]) && slots[0].record.offset < 128);
    ZASSERT(!zhasvalidcap(slots[0].pointers[1]) &&
            slots[0].record.frame_address >= stack_bottom);
    ZASSERT(zhasvalidcap(slots[1].pointers[0]) && slots[1].pointers[0] == arena);
    ZASSERT(zhasvalidcap(slots[1].pointers[1]) && slots[1].pointers[1] == arena);
}

static void check_roots(unsigned char* arena)
{
    size_t offsets[128];
    size_t total = zstack_root_offsets(arena, 128, offsets, 128);
    ZASSERT(total <= 128);
    unsigned mask = 0;
    for (size_t i = 0; i < total; ++i) {
        ZASSERT(offsets[i] < 128);
        if (offsets[i] == 17) mask |= 1;
        if (offsets[i] == 37) mask |= 2;
        if (offsets[i] == 53) mask |= 4;
        if (offsets[i] == 71) mask |= 8;
    }
    if (mask != 3) {
        fprintf(stderr, "mixed stack root mask %u, expected 3\n", mask);
        zerror("root layout regression");
    }
    check_root_records(arena);

    /* The second root lies exactly at the end of this range. */
    total = zstack_root_offsets(arena + 17, 20, offsets, 128);
    ZASSERT(total > 0 && total <= 128);
    for (size_t i = 0; i < total; ++i)
        ZASSERT(offsets[i] == 0);

    /* Capacity limits writes, while the result still counts all matches. */
    size_t limited[] = {SIZE_MAX, SIZE_MAX};
    total = zstack_root_offsets(arena, 128, limited, 1);
    ZASSERT(total >= 2 && limited[0] < 128 && limited[1] == SIZE_MAX);
    ZASSERT(zstack_root_offsets(arena, 128, NULL, 0) >= 2);
    ZASSERT(zstack_root_offsets(NULL, 0, NULL, 0) == 0);

    unsigned char* other = zgc_alloc(128);
    total = zstack_root_offsets(other, 128, offsets, 128);
    ZASSERT(total <= 128);
    for (size_t i = 0; i < total; ++i)
        ZASSERT(offsets[i] == 0);

    union output_slot {
        size_t offset;
        void* pointer;
    };
    union output_slot* slots = zgc_alloc(2 * sizeof(*slots));
    slots[0].pointer = arena;
    slots[1].pointer = arena;
    ZASSERT(zstack_root_offsets(arena, 128, &slots[0].offset, 1) >= 2);
    ZASSERT(!zhasvalidcap(slots[0].pointer) && slots[0].offset < 128);
    ZASSERT(zhasvalidcap(slots[1].pointer) && slots[1].pointer == arena);
}

__attribute__((noinline))
static void hold_roots(unsigned char* arena)
{
    const unsigned char* first = arena + 17;
    const unsigned char* slots[8] = {
        arena + 37, first, first, arena + 37,
        first, arena + 37, arena + 37, first
    };
    uintptr_t integer = address_bits(arena) + 71;
    visit_from_legacy_frame(arena, check_roots);
    v8_probe_use_pointer(first);
    v8_probe_use_pointer(slots[zthread_self_id() & 7]);
    v8_probe_use_integer(integer);
}

static void* worker(void* arena)
{
    hold_roots(arena);
    return NULL;
}

static unsigned observe_unwind_roots(unsigned char* arena)
{
    size_t offsets[128];
    size_t total = zstack_root_offsets(arena, 128, offsets, 128);
    ZASSERT(total <= 128);
    unsigned mask = 0;
    for (size_t i = 0; i < total; ++i) {
        if (offsets[i] == 37)
            mask |= 1;
        else if (offsets[i] == 53)
            mask |= 2;
        else
            ZASSERT(offsets[i] == 0);
    }
    return mask;
}

__attribute__((noinline, noreturn))
static void jump_from_child(jmp_buf environment, unsigned char* arena)
{
    const unsigned char* volatile root = arena + 53;
    ZASSERT(observe_unwind_roots(arena) == 3);
    ZASSERT(*root == 3);
    longjmp(environment, 1);
}

__attribute__((noinline))
static void check_unwound_frame(unsigned char* arena)
{
    jmp_buf environment;
    /* Keep the pointer in a slot across the jump at both optimization levels. */
    const unsigned char* volatile root = arena + 37;
    if (!setjmp(environment))
        jump_from_child(environment, arena);
    ZASSERT(observe_unwind_roots(arena) == 1);
    v8_probe_use_pointer(root);
}

int main(int argc, char** argv)
{
    unsigned char* arena = zgc_alloc(128);
    initialize_pointees(arena);

    if (argc > 1 && strcmp(argv[1], "invalid-range") == 0) {
        zstack_root_offsets(arena + 17, 128, NULL, 0);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "invalid-output") == 0) {
        size_t* output = zgc_alloc(128);
        zstack_root_offsets(arena, 128, output + 15, 2);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "invalid-record-output") == 0) {
        zstack_root_record* output = zgc_alloc(sizeof(*output));
        zstack_root_records(arena, 128, output, 2);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "overflow-record-output") == 0) {
        zstack_root_records(arena, 128, NULL, SIZE_MAX / sizeof(zstack_root_record) + 1);
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "invalid-capability") == 0) {
        zstack_root_offsets((void*)address_bits(arena), 128, NULL, 0);
        return 0;
    }

    hold_roots(arena);
    pthread_t thread;
    ZASSERT(pthread_create(&thread, NULL, worker, arena) == 0);
    ZASSERT(pthread_join(thread, NULL) == 0);
    check_unwound_frame(arena);
    puts("Bounded stack roots verified on mixed main and worker stacks");
}
