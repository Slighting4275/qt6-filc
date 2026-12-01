#include <array>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <iterator>
#include <string_view>

#include "src/codegen/external-reference-table.h"
#include "src/deoptimizer/deoptimizer.h"
#include "src/execution/isolate.h"
#include "src/runtime/runtime-utils.h"

namespace v8::internal {

int CheckAccessors();
int CheckBytecodeSizes();
int CheckStubCache();
int CheckStatsCounters();

extern "C" Deoptimizer* call_v8_new(const void* slot, Isolate* isolate);
extern "C" void call_v8_compute(const void* slot, Deoptimizer* deoptimizer);
extern "C" Address call_v8_cpp_function(const void* slot, Address* args,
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

#define DEFINE_RUNTIME(Name, ...)                                           \
  Address Runtime_##Name(int argc, Address* args, Isolate* isolate) {       \
    return argc == 2 && isolate                                             \
               ? args[0] + args[1] + static_cast<Address>(Runtime::k##Name) \
               : 0;                                                         \
  }
FOR_EACH_INTRINSIC_RETURN_OBJECT(DEFINE_RUNTIME)
#undef DEFINE_RUNTIME

#define DEFINE_RUNTIME_PAIR(Name, ...)                                   \
  ObjectPair Runtime_##Name(int argc, Address* args, Isolate* isolate) { \
    if (argc != 2 || !isolate) return {};                                \
    return {args[0] + static_cast<Address>(Runtime::k##Name), args[1]};  \
  }
FOR_EACH_INTRINSIC_RETURN_PAIR(DEFINE_RUNTIME_PAIR)
#undef DEFINE_RUNTIME_PAIR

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
        call_v8_cpp_function(entries + Table::OffsetOfEntry(target), args,
                             isolate) != functions[i](2, args, isolate)) {
      return 4;
    }
  }
  std::puts("V8 external-reference table preserved the C++ builtin targets");
  return 0;
}

ObjectPair CallRuntimePair(const void* slot, Address* args, Isolate* isolate) {
  ObjectPair (*function)(int, Address*, Isolate*);
  std::memcpy(&function, slot, sizeof(function));
  return function(2, args, isolate);
}

int CheckRuntimeFunctions() {
  using Table = ExternalReferenceTable;
  constexpr int first = Table::kSpecialReferenceCount +
                        Table::kExternalReferenceCountIsolateIndependent +
                        Table::kBuiltinsReferenceCount;
  std::array<Table::Entry, Table::kSizeIsolateIndependent> shared{};
  int index = first;
  Table::AddRuntimeFunctions(&index, {shared.data(), shared.size()});
  if (index != first + Table::kRuntimeReferenceCount) return 5;

  static_assert(sizeof(Runtime::Function) == 32);
  static_assert(offsetof(Runtime::Function, entry) == 16);
  const auto table_reference =
      ExternalReference::runtime_function_table_address_for_unittests(nullptr);
  const auto* descriptor_table = static_cast<const Runtime::Function*>(
      reinterpret_cast<const void*>(table_reference.table_entry()));
  if (descriptor_table != Runtime::RuntimeFunctionTable(nullptr)) return 6;

  Table table;
  table.InitIsolateIndependent({shared.data(), shared.size()});
  const auto* entries = reinterpret_cast<const char*>(&table);
  Address args[] = {17, 25};
  alignas(Isolate) unsigned char isolate_storage{};
  auto* isolate = reinterpret_cast<Isolate*>(&isolate_storage);
  for (int i = 0; i < Table::kRuntimeReferenceCount; ++i) {
    const auto* descriptor = &descriptor_table[i];
    const Address address = table.address(first + i);
    if (Runtime::FunctionForEntry(address) != descriptor) return 7;
    const auto* external_slot = entries + Table::OffsetOfEntry(first + i);
    const auto* runtime_slot = reinterpret_cast<const char*>(descriptor) +
                               offsetof(Runtime::Function, entry);
    for (const void* slot : {external_slot, runtime_slot}) {
      if (descriptor->result_size == 1) {
        if (call_v8_cpp_function(slot, args, isolate) != args[0] + args[1] + i)
          return 8;
      } else {
        const ObjectPair result = CallRuntimePair(slot, args, isolate);
        if (result.x != args[0] + i || result.y != args[1]) return 9;
      }
    }
  }
  const auto* inline_descriptor =
      Runtime::FunctionForId(Runtime::kInlineIncBlockCounter);
  const auto* inline_slot = reinterpret_cast<const char*>(inline_descriptor) +
                            offsetof(Runtime::Function, entry);
  if (inline_descriptor->intrinsic_type != Runtime::INLINE ||
      call_v8_cpp_function(inline_slot, args, isolate) !=
          args[0] + args[1] + Runtime::kIncBlockCounter) {
    return 10;
  }
  std::puts(
      "V8 runtime descriptors and external-reference copies stayed callable");
  return 0;
}

}  // namespace v8::internal

int main() {
  using v8::internal::ExternalReference;
  int result = v8::internal::CheckTable(
      ExternalReference::new_deoptimizer_function(),
      ExternalReference::compute_output_frames_function());
  if (result) return result;
  result = v8::internal::CheckCppBuiltins();
  if (result) return result;
  result = v8::internal::CheckRuntimeFunctions();
  if (result) return result;
  result = v8::internal::CheckAccessors();
  if (result) return result;
  result = v8::internal::CheckBytecodeSizes();
  if (result) return result;
  result = v8::internal::CheckStubCache();
  return result ? result : v8::internal::CheckStatsCounters();
}
