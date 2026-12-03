#include <clang/AST/ExternalASTSource.h>

#include <cstdint>
#include <cstdio>
#include <type_traits>

using Lazy = clang::LazyDeclStmtPtr;
static_assert(sizeof(Lazy) == sizeof(void *));
static_assert(std::is_trivially_copyable_v<Lazy>);

[[gnu::noinline]] Lazy initializerPointer(int *value)
{
    return Lazy(reinterpret_cast<clang::Stmt *>(value));
}

[[gnu::noinline]] int readInitializer(Lazy value)
{
    return *reinterpret_cast<int *>(value.get(nullptr));
}

int main()
{
    alignas(8) int value = 42;
    auto local = initializerPointer(&value);
    if (!local || local.isOffset() || readInitializer(local) != value)
        return 1;

    alignas(8) int replacement = 17;
    *local.getAddressOfPointer(nullptr) = reinterpret_cast<clang::Stmt *>(&replacement);
    if (readInitializer(local) != replacement)
        return 2;

    constexpr std::uint64_t offset = (std::uint64_t{1} << 63) - 1;
    local = offset;
    if (!local || !local.isValid() || !local.isOffset() || local.GetU64() >> 1 != offset)
        return 3;

    local = std::uint64_t{0};
    if (local || local.isOffset() || local.get(nullptr))
        return 4;

    std::puts("Clang lazy AST pointers preserved addresses and serialized offsets");
}
