#include <clang/AST/Type.h>

#include <cstdio>

namespace {

class FixtureType final : public clang::Type {
public:
    FixtureType() : Type(Builtin, {}, clang::TypeDependence::None) {}
};

[[gnu::noinline]] const clang::Type *underlyingType(clang::QualType type)
{
    return type.getTypePtr();
}

} // namespace

int main()
{
    const FixtureType base;
    const clang::QualType plain(&base, clang::Qualifiers::Const);
    if (underlyingType(plain) != &base || plain.getTypePtrOrNull() != &base ||
        !plain.getLocalQualifiers().hasConst())
        return 1;

    clang::Qualifiers qualifiers;
    qualifiers.setAddressSpace(clang::LangAS::opencl_global);
    const clang::ExtQuals extension(&base, {}, qualifiers);
    const clang::QualType extended(&extension, clang::Qualifiers::Volatile);
    const auto local = extended.getLocalQualifiers();
    if (underlyingType(extended) != &base || extended.getTypePtrOrNull() != &base ||
        !local.hasVolatile() || local.getAddressSpace() != clang::LangAS::opencl_global)
        return 2;

    if (clang::QualType().getTypePtrOrNull() != nullptr)
        return 3;
    std::puts("Clang recovered the type capability with fast and extended qualifiers");
}
