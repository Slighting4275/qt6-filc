// Build: fil++ -std=c++20 -O0/-O2 ... v8-filc-builtin-table.cpp
//        filc-builtin-table.cc filc-builtin-runtime.cc filc-asm-builtins.cc
//        filc-address-space.cc ReturnReceiver.cc
// Verifies Step 6 wiring of the master 2,137-entry Fil-C builtin table:
// 1. Table size matches Builtins::kBuiltinCount.
// 2. All 78 ASM builtins have non-null entries.
// 3. Direct dispatch via filc_v8_builtin_entry to DoubleToI and emitted
//    ReturnReceiver.
// 4. filc_v8_try_builtin_entry safely returns nullptr out-of-range.
// 5. CPP builtin trampoline (ObjectKeys) dispatches through real
//    CEntry_Return1_ArgvOnStack_BuiltinExit with BUILTIN_EXIT frame.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/base/filc-address-space.h"
#include "src/builtins/builtins-definitions.h"
#include "src/builtins/builtins.h"
#include "src/builtins/filc/filc-builtin-abi.h"
#include "src/execution/isolate.h"
#include "src/flags/flags.h"
#include "src/heap/heap-write-barrier.h"
#include "src/objects/shared-function-info-inl.h"
#include "src/sandbox/sandbox.h"

void V8_Fatal(const char* format, ...) {
  fprintf(stderr, "V8_Fatal: %s\n", format);
  abort();
}

static bool g_cpp_builtin_called = false;
static bool g_builtin_exit_frame_ok = false;

namespace v8::internal {
Address MainCage::base_ = 0;
Address TrustedCage::base_ = 0;
IsolateGroup* IsolateGroup::default_isolate_group_ = nullptr;
std::optional<Tagged<DebugInfo>> SharedFunctionInfo::TryGetDebugInfo(
    Isolate*) const {
  return std::nullopt;
}
const Runtime::Function* Runtime::FunctionForId(Runtime::FunctionId) {
  static Runtime::Function dummy = {};
  return &dummy;
}
Tagged<JSGlobalProxy> Context::global_proxy() const {
  return Tagged<JSGlobalProxy>();
}

static Address TestCppBuiltinImpl(int argc, Address* args, Isolate* isolate) {
  (void)args;
  g_cpp_builtin_called = true;
  Address exit_fp_addr = isolate->thread_local_top()->c_entry_fp_;
  if (exit_fp_addr != 0) {
    char* exit_fp = v8::base::AddressToPointer<char>(exit_fp_addr);
    const ::filc_v8::FilcFrameInfo* info =
        ::filc_v8::LookupFrameInfoFromSlot(exit_fp + 8);
    if (info &&
        strcmp(info->name, "CEntry_Return1_ArgvOnStack_BuiltinExit") == 0) {
      g_builtin_exit_frame_ok = true;
    }
  }
  return static_cast<Address>((argc + 10) << 1);  // Smi
}

// Provide weak stub definitions for all CPP builtins (needed when linking
// filc-builtin-table.cc standalone without the rest of V8).
#define STUB_CPP_BUILTIN(Name, ...)                                           \
  __attribute__((weak)) Address Builtin_##Name(int argc, Address* args,       \
                                               Isolate* isolate) {            \
    return TestCppBuiltinImpl(argc, args, isolate);                           \
  }
BUILTIN_LIST_C(STUB_CPP_BUILTIN)
#undef STUB_CPP_BUILTIN

}  // namespace v8::internal

namespace v8 {
void TryCatch::Reset() {}
}  // namespace v8

extern "C" {
double glibc_sin(double x) { return x; }
double glibc_cos(double x) { return x; }
}

namespace v8::internal {
FlagValues v8_flags;
Sandbox* Sandbox::default_sandbox_ = nullptr;
void WriteBarrier::CombinedGenerationalAndSharedBarrierSlow(
    Tagged<HeapObject>, Address, Tagged<HeapObject>) {}
void WriteBarrier::CombinedGenerationalAndSharedEphemeronBarrierSlow(
    Tagged<EphemeronHashTable>, Address, Tagged<HeapObject>) {}
void WriteBarrier::MarkingSlow(Tagged<HeapObject>, HeapObjectSlot,
                               Tagged<HeapObject>) {}
namespace math {
double pow(double a, double b) { return a + b; }
}  // namespace math
}  // namespace v8::internal

extern "C" {
extern const ::filc_v8::BuiltinFn filc_builtin_table[];
extern const int filc_builtin_table_size;
}

static int failures = 0;
static void Expect(bool ok, const char* what) {
  if (!ok) {
    printf("FAIL: %s\n", what);
    ++failures;
  }
}

