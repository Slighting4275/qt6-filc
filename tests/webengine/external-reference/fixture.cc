#include <array>
#include <cstdio>
#include <iterator>
#include <string_view>

#include "src/codegen/external-reference-table.h"
#include "src/deoptimizer/deoptimizer.h"
#include "src/execution/isolate.h"

namespace v8::internal {

extern "C" Deoptimizer* call_v8_new(const void* slot, Isolate* isolate);
extern "C" void call_v8_compute(const void* slot, Deoptimizer* deoptimizer);
extern "C" Address call_v8_cpp_builtin(const void* slot, Address* args,
                                       Isolate* isolate);

// The two entry points have the production signatures. The test supplies
// their bodies so it can link before the V8 snapshot is buildable.
Deoptimizer* Deoptimizer::New(Address function, DeoptimizeKind kind,
                              Address from, int delta, Isolate* isolate) {
  if (function != 41 || kind != DeoptimizeKind::kEager || from != 17 ||
      delta != 8) {
    return nullptr;
  }
  return reinterpret_cast<Deoptimizer*>(isolate);
}

void Deoptimizer::ComputeOutputFrames(Deoptimizer* deoptimizer) {
  ++*reinterpret_cast<int*>(deoptimizer);
}

// Supply the production symbols so the existing table initializer can link.
#define DEFINE_BUILTIN(Name, ...)                                           \
  Address Builtin_##Name(int argc, Address* args, Isolate* isolate) {       \
    return argc == 2 && isolate                                             \
               ? args[0] + args[1] + static_cast<Address>(Builtin::k##Name) \
               : 0;                                                         \
  }
BUILTIN_LIST_C(DEFINE_BUILTIN)
#undef DEFINE_BUILTIN

template <typename Reference>
int CheckTable(Reference create, Reference compute) {
  using Table = ExternalReferenceTable;
  const auto entry = [](Reference ref) {
    if constexpr (requires { ref.table_entry(); }) {
      return ref.table_entry();
    } else {
      return ref.address();
    }
  };
  Table table;
  int create_index = 0;
  int compute_index = 0;
  for (int i = 1; i < Table::kSizeIsolateIndependent; ++i) {
    const std::string_view name = table.name(i);
    if (name == "Deoptimizer::New()") create_index = i;
    if (name == "Deoptimizer::ComputeOutputFrames()") compute_index = i;
  }
  if (!create_index || !compute_index) return 1;

  std::array<decltype(entry(create)), Table::kSizeIsolateIndependent> shared{};
  shared[compute_index] = entry(compute);
  shared[create_index] = entry(create);
  constexpr Address numeric_address = 0x12345678;
  shared[1] = entry(Reference::FromRawAddress(numeric_address));

  table.InitIsolateIndependent({shared.data(), shared.size()});
  const std::string_view create_name = Table::NameOfIsolateIndependentAddress(
      create.address(), {shared.data(), shared.size()});
  if (table.address(0) != kNullAddress || table.address(1) != numeric_address ||
      table.address(compute_index) !=
          FUNCTION_ADDR(&Deoptimizer::ComputeOutputFrames) ||
      table.address(create_index) != FUNCTION_ADDR(&Deoptimizer::New) ||
      create_name != table.name(create_index)) {
    return 1;
  }

  // Check the actual table layout consumed by generated code.
  const auto* entries = reinterpret_cast<const char*>(&table);
  alignas(Isolate) alignas(Deoptimizer) int value = 41;
  auto* deoptimizer = reinterpret_cast<Deoptimizer*>(&value);
  call_v8_compute(entries + Table::OffsetOfEntry(compute_index), deoptimizer);
  if (value != 42 ||
      call_v8_new(entries + Table::OffsetOfEntry(create_index),
                  reinterpret_cast<Isolate*>(&value)) != deoptimizer) {
    return 2;
  }
  std::puts("V8 external-reference table preserved both deoptimizer targets");
  return 0;
}

int CheckCppBuiltins() {
  using Table = ExternalReferenceTable;
  constexpr int first = Table::kSpecialReferenceCount +
                        Table::kExternalReferenceCountIsolateIndependent;
  std::array<Table::Entry, Table::kSizeIsolateIndependent> shared{};
  int index = first;
  Table::AddBuiltins(&index, {shared.data(), shared.size()});
  if (index != first + Table::kBuiltinsReferenceCount) return 3;

  Table table;
  table.InitIsolateIndependent({shared.data(), shared.size()});
  using BuiltinFunction = Address (*)(int, Address*, Isolate*);
  constexpr BuiltinFunction functions[] = {
#define BUILTIN_POINTER(Name, ...) &Builtin_##Name,
      BUILTIN_LIST_C(BUILTIN_POINTER)
#undef BUILTIN_POINTER
  };
  static_assert(std::size(functions) == Table::kBuiltinsReferenceCount);
  const auto* entries = reinterpret_cast<const char*>(&table);
  Address args[] = {17, 25};
  alignas(Isolate) unsigned char isolate_storage{};
  auto* isolate = reinterpret_cast<Isolate*>(&isolate_storage);
  for (int i = 0; i < Table::kBuiltinsReferenceCount; ++i) {
    const int target = first + i;
    if (table.address(target) != FUNCTION_ADDR(functions[i]) ||
        call_v8_cpp_builtin(entries + Table::OffsetOfEntry(target), args,
                            isolate) != functions[i](2, args, isolate)) {
      return 4;
    }
  }
  std::puts("V8 external-reference table preserved the C++ builtin targets");
  return 0;
}

}  // namespace v8::internal

int main() {
  using v8::internal::ExternalReference;
  const int result = v8::internal::CheckTable(
      ExternalReference::new_deoptimizer_function(),
      ExternalReference::compute_output_frames_function());
  return result ? result : v8::internal::CheckCppBuiltins();
}
