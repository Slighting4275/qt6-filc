#include <cstdio>
#include <memory>

#include "include/libplatform/libplatform.h"
#include "include/v8.h"

#ifndef __FILC__
#error Build this test with fil++.
#endif

namespace {

void Invoke(const v8::FunctionCallbackInfo<v8::Value>& info) {
  if (!info.This()->IsCallable() || info.Length() != 1 ||
      !info[0]->IsInt32() || info[0].As<v8::Int32>()->Value() != 17) {
    return;
  }
  if (info.IsConstructCall()) {
    if (info.NewTarget()->StrictEquals(info.This())) {
      info.GetReturnValue().Set(info.This());
    }
  } else {
    info.GetReturnValue().Set(42);
  }
}

bool ExpectTypeError(v8::Isolate* isolate, v8::Local<v8::Context> context,
                     v8::Local<v8::Object> object, bool construct) {
  v8::TryCatch exception(isolate);
  auto result = construct
                    ? object->CallAsConstructor(context, 0, nullptr)
                    : object->CallAsFunction(context, v8::Undefined(isolate), 0,
                                             nullptr);
  if (!result.IsEmpty() || !exception.HasCaught() ||
      !exception.Exception()->IsNativeError()) {
    return false;
  }
  auto error = exception.Exception().As<v8::Object>();
  auto name = v8::String::NewFromUtf8Literal(isolate, "name");
  v8::Local<v8::Value> value;
  return error->Get(context, name).ToLocal(&value) &&
         value->StrictEquals(v8::String::NewFromUtf8Literal(isolate, "TypeError"));
}

bool TestCallAndConstruct(v8::Isolate* isolate, v8::Local<v8::Context> context) {
  auto object_template = v8::ObjectTemplate::New(isolate);
  object_template->SetCallAsFunctionHandler(Invoke);
  auto callable = object_template->NewInstance(context).ToLocalChecked();
  v8::Local<v8::Value> arguments[]{v8::Integer::New(isolate, 17)};

  bool called = false;
  {
    v8::TryCatch exception(isolate);
    v8::Local<v8::Value> result;
    called = callable->CallAsFunction(context, v8::Undefined(isolate), 1,
                                      arguments).ToLocal(&result) &&
             result->IsInt32() && result.As<v8::Int32>()->Value() == 42;
  }
  bool constructed = false;
  {
    v8::TryCatch exception(isolate);
    v8::Local<v8::Value> result;
    constructed = callable->CallAsConstructor(context, 1, arguments)
                      .ToLocal(&result) &&
                  result->StrictEquals(callable);
  }
  auto ordinary = v8::Object::New(isolate);
  auto proxy = v8::Proxy::New(context, ordinary, v8::Object::New(isolate))
                   .ToLocalChecked();
  const bool rejected =
      ExpectTypeError(isolate, context, ordinary, false) &&
      ExpectTypeError(isolate, context, ordinary, true) &&
      ExpectTypeError(isolate, context, proxy, false) &&
      ExpectTypeError(isolate, context, proxy, true);
  std::printf("Callable object: %s. Constructor: %s. TypeErrors: %s.\n",
              called ? "pass" : "fail", constructed ? "pass" : "fail",
              rejected ? "pass" : "fail");
  return called && constructed && rejected;
}

}  // namespace

int main(int argc, char* argv[]) {
  v8::V8::SetFlagsFromString("--jitless");
  v8::V8::InitializeICUDefaultLocation(argv[0]);
  auto platform = v8::platform::NewDefaultPlatform();
  v8::V8::InitializePlatform(platform.get());
  v8::V8::Initialize();

  std::unique_ptr<v8::ArrayBuffer::Allocator> allocator(
      v8::ArrayBuffer::Allocator::NewDefaultAllocator());
  v8::Isolate::CreateParams params;
  params.array_buffer_allocator = allocator.get();
  auto* isolate = v8::Isolate::New(params);
  bool passed = false;
  {
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handles(isolate);
    auto context = v8::Context::New(isolate);
    v8::Context::Scope context_scope(context);
    passed = TestCallAndConstruct(isolate, context);
  }
  isolate->Dispose();
  v8::V8::Dispose();
  v8::V8::DisposePlatform();
  return passed ? 0 : 1;
}
