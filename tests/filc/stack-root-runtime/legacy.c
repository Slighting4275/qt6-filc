#include <stdfil.h>
#include <stdint.h>

unsigned char read_legacy_root(const unsigned char*);

void initialize_pointees(unsigned char* arena)
{
    arena[17] = 1;
    arena[37] = 2;
    arena[53] = 3;
}

void visit_from_legacy_frame(unsigned char* arena, void (*visit)(unsigned char*))
{
    unsigned char* root = arena + 53;
    visit(arena);
    ZASSERT(read_legacy_root(root) == 3);
}

uintptr_t address_bits(const void* pointer)
{
    return (uintptr_t)pointer;
}
