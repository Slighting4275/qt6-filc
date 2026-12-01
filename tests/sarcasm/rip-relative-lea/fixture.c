#include <stdio.h>

int references_same_instruction(void);

int main(void)
{
    if (!references_same_instruction()) {
        fputs("Forward and backward LEA resolved to different addresses\n", stderr);
        return 1;
    }
    puts("Raw RIP-relative LEAs resolved to the same local instruction");
}
