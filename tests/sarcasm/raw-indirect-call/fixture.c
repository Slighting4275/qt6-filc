#include <stddef.h>
#include <stdio.h>

int call_raw_rax(int (*function)(int), int value);
int call_raw_pair(int *(*produce)(int), int (*consume)(int *), int value);

static int stored_value;

static int identity(int value)
{
    return value;
}

static int *store(int value)
{
    stored_value = value;
    return &stored_value;
}

static int load(int *value)
{
    return *value + 1;
}

int main(int argc, char **argv)
{
    (void)argv;
    if (argc > 1)
        return call_raw_rax(NULL, 41);
    if (call_raw_rax(identity, 41) != 42 || call_raw_pair(store, load, 41) != 42) {
        fputs("Typed raw indirect call returned an unexpected result\n", stderr);
        return 1;
    }
    puts("Raw register calls preserved their signatures and function pointers");
}