int main() {
  using v8::internal::Builtin;
  using v8::internal::Builtins;

  // 1. Table size
  Expect(filc_builtin_table_size == static_cast<int>(Builtins::kBuiltinCount),
         "filc_builtin_table_size == Builtins::kBuiltinCount");

  // 2. All 78 ASM builtins have non-null entries
  int asm_count = 0;
  int asm_non_null = 0;
#define CHECK_ASM_ENTRY(Name, ...)                                          \
  do {                                                                      \
    ++asm_count;                                                            \
    if (::filc_v8::filc_v8_try_builtin_entry(                               \
            nullptr, static_cast<uint64_t>(Builtin::k##Name)) != nullptr) { \
      ++asm_non_null;                                                       \
    }                                                                       \
  } while (0);
  BUILTIN_LIST(IGNORE_BUILTIN, IGNORE_BUILTIN, IGNORE_BUILTIN, IGNORE_BUILTIN,
               IGNORE_BUILTIN, IGNORE_BUILTIN, IGNORE_BUILTIN, IGNORE_BUILTIN,
               IGNORE_BUILTIN, CHECK_ASM_ENTRY)
#undef CHECK_ASM_ENTRY
  Expect(asm_count > 0 && asm_non_null == asm_count,
         "all ASM builtins present in filc_builtin_table");

  // 3. Out-of-range try lookup returns nullptr safely
  Expect(::filc_v8::filc_v8_try_builtin_entry(nullptr, 999999) == nullptr,
         "filc_v8_try_builtin_entry out-of-range returns nullptr");

  // 4. Dispatch DoubleToI through filc_v8_builtin_entry
  ::filc_v8::BuiltinFn d2i = ::filc_v8::filc_v8_builtin_entry(
      nullptr, static_cast<uint64_t>(Builtin::kDoubleToI));
  ::filc_v8::fret d2i_res = d2i(
      nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
      nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
      123.75, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(static_cast<int32_t>(::filc_v8::u64(d2i_res.r0)) == 123,
         "filc_v8_builtin_entry(kDoubleToI) -> 123");

  // 5. Dispatch emitted ReturnReceiver through filc_v8_builtin_entry
  constexpr size_t kIsoBufSize = 256 * 1024;
  char* iso_buf = static_cast<char*>(calloc(1, kIsoBufSize));
  v8::base::FilcRegisterBuffer(iso_buf, kIsoBufSize);
  ::filc_v8::fw r13 = iso_buf + v8::internal::Isolate::isolate_root_bias();
  ::filc_v8::fw stack_base = ::filc_v8::filc_v8_shadow_stack_alloc(65536);
  ::filc_v8::fw sp_top = stack_base + 65536 - 128;
  ::filc_v8::st_w(r13 - 96, stack_base);  // stack limit below sp -> fast path

  int receiver_obj = 54321;
  ::filc_v8::st_w(sp_top, reinterpret_cast<::filc_v8::fw>(&receiver_obj));
  ::filc_v8::BuiltinFn rr = ::filc_v8::filc_v8_builtin_entry(
      r13, static_cast<uint64_t>(Builtin::kReturnReceiver));
  ::filc_v8::fret rr_res = rr(
      ::filc_v8::w(1), nullptr, nullptr, nullptr, sp_top, nullptr, nullptr,
      nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, r13, nullptr,
      nullptr, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(*reinterpret_cast<int*>(rr_res.r0) == 54321,
         "filc_v8_builtin_entry(kReturnReceiver) returns receiver with cap");

  // 6. Dispatch CPP builtin trampoline (kEmptyFunction) -> CEntry BuiltinExit ->
  //    Builtin_EmptyFunction
  ::filc_v8::BuiltinFn empty_fn = ::filc_v8::filc_v8_builtin_entry(
      r13, static_cast<uint64_t>(Builtin::kEmptyFunction));
  ::filc_v8::fret ok_res = empty_fn(
      ::filc_v8::w(3), nullptr, nullptr, nullptr, sp_top, nullptr, nullptr,
      nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, r13, nullptr,
      nullptr, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(g_cpp_builtin_called && g_builtin_exit_frame_ok,
         "CPP builtin trampoline entered Builtin_EmptyFunction via BuiltinExit");
  Expect(::filc_v8::u64(ok_res.r0) == ((3 + 10) << 1),
         "CPP builtin trampoline returned Smi result");

  ::filc_v8::filc_v8_shadow_stack_free(stack_base);
  v8::base::FilcUnregisterBuffer(iso_buf);
  free(iso_buf);

  if (failures) return 1;
  puts("PASS");
  return 0;
}
