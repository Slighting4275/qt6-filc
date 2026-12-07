// Build: fil++ -std=c++20 -O0/-O2 -I<v8> v8-filc-shadow-frame.cpp <emitted>/ReturnReceiver.cc
// Exercises Step 3 of the Fil-C V8 builtin ABI on the emitted ReturnReceiver:
// 1. Shadow frame record (FilcFrameInfo) lookup via LookupFrameInfoFromSlot.
// 2. Live-across-call GC root spilling and moving-GC pointer update.
// 3. Exception unwinding through C++ builtin frames via the exception sentinel.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "src/builtins/filc/filc-builtin-abi.h"

FILC_BUILTIN_DECL(ReturnReceiver);

struct FakeObject {
  uint64_t tag;
  int value;
};

static FakeObject g_receiver_before = {0x1111, 42};
static FakeObject g_receiver_after = {0x2222, 99};
static FakeObject g_context = {0x3333, 7};
static FakeObject g_function = {0x4444, 8};
static FakeObject g_sentinel = {0x5555, -1};

static bool g_throw_in_centry = false;
static bool g_exception_pending = false;
static bool g_centry_called = false;
static bool g_gc_walk_ok = false;

extern "C" {

::filc_v8::fw filc_v8_recover(::filc_v8::fw address, uint64_t size) {
  (void)size;
  return address;
}

bool filc_v8_exception_pending(::filc_v8::fw root) {
  (void)root;
  return g_exception_pending;
}

::filc_v8::fw filc_v8_exception_sentinel(::filc_v8::fw root) {
  (void)root;
  return reinterpret_cast<::filc_v8::fw>(&g_sentinel);
}

::filc_v8::fw filc_v8_take_exception(::filc_v8::fw root) {
  (void)root;
  g_exception_pending = false;
  return reinterpret_cast<::filc_v8::fw>(&g_sentinel);
}

// Simulated CEntry called by ReturnReceiver when the stack check triggers.
// Walks the caller's shadow frame, verifies FilcFrameInfo, simulates a moving
// GC on the spilled tagged receiver, or sets a pending exception.
::filc_v8::fret filc_builtin_CEntry_Return1_ArgvOnStack_NoBuiltinExit(
    FILC_BUILTIN_PARAMS) {
  (void)r0; (void)r1; (void)r2; (void)r3; (void)r4; (void)r6; (void)r7;
  (void)r8; (void)r9; (void)r10; (void)r11; (void)r12; (void)r13; (void)r14;
  (void)r15; (void)x0; (void)x1; (void)x2; (void)x3; (void)x4; (void)x5;
  (void)x6; (void)x7;

  g_centry_called = true;
  // r5 is ReturnReceiver's fp.
  const ::filc_v8::FilcFrameInfo* info =
      ::filc_v8::LookupFrameInfoFromSlot(r5 + 8);
  if (info != nullptr && strcmp(info->name, "ReturnReceiver") == 0 &&
      info->fixed_slots == 3 && info->raw_slots == 0 &&
      info->gc_spill_slots == 1 &&
      (info->flags & ::filc_v8::kFilcFrameFlagJS) != 0) {
    // Check fixed slots (context at fp - 8, function at fp - 16) and spill slot
    // (receiver at fp - 8 * (fixed_slots + 1) = fp - 32).
    ::filc_v8::fw ctx = ::filc_v8::ld_w(r5 - 8);
    ::filc_v8::fw fn = ::filc_v8::ld_w(r5 - 16);
    ::filc_v8::fw spilled = ::filc_v8::ld_w(r5 - 8 * (info->fixed_slots + 1));
    if (ctx == reinterpret_cast<::filc_v8::fw>(&g_context) &&
        fn == reinterpret_cast<::filc_v8::fw>(&g_function) &&
        spilled == reinterpret_cast<::filc_v8::fw>(&g_receiver_before)) {
      g_gc_walk_ok = true;
      // Simulate moving GC relocating the receiver object.
      ::filc_v8::st_w(r5 - 8 * (info->fixed_slots + 1),
                      reinterpret_cast<::filc_v8::fw>(&g_receiver_after));
    }
  }

  if (g_throw_in_centry) {
    g_exception_pending = true;
    return ::filc_v8::fret{reinterpret_cast<::filc_v8::fw>(&g_sentinel),
                           nullptr, 0.0, 0.0};
  }
  return ::filc_v8::fret{nullptr, nullptr, 0.0, 0.0};
}

}  // extern "C"

