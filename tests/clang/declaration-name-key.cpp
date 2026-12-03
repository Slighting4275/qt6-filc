#include <clang/Serialization/ASTBitCodes.h>

#include <cstdint>
#include <cstdio>

using Key = clang::serialization::DeclarationNameKey;
static_assert(sizeof(Key) == 2 * sizeof(void *));

template<class T>
[[gnu::noinline]] T identifierKey(int *value)
{
    constexpr auto kind = clang::DeclarationName::Identifier;
    if constexpr (requires { T::fromPointer(kind, value); }) {
        return T::fromPointer(kind, value);
    } else {
        return T(kind, reinterpret_cast<uintptr_t>(value));
    }
}

[[gnu::noinline]] int readIdentifier(Key key)
{
    return *reinterpret_cast<int *>(key.getIdentifier());
}

int main()
{
    alignas(8) int value = 42;
    const auto original = identifierKey<Key>(&value);
    const auto copy = original;
    if (!(copy == original) || readIdentifier(copy) != value)
        return 1;

    const Key operatorKey(clang::DeclarationName::CXXOperatorName, clang::OO_EqualEqual);
    if (operatorKey.getOperatorKind() != clang::OO_EqualEqual)
        return 2;

    using KeyTraits = llvm::DenseMapInfo<Key>;
    if (KeyTraits::getEmptyKey() == KeyTraits::getTombstoneKey() ||
        original == KeyTraits::getEmptyKey() || original == KeyTraits::getTombstoneKey())
        return 3;
    std::puts("Clang serialized declaration name keys preserved pointers and operator values");
}
