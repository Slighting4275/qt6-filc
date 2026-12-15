#include <stdlib.h>

int main(int argc, char **argv, char **envp)
{
    (void)argc;
    (void)argv;
    return getenv("MISSING") != NULL || envp == NULL || envp[0] != NULL;
}
