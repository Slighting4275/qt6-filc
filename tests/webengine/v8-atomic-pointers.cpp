// Build: fil++ -std=c++20 -DV8_TARGET_ARCH_X64 -I<v8> -I<v8>/include v8-atomic-pointers.cpp
// V8's AsAtomicPointer used to round-trip pointers through an integer
// AtomicWord, which drops their Fil-C capability. After WebEngine patch 0548
// every pointer that goes through it must still be dereferenceable.
#include <stdio.h>

#include <memory>

#include "src/base/atomic-utils.h"

using v8::base::AsAtomic32;
using v8::base::AsAtomicPointer;
using v8::base::AsAtomicWord;

struct Block {
  int value;
};

static int failures = 0;

static void Expect(bool ok, const char* what) {
  if (!ok) {
    printf("FAIL: %s\n", what);
    ++failures;
  }
}

int main() {
  auto a = std::make_unique<Block>(Block{11});
  auto b = std::make_unique<Block>(Block{22});
  Block* slot = nullptr;

  AsAtomicPointer::Release_Store(&slot, a.get());
  Expect(AsAtomicPointer::Acquire_Load(&slot)->value == 11, "release/acquire");
  AsAtomicPointer::Relaxed_Store(&slot, b.get());
  Expect(AsAtomicPointer::Relaxed_Load(&slot)->value == 22, "relaxed");
  AsAtomicPointer::SeqCst_Store(&slot, a.get());
  Expect(AsAtomicPointer::SeqCst_Load(&slot)->value == 11, "seq_cst");
  Expect(AsAtomicPointer::SeqCst_Swap(&slot, b.get())->value == 11,
         "swap returns old");
  Expect(slot->value == 22, "swap stores new");

  // A failing CAS returns the value in memory, still usable.
  Block* seen = AsAtomicPointer::Release_CompareAndSwap(&slot, a.get(), a.get());
  Expect(seen == b.get() && seen->value == 22, "failed CAS returns current");
  seen = AsAtomicPointer::AcquireRelease_CompareAndSwap(&slot, b.get(), a.get());
  Expect(seen == b.get() && slot->value == 11, "successful CAS");
  seen = AsAtomicPointer::Relaxed_CompareAndSwap(&slot, a.get(), b.get());
  Expect(seen->value == 11 && slot->value == 22, "relaxed CAS");
  seen = AsAtomicPointer::SeqCst_CompareAndSwap(&slot, b.get(), nullptr);
  Expect(seen->value == 22 && slot == nullptr, "seq_cst CAS to null");

  // Integer types keep their path.
  v8::base::AtomicWord word = 0;
  AsAtomicWord::Release_Store(&word, 5);
  Expect(AsAtomicWord::Acquire_Load(&word) == 5, "word");
  uint32_t bits = 0;
  Expect(AsAtomic32::Release_SetBits(&bits, 0x6u, 0xeu) && bits == 0x6u,
         "set bits");

  if (failures) return 1;
  puts("PASS");
  return 0;
}
