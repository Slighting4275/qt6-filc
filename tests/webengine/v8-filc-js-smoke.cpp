// Fil-C V8 JavaScript end-to-end smoke test.
// Links against V8 base, pure-C++ embedded-filc.o, snapshot-filc.o,
// filc-builtin-table.o, filc-builtin-runtime.o, filc-asm-builtins.o, and the
// 1,706 emitted C++ builtins (libv8_filc_builtins.a), then runs real JS under
// --jitless with zero executable JIT/assembly code.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/libplatform/libplatform.h"
#include "include/v8.h"

static int failures = 0;

static void EvalAndExpectInt(v8::Isolate* isolate,
                             v8::Local<v8::Context> context,
                             const char* src_str, int expected) {
  v8::TryCatch try_catch(isolate);
  v8::Local<v8::String> source =
      v8::String::NewFromUtf8(isolate, src_str).ToLocalChecked();
  v8::Local<v8::Script> script;
  if (!v8::Script::Compile(context, source).ToLocal(&script)) {
    printf("FAIL compile: %s\n", src_str);
    ++failures;
    return;
  }
  v8::Local<v8::Value> result;
  if (!script->Run(context).ToLocal(&result)) {
    printf("FAIL run: %s\n", src_str);
    ++failures;
    return;
  }
  int got = result->Int32Value(context).FromMaybe(-999999);
  if (got != expected) {
    printf("FAIL %s: expected %d, got %d\n", src_str, expected, got);
    ++failures;
  } else {
    printf("OK: %s => %d\n", src_str, got);
  }
}

int main(int argc, char* argv[]) {
  v8::V8::SetFlagsFromString("--jitless");
  v8::V8::SetFlagsFromCommandLine(&argc, argv, true);
  std::unique_ptr<v8::Platform> platform = v8::platform::NewDefaultPlatform();
  v8::V8::InitializePlatform(platform.get());
  v8::V8::Initialize();

  v8::Isolate::CreateParams create_params;
  create_params.array_buffer_allocator =
      v8::ArrayBuffer::Allocator::NewDefaultAllocator();
  v8::Isolate* isolate = v8::Isolate::New(create_params);
  {
    v8::Isolate::Scope isolate_scope(isolate);
    v8::HandleScope handle_scope(isolate);
    v8::Local<v8::Context> context = v8::Context::New(isolate);
    v8::Context::Scope context_scope(context);

    EvalAndExpectInt(isolate, context, "1 + 2 * 3", 7);
    EvalAndExpectInt(isolate, context, "((a, b) => a * a + b * b)(3, 4)", 25);
    EvalAndExpectInt(isolate, context, "[1, 2, 3, 4][2]", 3);
    EvalAndExpectInt(isolate, context, "[1, 2, 3, 4].reduce((a, b) => 42, 7)", 42);
    EvalAndExpectInt(isolate, context, "[1, 2, 3, 4].map(x => x * 10)[0]", 10);
    EvalAndExpectInt(isolate, context, "[1, 2, 3, 4].reduce((a, b) => a + b, 0)", 10);
    EvalAndExpectInt(isolate, context,
                     "[1, 2, 3, 4].map(x => x * 10).reduce((a, b) => a + b, 0)",
                     100);
  }

  isolate->Dispose();
  v8::V8::Dispose();
  v8::V8::DisposePlatform();
  delete create_params.array_buffer_allocator;

  if (failures) return 1;
  puts("PASS");
  return 0;
}