static int failures = 0;
static void Expect(bool ok, const char* what) {
  if (!ok) {
    printf("FAIL: %s\n", what);
    ++failures;
  }
}

int main() {
  // Fake isolate root buffer large enough for r13 - 96 and r13 + 44440.
  alignas(16) static char root_buf[65536];
  memset(root_buf, 0, sizeof(root_buf));
  ::filc_v8::fw r13 = root_buf + 1024;

  // Fake shadow stack (64 KiB).
  alignas(16) static char stack_buf[65536];
  memset(stack_buf, 0, sizeof(stack_buf));
  ::filc_v8::fw sp_top = stack_buf + sizeof(stack_buf) - 128;

  // Place receiver as incoming stack arg 0 (callee reads fp + 16, where
  // fp = r4 - 16, so r4 + 0 holds receiver).
  ::filc_v8::st_w(sp_top, reinterpret_cast<::filc_v8::fw>(&g_receiver_before));

  // 1. Fast path: stack limit below sp -> CEntry not called, returns original.
  ::filc_v8::st_w(r13 - 96, stack_buf);
  g_centry_called = false;
  g_gc_walk_ok = false;
  g_throw_in_centry = false;
  g_exception_pending = false;
  ::filc_v8::fret res1 = filc_builtin_ReturnReceiver(
      ::filc_v8::w(1), nullptr, nullptr, nullptr, sp_top, nullptr,
      reinterpret_cast<::filc_v8::fw>(&g_context),
      reinterpret_cast<::filc_v8::fw>(&g_function),
      nullptr, nullptr, nullptr, nullptr, nullptr, r13, nullptr, nullptr,
      0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(!g_centry_called, "fast path skips CEntry");
  auto* obj1 = reinterpret_cast<FakeObject*>(res1.r0);
  Expect(obj1 == &g_receiver_before && obj1->value == 42,
         "fast path returns original receiver with capability");

  // 2. Moving-GC path: stack limit above sp -> CEntry runs, walks shadow frame,
  //    relocates receiver in spill slot -> ReturnReceiver returns moved object.
  ::filc_v8::st_w(r13 - 96, stack_buf + sizeof(stack_buf));
  g_centry_called = false;
  g_gc_walk_ok = false;
  g_throw_in_centry = false;
  g_exception_pending = false;
  ::filc_v8::fret res2 = filc_builtin_ReturnReceiver(
      ::filc_v8::w(1), nullptr, nullptr, nullptr, sp_top, nullptr,
      reinterpret_cast<::filc_v8::fw>(&g_context),
      reinterpret_cast<::filc_v8::fw>(&g_function),
      nullptr, nullptr, nullptr, nullptr, nullptr, r13, nullptr, nullptr,
      0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(g_centry_called, "slow path calls CEntry");
  Expect(g_gc_walk_ok, "shadow frame walk verified FilcFrameInfo and slots");
  auto* obj2 = reinterpret_cast<FakeObject*>(res2.r0);
  Expect(obj2 == &g_receiver_after && obj2->value == 99,
         "moving GC updates spilled receiver across call");

  // 3. Exception path: CEntry sets exception pending -> ReturnReceiver unwinds
  //    and returns the exception sentinel.
  g_centry_called = false;
  g_gc_walk_ok = false;
  g_throw_in_centry = true;
  g_exception_pending = false;
  ::filc_v8::fret res3 = filc_builtin_ReturnReceiver(
      ::filc_v8::w(1), nullptr, nullptr, nullptr, sp_top, nullptr,
      reinterpret_cast<::filc_v8::fw>(&g_context),
      reinterpret_cast<::filc_v8::fw>(&g_function),
      nullptr, nullptr, nullptr, nullptr, nullptr, r13, nullptr, nullptr,
      0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0);
  Expect(g_centry_called && g_exception_pending, "exception pending set");
  auto* obj3 = reinterpret_cast<FakeObject*>(res3.r0);
  Expect(obj3 == &g_sentinel && obj3->value == -1,
         "exception unwinds and returns sentinel");

  // 4. Negative check: non-FilcFrameInfo slot returns nullptr without trapping.
  uint64_t raw_int = 0xdeadbeefcafebabeULL;
  Expect(::filc_v8::LookupFrameInfoFromSlot(&raw_int) == nullptr,
         "non-pointer slot returns nullptr");

  if (failures) return 1;
  puts("PASS");
  return 0;
}
