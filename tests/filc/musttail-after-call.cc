// A musttail call after another call whose result is discarded. Fil-C used
// to leave a dead return-size extract between the musttail call and its ret,
// so SimplifyCFG merged the ret with the exception-resume return and the
// backend rejected the function ("musttail call must precede a ret").
// The callee lives in another translation unit (-DCALLEE_TU), so the call
// goes through Fil-C's generic call path. Ten million tail calls only pass
// if every one reuses the frame.
#include <stdio.h>
#include <stdlib.h>

struct ret { char* a; char* b; double c; double d; };

extern "C" ret ping(char* p, long n, double x);
extern "C" ret pong(char* p, long n, double x);
extern "C" char* side(char* p);

#ifdef CALLEE_TU
extern "C" char* side(char* p) { return p; }
extern "C" ret pong(char* p, long n, double x) {
  if (n == 0) return ret{p, p + 1, x, -x};
  side(p);  // result discarded
  [[clang::musttail]] return ping(p, n - 1, x + 1);
}
#else
extern "C" ret ping(char* p, long n, double x) {
  side(p);  // result discarded
  [[clang::musttail]] return pong(p, n, x);
}
int main() {
  char* obj = static_cast<char*>(malloc(16));
  ret r = ping(obj, 10000000, 0.0);
  bool ok = r.a == obj && r.b == obj + 1 && r.c == 10000000.0 && r.d == -10000000.0;
  r.b[0] = 1;  // the returned pointer kept its capability
  printf("%s\n", ok ? "PASS" : "FAIL");
  return ok ? 0 : 1;
}
#endif
