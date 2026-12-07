// Build: fil++ -std=c++20 -O0/-O2 -I<v8> ... v8-filc-asm-builtins.cpp
//        filc-asm-builtins.o ReturnReceiver.cc filc-address-space.cc
// Exercises the hand-written Fil-C ASM builtins in filc-asm-builtins.cc:
// 1. DoubleToI, MemCopyUint8Uint8, MemMove (overlapping forward & backward).
// 2. DirectCEntry via both capability pointer and FunctionToAddress integer.
// 3. Emitted ReturnReceiver -> real CEntry_Return1_ArgvOnStack_NoBuiltinExit ->
//    registered C++ runtime function, checking ExitFrame layout, c_entry_fp_,
//    and moving-GC relocation of ReturnReceiver's spilled receiver.
// 4. Real CEntry_Return2_ArgvOnStack_NoBuiltinExit returning an ObjectPair.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/base/filc-address-space.h"
#include "src/builtins/filc/filc-builtin-abi.h"
#include "src/execution/isolate.h"
#include "src/runtime/runtime-utils.h"

FILC_BUILTIN_DECL(ReturnReceiver);
FILC_BUILTIN_DECL(DoubleToI);
FILC_BUILTIN_DECL(MemCopyUint8Uint8);
FILC_BUILTIN_DECL(MemMove);
FILC_BUILTIN_DECL(DirectCEntry);
FILC_BUILTIN_DECL(CEntry_Return1_ArgvOnStack_NoBuiltinExit);
FILC_BUILTIN_DECL(CEntry_Return2_ArgvOnStack_NoBuiltinExit);
FILC_BUILTIN_DECL(CallApiCallbackOptimized);

// Minimal stubs for runtime hooks referenced by filc-asm-builtins.o and
// ReturnReceiver.cc when linked standalone without full V8.
#include "src/objects/shared-function-info-inl.h"

void V8_Fatal(const char* format, ...) {
  fprintf(stderr, "V8_Fatal: %s\n", format);
  abort();
}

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
}

static bool g_exception_pending = false;

extern "C" {

::filc_v8::fw filc_v8_recover(::filc_v8::fw address, uint64_t size) {
  (void)size;
  return static_cast<::filc_v8::fw>(
      v8::base::FilcPointerFromAddress(reinterpret_cast<uintptr_t>(address)));
}

bool filc_v8_exception_pending(::filc_v8::fw root) {
  (void)root;
  return g_exception_pending;
}

::filc_v8::fw filc_v8_exception_sentinel(::filc_v8::fw root) {
  (void)root;
  return ::filc_v8::w(0xdead);
}

::filc_v8::fw filc_v8_take_exception(::filc_v8::fw root) {
  (void)root;
  g_exception_pending = false;
  return nullptr;
}

::filc_v8::BuiltinFn filc_v8_builtin_entry(::filc_v8::fw root, uint64_t id) {
  (void)root;
  (void)id;
  abort();
}

::filc_v8::fw filc_v8_shadow_stack_alloc(size_t size) {
  void* mem = nullptr;
  if (posix_memalign(&mem, 16, size) != 0 || !mem) abort();
  memset(mem, 0, size);
  v8::base::FilcRegisterBuffer(mem, size);
  return static_cast<::filc_v8::fw>(mem);
}

void filc_v8_shadow_stack_free(::filc_v8::fw base) {
  if (!base) return;
  v8::base::FilcUnregisterBuffer(base);
  free(base);
}

void filc_v8_unsupported(const char* b, const char* w) {
  fprintf(stderr, "unsupported: %s: %s\n", b, w);
  abort();
}

}  // extern "C"

struct FakeObj {
  uint64_t header;
  int value;
};

static FakeObj g_recv_before = {0x101, 111};
static FakeObj g_recv_after = {0x202, 222};
static FakeObj g_ctx = {0x303, 333};
static FakeObj g_fn = {0x404, 444};

static bool g_runtime_called = false;
static bool g_exit_frame_ok = false;

static v8::internal::Address FakeStackGuardRuntime(
    int argc, v8::internal::Address* argv, v8::internal::Isolate* isolate) {
  (void)argc;
  (void)argv;
  g_runtime_called = true;
  v8::internal::Address exit_fp_addr =
      isolate->thread_local_top()->c_entry_fp_;
  if (exit_fp_addr != 0) {
    char* exit_fp = v8::base::AddressToPointer<char>(exit_fp_addr);
    const ::filc_v8::FilcFrameInfo* exit_info =
        ::filc_v8::LookupFrameInfoFromSlot(exit_fp + 8);
    char* caller_fp = ::filc_v8::ld_w(exit_fp);
    const ::filc_v8::FilcFrameInfo* caller_info =
        ::filc_v8::LookupFrameInfoFromSlot(caller_fp + 8);
    if (exit_info &&
        strcmp(exit_info->name, "CEntry_Return1_ArgvOnStack_NoBuiltinExit") ==
            0 &&
        caller_info && strcmp(caller_info->name, "ReturnReceiver") == 0 &&
        caller_info->gc_spill_slots == 1) {
      // Relocate the spilled receiver in ReturnReceiver's shadow frame.
      char* spill_slot = caller_fp - 8 * (caller_info->fixed_slots + 1);
      if (::filc_v8::ld_w(spill_slot) ==
          reinterpret_cast<::filc_v8::fw>(&g_recv_before)) {
        g_exit_frame_ok = true;
        ::filc_v8::st_w(spill_slot,
                        reinterpret_cast<::filc_v8::fw>(&g_recv_after));
      }
    }
  }
  return 0;  // Smi::zero()
}

