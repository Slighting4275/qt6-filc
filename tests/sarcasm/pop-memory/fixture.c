#include <stdio.h>

void pop_stores(long *destination, long first, long second);

int main(int argc, char **argv)
{
    (void)argv;
    if (argc > 1) {
        long destination[2] = {0, 0};
        pop_stores(destination + 1, 17, 42);
        return 0;
    }

    long destination[2] = {0, 0};
    pop_stores(destination, 17, 42);
    if (destination[0] != 42 || destination[1] != 17) {
        fprintf(stderr, "Expected stores of 42 and 17, got %ld and %ld\n",
                destination[0], destination[1]);
        return 1;
    }
    puts("Memory pops stored both spill values in stack order");
}
