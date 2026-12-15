#include <latch>
#include <memory>
#include <thread>
#include <utility>

#include "include/cppgc/allocation.h"
#include "include/cppgc/garbage-collected.h"
#include "include/libplatform/libplatform.h"
#include "include/v8-cppgc.h"
#include "include/v8.h"
#include "src/api/api-inl.h"
#include "src/handles/local-handles-inl.h"
#include "src/handles/persistent-handles.h"
#include "src/heap/local-heap-inl.h"
#include "src/heap/parked-scope.h"
#include "src/objects/objects-inl.h"

#if !defined(__FILC__) || !defined(V8_FILC_STACK_ROOT_PROBE) || \
    defined(V8_ENABLE_DIRECT_HANDLE)
#error This fixture requires Fil-C stack-root records and indirect V8 handles.
#endif

namespace {

namespace i = v8::internal;

constexpr unsigned kFirst = 1;
constexpr unsigned kSecond = 2;
constexpr unsigned kUnreachable = 4;
unsigned finalized;

class Leaf final : public cppgc::GarbageCollected<Leaf> {
 public:
  explicit Leaf(unsigned bit) : bit_(bit), value_(bit + 7) {}
  ~Leaf() { finalized |= bit_; }

  void Trace(cppgc::Visitor* visitor) const { visitor->Trace(reference_); }
  const unsigned* interior() const { return &value_; }

  void SetReference(v8::Isolate* isolate, v8::Local<v8::Object> value) {
    reference_.Reset(isolate, value);
  }