static v8::internal::ObjectPair FakePairRuntime(
    int argc, v8::internal::Address* argv, v8::internal::Isolate* isolate) {
  (void)argv;
  (void)isolate;
  // Return two Smis (LSB == 0): argc * 2 and 0x42.
  return v8::internal::MakePair(
      v8::internal::Tagged<v8::internal::Object>(
          static_cast<v8::internal::Address>(argc << 1)),
      v8::internal::Tagged<v8::internal::Object>(
          static_cast<v8::internal::Address>(0x42)));
}

static ::filc_v8::fw FakeDirectTarget(::filc_v8::fw a, ::filc_v8::fw b,
                                      ::filc_v8::fw c, ::filc_v8::fw d) {
  return ::filc_v8::w(::filc_v8::u64(a) + ::filc_v8::u64(b) +
                      ::filc_v8::u64(c) + ::filc_v8::u64(d));
}

static bool g_api_callback_ok = false;
static v8::internal::Isolate* g_expected_isolate = nullptr;

static void FakeApiCallback(const v8::FunctionCallbackInfo<v8::Value>& info) {
  // Verify info.GetIsolate() returns a capability-bearing Isolate* and can be
  // dereferenced cleanly under Fil-C!
  v8::Isolate* v8_iso = info.GetIsolate();
  auto* i_iso = reinterpret_cast<v8::internal::Isolate*>(v8_iso);
  if (i_iso == g_expected_isolate && info.Length() == 2 &&
      i_iso->thread_local_top()->c_entry_fp_ != 0) {
    g_api_callback_ok = true;
    // Write a Smi return value (77 << 1 = 154) directly into kReturnValueIndex.
    struct RawFCI {
      v8::internal::Address* implicit_args;
      v8::internal::Address* values;
      int length;
    };
    const auto* raw = reinterpret_cast<const RawFCI*>(&info);
    raw->implicit_args[3] = static_cast<v8::internal::Address>(77 << 1);
  }
}

static int failures = 0;
static void Expect(bool ok, const char* what) {
  if (!ok) {
    printf("FAIL: %s\n", what);
    ++failures;
  }
}

