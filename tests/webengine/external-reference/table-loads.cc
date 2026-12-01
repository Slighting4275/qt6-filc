#include <cstddef>
#include <cstring>

#include "src/deoptimizer/deoptimizer.h"

namespace v8::internal {
namespace {

template <typename Pointer>
Pointer LoadTableEntry(const void* slot) {
  static_assert(sizeof(Pointer) == kSystemPointerSize);
  Pointer pointer;
  std::memcpy(&pointer, slot, sizeof(pointer));
  return pointer;
}

}  // namespace

extern "C" void call_v8_compute(const void* slot, Deoptimizer* deoptimizer) {
  LoadTableEntry<decltype(&Deoptimizer::ComputeOutputFrames)>(slot)(deoptimizer);
}

extern "C" Deoptimizer* call_v8_new(const void* slot, Isolate* isolate) {
  return LoadTableEntry<decltype(&Deoptimizer::New)>(slot)(
      41, DeoptimizeKind::kEager, 17, 8, isolate);
}

extern "C" Address call_v8_cpp_function(const void* slot, Address* args,
                                        Isolate* isolate) {
  using Function = Address (*)(int, Address*, Isolate*);
  return LoadTableEntry<Function>(slot)(2, args, isolate);
}

extern "C" int read_v8_bytecode_size(const void* slot, size_t offset) {
  return LoadTableEntry<const uint8_t*>(slot)[offset];
}

}  // namespace v8::internal