 private:
  unsigned bit_;
  unsigned value_;
  v8::TracedReference<v8::Object> reference_;
};

void Collect(v8::Isolate* isolate) {
  isolate->RequestGarbageCollectionForTesting(
      v8::Isolate::kFullGarbageCollection,
      v8::StackState::kMayContainHeapPointers);
}

[[gnu::noinline]] const unsigned* AllocateTracedRoot(
    v8::Isolate* isolate, cppgc::AllocationHandle& allocation,
    v8::Global<v8::Object>& observer) {
  v8::HandleScope setup(isolate);
  auto* leaf = cppgc::MakeGarbageCollected<Leaf>(allocation, kFirst);
  auto value = v8::Object::New(isolate);
  leaf->SetReference(isolate, value);
  observer.Reset(isolate, value);
  observer.SetWeak();
  return leaf->interior();
}

[[gnu::noinline]] const unsigned* AllocateSecondRoot(
    cppgc::AllocationHandle& allocation) {
  return cppgc::MakeGarbageCollected<Leaf>(allocation, kSecond)->interior();
}

[[gnu::noinline]] void AllocateUnreachable(
    cppgc::AllocationHandle& allocation) {
  cppgc::MakeGarbageCollected<Leaf>(allocation, kUnreachable);
}

[[gnu::noinline]] bool CheckValue(const volatile unsigned* value,
                                  unsigned expected) {
  return *value == expected;
}

[[gnu::noinline]] bool CollectWithLiveRoots(
    v8::Isolate* isolate, v8::Local<v8::Context> context,
    cppgc::AllocationHandle& allocation, v8::Global<v8::Object>& main_observer,
    v8::Global<v8::Object>& worker_observer,
    v8::Global<v8::Object>& traced_observer) {
  v8::HandleScope handles(isolate);
  auto value = v8::Object::New(isolate);
  main_observer.Reset(isolate, value);
  main_observer.SetWeak();
  auto key = v8::String::NewFromUtf8Literal(isolate, "value");
  if (!value->Set(context, key, v8::Integer::New(isolate, 42))
           .FromMaybe(false)) {
    return false;
  }

  const unsigned* first = AllocateTracedRoot(isolate, allocation, traced_observer);
  const unsigned* second = AllocateSecondRoot(allocation);
  AllocateUnreachable(allocation);
  Collect(isolate);

  v8::Local<v8::Value> result;
  return finalized == kUnreachable && CheckValue(first, kFirst + 7) &&
         CheckValue(second, kSecond + 7) && !traced_observer.IsEmpty() &&
         !main_observer.IsEmpty() && !worker_observer.IsEmpty() &&
         value->Get(context, key).ToLocal(&result) && result->IsInt32() &&
         result.As<v8::Int32>()->Value() == 42;
}

bool CheckCollection(v8::Isolate* isolate, v8::CppHeap& cpp_heap) {
  auto* internal = reinterpret_cast<i::Isolate*>(isolate);
  auto* heap = internal->heap();
  if (heap->ConservativeStackScanningModeForMajorGC() !=
      i::Heap::StackScanMode::kNone) {
    return false;
  }

  v8::Isolate::Scope enter(isolate);
  v8::HandleScope outer_handles(isolate);
  auto context = v8::Context::New(isolate);
  v8::Context::Scope enter_context(context);
  v8::Global<v8::Object> main_observer;
  v8::Global<v8::Object> worker_observer;
  v8::Global<v8::Object> traced_observer;
  auto transfer = internal->NewPersistentHandles();
  i::IndirectHandle<i::JSReceiver> incoming;
  {
    v8::HandleScope setup(isolate);
    auto value = v8::Object::New(isolate);
    worker_observer.Reset(isolate, value);
    worker_observer.SetWeak();
    incoming = transfer->NewHandle(v8::Utils::OpenIndirectHandle(*value));
  }

  std::latch parked(1);
  std::latch resume(1);
  bool worker_read = false;
  std::thread worker([&, transfer = std::move(transfer)]() mutable {
    i::LocalHeap local(heap, i::ThreadKind::kBackground, std::move(transfer));
    i::UnparkedScope unpark(&local);
    i::LocalHandleScope handles(&local);
    i::IndirectHandle<i::JSReceiver> value(*incoming, &local);
    local.DetachPersistentHandles().reset();
    local.ExecuteBackgroundThreadWhileParked([&] {
      parked.count_down();
      resume.wait();
    });
    worker_read = i::IsJSObject(*value);
  });

  parked.wait();
  const bool retained = CollectWithLiveRoots(
      isolate, context, cpp_heap.GetAllocationHandle(), main_observer,
      worker_observer, traced_observer);
  resume.count_down();
  worker.join();
  if (!retained) return false;

  Collect(isolate);
  return worker_read && main_observer.IsEmpty() && worker_observer.IsEmpty() &&
         traced_observer.IsEmpty() &&
         finalized == (kFirst | kSecond | kUnreachable);
}

}  // namespace

int main(int, char* argv[]) {
  v8::V8::SetFlagsFromString(
      "--jitless --expose-gc --compact-on-every-full-gc --no-concurrent-sweeping");
  if (!v8::V8::InitializeICUDefaultLocation(argv[0])) return 1;
  v8::V8::InitializeExternalStartupData(argv[0]);
  auto platform = v8::platform::NewDefaultPlatform();
  v8::V8::InitializePlatform(platform.get());
  if (!v8::V8::Initialize()) return 1;

  v8::CppHeapCreateParams cpp_params{{}};
  cpp_params.marking_support = cppgc::Heap::MarkingType::kAtomic;
  cpp_params.sweeping_support = cppgc::Heap::SweepingType::kAtomic;
  auto cpp_heap = v8::CppHeap::Create(platform.get(), cpp_params);
  auto* attached_heap = cpp_heap.get();
  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());
  v8::Isolate::CreateParams params;
  params.array_buffer_allocator = allocator.get();
  params.cpp_heap = cpp_heap.release();
  auto* isolate = v8::Isolate::New(params);
  const bool passed = CheckCollection(isolate, *attached_heap);
  isolate->Dispose();
  v8::V8::Dispose();
  v8::V8::DisposePlatform();
  return passed ? 0 : 1;
}
