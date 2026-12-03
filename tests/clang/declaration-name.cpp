#include <clang/AST/DeclarationName.h>
#include <stdfil.h>

#include <cstdio>

[[gnu::noinline]] clang::DeclarationName nameFrom(clang::IdentifierInfo *identifier)
{
    return clang::DeclarationName(identifier);
}

[[gnu::noinline]] clang::DeclarationName fromOpaque(void *pointer)
{
    return clang::DeclarationName::getFromOpaquePtr(pointer);
}

int main()
{
    clang::IdentifierTable identifiers;
    auto *identifier = &identifiers.get("probe");
    int data = 42;
    identifier->setFETokenInfo(&data);

    const auto name = nameFrom(identifier);
    const auto opaque = name.getAsOpaquePtr();
    const auto *roundTrip = fromOpaque(opaque).getAsIdentifierInfo();
    if (roundTrip != identifier || !zvalinbounds(const_cast<clang::IdentifierInfo *>(roundTrip),
                                                 sizeof(clang::IdentifierInfo))) {
        std::fputs("Declaration name lost its identifier capability\n", stderr);
        return 1;
    }
    if (roundTrip->getFETokenInfo() != &data)
        return 1;
    std::puts("Declaration name preserved its identifier capability");
}
