// V8 stores C++ callbacks (accessors, interceptors, CPP builtins) as integer
// addresses. A Fil-C pointer rebuilt from an integer has no capability, so the
// call traps. WebEngine patch 0548 registers each function in a strong
// zexact_ptrtable when FUNCTION_ADDR turns it into an integer, and decodes the
// integer in FUNCTION_CAST. This checks the runtime guarantees it relies on:
// the encoded value is the function's own address, the decoded pointer is
// callable, and any other address decodes without a capability.
#include <stdfil.h>
#include <stdint.h>
#include <stdio.h>

static int add1(int x) { return x + 1; }
static int twice(int x) { return x * 2; }

int main() {
  zexact_ptrtable* table = zexact_ptrtable_new();
  uintptr_t a = zexact_ptrtable_encode(table, reinterpret_cast<void*>(&add1));
  uintptr_t b = zexact_ptrtable_encode(table, reinterpret_cast<void*>(&twice));
  if (a != reinterpret_cast<uintptr_t>(&add1) ||
      b != reinterpret_cast<uintptr_t>(&twice)) {
    puts("FAIL: encoded value is not the function address");
    return 1;
  }
  // Encoding again must give the same value.
  if (zexact_ptrtable_encode(table, reinterpret_cast<void*>(&add1)) != a) {
    puts("FAIL: re-encoding changed the value");
    return 1;
  }
  auto fa = reinterpret_cast<int (*)(int)>(zexact_ptrtable_decode(table, a));
  auto fb = reinterpret_cast<int (*)(int)>(zexact_ptrtable_decode(table, b));
  if (fa(41) != 42 || fb(21) != 42) {
    puts("FAIL: decoded function returned the wrong value");
    return 1;
  }
  if (zhasvalidcap(zexact_ptrtable_decode(table, a + 16))) {
    puts("FAIL: unregistered address decoded with a capability");
    return 1;
  }
  puts("PASS");
  return 0;
}
