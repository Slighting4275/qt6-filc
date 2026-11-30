#include <stddef.h>

extern void observe_stack(void);
extern void use_pointer(const unsigned char* pointer);

void keep_interior_pointers(unsigned char* allocation, size_t first_offset,
                            size_t second_offset)
{
    const unsigned char* first = allocation + first_offset;
    const unsigned char* second = allocation + second_offset;

    /* Keep both interior pointers live across the observation call. */
    use_pointer(first);
    use_pointer(second);
    observe_stack();
    use_pointer(first);
    use_pointer(second);
}
