#include <stdarg.h>
#include <stdfil.h>

#include "roots.h"

unsigned hold_direct_root(unsigned char* arena, const unsigned char* root)
{
    unsigned observed = observe_roots(arena);
    use_root(root);
    return observed;
}

unsigned hold_root_pair(unsigned char* arena, struct root_pair pair)
{
    unsigned observed = observe_roots(arena);
    use_root(pair.first);
    use_root(pair.second);
    return observed;
}

unsigned hold_variadic_root(unsigned char* arena, const unsigned char* root, ...)
{
    unsigned observed = observe_roots(arena);
    va_list args;
    va_start(args, root);
    ZASSERT(va_arg(args, int) == 9);
    va_end(args);
    use_root(root);
    return observed;
}
