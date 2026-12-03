#include <clang/Sema/Ownership.h>

#include <cstdio>

using Result = clang::ActionResult<int *, true>;
static_assert(sizeof(Result) == sizeof(void *));

[[gnu::noinline]] Result makeResult(int *value)
{
    return Result(value);
}

[[gnu::noinline]] int readResult(Result result)
{
    auto restored = Result::getFromOpaquePointer(result.getAsOpaquePointer());
    return *restored.get();
}

int main()
{
    int value = 42;
    auto result = makeResult(&value);
    if (!result.isUsable() || readResult(result) != 42)
        return 1;

    const Result unset;
    const Result invalid(true);
    if (!unset.isUnset() || unset.isInvalid() || unset.get() ||
        !invalid.isInvalid() || invalid.isUnset() || invalid.get() ||
        !Result::getFromOpaquePointer(invalid.getAsOpaquePointer()).isInvalid())
        return 1;

    result = nullptr;
    if (!result.isUnset())
        return 1;
    std::puts("Clang action results preserved pointer capabilities and sentinel states");
}