int main() {
  // 1. DoubleToI
  auto call_d2i = [](double x) -> int32_t {
    ::filc_v8::fret r = filc_builtin_DoubleToI(
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
        x, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
    return static_cast<int32_t>(::filc_v8::u64(r.r0));
  };
  Expect(call_d2i(42.9) == 42, "DoubleToI(42.9)");
  Expect(call_d2i(-42.9) == -42, "DoubleToI(-42.9)");
  Expect(call_d2i(NAN) == 0, "DoubleToI(NaN)");
  Expect(call_d2i(INFINITY) == 0, "DoubleToI(Inf)");
  Expect(call_d2i(4294967296.0 + 7.0) == 7, "DoubleToI(2^32+7)");
  Expect(call_d2i(-4294967296.0 - 5.0) == -5, "DoubleToI(-2^32-5)");

  // 2. MemCopyUint8Uint8 and overlapping MemMove
  char buf[32] = "abcdefghij";
  char dst[32] = {};
  filc_builtin_MemCopyUint8Uint8(
      nullptr, nullptr, ::filc_v8::w(10), nullptr, nullptr, nullptr, buf, dst,
      nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
      0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(memcmp(dst, "abcdefghij", 10) == 0, "MemCopyUint8Uint8");

  filc_builtin_MemMove(
      nullptr, nullptr, ::filc_v8::w(6), nullptr, nullptr, nullptr, buf,
      buf + 2, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
      nullptr, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(memcmp(buf, "ababcdefij", 10) == 0, "MemMove overlapping");

  // 3. DirectCEntry (capability pointer + FunctionToAddress integer)
  ::filc_v8::fret dr1 = filc_builtin_DirectCEntry(
      nullptr, ::filc_v8::w(4), ::filc_v8::w(3), nullptr, nullptr, nullptr,
      ::filc_v8::w(2), ::filc_v8::w(1), nullptr, nullptr,
      reinterpret_cast<::filc_v8::fw>(&FakeDirectTarget), nullptr, nullptr,
      nullptr, nullptr, nullptr, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(::filc_v8::u64(dr1.r0) == 10, "DirectCEntry direct ptr");

  uintptr_t fn_addr = v8::base::FunctionToAddress(&FakeDirectTarget);
  ::filc_v8::fret dr2 = filc_builtin_DirectCEntry(
      nullptr, ::filc_v8::w(40), ::filc_v8::w(30), nullptr, nullptr, nullptr,
      ::filc_v8::w(20), ::filc_v8::w(10), nullptr, nullptr,
      ::filc_v8::w(fn_addr), nullptr, nullptr, nullptr, nullptr, nullptr, 0.0,
      0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(::filc_v8::u64(dr2.r0) == 100, "DirectCEntry FunctionToAddress");

  // 4. Emitted ReturnReceiver -> real CEntry_Return1_ArgvOnStack_NoBuiltinExit
  //    -> registered FakeStackGuardRuntime (walks ExitFrame + ReturnReceiver
  //    shadow frame, relocates receiver).
  constexpr size_t kIsoBufSize = 256 * 1024;
  char* iso_buf = static_cast<char*>(calloc(1, kIsoBufSize));
  v8::base::FilcRegisterBuffer(iso_buf, kIsoBufSize);
  ::filc_v8::fw r13 = iso_buf + v8::internal::Isolate::isolate_root_bias();

  ::filc_v8::fw stack_base = filc_v8_shadow_stack_alloc(65536);
  ::filc_v8::fw sp_top = stack_base + 65536 - 128;

  // Set real stack limit above sp_top so ReturnReceiver takes slow path to
  // CEntry_Return1_ArgvOnStack_NoBuiltinExit.
  ::filc_v8::st_w(r13 - 96, stack_base + 65536);
  // ReturnReceiver loads Runtime::kStackGuard C function from r13 + 16728.
  uintptr_t rt_addr = v8::base::FunctionToAddress(&FakeStackGuardRuntime);
  ::filc_v8::st_w(r13 + 16728, ::filc_v8::w(rt_addr));
  // Incoming arg 0 (receiver) at sp_top.
  ::filc_v8::st_w(sp_top, reinterpret_cast<::filc_v8::fw>(&g_recv_before));

  ::filc_v8::fret res = filc_builtin_ReturnReceiver(
      ::filc_v8::w(1), nullptr, nullptr, nullptr, sp_top, nullptr,
      reinterpret_cast<::filc_v8::fw>(&g_ctx),
      reinterpret_cast<::filc_v8::fw>(&g_fn), nullptr, nullptr, nullptr,
      nullptr, nullptr, r13, nullptr, nullptr, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
      0.0, 0.0);

  auto* iso = reinterpret_cast<v8::internal::Isolate*>(iso_buf);
  Expect(g_runtime_called, "ReturnReceiver reached real CEntry -> runtime");
  Expect(g_exit_frame_ok, "ExitFrame + ReturnReceiver shadow frame walk ok");
  Expect(iso->thread_local_top()->c_entry_fp_ == 0,
         "c_entry_fp_ cleared after CEntry return");
  auto* moved = reinterpret_cast<FakeObj*>(res.r0);
  Expect(moved == &g_recv_after && moved->value == 222,
         "ReturnReceiver returned GC-relocated receiver");

  // 5. Real CEntry_Return2_ArgvOnStack_NoBuiltinExit (ObjectPair return)
  uintptr_t pair_addr = v8::base::FunctionToAddress(&FakePairRuntime);
  ::filc_v8::fret pr = filc_builtin_CEntry_Return2_ArgvOnStack_NoBuiltinExit(
      ::filc_v8::w(5), nullptr, nullptr, ::filc_v8::w(pair_addr), sp_top,
      nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
      r13, nullptr, nullptr, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(::filc_v8::u64(pr.r0) == 10 && ::filc_v8::u64(pr.r2) == 0x42,
         "CEntry_Return2 ObjectPair return");

  // 6. Real CallApiCallbackOptimized: typed Isolate* in kIsolateIndex so
  //    info.GetIsolate() keeps its Fil-C capability, plus API_CALLBACK_EXIT.
  iso->thread_local_top()->exception_ =
      v8::internal::ReadOnlyRoots(iso).the_hole_value();
  g_expected_isolate = iso;
  g_api_callback_ok = false;
  uintptr_t api_addr = v8::base::FunctionToAddress(&FakeApiCallback);
  ::filc_v8::fret api_res = filc_builtin_CallApiCallbackOptimized(
      nullptr, ::filc_v8::w(2), ::filc_v8::w(api_addr), nullptr, sp_top,
      nullptr, reinterpret_cast<::filc_v8::fw>(&g_ctx), nullptr, nullptr,
      nullptr, nullptr, nullptr, nullptr, r13, nullptr, nullptr, 0.0, 0.0, 0.0,
      0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(g_api_callback_ok,
         "CallApiCallbackOptimized GetIsolate() kept capability & exit frame");
  Expect(::filc_v8::u64(api_res.r0) == (77 << 1),
         "CallApiCallbackOptimized returned callback return value");
  Expect(iso->thread_local_top()->c_entry_fp_ == 0,
         "c_entry_fp_ cleared after CallApiCallbackOptimized");

  filc_v8_shadow_stack_free(stack_base);
  v8::base::FilcUnregisterBuffer(iso_buf);
  free(iso_buf);

  if (failures) return 1;
  puts("PASS");
  return 0;
}
