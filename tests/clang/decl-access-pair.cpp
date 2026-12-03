#include <clang/AST/DeclAccessPair.h>

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace clang {
class alignas(8) NamedDecl {
public:
    int kind;
};
}

[[gnu::noinline]] clang::DeclAccessPair makePair(clang::NamedDecl *decl)
{
    return clang::DeclAccessPair::make(decl, clang::AS_public);
}

[[gnu::noinline]] int readKind(clang::DeclAccessPair pair)
{
    return pair.getDecl()->kind;
}

int main()
{
    clang::NamedDecl first{42};
    clang::NamedDecl second{17};
    auto pair = makePair(&first);
    clang::DeclAccessPair copy;
    std::memcpy(&copy, &pair, sizeof(copy));
    if (copy.getAccess() != clang::AS_public || readKind(copy) != 42)
        return 1;

    copy.setAccess(clang::AS_protected);
    copy.setDecl(&second);
    if (copy.getAccess() != clang::AS_protected || readKind(copy) != 17)
        return 1;

    constexpr std::uint64_t id = (std::uint64_t(1) << 60) | 97;
    const auto lazy = clang::DeclAccessPair::makeLazy(id, clang::AS_private);
    if (lazy.getAccess() != clang::AS_private || lazy.getDeclID() != id)
        return 1;

    std::puts("Clang declaration-access pairs preserved pointers and lazy IDs");
}
