# Changelog

Changes to the Qt 6.12.1 port for Fil-C on x86-64 Linux. Dates identify development checkpoints from the repository history. The [module status](docs/qt-module-status.md) records the scope and evidence of each runtime check.

## 2026-12-17

- `0633` fixes extension registration by preserving absent inline Mojo unions. `0634` adds the Vulkan header dependency for Dawn's Ozone image representation. `0635` preserves pointer capabilities in Dawn's `Result` type.
- `0636`–`0638` preserve the capability for Gin's shared WebGPU mapping, allow Dawn to try hardware Vulkan after OpenGL ES on Fil-C, and fix Dawn's toggle metadata order.
- The combined WebRTC and WebGPU build passed sandboxed WebGPU compute readback on Intel Lunar Lake using the Fil-C Vulkan loader and Mesa ANV with Iris EGL. Sandboxed WebRTC with numeric and mDNS ICE candidates, extension content scripts, and DrumBrake WebAssembly also passed. [Development checkpoint](docs/qt-port-resume.md#sandboxed-webgpu-compute-readback-through-patch-0638)
- `0639`–`0642` add Blink's direct includes, preserve the Fil-C worker stack limit, and pass matching runtime headers into GN. `0643`–`0644` link WebEngine Core and its consumers with the patched Fil-C runtime and make NSS and NSPR available to the helper link.
- Added `scripts/build-webengine.sh` to verify dependency checksums, build and install the combined profile, and run its five smoke tests. The clean checkout built through `0644` and passed all five checks with the renderer sandbox active. The CMake and Chromium command audits found zero Python interpreter actions. [Clean rebuild results](docs/qt-port-resume.md#clean-rebuild-verification)

## 2026-12-15

### WebRTC, WebGPU, and Wasm development through patch `0632`

- `0625`–`0626` preserve Wasm serialization buffers and caught JavaScript exceptions in DrumBrake. Three focused upstream V8 tests and the sandboxed Qt WebEngine Wasm smoke passed.
- `0627` configures the Linux Fil-C WebEngine profile without a script interpreter and adds an experimental WebGPU option. `0628` generates the Dawn OpenGL loader with Fil-C.
- `0629`–`0630` preserve WebRTC thread-name and callback capabilities. The native data-channel loopback passed over ICE, DTLS, and SCTP. Browser fixtures cover a WebRTC echo and WebGPU compute readback for feature-enabled stages. [Development checkpoint](docs/qt-port-resume.md#webrtc-webgpu-and-drumbrake-development-through-patch-0630)
- `0631` builds the Media Engagement, WebRTC Logs, and WebRTC Internals resources with Fil-C. Both resource packs and their C++ maps built through Ninja. The WebRTC-only browser build graph has no script-interpreter actions. [WebRTC build checkpoint](docs/qt-port-resume.md#webrtc-browser-build-through-patch-0631)
- `0632` generates Dawn's 15 native metadata files with Fil-C. The combined WebRTC and WebGPU browser graph has no Python interpreter actions for WebEngine Core or its resources. [Dawn build checkpoint](docs/qt-port-resume.md#dawn-native-generation-through-patch-0632)

### Sandboxed GPU/WebGL QtWebEngine, V8 `0621`, `QThread::terminate()`, and 38/38 upstream Qt 6.12.1 autotests

- **Full Chromium Linux process sandbox (`filc/0025`–`0034`, `qtwebengine/0608`–`0614`):**
  - Added Fil-C runtime support for namespace fork, empty-dir chroot, worker pausing, and seccomp-BPF filter installation (`zpause_runtime_workers`, `zfork_in_namespaces`, `zchroot_to_empty_dir`, `zseccomp_filter`) plus `qtwebengine/0608`–`0614` (skipping `RLIMIT_DATA` cap on Fil-C alongside sanitizers).
  - Verified: `page-smoke --require-sandbox` passes 3/3 consecutive runs (`exit 0`, `NSpid=3/1 NoNewPrivs=1 Seccomp=2 filters=1/0`) across all 33 JS/DOM/fetch/navigation checks inside the full Chromium Linux sandbox.
- **Hardware GPU & WebGL 2.0 with Mesa shader disk cache (`filc/0035`, `qtwebengine/0615`–`0619`):**
  - Enabled hardware GPU rendering (`--disable-gpu` removed) and Mesa shader disk cache on Intel Lunar Lake Iris (Mesa 24.3.4).
  - `qtwebengine/0619`: preserved Fil-C pointer capabilities across `base::internal::operator±(L*, StrictNumeric<R>)` in `base/numerics/checked_math.h` using `zmkptr`, fixing `gl.readPixels` into JS `Uint8Array`.
  - Verified: `webgl-smoke` passes (`exit 0`, `WebGL 2.0 (OpenGL ES 3.0 Chromium) | Google Inc. (Intel) | ANGLE (Intel, Mesa Intel(R) Graphics (LNL), OpenGL ES 3.2) | rgba=64,128,191,255`) with full Chromium sandbox and Mesa shader disk cache both active, alongside `browser-smoke widgets`, `browser-smoke quick`, and `page-smoke --require-sandbox`.
- **V8 14.0.365 upstream `mjsunit` & `intl` verification (`qtwebengine/0581`–`0607`, `0620`–`0621`):**
  - `qtwebengine/0620`: recovered capabilities in `HasUnpairedSurrogate` / `ReplaceUnpairedSurrogates` (`external-reference.cc`) via `FilcRecoverExternalRefPointer` and in `Runtime_CopyDataPropertiesWithExcludedPropertiesOnStack` (`runtime-object.cc`) via `base::AddressToPointer<Address>`.
  - `qtwebengine/0621`: preserved `LazyCompileDispatcher::Job*` capabilities across `UncompiledData*WithJob` via `base::FilcRegisterExternalPointer` / `base::FilcExternalPointerFromAddress` (`lazy-compile-dispatcher.cc`).
  - Verified on post-`0621` `d8` against `filc-runtime-0035`: **4,971 upstream V8 tests** across `es6`–`es9`, `harmony`, `shared-memory` (`853/863` executed PASS = 98.8%, 0 timeouts), `test/intl` (`291/301` PASS, 0 traps), `protector-cell` (`84/84`), `ignition` (`12/12`), `async-hooks` (`8/8`), `decorators` (`1/1`), `temporal`, `bugs`, and `regress` (`2,559/2,594` non-Wasm/non-asm JS executed PASS = 98.7%) with **zero production V8 capability traps**.
- **WebAssembly via V8's pure-C++ DrumBrake interpreter promoted into `QtWebEngineCore` (`qtwebengine/0622`–`0624`):**
  - Built DrumBrake into Fil-C `QtWebEngineCore` with `v8_enable_drumbrake=true` and `v8_drumbrake_bounds_checks=true`: wired `filc_builtin_GenericJSToWasmInterpreterWrapper` → C++ `FilcBuiltin_GenericJSToWasmInterpreterWrapper`, added a direct `Execution::Call` Wasm→JS bridge in `WasmInterpreterRuntime::CallWasmToJSBuiltin`, and preserved Fil-C capabilities across `WasmValue` (`alignas(void*)`), `Simd128`, `CWasmArgumentsPacker`, `Decoder::read_little_endian`, `TrustedManaged::From`, `WasmTrustedInstanceData` (`memory0_start`, `globals_start`, `memory_base`, `data_segment_starts`, `GetGlobalStorage`), `WasmExportedFunctionData::sig()`, WasmGC `WasmStruct`/`WasmArray` element/field copies (`factory.cc`, `runtime-wasm.cc`, `constant-expression-interface.cc`, `wasm-external-refs.cc`, `wasm-interpreter.cc`), and DrumBrake ref-stack `WasmRef` handle recovery (`FilcRecoverWasmRef` across `roots_table` and `handle_scope_implementer()->blocks()`).
  - Verified on DrumBrake `d8`: 11/11 core feature smoke checks pass and **181/272** upstream V8 `test/mjsunit/wasm` tests pass with **zero DrumBrake/WasmGC capability traps**.
  - Verified on promoted `build/qt-addons-stage/lib/libQt6WebEngineCore.so.6.12.1`: live sandboxed `tests/webengine/wasm-smoke.cpp` passes (`OK|add=42|wasm2js_mem=43|view=43`), alongside `page-smoke --require-sandbox` (`NSpid=3/1 NoNewPrivs=1 Seccomp=2 filters=1/0`) and hardware Intel Iris `webgl-smoke` (`rgba=64,128,191,255`). `prepare-webengine --check` passes through `0623`.
  - Patch `0624` selects JavaScript interpreter mode before V8 initializes. When WebAssembly and DrumBrake are enabled, it selects the Wasm interpreter and disables compiler-based Wasm coverage. The `test-addon qtwebengine --wasm` smoke checks the Linux renderer sandbox with the default V8 flags.
- **Upstream Qt 6.12.1 `qtbase` & addon autotests and runtime fixes (`filc/0036`, `qtbase/0008`–`0010`):**
  - `filc/0036`: implemented `FUTEX_WAKE_OP` / `FUTEX_WAKE_OP | FUTEX_PRIVATE_FLAG` (`op=133`) in `filc/src/runtime.c` (unblocking `QSemaphore::release`, `tst_qhash`, `tst_qlist`).
  - `qtbase/0008`: copied/swapped pointer member `d` instead of integer `ShortData` in `QDateTime::Data`, fixing `tst_qdatetime` (`772` passed).
  - `qtbase/0009`: passed `&ts` as `const void*` in `QtLinuxFutex::_q_futex` to preserve `timespec` capability on timed `futexWait`.
  - `qtbase/0010`: switched `QBasicMutex::d_ptr` to `QBasicAtomicInteger<quintptr>` under `__FILC__ && Q_OS_LINUX`, eliminating the Fil-C atomic pointer boxing / raw payload mirror race with kernel `futex(2)` (`qmutex_stress` 5/5 × 200k locks, `tst_qtconcurrentmap` 15/15 full runs, `tst_qregularexpression` 5/5 full runs).
  - `filc/0037` + `qtbase/0011` + `libgcc_s.so.6661 -> libpizlo.so`: remapped `user-glibc`'s `SIGCANCEL` (32) to host `SIGRTMAX` (64) in `filc_runtime.c` and added `pthread_testcancel()` to `qt_safe_poll` and `QEventDispatcherGlib::processEvents`, enabling `pthread_cancel` and `QThread::terminate()` end-to-end (`tst_qthread`: **66 passed, 0 failed**, including `terminate()`, `terminated()`, `terminateAndPrematureDestruction()`, `terminateAndDoubleDestruction()`, and `terminateSelfStressTest()`).
  - Verified: **38 / 38 (100%) upstream Qt 6.12.1 autotests pass cleanly (`25,875` assertions, `0` failures, `0` Fil-C traps)** across `qtbase` (28/28: `tst_json`, `tst_qbytearray`, `tst_qstring`, `tst_qurl`, `tst_qfile`, `tst_qsettings`, `tst_qdom`, `tst_qsqlquery`, `tst_qnetworkrequest`, `tst_qhostaddress`, `tst_qlocalsocket`, `tst_qhash`, `tst_qlist`, `tst_qdatetime`, `tst_qimage`, `tst_qpainter`, `tst_qpushbutton`, `tst_qlineedit`, `tst_qtableview`, `tst_qtconcurrentmap`, `tst_qregularexpression`, `tst_qsslcipher`, `tst_qsslkey`, `tst_qcryptographichash`, `tst_qeventloop`, `tst_qtimer`, `tst_qcborvalue`, `tst_qthread`) and 6 Qt addon modules (`tst_qwebsocketserver`, `tst_qwebsocket`, `tst_webchannel`, `tst_qhttpserver` [HTTP/1.1, HTTPS/1.1 TLS, HTTP/2], `tst_qgeoaddress`, `tst_qgeocoordinate`, `tst_qtextcodec`, `tst_qregexp`, `tst_scxmlcoutput_default`, `tst_scxmlcoutput_namespace`). [Development checkpoint](docs/qt-port-resume.md)

## 2026-12-10

### Checkpoint through WebEngine patch `0580`

- **Smoke coverage for all 43 runtime repositories:** `qtwebengine` and `qtwebview` now have rows in the module status table, based on the browser tests from `0578`. Qt PDF is built from the `qtwebengine` repository and keeps its own row.
- `0579`: `d8 --print-bytecode` works. The bytecode iterator, disassembler and one-byte operand decoder read bytecode arrays through checked pointers.
- `0580`: `d8` runs script files. File mappings pass no address hint under Fil-C.
- The native QV4 JIT is documented as disabled by design: Fil-C rejects executable mappings, and generated machine code would bypass its checks.
- Verified: bytecode for 9 functions of a test script prints correctly, and the script returns the expected results. The three browser tests still pass, and the page smoke test passes 5 of 5 runs. Both patches match the tree, checked with a reverse `patch --dry-run`. [Development checkpoint](docs/qt-port-resume.md#resume-from-patch-0579)

### Checkpoint through WebEngine patch `0578`

- **Fil-C browser views:**
  - WebEngine Core, Widgets and Quick, their QML plugins, the designer plugin, resources and 53 locales are installed in the shared stage `build/qt-addons-stage`. Everything is built with Fil-C.
  - `test-addon qtwebengine` passes the Widgets and Quick views under Xvfb.
  - Qt WebView was rebuilt with its WebEngine backend, and `test-addon qtwebview` passes.
- `test-addon` for `qtwebengine` and `qtwebview` links against NSS and NSPR and runs with the patched Fil-C runtime, the WebEngine resource and locale paths, and jitless V8 without the sandbox or GPU.
- `0577`: Chromium's frame-pointer stack trace returns no frames under Fil-C. The Quick renderer had trapped when recording a trace on disconnect.
- `0578`: protobuf's `prefetcht0` inline asm is disabled under Fil-C. The WebView browser had trapped serializing a network quality proto. 779 objects were recompiled.
- Verified: the three browser tests exit 0, and the page smoke test passes 5 of 5 runs. The two patches match the tree, checked with a reverse `patch --dry-run`. [Development checkpoint](docs/qt-port-resume.md#resume-from-patch-0577)

### Checkpoint through WebEngine patch `0576`

- **Page smoke test past one inline script:** the new Fil-C C++ test `tests/webengine/page-smoke.cpp` serves pages and data from a `filc-smoke://` scheme handler and checks 33 results in three stages. It covers DOM events, timers and microtask order, `await`, `fetch` of JSON, text and a missing resource, typed arrays, a second navigation and `history.back()`. It passed 10 of 10 runs, and the original smoke test still passes.
- `0569`: `Function.prototype.apply` and `Reflect.apply` with an array-like now tail-call `CallWithArrayLike`, and `Reflect.construct` tail-calls `ConstructWithArrayLike`, as x64 does. Before, `apply` stopped in `d8` because `CreateListFromArrayLike` is a runtime function, not a builtin. Spread calls pass the spread value. Calling a class without `new` or calling a non-function throws a `TypeError` instead of aborting.
- `0570`: Torque builtin pointers are Smi builtin ids, and the emitted calls now untag them. `join` on an array of strings and the TypedArray sort builtins had trapped.
- `0571`: `ArrayBuffer` and `TypedArray` data pointers, backing stores, `DataView` pointers and buffer extensions recover their Fil-C capabilities.
- `0572`: sequence-local storage keeps inline values as pointers. A struct of only chars passed by value drops a pointer's capability, which trapped `sessionStorage`.
- `0573`: `ToCData`/`FromCData` and the C++ microtask queue register data pointers that a `Foreign` keeps as integers.
- `0574`: the full V8 sandbox registers its reservation, and the sandboxed `ArrayBuffer` allocator returns pointers with capabilities.
- `0575`: generators and `async` functions stop at `SuspendGenerator`, and resuming stores the sent value and enters through the interpreter entry, as on x64. Before, `g()` returned `undefined` and `await 5` produced `67`.
- `0576`: `absl::Mutex` and `absl::CondVar` decode their packed waiter pointers through a Fil-C exact pointer table. This fixes an intermittent trap in contended unlocks.
- Verified: applying `0559` to `0576` reproduces all 70 changed files byte for byte, and `prepare-webengine --check` passed through `0576`. The test and every probe are Fil-C. [Development checkpoint](docs/qt-port-resume.md#resume-from-patch-0569)

### Checkpoint through WebEngine patch `0568`

- **First live Fil-C `QWebEnginePage`:** the smoke test loads an HTML page in the Fil-C build of `libQt6WebEngineCore.so.6.12.1`. The page's inline script runs in a Fil-C renderer, and `runJavaScript()` returns `Fil-C 42 | 10,20,30` (`loadFinished ok=1`, exit code 0, no Fil-C traps, three runs in a row).
- Patches `0559` to `0568` fix the traps that the smoke test hit in order, from browser startup to script execution:
  - `0559`: Chromium stored pointers as integers in `LazyInstance`/`Singleton`, `WeakPtrFactory`, ipcz and Mojo handles, and the histogram caches. These now keep their capabilities through `std::atomic<void*>` storage or a Fil-C `zexact_ptrtable`. The child processes skip signals that the Fil-C runtime owns, and thread isolation stays off.
  - `0560`: the Clang plugin annotation macros are empty under Fil-C. They emit `llvm.ptr.annotation`, which the runtime rejects. BoringSSL skips its `madvise(-1)` qemu probe.
  - `0561`: the sandbox's libc interceptor, its capability and rlimit wrappers, and the `xgetbv` reads in cpuinfo, libwebp and Highway use calls and instructions that Fil-C supports.
  - `0562`: PartitionAlloc roots forward to the Fil-C libc heap.
  - `0563`: gin uses V8's own page allocator, and `base::bits::AlignUp`/`AlignDown` move the original pointer.
  - `0564`: Blink's heap collections copy pointer-sized words as `void*`.
  - `0565`: V8 registers the C++ pointers it keeps as integers: external string resources, embedder data, and C++ wrappables. The public inline API looks them up in both the sandbox and the compressed-pointer branches.
  - `0566`: the Fil-C `CEntry` builtin publishes the caller's context, as x64 `EnterExitFrame` does. Before this, every closure after a function's first one got the native context.
  - `0567`: `v8::PersistentValueMap`/`GlobalValueMap` register the global handle slots they keep as integers. Blink's string cache uses these maps.
  - `0568`: `Internals::GetSharedExternalPointerTableBase()` loads the shared table as a pointer.
- Each fix was checked with a Fil-C probe (`filcc`/`fil++`) under `build/port-tests/webengine-filc-resume-0559/`. Only the objects whose code changed were recompiled, and the library was relinked. Its runtime dependencies are `libm.so.6666`, `libc.so.6666`, `libpizlo.so` and `ld-fil1-x86_64.so`.
- Verified: `smoke/run22.log` to `run24.log` pass. Applying `0559` to `0568` reproduces all 60 changed files byte for byte, and `prepare-webengine --check` passed through `0568`. [Development checkpoint](docs/qt-port-resume.md)

## 2026-12-08

### Checkpoint through WebEngine patch `0558`

- **First clean Fil-C link of `libQt6WebEngineCore.so.6.12.1`** (2.4 GB, `SONAME libQt6WebEngineCore.so.6`, `libc.so.6666` / `libpizlo.so` / `ld-fil1-x86_64.so`) — zero undefined symbols, zero duplicate symbols, zero executable JIT, zero V8 assembly builtins, and zero media-codec assembly:
  - `third_party/dav1d/BUILD.gn`, `third_party/libvpx/BUILD.gn`, `third_party/libaom/BUILD.gn`, and `third_party/ffmpeg/ffmpeg_options.gni`: switched `use_filc` onto Chromium's existing pure-C (`is_msan` / `linux-noasm` / `generic`) media codec configurations, eliminating all 2,077 x86 NASM assembly symbol references.
  - `third_party/blink/renderer/platform/wtf/stack_util.cc`: guarded the glibc `__libc_stack_end` fallback with `!defined(__FILC__)` (Fil-C's `pthread_getattr_np` succeeds for all threads).
  - `services/resource_coordinator/public/cpp/memory_instrumentation/os_metrics_linux.cc`: guarded raw linker symbol `__ehdr_start` in `GetMainModuleData()` with `!defined(__FILC__)`.
  - `third_party/blink/public/mojom/BUILD.gn`: omitted duplicate `traits_sources` from `policy_value_blink` and `preferences_blink` (`policy_value_blink_typemap` and `blink_preferences_blink_typemaps`) so jumbo non-component builds do not emit duplicate `PolicyValue` and `UserAgent*` mojom traits.
- Verified: `QtWebEngineCore.stamp` completed (all 5,072 objects and 1,304 archives present, including all 64 `v8_filc_builtins` shards and `v8_snapshot_jumbo_1.o`), all 41 Qt API `.o` files compiled, `libQt6WebEngineCore.so.6.12.1` linked cleanly with `ld.lld` (`rc=0`), `readelf -d` confirmed Fil-C dynamic dependencies (`libc.so.6666`, `libpizlo.so`, `ld-fil1-x86_64.so`), and `prepare-webengine --check` passed through `0558`. [Development checkpoint](docs/qt-port-resume.md)

## 2026-12-07

### Checkpoint through WebEngine patch `0557`

- Expanded V8 14.0.365 JavaScript runtime support under Fil-C (`--jitless --no-wasm-trap-handler`) in patch `0557` so `d8` passes classes, object literals, `JSON.stringify`/`JSON.parse`, `Array.prototype.join`, `try`/`catch`/`finally` with formatted JS stack traces, `RegExp.prototype.exec`, `Map`/`Set`, and `Promise.resolve().then(...)` microtasks:
  - `src/base/pointer-with-payload.h`: stored `pointer_with_payload_` as `char*` using Fil-C `zandptr`/`zorptr` (preserving 8-byte size while keeping pointer capabilities across V8 AST/parser/compiler `PointerWithPayload` users, fixing `ObjectLiteral::CalculateEmitStore` and `ClassBoilerplate::New`).
  - `src/builtins/filc/filc-asm-builtins.cc`:
    - Updated `FilcCEntryImpl` for `kBuiltinExit == true` to push the 4 `BuiltinArguments` extra slots (`new_target`, `target`, `Smi(argc)`, `undefined`) directly below `r4`, with `call_argc = argc + 4` and `argv_ptr = extra + (call_argc - 1) * 8` (matching `Arguments<ArgumentsType::kJS>::address_of_arg_at(i)` downward indexing — fixing all 339 `CPP` builtins including `JSON.stringify` and `ErrorConstructor`).
    - Added `bool is_construct` to `FilcInvokeJSFunction` so `ConstructFunction` preserves `r2` (`new.target`) while `Call*` passes `undefined_value`.
    - Added `HandlerTable`-based `try`/`catch`/`finally` exception dispatch in `FilcInterpreterEntryImpl`.
  - `src/execution/frames.cc`: updated `GcSafeLookupCodeAndOffset` and `ComputeStackFrameType` to look up each frame's own `FilcFrameInfo` at `fp + StandardFrameConstants::kCallerPCOffset` first and check `StackFrame::IsTypeMarker(marker)` before calling `MarkerToType`, fixing `Error` stack trace capture and formatting.
  - `src/compiler/turboshaft/filc-cpp-emitter.cc`: stopped truncating `IsAnyTagged(t.representation())` C-call arguments to `uint32_t` under `V8_COMPRESS_POINTERS` (fixing `CallEnqueueMicrotask` and `ArrayJoinConcatToSequentialString` across 63 re-emitted builtin shards).
  - `src/execution/microtask-queue.cc` & `src/builtins/filc/filc-builtin-runtime.cc`: registered `MicrotaskQueue` in `FilcRegisterBuffer`/`FilcUnregisterBuffer`, decoded `microtask_queue_pointer` via `base::AddressToPointer<MicrotaskQueue>` in `CallEnqueueMicrotask`, and routed `filc_v8_recover` through `FilcExternalPointerFromAddress`.
  - `src/execution/isolate-data.h`: stored `regexp_exec_vector_argument_` as `void*` under `__FILC__` so `RegExp` exec result vectors retain their capability.
  - `src/codegen/external-reference.cc`: added capability recovery (`FilcRecoverExternalRefPointer`) in `libc_memchr`, `libc_memcpy`, `libc_memmove`, `libc_memset`, `relaxed_memcpy`, `relaxed_memmove`, `StringWriteToFlatOneByte`, and `StringWriteToFlatTwoByte` for raw heap pointers passed from emitted builtins.
- Verified: re-emitted and recompiled all 63 affected `v8_filc_builtins` shards + `v8_snapshot` + `v8_base_without_compiler`, relinked `./d8-filc`, and passed `fib(15) = 610`, `new Point(3, 4).dist2() = 25`, `[10, 20, 30, 40].length = 4`, `[10, 20, 30, 40].join("-") = "10-20-30-40"`, `JSON.stringify({a: 1, b: [2, 3]})`, `JSON.parse(...)`, `Map`/`Set`, `try`/`catch`/`finally` (`caught = boom`, `finally = 1 err`), `/hello (\w+)/.exec("hello filc")[1] = "filc"`, and `Promise.resolve(42).then(...)` (`rc=0`). `prepare-webengine --check` passed through `0557`. [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0556`

- Wired the Fil-C C++ builtin pipeline into `v8/BUILD.gn` and ran the full V8 **`d8`** shell under Fil-C (`--jitless --no-wasm-trap-handler`, zero executable JIT, zero assembly builtins) in patch `0556`:
  - Added `PrepareFilcBuiltinEmitDir` and `WriteFilcBuiltinShards(dir, 64)` (`filc-cpp-emitter.{h,cc}`, `mksnapshot.cc`) so `run_mksnapshot_default` deterministically emits 64 shard files (`filc_builtins_shard_{00..63}.cc`) alongside pure-C++ `embedded.cc` and `snapshot.cc`.
  - Wired `run_mksnapshot`, `source_set("v8_filc_builtins")` (non-jumbo, `-O1 -Wno-shadow`, linked directly as object files), and `v8_snapshot` (`embedded.cc`, `filc-asm-builtins.cc`, `filc-builtin-runtime.cc`, `filc-builtin-table.cc`, and `:v8_filc_builtins`) in `v8/BUILD.gn` under `use_filc`.
  - Fixed jumbo-build symbol collisions in `filc-builtin-runtime.cc` (`FilcRuntimeAddressOf` / `FilcRuntimeIsolateOf`).
  - Fixed V8 public API and embedder capability issues uncovered by `d8`:
    - Routed `v8::internal::Internals::ReadRawField` (`v8/include/v8-internal.h`) through `v8::base::FilcPointerFromAddress` on `__FILC__` (fixing `Context::GetEmbedderData`, `Object::GetInternalField`, and other inline V8 API helpers used by `d8` and Blink).
    - Registered built-in accessors in `ExternalReferenceTable::AddAccessors` (`external-reference-table.cc`) via `base::FilcRegisterFunction` so deserialized `AccessorInfo::getter` callbacks (such as `Array.length` and `Function.prototype`) keep Fil-C capabilities.
    - Registered/decoded `Managed<T>` / `ManagedResource` pointers through `FilcRegisterExternalPointer` / `FilcExternalPointerFromAddress` (`managed.h`, `managed-inl.h`, `external-pointer-table-inl.h`).
    - Fixed `FilcInvokeJSFunction` (`filc-asm-builtins.cc`) to pass `undefined_value` in `r2` (`new.target`) for non-construct calls (so `HandleApiCallOrConstruct` enters the call path) and fixed `FilcCallApiCallbackImpl`'s `values_ptr` to `r4 + 8` (arg0, with `values_[-1]` as receiver).
- Verified: Ninja built `mksnapshot`, ran `//v8:run_mksnapshot_default` (`embedded.cc` 6.9 MB, `snapshot.cc` 800 KB, 64 shards), compiled `v8_snapshot_jumbo_1.o` + all 64 shards (staged Fil-C patch `0024` compiler), linked `./d8-filc` from `d8.ninja`'s exact inputs, and ran recursive `fib(15) = 610`, `[10, 20, 30, 40].length = 4`, `[1,2,3,4].map(x => x * 10).reduce((a,b) => a + b, 0) = 100`, and `print(...)` (`rc=0`). `prepare-webengine --check` passed through `0556`. [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0555`

- **First end-to-end JavaScript execution in V8 14.0.365 under Fil-C (`--jitless`, zero executable JIT, zero assembly builtins)** in patch `0555`:
  - Compiled all **1,706 / 1,706** emitted C++ builtins (using staged Fil-C patch `0024` compiler) into `libv8_filc_builtins.a` and linked them (via `--whole-archive`) with pure-C++ `.rodata` `embedded-filc.o`, `snapshot-filc.o`, `filc-builtin-table.o`, `filc-builtin-runtime.o`, and `filc-asm-builtins.o`.
  - Fixed V8/Fil-C runtime and emitter issues uncovered during live JS execution:
    - Added `FilcRegisterExternalPointer` / `FilcExternalPointerFromAddress` (`src/base/filc-address-space.{h,cc}`, backed by strong `zexact_ptrtable`) and wired `EXTERNAL_POINTER_ACCESSORS_MAYBE_READ_ONLY_HOST` (`src/objects/object-macros.h`) so sandboxed `ExternalPointerTable` fields such as `NativeContext::microtask_queue` retain Fil-C capabilities.
    - Fixed `filc-cpp-emitter.cc`: used 32-bit `AsU32` comparisons for `RegisterRepresentation::Tagged()` under `COMPRESS_POINTERS_BOOL` (matching V8's `kX64Cmp32`, fixing 1,058 builtins comparing compressed loads against decompressed tagged pointers) and used `CallDescriptor::GetStackIndexFromSlot` for non-tail `CallOp` stack arguments (matching `instruction-selector.cc:1314`).
    - Fixed `filc-asm-builtins.cc`: added the `InterpreterEnterAtNextBytecode` continuation loop in `FilcInterpreterEntryImpl` (so `Call*`/`Construct*` handlers that tail-call callees resume the caller's next bytecode), fell back to `undefined_value()` when `raw_feedback_cell()->value()` is not a `FeedbackVector`, guarded `incoming_new_target_or_generator_register().is_valid()`, and passed `fn->dispatch_handle()` in `r15` under `V8_ENABLE_LEAPTIERING`.
    - Fixed `ExternalReference::interpreter_dispatch_table_address` (`external-reference.cc`) to return `filc_dispatch_table()`, guarded `xgetbv` inline assembly in `assembler-x64.cc` under `__FILC__`, fixed `alignas(64) extern const uint8_t` linkage in `embedded-file-writer.h`, made `filc_v8_try_builtin_entry` weak in `interpreter.cc` for stage-1 `mksnapshot`, and fixed `const_cast<Address**>(argv)` in `execution.cc`.
- Added `tests/webengine/v8-filc-js-smoke.cpp`, passing all 7 JavaScript evaluations (`1 + 2 * 3 => 7`, `((a, b) => a * a + b * b)(3, 4) => 25`, `[1, 2, 3, 4][2] => 3`, `[1, 2, 3, 4].reduce((a, b) => 42, 7) => 42`, `[1, 2, 3, 4].map(x => x * 10)[0] => 10`, `[1, 2, 3, 4].reduce((a, b) => a + b, 0) => 10`, and `[1, 2, 3, 4].map(x => x * 10).reduce((a, b) => a + b, 0) => 100`) with clean `Isolate::Dispose()` / `V8::Dispose()` (`rc=0`). [Regression](tests/webengine/v8-filc-js-smoke.cpp) · [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0554`

- Started Step 6 (wiring V8's Fil-C C++ builtin execution path) in patch `0554`:
  - Added `src/builtins/filc/filc-builtin-table.cc` defining the master 2,137-entry `filc_builtin_table[]` (exact `Builtins::kBuiltinCount` match), generating C++ trampolines for all `CPP` builtins through `CEntry_Return1_ArgvOnStack_BuiltinExit`, and added the 13 `IF_WASM(ASM, ...)` jitless stubs to `filc-asm-builtins.cc` (now **91 / 91** ASM builtins including Wasm).
  - Added `filc_v8_try_builtin_entry` (`filc-builtin-abi.h`, `filc-builtin-runtime.cc`) and wired `Interpreter::filc_dispatch_table_` (`interpreter.h`, `interpreter.cc`) so bytecode handlers dispatch directly through capability-bearing `BuiltinFn` pointers.
  - Hooked `Execution::Invoke` (`execution.cc`) under `#if defined(__FILC__)` to call `filc_v8_js_entry` and `filc_v8_js_run_microtasks` (keeping `MicrotaskQueue*`'s Fil-C capability).
  - Added pure-C++ `.rodata` embedded-blob emission (`WriteFilcCppEmbeddedFile`) to `EmbeddedFileWriter` (`embedded-file-writer.h`) when `--embedded_src` ends with `.cc`, replacing x64 `embedded.S` assembly on Fil-C.
- Added `tests/webengine/v8-filc-builtin-table.cpp`, passing at `-O0` and `-O2` (verifying `filc_builtin_table_size == Builtins::kBuiltinCount`, all 91 / 91 ASM entries non-null, `DoubleToI` and emitted `ReturnReceiver` dispatch, out-of-range `filc_v8_try_builtin_entry`, and `CPP` builtin trampoline `kEmptyFunction` -> `CEntry_Return1_ArgvOnStack_BuiltinExit` -> `Builtin_EmptyFunction`). [Regression](tests/webengine/v8-filc-builtin-table.cpp) · [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0553`

- Completed Step 5 (all **78 / 78** V8 `ASM` builtins rewritten in C++ for Fil-C) in patch `0553` (`src/builtins/filc/filc-asm-builtins.cc`), adding the final 32 builtins:
  - **Interpreter push-args, enter, and generator resume (11):** `InterpreterPushArgsThenCall`, `InterpreterPushUndefinedAndArgsThenCall`, `InterpreterPushArgsThenCallWithFinalSpread`, `InterpreterPushArgsThenConstruct`, `InterpreterPushArgsThenFastConstructFunction`, `InterpreterPushArgsThenConstructArrayFunction`, `InterpreterPushArgsThenConstructWithFinalSpread`, `InterpreterForwardAllArgsThenConstruct`, `InterpreterEnterAtBytecode`, `InterpreterEnterAtNextBytecode`, and `ResumeGeneratorTrampoline`.
  - **RegExp and continuations (6):** `RegExpInterpreterTrampoline`, `RegExpExperimentalTrampoline`, `ContinueToCodeStubBuiltin{,WithResult}`, and `ContinueToJavaScriptBuiltin{,WithResult}`.
  - **Jitless-only stubs (15):** `DeoptimizationEntry_{Eager,Lazy,LazyAfterFastCall}`, `NotifyDeoptimized`, `RestartFrameTrampoline`, `InterpreterOnStackReplacement{,_ToBaseline}`, `Baseline{OutOfLinePrologue,OutOfLinePrologueDeopt,OnStackReplacement,LeaveFrame}`, `Maglev{FunctionEntryStackCheck_WithoutNewTarget,FunctionEntryStackCheck_WithNewTarget,OptimizeCodeOrTailCallOptimizedCodeSlot}`, and `WasmCEntry`.
- Verified 100% (78 / 78) symbol coverage against `builtins-definitions.h`, clean Fil-C compilation with `-Wall -Wextra` at `-O0` and `-O2`, and passing `tests/webengine/v8-filc-asm-builtins.cpp` at both optimization levels. [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0552`

- Added the next 28 `ASM` builtins to `src/builtins/filc/filc-asm-builtins.cc` in patch `0552` (now **46 / 78** complete):
  - **API callbacks & getters (4):** `CallApiCallbackGeneric`, `CallApiCallbackOptimized`, `CallApiCallbackOptimizedNoProfiling`, and `CallApiGetter`. All four store a typed `Isolate*` in `kIsolateIndex` so `FunctionCallbackInfo::GetIsolate()` and `PropertyCallbackInfo::GetIsolate()` keep their Fil-C capability, build `API_CALLBACK_EXIT` / `API_ACCESSOR_EXIT` frames on the shadow stack, and invoke the C++ callback via `FunctionFromAddress`.
  - **Call / Construct / Function.prototype / Reflect (24):** `CallFunction_ReceiverIs{NullOrUndefined,NotNullOrUndefined,Any}`, `Call_ReceiverIs{NullOrUndefined,NotNullOrUndefined,Any}`, `CallBoundFunction`, `CallVarargs`, `CallForwardVarargs`, `CallFunctionForwardVarargs`, `Construct`, `ConstructFunction`, `ConstructBoundFunction`, `ConstructedNonConstructable`, `ConstructVarargs`, `ConstructForwardVarargs`, `ConstructForwardAllArgs`, `ConstructFunctionForwardVarargs`, `JSConstructStubGeneric`, `JSBuiltinsConstructStub`, `FunctionPrototypeCall`, `FunctionPrototypeApply`, `ReflectApply`, and `ReflectConstruct`.
- Extended `tests/webengine/v8-filc-asm-builtins.cpp` to verify `CallApiCallbackOptimized` (`info.GetIsolate()` capability preservation, `API_CALLBACK_EXIT` frame, and callback return value); passes at `-O0` and `-O2`. [Regression](tests/webengine/v8-filc-asm-builtins.cpp) · [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0551`

- Started Step 5 (rewriting V8's 78 `ASM` builtins in C++ for Fil-C) in patch `0551` (`src/builtins/filc/filc-asm-builtins.cc`), implementing the first 18 core builtins:
  - All 6 `CEntry_*` variants plus `DirectCEntry`, building V8 `ExitFrame` / `BuiltinExitFrame` records on the Fil-C shadow stack, updating `ThreadLocalTop::c_entry_fp_` / `c_function_`, invoking runtime functions through `FunctionFromAddress`, and returning 1-word or 2-word `ObjectPair` results.
  - `JSEntry`, `JSConstructEntry`, `JSRunMicrotasksEntry`, `JSEntryTrampoline`, `JSConstructEntryTrampoline`, and `RunMicrotasksTrampoline`, building x64-layout `EntryFrame` and `INTERNAL` frames on a thread-local Fil-C shadow stack.
  - `InterpreterEntryTrampoline` and `InterpreterEntryTrampolineForProfiling`, building `INTERPRETED` frames and dispatching into the bytecode handler table.
  - `DoubleToI`, `MemCopyUint8Uint8`, and `MemMove`.
- Added the `v8-filc-asm-builtins` regression, passing at `-O0` and `-O2` when linked against `filc-asm-builtins.cc`, `filc-address-space.cc`, and the emitted `ReturnReceiver.cc` — including an end-to-end `ReturnReceiver` -> real `CEntry_Return1_ArgvOnStack_NoBuiltinExit` -> registered runtime call with `ExitFrame` + shadow-frame GC relocation. [Regression](tests/webengine/v8-filc-asm-builtins.cpp) · [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0550`

- Implemented Step 3 of the Fil-C V8 builtin ABI (shadow frame record, live-across-call GC root spilling, `StackFrameIterator` integration, and capability-preserving exception unwinding) in patch `0550`.
- Added `kFilcFrameInfoMagic`, `raw_slots`, `gc_spill_slots`, `LookupFrameInfoFromSlot`, and registered shadow-stack allocation (`filc_v8_shadow_stack_alloc` / `free`) to `filc-builtin-abi.h` and `filc-builtin-runtime.cc`, and routed `filc_v8_exception_sentinel` and `filc_v8_take_exception` through `base::AddressToPointer`.
- Added backward liveness analysis over tagged SSA values in `filc-cpp-emitter.cc`, spilling live tagged values to zero-initialized shadow-frame GC slots before every call and reloading them afterward so moving GC updates them cleanly. All 1,706 builtins re-emitted cleanly with `mksnapshot` (`rc=0`).
- Wired `LookupFilcFrameInfo`, capability-preserving `pc_address` construction, `GcSafeLookupCodeAndOffset`, `ComputeStackFrameType`, and `IterateFilcShadowFrame` into `v8/src/execution/frames.cc`.
- Added the `v8-filc-shadow-frame` regression against the emitted `ReturnReceiver.cc`, passing at `-O0` and `-O2` for fast path, moving-GC relocation of a spilled receiver, exception unwinding, and negative non-pointer slot lookup. [Regression](tests/webengine/v8-filc-shadow-frame.cpp) · [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0549`

- Kept Fil-C capabilities through V8's snapshot serializer, deserializer, `IdentityMap`, and embedded blob writer in patch `0549`. Fil-C `mksnapshot` now runs to completion under `--jitless` (both standalone and with `--filc-emit-builtins-dir`), writing `embedded-filc.S` (5.32 MB), `snapshot-filc.cc` (818 KB), and all 1,706 emitted C++ builtins, and exits cleanly (`rc=0`) when run with the Fil-C patch `0001` `libpizlo.so` runtime.
- Stored `IdentityMapBase::values_` as `void**` instead of `uintptr_t*` (via `NewValueArray` / `DeleteValueArray`), so pointer-valued maps such as `Serializer::forward_refs_per_pending_object_` (`std::vector<int>*`), `CanonicalHandlesMap`, and `SharedToJobMap` keep their Fil-C capabilities across `Resize`, `Rehash`, and `Delete`.
- Routed raw object-body copies and read-only segment copies in `serializer.cc`, `read-only-serializer.cc`, `read-only-deserializer.cc`, and `embedded-file-writer.cc` through `base::AddressToPointer`, registered the temporary `ReadOnlySegmentForSerialization` copy buffer for its lifetime, and kept typed-array backing-store calculations as pointer arithmetic.
- Fixed `SerializedData` (`snapshot-data.h`), `SnapshotImpl` (`snapshot.cc`), and `ro::EncodedTagged` (`read-only-serializer-deserializer.h`) so header reads/writes and stack-value decoding keep their pointer capabilities instead of round-tripping through `Address`. [Development checkpoint](docs/qt-port-resume.md)

## 2026-12-06

### Checkpoint through WebEngine patch `0548`

- Kept Fil-C capabilities on pointers that V8 passes around as integers, in patch `0548`. `mksnapshot` now gets past `Genesis`, completes a full garbage collection, and reaches read-only promotion in `SnapshotCreatorImpl::CreateBlob`.
- Added an exact function table to the address registry, built on Fil-C's `zexact_ptrtable`. `FUNCTION_ADDR` registers a function as it becomes an integer, and `FUNCTION_CAST` returns it callable. Any other address comes back without a capability, so a stray call still traps. Accessor, interceptor and API function callbacks, `ToCData` and `FromCData` for function pointers, and synthetic module steps go through it. [Regression](tests/filc/function-address-roundtrip.cc)
- Stored the isolate in API callback argument slots as a typed `Isolate*`, so `PropertyCallbackArguments::isolate()` and the public `GetIsolate()` keep its capability. The bits in the slot are unchanged.
- Made `AsAtomicPointer` and the rest of `AsAtomicImpl` use `std::atomic<T*>` for pointer types on Fil-C, instead of round-tripping pointers through an integer `AtomicWord`. The regression passes at `-O0` and `-O2` and traps against the original header. [Regression](tests/webengine/v8-atomic-pointers.cpp)
- Built GC root slots in `Isolate::Iterate`, page discards in both sweepers, `MemoryAllocator::FreeMemoryRegion`, and the `CopyTagged` and `CopyWords` block copies from capability-carrying pointers. The block copy fix has not yet been exercised by a full `mksnapshot` run. [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0547` and Fil-C patch `0024`

- Made `mksnapshot` emit V8's builtins as Fil-C C++ in patch `0547`. With `--filc-emit-builtins-dir`, every CSA, Torque and bytecode-handler builtin is written as C++ from its lowered Turboshaft graph. Of 1,706 builtins, 1,688 translate completely, and the rest are 18 Wasm stack-switching builtins that jitless V8 does not run, plus one. All 1,706 pass a Fil-C syntax check, and with Fil-C patch `0024` all 1,706 compile at `-O2`. See [V8 builtins in Fil-C](docs/v8-filc-builtins.md).
- Defined the C++ builtin ABI (`v8/src/builtins/filc/filc-builtin-abi.h`). Every builtin takes the x64 register file by value, so any call descriptor maps onto one signature and every tail call can be `musttail`. Frames live on a Fil-C shadow stack with V8's own layout. Word values are pointers, so cage-relative and root-relative addresses keep their capabilities, and anything else goes through the address registry or traps. The emitted `ReturnReceiver`, compiled by Fil-C, returns its receiver with the capability intact and builds its frame where V8 expects it, at `-O0` and `-O2`.
- Fixed Fil-C's `musttail` lowering in Fil-C patch `0024`. A dead return-size extract between the call and its `ret` made 72 emitted builtins fail in the backend at `-O1` and above, and made `-O0` push a frame on every hop. Ten million tail calls overflowed the stack before the fix and pass after it at every optimization level. The installed `/opt/fil` is unchanged; the patch was tested with a staged compiler. [Compiler patch](patches/filc/0024-keep-musttail-calls-adjacent-to-their-return.patch) · [Regression](tests/filc/musttail-after-call.cc)
- Validated checkpoint `0546`: all 15 regressions passed, and the series applies through `0547`. `mksnapshot` now gets past the embedded blob into `Genesis`, where it traps on an accessor callback that V8 stores as an integer address. [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0546`

- Built V8's `mksnapshot` with Fil-C in patch `0546`, together with its compiler and assembler. Under `--jitless` it now generates every builtin (ASM, CSA and Torque) and reaches the embedded blob. The builtins are still x64 machine code, so the next step is emitting them as C++. See [V8 builtins in Fil-C](docs/v8-filc-builtins.md).
- Added an address registry (`v8/src/base/filc-address-space`). V8 keeps heap, cage and buffer addresses as integers, and Fil-C drops a pointer's capability when it is cast to one. `base::AddressToPointer` rebuilds a checked pointer from the registered sandbox, cages, assembler buffers and embedded blob. Addresses outside every range still trap. Object field macros, slots, `Tagged<T>::ToRawPtr`, memory chunks and code-space writes go through it. Pointers that were cast to integers and back now use `char*` arithmetic, including Turboshaft's operation buffer, compiler nodes and the x64 assembler's buffer growth.
- Replaced runtime constructs that Fil-C rejects. `MemsetUint32` and `MemsetPointer` no longer use their `rep stos` inline assembly on Fil-C. The flags page is no longer `mprotect`ed. On Fil-C, `base::Mutex` and `base::ConditionVariable` use `std::mutex` and `std::condition_variable` instead of `absl::Mutex`, which packs pointers into integers. The off-heap embedded blob is mapped read-only instead of read-execute. Native builds are unchanged.
- Saved before a reboot. The regressions and `prepare-webengine --check` have not run against `0546`. [Development checkpoint](docs/qt-port-resume.md)

## 2026-12-05

### Checkpoint through WebEngine patch `0545`

- Switched Blink's `generate_bindings_all` to the native bindings generator in patch `0545` and removed the ad hoc Web IDL actions it replaces. The first full Core build with native bindings compiled all of Blink after five include fixes for gaps that jumbo ordering had hidden.
- Matched upstream's mojom rules for inlined structs (at most four fields, no reference fields except strings) and versioned struct constructors (one per version boundary, in ordinal order). Generated content code had called the four-argument `MediaPosition` constructor and expected an inlined image annotation struct.
- Replaced three native assembly objects on Fil-C targets. The V8 heap base uses the Fil-C stack position as its scan marker. The seccomp `Syscall::Call` keeps pointer arguments as pointers, routes its own `write`, `prctl` and `exit_group` through libc, and returns `-ENOSYS` instead of panicking on syscalls Fil-C cannot make. Crashpad's context capture records the caller's real resume address and stack pointer. Native toolchains keep the original assembly.
- Added the `filc-native-entrypoints` regression, which runs the Crashpad and seccomp replacements at `-O0` and `-O2` and checks the Core graph no longer builds the trampolines. All 15 regressions passed. The Core build now stops only at V8's `embedded.o` and a profile-only `qt_api_features.h` include. [Development checkpoint](docs/qt-port-resume.md)

### Checkpoint through WebEngine patch `0544`

- Ported Blink's bindings generator (`generate_bindings.py` with `bind_gen/`) to Fil-C C++ in patch `0544`. This includes the `CodeNode` and Mako template framework and every generator kind: enumerations, typedefs, observable arrays, callback functions and interfaces, unions, dictionaries, interfaces, namespaces, async and sync iterators, the origin-trial property installer, and the cross-component initializer. On the full Web IDL database the native generator writes all 4,556 sources GN declares in about 20 seconds. All 2,650 generated C++ sources pass a syntax check with the Blink bindings flags.
- Added a forward declaration of `CSSParserTokenStream` to Blink's `css_math_expression_node.h`. Eight generated bindings, among them `v8_keyframe_effect.cc` and `v8_html_marquee_element.cc`, reach that header first and did not compile without it, even in their jumbo units.
- Extended the `bind-gen` regression to run every generator kind and require success. It checks the interface bridge class and cross-component trampoline initialization, and compiles interface, namespace, iterator, per-feature installer and init samples with the Blink bindings flags. It and the other 13 regressions passed with the generator tools rebuilt in both profiles, and `prepare-webengine --check` applied the series through `0544`.
- Built the Web IDL database natively in patch `0542`, replacing `build_web_idl_database.py`, `validate_web_idl.py` and `check_generated_file_list.py`. Patch `0543` brought the native mojom and extension schema generators closer to upstream, including hashable kinds, nested enum forward declarations, handle and interface includes, and `base::expected` error messages. All 13 regressions passed at `0543`. [Development checkpoint](docs/qt-port-resume.md)

## 2026-12-04

### Checkpoint through WebEngine patch `0541`

- Moved more than 40 WebUI TypeScript libraries to the native TypeScript action in patches `0526` to `0540`, among them 22 internal pages, `cr_elements`, seven `cr_components`, `commerce`, `app_management`, `theme_color_picker` and `flags`. The declaration emitter gained auto-accessors, mixin base inference, `super` member types, bare package specifiers through the pinned `node_modules` tree, and `tsc`-compatible constant enum folding.
- Bundled WebUI modules natively (`0535`, `0536`), including the neterror and interstitial bundles, with live bindings through import cycles. Headless Chromium loads the neterror and interstitial pages without parse errors.
- Built the Qt extensions, `components_resources`, `dev_ui_components_resources`, `traces_internals` and shared `webui_resources` packs with the native GRIT packer (`0529` to `0541`). Checks compare gzip payloads with their sources and compile the resource maps.
- The full Core build after `0543` stops at five failures: the four Crashpad, seccomp and V8 assembly objects, and the bindings generator that patch `0544` replaces.

### Paused checkpoint through WebEngine patch `0525`

- Ported more Mojo and extension schema generators to Fil-C C++, including Viz, Storage, IndexedDB, WebUI, and Qt's Tabs and desktop-capture APIs. Focused checks in Core and PDF covered typed IPC, preserved message IDs, and extension argument validation.
- Built Dawn's generated C and C++ headers, procedure dispatch, and wire implementation in Core and PDF. Linked checks covered reference counts, typed callbacks, wire commands, and rejection of truncated payloads.
- Ported and packaged more Chromium WebUI and DevTools resources, including Lit, the trace recorder, Autofill, Console Insights, Recorder, Timeline, and the Inspector Overlay. Both profiles produced matching DevTools frontend packs with 2,508 path mappings.
- Added native generation for classic and Lite Mojo bindings, Trusted Types event handler names, and browser and renderer resources. Both profiles built the extension renderer pack. Focused browser fixtures checked packed Mojo request and response data in system Chromium.
- Added TypeScript auto-accessor lowering and native checks for shared WebUI inputs. Both profiles linked the updated host tool, and the focused lint replay passed all 34 shared TypeScript inputs. The new browser regression and the PDF shared-resource check are pending.
- Added Fil-C patch `0023` for Linux x86-64 signal context capture. An isolated runtime passed 40 regression runs across two optimization levels, covering immediate and asynchronous signal delivery. Crashpad's direct context capture still needs integration.
- Verified fresh WebEngine preparation through `0525` and cleared the shared scratch directory. The Linux inventory remains at 41 of 43 runtime repositories with smoke coverage. WebEngine browser startup, the Qt WebView backend, and the native QV4 JIT remain open. [Development checkpoint](docs/qt-port-resume.md)

## 2026-12-03

- Generated the annotation and context-menu Mojo bindings in Core and PDF. Both profiles compile Chromium's original link-to-text and context-menu traits and check the typed form-control fields.
- Generated the Idle extension API and incognito manifest bindings in C++. The linked Core and PDF fixtures exercise enum conversions, argument checks, event results, and valid and invalid manifest values.
- Used Fil-C's managed stack boundary in Chromium's base and PartitionAlloc. The linked extension fixtures now resolve the stack-boundary dependency through Fil-C.
- Generated the drag and data-transfer bindings in Core and PDF. Both profiles compile Chromium's original drag traits and check the typed file-system access endpoint.
- Generated the fenced-frame configuration and owner interface bindings in Core and PDF. Both profiles compile Chromium's original redaction traits.
- Generated Blink CSS keyword and XLink, XML, and XMLNS attribute tables in C++. Both profiles compile the attribute tables and pass the linked CSS lookup and parser-mode regression.
- Ran the full Core build through patch `0363`. Ninja reported 207 failed actions, including 82 remaining Mojom parser actions and 75 extension schema actions.
- Generated Chromium's general strings, branding strings, and plus-address strings in Core and PDF. Each target emits 336 locale and grammatical gender packs. The plus-address header uses the shared include path declared by GN.
- Generated the Power extension's C++ bindings from its IDL. The linked Core and PDF tests check wake-lock levels and the empty asynchronous result alongside the Idle and incognito APIs.
- Generated native Blink script, quota, storage-key, GPU, memory monitor, and page metadata bindings in both profiles. The Core profile also compiles Qt's original user-script traits.
- Generated eight infrastructure Mojo schemas in Core and PDF. The tests check accessibility constants, the XML parser's scoped enum, the named Geoposition defaults, and Chromium's original cursor, latency, and Web Bundle traits.
- Generated the content resource path map in Core and PDF. The four DevTools cursor PNGs match the original assets, and the generated map compiles with Chromium's resource path type.
- Generated the component and extension image packs and maps. Both profiles verify native-scale images, Chromium's marker on fallback PNGs, and dependencies on the nested component manifests.
- Generated the search-engine and regional settings tables in C++. Both profiles pass linked checks for UTF-16 names, optional regulatory parameters, arrays, and country aliases.
- Ran the full Core build through patch `0370`. Ninja reported 196 failed actions, including 77 remaining Mojom parser actions, 74 extension schema actions, and four V8, Crashpad, and seccomp objects.
- Generated the component extension resource map in C++. Core and PDF checks verify the active branding and Hangouts flags and compare the unpacked speech synthesis resource with the pinned source.
- Generated C++ bindings for the DNS and System Memory extension APIs. Both linked profile tests check the optional DNS address, JSON field names, and fractional memory sizes.
- Generated Address Input's C++ message lookup and locale packs. The linked Core and PDF checks verify the English label and the original French translation.
- Generated Blink's default, baseline, and test-inventory sanitizer configurations. Both profiles verify the original policy data and rejection of an unknown name.
- Generated Blink's Page Broadcast, Inspector Issue, and widget input bindings. Core and PDF compile the ordinary and Blink variants with the original color palette traits and typed endpoints.
- Generated the Blink HTML, MathML, and SVG element factories and qualified names. Core and PDF compile the name tables, including ARIA attributes, and check the generated constructor choices and runtime feature gates.
- Generated HTML, MathML, and SVG downcast helpers. Both profiles check the HTML interface aliases, custom downcasts, and document-specific feature gates.
- Generated the i18n extension bindings with typed scalar arrays. The linked Core and PDF checks verify that the accept-language result preserves the language codes and their order.
- Generated the HTML hidden attribute's Boolean, string, and unrestricted-double union and the double-or-string union from Chromium's Web IDL. Both profiles compile the conversion code and preserve Boolean and number checks before string conversion.
- Generated the Service Manager and CORS origin-pattern Mojo bindings. Core and PDF compile the original Service Manager identity and filter traits and check the associated receiver and typed rule lists.
- Ran the full WebEngine Core build through patch `0381`. Ninja reported 181 failed actions, including 75 Mojo parser actions, 71 extension schema compiler actions, and four V8, Crashpad, and seccomp objects.
- Generated Blink's 757 CSS property IDs and 97 computed-style enums in C++. Core and PDF pass linked checks for property aliases, alternative and internal names, flag operations, and debug formatting.
- Generated the Offscreen extension bindings from Chromium's IDL. Both linked tests preserve typed reason arrays and required document options, and reject an unknown enum value.
- Generated native renderer service bindings for language detection, network hints, visited links, WebCache, and spellcheck. Both profiles compile the original spellcheck serialization traits and the typed service calls.
- Supplied the JavaScript heap's pointer-compression, trusted, and code reservation capabilities to the experimental Fil-C stack walker. The production heap source compiles with the patched toolchain, and the linked cage regression passed 30 runs. Tagged JavaScript root registration and V8 startup remain open.
- Generated the System CPU and System Network extension bindings. Both linked tests round-trip nested processor usage and arrays of network adapter records.
- Ran the full WebEngine Core build through patch `0386`. Ninja reported 173 failed actions, including 70 Mojo parser actions, 68 extension schema compiler actions, and four V8, Crashpad, and seccomp objects.
- Generated Blink's CSS property instance tables, visited-property mappings, and three property bitsets. Both profiles pass the linked bitset checks for logical properties, ordinary color, aliases, and restricted properties.
- Generated 465 computed-style initial-value declarations, including the original field aliases and runtime-dependent defaults. The header now compiles in both Core and PDF.
- Generated declarations for all 757 Blink longhand and shorthand classes in C++. Both profiles verify the visited-property flags, methods for logical properties, runtime exposure, and shorthand aliases.
- Generated 96 CSS keyword-to-style enum mappings in C++. Core and PDF pass linked tests for numeric ranges, external enum ordering, legacy aliases, and flag values.
- Generated the longhand and shorthand implementations through the native C++ build action. Both profiles verify the generated style application code for visited colors, logical properties, animations, counters, and mask images. Source compilation reached the remaining animation Web IDL dependencies.
- Generated the stylesheet and speech recognition observable-array bindings from Blink's Web IDL. Core and PDF compile the typed callback contracts and existing proxy handler registrations, including their per-world V8 template caches.
- Generated the Blink policy-disposition Mojo enum and its ordinary and Blink bindings in C++. Both linked tests preserve the enforcing and report-only wire values and reject an unknown value.
- Ran the full WebEngine Core build through patch `0393`. Ninja reported 168 failed actions, including 70 Mojo parser actions, 68 extension schema compiler actions, and four V8, Crashpad, and seccomp objects.
- Generated the timeline-range dictionary and four animation Web IDL unions. Both profiles compile the interfaces and dictionaries with their original conversion order and garbage-collected members.
- Generated Blink's color picker and eyedropper Mojo bindings in C++. Core and PDF compile both variants with their typed endpoints, color suggestion labels, and eyedropper response.
- Generated the Qt WebChannel and WebEngine page Mojo interfaces, preserving the configured message ID scrambling. The Core profile compiles both variants and verifies the existing channel payload and document-fetch callback types.
- Generated Blink's gesture-event enums. Linked tests check the original `WebGestureDevice` alias and the gesture and inertial-phase wire values.
- Generated the animation-trigger options dictionary with traced union fields and its original `normal` and `auto` defaults. Core and PDF compile the dictionary and its dependent animation bindings.
- Generated the variation-header map and video-capture buffer ID in both Core and PDF. The binding checks verify the typed map keys, strings, and the signed invalid buffer sentinel.
- Generated Blink's permission service and page-state bindings in both profiles. The native parser preserves the historical names of stable enums and unions alongside their existing wire versions.
- Added Fil-C compiler support for the native DWARF canonical frame address as a diagnostic address. The isolated compiler's `-O0` and `-O2` regressions verify that the result carries no memory capability.
- Ran the full WebEngine Core build through patch `0401`. Ninja reported 165 failed actions, including 67 Mojo parser actions, 68 extension schema compiler actions, and four V8, Crashpad, and seccomp objects. The Qt browser Mojo targets compiled to objects through the normal graph.
- Generated Blink's input-event enums in C++. Core and PDF pass the linked checks for the negative undefined wire value and the shared mouse and stylus button number.
- Generated the MIDI service, discardable memory manager, Viz debugger, and Viz feature Mojo bindings. Core and PDF compile the ordinary and Blink bindings with Chromium's original shared-memory and time types.
- Generated Blink's DOM Part dictionary and three Node and PartRoot unions from Web IDL. The Core and PDF compile checks cover frozen string arrays, original interface dispatch, and tracing for the union's garbage-collected members.
- Generated the audio, CEC, extension-options, Mojo Private, and system storage extension bindings in C++. The Core and PDF linked tests check event payloads, the CEC enum array, and the original extension event names. Mojo Private retains its `nocompile` operation outside the C++ bindings.
- Generated Blink's Typed CSSOM type and keyword checks in C++. Both profiles compile the generated sources and verify width's length, percentage, and keyword predicates and the existing handling of custom properties.
- Enabled the x86-64 RFLAGS read intrinsic in Fil-C. The isolated compiler passes the C regression at `-O0` and `-O2`, including the native frame address check. The flags-write intrinsic still traps.
- Generated the storage directory, event-latency metadata, and encryptor Mojo bindings. Core and PDF compile Chromium's original traits, including the synchronous directory API, timestamp data views, and optional key map.
- Ran the full WebEngine Core build through patch `0411`. Ninja reported 152 failed actions, including 61 Mojo parser actions, 63 extension schema compiler actions, and four V8, Crashpad, and seccomp objects. The storage, event-latency, and encryptor bindings compiled to objects through the normal graph.
- Generated Blink's computed-style base in C++, including its 514 fields, 33 storage groups, and 39 invalidation reasons. Core and PDF compile its implementation and check the copy-on-write and debug paths. The isolated layout probe retained Blink's expected object sizes.
- Generated the CSS shorthand tables and FocusOptions dictionary. Core and PDF compile the original shorthand extension with the generated tables and verify feature-gated expansions and reverse lookup ordering.
- Generated the ordinary and Blink frame ad-evidence bindings with Chromium's original typemaps. Both profiles compile the bindings and their original traits.
- Added the path-type include needed by Blink's CSS identifier mappings. The generated longhand and shorthand implementations pass Fil-C C++ syntax checks in Core and PDF.
- Generated the protocol-handler and file-handler extension manifest types. Core and PDF pass linked checks for nested validation errors, arbitrary MIME keys, and optional icon lists.
- Generated the back-forward cache diagnostics and controller bindings. Core and PDF generate the controller and diagnostics, and the full Core build compiles both binding targets to objects.
- Ran the full WebEngine Core build through patch `0418`. Ninja reported 149 failed actions, including 61 Mojo parser actions, 61 extension schema actions, and four V8, Crashpad, and seccomp objects.
- Generated Content's browser DevTools bindings in C++. The normal Core action respects the optional domains selected by GN. The regression compiles the Audits, Browser, and BackgroundService sources and verifies the declared file inventory.
- Generated Blink's inspector protocol bindings in C++. Core and PDF compile the Accessibility, Network, Page, and protocol support sources against the original V8 inspector types.
- Ran the full WebEngine Core build through patch `0420`. Ninja reported 147 failed actions after both inspector generators passed. The remaining failures include 61 Mojo parser actions, 61 extension schema actions, and four V8, Crashpad, and seccomp objects.
- Generated the Blink instrumentation probes in C++. Core and PDF compile the sink declarations and verify scoped callbacks, overloaded probes, preserved argument defaults, and agent registration masks.
- Generated and compiled Content's Auction Worklet debugger bindings in Core with the two original instrumentation breakpoint commands.
- Generated the same-document navigation enum, the subresource pause handle, and the renderer reporting interface. Core and PDF compile the ordinary and Blink bindings and check wire values, nullable timestamps, and the typed URL parameters.
- Generated Blink's Element-or-Text union and AssignedNodesOptions dictionary. The generated sources pass Fil-C C++ syntax checks in both profiles.
- Generated the Linux font, font data, quarantine, download stream, and memory coordination Mojo bindings. Core compiles all five to objects, and the PDF bindings pass Fil-C syntax checks with the PDF-specific font method enabled.
- Generated the widget input handler and the input event, pointer lock, and stylus bindings it imports. The original keyboard-code exception remains specific to that published enum.
- Generated Blink's navigation metadata, visibility timing, and code-cache bindings. The C++ checks verify the original code-cache and reporting message IDs.
- Ran the full WebEngine Core build through patch `0429`. Ninja reported 139 failed actions, including 55 Mojo parser actions, 61 extension schema actions, and four V8, Crashpad, and seccomp objects.
- Generated the cross-origin isolation, OAuth2, and shared-module manifest dictionaries. The linked Core and PDF checks cover nested error paths, required scopes, and the original `export` manifest key.
- Generated Blink's ordinary and Blink navigation parameters with their original URL, optional initiator URL, timestamp, and request body types. Both profiles compile the generated sources and the typed checks.
- Generated the Clipboard extension bindings with binary image data. The linked Core and PDF tests preserve byte values, typed additional items, and the original event and callback signatures.
- Generated ten compositor layer-tree schemas and the stable interleaved audio buffer bindings. The audio test checks signed samples and the original wire layout in Core and PDF.
- Matched Chromium's published enum allowlist in the native Mojo parser, including stable enums nested in structs and interfaces. The parser rejects unlisted extensible enums that omit their default.
- Generated the original native wire enum representation for declarations inside Mojom structs and interfaces.
- Generated the Web Speech and audio focus bindings with Fil-C. Both profiles compile the generated speech recognizer and audio focus sources.
- Selected top-level Mojo scalar constants using their feature conditions. The parser rejects duplicate active declarations and preserves the previous module output.
- Typed Mojo enum constants and resolved the configured MediaService sandbox through its original constant. Core and PDF check the metadata reference and both C++ binding variants.
- Generated the ordinary and Blink compositor frame submission bindings with Chromium’s predictive allocation. Both profiles also generate and compile the shared compositor bindings.
- Completed the installed QDoc C++ fixture against rebuilt Fil-C libclang. The fixture checks the hidden-friend annotation in WebXML and the link to its declaration in HTML. The supporting LLVM and Clang changes preserve declaration, type, AST, and link capabilities and verify temporary-file cleanup on SIGTERM.
- Generated matching metadata and message-ID headers for all 35 Linux Mojo base schemas in Core and PDF. The native message-ID action preserves fixed IDs and uses Chromium's configured scrambling salt for implicit IDs.
- Generated all 245 shared C++ files for the Linux Mojo base schemas through the normal Core and PDF targets. The generator preserves struct imports, typed handles, enum values, unions, nested arrays and maps, interface receivers, and binder parameters. Focused C++ checks compile the results with Chromium's traits and both serializer modes.
- Ported Mojo URL, SchemeHostPort, and Origin to native schema, shared, ordinary, and Blink C++ generation. Core and PDF outputs match, including the URL length constant, wire layout, and optional Origin nonce.
- Ported the Mojo control, graphics-handle, and Skia schema and shared binding actions. Core and PDF generated 104 matching files. The checks cover nullable records, explicit serializers, dependency-specific platform features, and historical Skia bitmap names.
- Generated six platform and content enum schemas, and preserved signed and unsigned integer constants, strings, and scalar defaults in the next group of Mojo bindings. Focused Core and PDF builds produced 40 matching outputs across these schemas and Origin.
- Generated 1,680 matching UI, accessibility, Bluetooth, and FIDO locale packs in Core and PDF. The native GRIT tool preserves fingerprinted catalog keys, placeholders, plural patterns, and pseudolocale strings.
- Generated 140 matching files across ten GPU, media, networking, and Viz Mojo schemas. The C++ checks cover native speech phrase arrays, Blink struct pointers, and nullable surface identifiers.
- Generated matching UKM and DWA builders and decoders in Core and PDF. The checks preserve the pinned metric and study hashes, skip obsolete UKM entries, and retain DWA content sanitization.
- Generated 54 matching module metadata, message-ID, and shared C++ files across six metrics and GPU interfaces. The wire checks cover metrics maps, nullable endpoints, and histogram response layouts.
- Generated 14 matching native and Blink GPU memory statistics binding files. The C++ checks exercise map serialization with the mapped process statistics type and the Blink record pointer.
- Ported the GPU shared image pool client and three metrics interfaces to native ordinary and Blink C++ generation. Core and PDF emitted 68 matching files and compiled the proxy, endpoint, and validator checks alongside the generated UKM and DWA builders and decoders.
- Generated 17 matching vibration interface files in Core and PDF. The async checks retain request IDs and trace nonces and compile both empty replies and ordinary and Blink string replies.
- Generated 70 matching OpenGL and UI binding files across five mixed enum and struct schemas. The C++ check compiles Chromium's OpenGL enum typemaps and both ordinary and Blink serializers.
- Generated 22 matching accessibility and WebNN Mojo binding files. The linked Fil-C test verifies the Linux feature names and defaults, and generator replays verify the macOS and iOS Core ML defaults.
- Preserved the original V8 pointers when fresh and pooled data pages are initialized and when zone memory is returned. The three affected WebEngine Core V8 objects compile with Fil-C.
- Generated 19 matching GPU fence handle binding files in Core and PDF. The ordinary and Blink serializers move the handle and enforce its required wire field. A separate socket fixture checks nullable handle validation.
- Generated matching 100% and 200% Blink image packs, inventories, and the resource header in Core and PDF. The packs retain the native 2x images and Chromium's scale marker on 1x fallbacks.
- Built the UI resource map and three scale packs in Core and PDF. Linux folder resources retain their assigned IDs, and the configured Views toolkit controls the four drag cursor entries.
- Generated the Linux cursor resource header and UTF-16 script in Core and PDF. The original Windows-only cursor entries stay conditional.
- Generated nine matching Gamepad metadata and shared C++ files in Core and PDF. The checks confirm the two synchronous methods, the shared-memory reply, the empty reply, and an asynchronous observer registration.
- Generated matching ordinary and Blink Gamepad proxies in Core and PDF. The checks cover synchronous polling, the move-only shared-memory reply, message validation, and the `NoInterrupt` request flag.
- Generated matching versioned HID bindings, including stable UUIDs and associated client endpoints. The Fil-C regression verifies older message layouts and permission defaults. Chromium's Gamepad monitor compiles against the new headers.
- Generated 672 matching Blink form and permission locale packs in Core and PDF, with matching resource inventories and headers. The checks cover French translations, form placeholders, and each catalog's pseudolocale policy.
- Generated matching Blink resource packs, inventories, and headers in Core and PDF. The native tool writes Chromium's Brotli wrapper, embeds six original SVGs in the HTML stylesheet, and preserves the spatial-audio FLAC.
- Generated matching media controls resources and combined Blink scale packs in both profiles. The media-remoting stylesheet embeds the original 1x and 2x PNGs.
- Generated a matching combined permission pack with 810 translations. The linked Blink locale lookup returns the assigned French and German resource IDs.
- Generated matching public Blink runtime feature headers and Common feature definitions in Core and PDF. The tests cover renamed features, inherited origin trials, and explicit and platform-specific defaults.
- Generated matching Blink browser runtime state contexts and Common origin-trial tables. The tests cover browser read and write access, third-party permissions, shared trial names, implied features, and Linux availability.
- Generated matching ordinary and Blink origin-trial state Mojo bindings across Core and PDF. The bindings carry move-only feature maps and retain inherited URL origin typemaps, enum validation, and salted message IDs.
- Generated matching renderer feature overrides, browser interface broker bindings, and Blink metrics enums in both profiles. The renderer context and both broker variants compile with Fil-C.
- Generated the Blink runtime feature definitions, public wrappers, test helpers, and Web IDL metadata. A linked Fil-C test exercised protected storage, inherited origin trials, flag dependencies, and backup restoration.
- Generated matching web origin-trial accessors and referrer and priority Mojo bindings in Core and PDF. The linked regression exercises Chromium's request policy conversions. The web bridge still needs the cookie manager bindings for compilation.
- Added native Mojo support for struct-scoped enums, aliases, and named defaults. Core and PDF compiled the generated Integrity Policy bindings with Chromium's traits.
- Preserved Mojo process-context checks and record map keys in the native generator. Core and PDF generated matching shared bindings for cookies, First-Party Sets, and Content Settings.
- Generated matching ordinary and Blink wrappers for First-Party Sets and Content Settings. The tests cover move-only typemaps and by-value `base::Time` fields.
- Generated ordinary and Blink wrappers for owned Mojo records imported from other namespaces. The regressions cover fields, arrays, and interface parameters in Core and PDF.
- Generated ordinary and Blink Mojo union wrappers. The checks compile recursive members and sparse wire tags, and the linked control exercises ownership and active-field changes.
- Generated 60 matching ordinary and Blink cookie bindings. The tests compile Chromium's original traits, including the imported cookie listener and ownership of the shared-memory response.
- Generated 108 matching files for six Blink document enum schemas. The linked regression checks permission aliases and the gaps left by retired Document Policy wire values.
- Generated matching Blink token records and unions. Both profiles compile Chromium's original token traits with named data views.
- Generated matching ordinary and Blink wrappers for 35 Mojo Base schemas and nine Skia schemas. The regressions cover generic associated receivers and Chromium's original bitmap and image traits.
- Preserved Mojom feature conditions on imports. Both profiles reject a missing active import before replacing a compiled module.
- Preserved presence bits and versioned layouts for nullable Mojo scalars. Core and PDF generated matching wrappers for 25 graphics, native-handle, and HDR schemas.
- Generated matching Viz and Blink view-transition bindings. The serializer sources include Chromium's private trait definitions.
- Ported Blink's Web IDL lexer, parser, and AST collector to C++. Core and PDF generated six matching AST groups, including generated testing inputs. The regression checks the component flags and parent references in the serialized trees.
- Added the native reader and definition graph for Blink's Web IDL compiler. Both profiles verified 2,633 definitions, 192 partial declarations, and 173 mixin inclusions, including Blink's direct WebGL mixin behavior.
- Generated the Blink event inventories and event-interface name tables from the native Web IDL graph. Core and PDF emitted six matching files covering 50 Core and 67 Modules interfaces, including the WebXR runtime flag.
- Generated matching Core and Modules event factories in both profiles. The C++ generator preserves legacy aliases, ASCII case-insensitive matching, use counters, runtime gates, and the script state passed to ErrorEvent.
- Resolved 17,791 Blink Web IDL type expressions in each profile. The native compiler stage preserves typedefs, nested unions and collections, and optional and variadic arguments. The checks distinguish exposure metadata from actual legacy factory function arguments.
- Generated 95 matching ordinary, Blink, and shared Mojo files for Content Security Policy, Permissions Policy, and integrity metadata. The checks compile Chromium's original traits and verify nullable enum values, array storage, versioned presence bits, and imported forward declarations.
- Generated the Blink policy helper for 105 permissions and six document policies. The matching Core and PDF source preserves isolated-context visibility, privacy-sensitive flags, runtime overrides, and origin-trial gates.
- Generated and compiled 708 matching C++ Web IDL files for 354 Blink enum wrappers in both profiles. Linked Fil-C probes exercised Core, Modules, and testing wrappers, including the empty ReferrerPolicy literal.
- Classified 825 Web IDL dictionaries for Blink conversion. The regression checks inherited dictionary members, callback direction, Promise results, and explicit object conversion.
- Generated matching Blink EventInit and UIEventInit dictionaries from the native Web IDL graph. Both profiles compile EventInit against Chromium's V8 conversion APIs and verify UIEventInit's inherited defaults, typed pointers, and tracing declarations.
- Generated 76 matching cross-origin policy and Fetch Mojo files. The Core and PDF regressions compile Chromium's policy traits and check imported enums, nullable endpoints, and ownership of reporter pipes.
- Generated 270 matching files for 15 additional Blink frame, navigation, and renderer enum schemas. Both profiles compile the generated sources and pass linked wire-value and flag validation checks.
- Generated 57 matching files for Blink's policy value union, frame policy, and frame replication state. Both profiles compile Chromium's original traits and the frame policy map serialization templates.
- Generated 150 matching files for the frame layout, lifecycle, policy-container, and IP address space schemas. Both profiles compile ordinary and Blink records and preserve the associated policy-update endpoints.
- Generated 133 matching files for seven Blink preferences and user-agent schemas. Both profiles accept fractional and exponent Mojo defaults, preserve the mapped Web Preferences serializers, and reject malformed exponents without replacing the prior module.
- Generated 266 matching files for 14 display and browser-controls schemas. Both profiles compile the generated bindings and Chromium's original display traits.
- Generated 95 matching files for Blink frame visuals, widget visuals, device emulation, and device posture. The generator includes the full bindings for mapped records so their nested types can serialize with Chromium's traits.
- Generated 171 matching files for nine Blink frame and navigation support schemas. Both profiles compile the original download policy traits, referrer URL variants, scrolling records, reporting observer, and keep-alive receiver.
- Ran the full Qt WebEngine Core build through patch `0320`. Its 249 failed actions include unported Chromium generators, V8 stack and snapshot assembly, Crashpad assembly, and seccomp compilation.
- Generated 57 matching files for the legacy browser-controls, touch-action, and scroll-granularity enums. Linked Core and PDF checks round-trip the original integer payloads and reject out-of-range values through Chromium's IPC traits.
- Generated 57 matching files for the network timing records and native network enums. Both profiles compile the original network traits and instantiate serialization of the mapped time and connection measurements.
- Generated 39 matching files for Mojo's native struct and interface and pipe control schemas. Both profiles compile Chromium's original proxy, handler, and native struct serialization implementations.
- Generated 19 matching overscroll behavior files. Ordinary and Blink bindings use Chromium's legacy IPC record serializer. A separate regression compiles both single and array fields that import the native record.
- Generated 19 matching network parameter files. Both profiles compile the original network parameter traits and preserve the ordinary and Blink types used for native records, certificates, and proxy settings.
- Generated 95 matching loader status files for five schemas. Both profiles compile the original CORS and loader completion traits and preserve the optional service worker rule ID's explicit zero default.
- Generated 323 matching files for 17 request support and shared dictionary schemas. Both profiles compile Chromium's original header, isolation, source type, and shared dictionary traits and check the typed data-pipe callbacks.
- Generated 304 matching files for 16 address and response-header schemas. Both profiles compile Chromium's original endpoint, address, and cookie traits and instantiate serialization for parsed response headers.
- Generated 38 matching proxy resolver and network anonymization key files. Both profiles compile Chromium's original traits and preserve the service sandbox selection.
- Generated 57 matching URL loader, response head, and device-bound session files. Both profiles expose the interface-scoped disconnect reason and compile the original session and network IPC traits.
- Generated 95 matching files for five network observer, shared storage, and ad auction schemas. Both profiles compile the original traits and check pending receiver ownership in the observer methods. The parser handles the repeated time import in Chromium's DevTools observer schema.
- Generated 76 matching files for four proxy configuration and traffic annotation schemas. Both profiles compile the original C++ proxy configuration traits and instantiate serialization of the traffic annotation ID.
- Generated 133 matching files for seven URL request, loader factory, network state, and WebTransport schemas. Both profiles preserve the const and mutable request overloads and compile serialization through Chromium's original request and isolation key traits.
- Generated 114 matching files for six Blink Blob schemas. Both profiles compile Chromium's original serialized Blob traits and preserve the embedded-data size constant and typed pipe endpoints.
- Generated 76 matching files for four Blink fetch schemas. Both profiles compile Chromium's original request-body traits and check the distinct ordinary and Blink body types.
- Generated 114 matching files for six Blink window support schemas, including popup menus, close listeners, favicons, navigation history records, Open Graph metadata, and window features.
- Generated 95 matching files for five text input, virtual keyboard, and image schemas. Both profiles compile Chromium's IME and Skia traits and instantiate image serialization.
- Generated and compiled native GPU interface, preferences, and shared image format bindings in Core and PDF. Sixteen schemas produced 304 matching files. The PDF configuration also compiles GPU information with the configured Vulkan imports.
- Generated 38 matching files for two Blink file system transfer token interfaces. Both profiles check the typed clone receivers and opaque token callbacks.
- Ran the full Qt WebEngine Core build through patch `0351`. Ninja reported 223 failed actions, down from 243 at patch `0337`. The remaining work includes 88 legacy Mojo parser actions, 77 extension schema compiler actions, and four V8, Crashpad, and seccomp objects.
- Generated Crashpad's Linux x86-64 ELF note with Fil-C C++. A linked test used the normal GN-built CrashpadInfo object and verified that the note resolves to its hidden payload.
- Generated 133 matching files for seven Blink messaging schemas. Both profiles compile Chromium's original messaging traits, including arrays of typed endpoints and the native ImageBitmapOptions dictionary.
- Generated resource timing, Viz selection, and frame metadata bindings, including Qt WebEngine's compositor controls fields.
- Generated 76 matching files for four attribution schemas. Both profiles compile Chromium's original registration, error, and impression traits.
- Generated matching Core and Modules Web IDL typedef headers. The native action preserves union names and both headers compile with Chromium's `MojoHandle` declaration.
- Preserved Vulkan accessor spelling. The PDF profile compiles Chromium's original Vulkan traits through the native bindings.
- Generated remote-frame bindings in Core and PDF. C++ checks cover associated browser and renderer endpoints, child frames, and the original URL-opening method.
- Ported native GRIT generation for service, extension, and component locale packs, including nested string parts and GN feature defines. Both profiles passed the translated extension string and compressed feature resource checks.
- Ported the extension feature compiler. The Core and PDF profiles compile the original provider interfaces with generated feature rules, and the regression checks inheritance, aliases, and build flags. Core also generates the Qt WebEngine-specific providers.
- Generated the Blink storage area and DevTools interfaces. Both profiles compile the original storage quota constants, synchronous reads, and the two DevTools methods with their existing message-size setting.
- Baked all 20 domain reliability configurations with Fil-C C++. Both profiles linked the generated configuration array and verified rejection of an out-of-scope origin.
- Encoded the SSL error assistant resource with native Protobuf. Both profiles wrote matching binary and versioned copies and rejected an invalid captive portal fingerprint.
- Generated 42 matching DevTools assistance and code completion files in Core and PDF. Both profiles passed the resource inventory check.
- Verified fresh WebEngine source preparation through patch `0351` using the shared scratch directory. The check preserved logs and removed its extracted source tree.

## 2026-12-02

### Paused checkpoint (`bd5f245`)

- Extended the native WebEngine build tools through patch `0214`. The series covers Dawn version and GPU information, Linux library loaders, Perfetto trace tables, V8 inspector bindings, and additional DevTools resources. Fresh source preparation applied the complete series.
- Added native Mojo generation for geometry and range structs, network and platform enums, C++ typemaps, and WebUI enum bindings. Focused Core and PDF builds generated matching outputs, and selected ordinary and Blink bindings compiled with Fil-C.
- Extended the DevTools emitter and packager to cover protocol metadata, the SDK, Lantern analysis, formatter workers, bindings, issue and network models, legacy UI, and panel components. Packaged the pinned Puppeteer and Puppeteer Replay modules with their runtime dependencies. Both GN profiles passed the focused resource inventory checks. The original emitter reproduced the private-field declaration bug, and the updated emitter passed the direct package replay. The production regression stopped at the checkpoint. [Resume notes](docs/qt-port-resume.md#webengine)
- Fixed GN package lookups to carry the staged Fil-C search paths through from CMake, including the JPEG, NSS, and NSPR prefixes. Switched libyuv to its checked scalar kernels on x86 and verified a 256-sample grayscale JPEG round trip. The installed Qt PDF smoke test also passed.
- Preserved pointer capabilities in LLVM callbacks, directory iterators, tagged pairs, and bump-allocator slabs, and in Clang declaration names and identifier resolution. Focused regressions passed. The patched libclang rebuild stopped before the end-to-end QDoc fixture could run. [QDoc checkpoint](docs/qt-port-resume.md#qdoc)
- Verified Qt Wayland hardware buffer import over both legacy EGL and Linux DMA-BUF on Intel Iris. Kept the Wayland format table mapping local and preserved Mesa EGL device handle capabilities.
- Verified Qt Speech with a staged Fil-C Speech Dispatcher, Flite, and a PipeWire PulseAudio sink. Updated worker shutdown and playback completion, and added the Qt smoke test for the start and completion of an utterance.
- Expanded shared Qt Declarative smoke coverage and verified canceled and completed pen traces with Virtual Keyboard's open-source example handwriting plugin. The Qt WebView libraries and QML plugin built, and a probe verified load-status metadata.
- Preserved NSS arena zeroing capabilities. The upstream standard-cycle cipher, lowhash, gtest, and MPI suites reported 6,689 successful checks. The focused checks covered SHA-256, AES-GCM, TLS 1.3 discovery, and SQLite certificate database reopening.
- Serialized WebEngine preparation checks through a shared scratch directory and removed completed preparation trees while preserving 339 test logs. [Build storage notes](docs/qt-port-resume.md#build-storage)

### Earlier changes

- Added native DevTools TypeScript handling for type-only modules, annotated functions, constants, const enums, overloads, classes, namespace entrypoints, and source maps. Packaged the platform modules, Lit, Web Vitals, Acorn, localization, CodeHighlighter, and related UI assets. Added regressions for runtime exports, source maps, and incremental output.
- Moved asset metadata, stylesheet and HTML wrappers, GRIT condition evaluation, resource ID generation, and selected browser, platform, network, metrics, tracing, and locale packs to native tools. Preserved GRIT's upstream fallback for profiles that lack the native pack tools.
- Added Fil-C generators for Blink names, media features, at-rule descriptors, lookup tries, named colors, deprecations, permissions policy names, internal runtime flags and settings, SettingsBase, and document policy. Added native V8 configuration and WebRTC field trial generation. Selected checked C implementations for Chromium's Zstandard Huffman decoding.
- Added native attribution reporting, UI, accessibility, and Blink feature Mojom generation, including ordinary, shared, and Blink C++ bindings. Verified wire values, extensible enum behavior, and generated resource dependencies in focused tests.
- Verified the Quick Effect Maker editor under Xvfb. It created and reopened a project and exported QML, GLSL, vertex and fragment QSB packages, and a resource manifest. The separate effect-manager check exercised shader editing. [Runtime checks](docs/qt-module-status.md#runtime-checks)

### Open work at this checkpoint

- The Linux inventory has smoke coverage for 41 of 43 runtime repositories. Full Qt WebEngine linking and browser startup, the Qt WebView Linux browser backend, QDoc C++ rendering, and the native QV4 JIT remain open. The QML interpreter and ahead-of-time generation have separate passing checks. [Module status](docs/qt-module-status.md#remaining-module-work)

## 2026-12-01

- Bootstrapped GN directly with Fil-C on Linux. Moved source discovery, version and timestamp handling, Ninja pool sizing, `pkg-config` queries, linker wrappers, linker maps, debug packaging, jumbo source merging, and selected Qt generators to native tools.
- Added Fil-C launchers and wrappers for the existing DevTools, V8, Protobuf, and Open Screen build steps. Moved Mojo typemap validation and merging to C++. Selected Chromium actions still rely on upstream script tools. [WebEngine build tools](docs/qt-module-status.md#webengine-build-tools)
- Added native generators for Perfetto SQL, vector icons, Dawn extraction, Ozone lists, Chromium versions and branding, Vulkan manifests, ANGLE and MediaPipe version data, libdrm format modifiers, GPU workaround and control lists, and SPIR-V and glslang metadata.
- Added native generation for locale lists, GRIT dependencies, Chromium DAFSA tables, HTML entities, USB IDs, breadcrumbs, geolanguage data, Autofill regexes, permission element strings, CT logs, and hyphenation resources.
- Moved DevTools resource staging, compression, inventory validation, and selected entrypoint and workspace metadata generation to Fil-C tools. Generated, merged, and checked the pinned Blink, browser, V8, and UI inspector protocols.
- Extended the V8 external reference regressions to verify capability retention for counter references.

## 2026-11-30

- Preserved Fil-C capabilities through Chromium protected memory, V8 page reservations and address subspaces, and Oilpan page, member, and object-header lookups. Focused runtime probes covered permission transitions, capability revocation, zeroing on reuse, overlapping writers, and conservative tracing. Added a Linux teardown retry for large virtual reservations after a memory commitment failure.
- Prototyped compiler and runtime support for V8 and Oilpan stack-root snapshots. Regressions covered stack arguments, copies and scalar stores, branch joins, slot lifetimes, promoted locals, nested markers, worker publication, and `longjmp`. Added opt-in integration with the regular Oilpan heap and selective V8 stack bounds. [Stack-root verification](docs/qt-module-status.md#webengine-stack-root-experiment)
- Improved compatibility with V8 snapshot assembly and preserved typed external references for builtins, runtime descriptors, accessors, bytecode-size tables, and the stub cache. Added standalone regressions for the affected values and pointers.
- Selected portable BoringSSL cryptography and V8 BigInt digit division on Fil-C. BoringSSL matched AES-GCM and SHA-256 known answers, and V8's standalone BigInt library passed the upstream test groups.
- Applied explicit Qt thread priorities inside the worker before its user code starts. Verified the idle-priority path and added more add-on runtime probes.
- Verified Qt 3D and Qt Quick 3D pixel readback on Mesa softpipe and Intel Iris. Documented upstream Fil-C setup, the module inventory, and how to report issues or contribute changes.

## 2026-11-29

- Imported the existing static QtBase 6.12.1 port, pinned source checksums, Fil-C toolchain settings, and a QtCore/Widgets smoke program. Documented QtBase and generator licensing.
- Preserved pointer capabilities in Qt property bindings, tagged pointers and shared Qt plugin metadata. Added shared X11 and Wayland builds with CUPS, software EGL through Mesa softpipe, and support for experimental Intel Iris.
- Ported the QV4 interpreter and Qt Quick wrapper pointers. Verified QML ahead-of-time generation from `qmlcachegen`, explicit X11 software GLX pixel readback, and the Fil-C Vulkan loader in a driverless environment.
- Consolidated build and regression commands in the Fil-C driver. Added shared application build instructions and staged desktop add-ons and early WebEngine dependencies.
- Fixed capability handling in Protobuf code generation and recorded early WebEngine build progress. The project wiki and verified desktop support notes describe the separate static and shared profiles. [Build guide](README.md) · [Module status](docs/qt-module-status.md)

## Commit history

The following index covers all 197 commits from the initial import through `9c6b0b6`, ordered by author date and repository history within each date.

<details>
<summary>2026-11-29</summary>

- `9fc5c03` Import the existing Qt 6.12.1 Fil-C port
- `1251db0` Preserve Fil-C capabilities in Qt property bindings
- `da8e442` Document QtBase and tool licensing
- `286f476` Configure shared QtBase with Wayland and CUPS
- `d270e30` Restore shared Qt plugin metadata and build software EGL dependencies
- `9df890e` Enable software EGL on X11 and Wayland
- `0322a64` Port Qt Declarative interpreter and QML bindings to Fil-C
- `99bc531` Preserve Qt Quick wrapper pointers through moc
- `ea05479` Document application builds against shared Qt
- `a6e02c4` Document verified desktop support and project wiki
- `ca4954e` Link public GitHub wiki and build documentation
- `ea69c04` Verify software GLX, QML AOT, and the Fil-C Vulkan loader
- `5d287e5` Assert that qmlcachegen generates native C++ for the QML fixture
- `560391d` Read back the explicit GLX front buffer
- `e66bda1` Port Qt build tooling and Intel Iris graphics to Fil-C
- `7a3e7b8` Run Qt port builds and regressions from the Fil-C driver
- `01c66bd` Port Qt desktop add-ons and stage Fil-C WebEngine dependencies
- `492c909` Fix Fil-C Protobuf code generation and advance WebEngine builds

</details>

<details>
<summary>2026-11-30</summary>

- `4f6fcc5` Build portable BoringSSL and verify Qt add-on runtime paths
- `f89d309` Port Qt thread scheduling and V8 BigInt division to Fil-C
- `d2407ab` Document upstream Fil-C setup and Qt port status
- `7f5ded5` Verify Qt 3D and Quick 3D rendering on softpipe and Iris
- `fd7d5a6` Port Chromium protected memory to Fil-C mappings
- `13dea78` Preserve V8 page reservations and stack bounds on Fil-C
- `45506f0` Retain Fil-C capabilities in Oilpan page reservations
- `fd2933e` Preserve Fil-C capabilities in Oilpan members and metadata
- `491ab86` Port Oilpan tagged fields and conservative heap tracing to Fil-C
- `c4755bb` Preserve Fil-C capabilities in Oilpan object header lookup
- `bfc7380` Preserve Fil-C capabilities in V8 address subspaces
- `38fbd28` Preserve Fil-C capabilities in the V8 page allocator adapter
- `d1c58cf` Retry Fil-C mapping teardown after memory commitment failure
- `c5a8b88` Document the Fil-C stack root requirements for V8
- `d2c448f` Preserve Fil-C capabilities in the V8 process address space
- `47e6c92` Preserve Fil-C capabilities in V8 emulated subspaces
- `4b0127f` Prototype Fil-C stack root address snapshots
- `a44472b` Expose scoped Fil-C stack root offsets
- `2dd2a8f` Exercise V8 stack markers with Fil-C root snapshots
- `7c48a0e` Retain Fil-C interior roots across branch joins
- `19d7317` Register scoped strong tagged roots in the Fil-C stack probe
- `38cb25f` Record incoming pointer arguments in Fil-C root snapshots
- `2096b48` Record copied pointer addresses in Fil-C root snapshots
- `74130ac` Refresh Fil-C snapshot addresses after scalar stores
- `0584488` Respect Fil-C snapshot frame-slot lifetimes
- `fdc1b85` Restore Fil-C snapshot addresses across longjmp
- `a4afda7` Recover Fil-C stack roots in promoted locals
- `c1d8bed` Document how to contribute to Qt on Fil-C
- `8d0d7c3` Clear expired promoted stack roots in Fil-C
- `266b1a3` Filter dead direct Fil-C stack roots at calls
- `c070228` Wire Fil-C stack roots into Oilpan collection
- `2ace07d` Honor V8 selective stack boundaries on Fil-C
- `4264cc8` Preserve V8 cage reservation capabilities on Fil-C
- `99028c1` Support multiple V8 stack root reservations on Fil-C
- `decb5a2` Preserve Fil-C V8 table capabilities and assembler octa bytes
- `b727af5` Decode V8 packed moves and local RIP-relative LEA on Fil-C
- `cd1313c` Decode typed x86 register-indirect calls on Fil-C
- `0bca72e` Restore x86 stack alignment from proven Fil-C frame slots
- `12f345a` Allow Fil-C restores from reallocated x86 frame slots
- `dbf73df` Lower x86 memory pops from proven Fil-C spills
- `eac4db0` Guard the native V8 profiler marker in Fil-C snapshot assembly
- `bc82fe7` Preserve checked V8 external references on Fil-C
- `2f8c404` Preserve V8 C++ builtin external references on Fil-C
- `b335a96` Preserve V8 runtime descriptor entries on Fil-C
- `74609e0` Preserve V8 accessor table entries on Fil-C
- `c495459` Preserve V8 bytecode-size table capabilities on Fil-C
- `efe69e6` Run port regressions with Fil-C and preserve V8 stub-cache pointers

</details>

<details>
<summary>2026-12-01</summary>

- `6a39171` Move Qt build generators onto Fil-C and fix V8 counter references
- `1a611cd` Run WebEngine source discovery and timestamp generation with Fil-C
- `6b358d0` Size Chromium Ninja pools with Fil-C
- `5d23770` Run Chromium Linux linker wrappers with Fil-C
- `f7d27d4` Run Chromium linker maps and debug packaging with Fil-C
- `e3c002e` Bootstrap Qt WebEngine GN directly with Fil-C
- `8ef879d` Run Chromium package queries and host environment cleanup with Fil-C
- `785ed75` Use Fil-C pkgconf with system package search defaults
- `6d1168f` Generate Chromium version and branding files with Fil-C
- `a9d85c8` Generate the Chromium Reading Mode manifest with Fil-C
- `6b179e3` Merge Chromium jumbo sources with Fil-C
- `64d100f` Launch Chromium DevTools Node actions with Fil-C
- `62e8822` Run Chromium and Open Screen protobuf generation with Fil-C
- `908ce71` Launch Chromium TypeScript protobuf plugins with Fil-C
- `b231261` Validate and merge Chromium Mojo typemaps with Fil-C
- `b73d124` Port more Qt WebEngine build tools to Fil-C
- `116cff4` Generate Perfetto SQL headers and stamps with Fil-C
- `1116382` Generate Chromium vector icons with Fil-C
- `f9b390e` Extract Dawn generated files with Fil-C
- `f23b20e` Generate Chromium histogram allowlists with Fil-C
- `14ed21b` Generate Chromium Ozone platform and constructor lists with Fil-C
- `5b93ff5` Generate Chromium locale lists and GRIT dependencies with Fil-C
- `40c27c1` Generate Chromium Vulkan manifests with Fil-C
- `c13c93e` Generate ANGLE and MediaPipe version headers with Fil-C
- `f44b07c` Generate libdrm format modifier tables with Fil-C
- `95f6f45` Detect Chromium Google API key headers with Fil-C GN
- `cb9e410` Generate Chromium GPU workaround headers with Fil-C
- `25ae9e9` Generate Chromium GPU control lists with Fil-C
- `6e363ac` Launch V8 build tools with Fil-C
- `660af56` Generate Chromium DAFSA tables with Fil-C
- `28b950f` Generate Chromium SPIR-V language headers with Fil-C
- `5863f8a` Generate glslang headers with Fil-C
- `4de1398` Generate SPIRV-Tools metadata with Fil-C
- `5767dba` Generate SPIRV-Tools core tables with Fil-C
- `4bfebb6` Generate Chromium HTML entity and USB ID tables with Fil-C
- `e77d055` Generate Chromium breadcrumb action tables with Fil-C
- `66658c8` Generate Chromium geolanguage data with Fil-C
- `2ad47dd` Generate Chromium Autofill regex tables with Fil-C
- `afde49b` Generate Blink permission-element strings with Fil-C
- `c8bed3e` Generate Chromium CT log tables with Fil-C
- `63176ab` Package Chromium hyphenation dictionaries with Fil-C
- `f0d65c8` Generate the DevTools resource manifest with Fil-C
- `0f63f4a` Compress DevTools release resources with Fil-C
- `27a86b4` Stage DevTools build assets with Fil-C
- `cdee303` Validate DevTools resource inventories with Fil-C
- `1ecec70` Generate Blink inspector protocol JSON with Fil-C
- `99133aa` Check Blink inspector protocol compatibility with Fil-C
- `d69e9f1` Merge browser inspector protocols with Fil-C
- `76a99e8` Check V8 and UI DevTools inspector protocols with Fil-C
- `2863333` Generate DevTools entrypoints and workspace metadata with Fil-C

</details>

<details>
<summary>2026-12-02</summary>

- `4a5e2ed` Generate DevTools TypeScript build support with Fil-C
- `5855cdb` Minify DevTools resource JSON with Fil-C
- `8c2e34d` Generate DevTools asset metadata with Fil-C
- `b5b0c01` Generate DevTools stylesheet modules with Fil-C
- `64f31b5` Generate WebUI stylesheet wrappers with Fil-C
- `199c976` Preprocess Grit resource conditions with Fil-C
- `8902bc1` Generate WebUI HTML wrappers with Fil-C
- `3aaba71` Generate Blink name tables with Fil-C
- `f8b5759` Generate Blink media features with Fil-C
- `d8cd717` Generate Blink at-rule descriptors with Fil-C
- `dc1f1c2` Generate Blink lookup tries with Fil-C
- `32f3b73` Generate Blink named colors with Fil-C
- `04783f1` Generate Blink deprecation notices with Fil-C
- `d18979a` Generate DevTools TypeScript project configs with Fil-C
- `6122c7f` Emit DevTools type-only modules with Fil-C
- `d5db740` Emit annotated DevTools functions with Fil-C
- `bfe55a4` Emit extended DevTools function signatures with Fil-C
- `bd5c6f7` Emit DevTools exported constants with Fil-C
- `87df58b` Emit DevTools const enums and overloads with Fil-C
- `afdd9f6` Emit DevTools platform classes with Fil-C
- `0491ea0` Emit DevTools color utilities with Fil-C
- `f0208d7` Emit DevTools static entrypoints with Fil-C
- `acaf299` Package the DevTools message formatter with Fil-C
- `55bf7be` Package DevTools platform namespaces with Fil-C
- `921838f` Emit DevTools package re-exports with Fil-C
- `a1633ea` Emit the DevTools i18n library with Fil-C
- `8f2486e` Emit the DevTools input and Third Party Web entrypoints with Fil-C
- `50df486` Package DevTools image assets with Fil-C
- `862f0ce` Package the DevTools Lit library with Fil-C
- `6a4d3d6` Package DevTools input stylesheets with Fil-C
- `3414a60` Package DevTools i18n dependencies with Fil-C
- `922e43a` Emit and package DevTools formatter actions with Fil-C
- `ca98a48` Emit and package the DevTools render coordinator with Fil-C
- `24c6cd2` Emit and package DevTools DOM extensions with Fil-C
- `8246a60` Package more DevTools prebuilt modules with Fil-C
- `e1562e2` Compile DevTools runtime enums and deprecation data with Fil-C
- `55d673c` Package the DevTools runtime release with Fil-C
- `05cdd94` Package DevTools Web Vitals with native re-export linking
- `271b6a0` Route Chromium Zstandard through checked C paths with Fil-C
- `2ba4f96` Compile the DevTools Acorn adapter and declarations with Fil-C
- `db48862` Package the DevTools Acorn release with Fil-C
- `d65356d` Generate Chromium GRIT resource IDs with Fil-C
- `a33f71b` Generate the WebRTC field trial registry with Fil-C
- `3b67889` Compile DevTools core localization sources with Fil-C
- `d38828b` Package the DevTools core localization release with Fil-C
- `cd7a649` Collect DevTools localization strings with Fil-C
- `986b68e` Compile and bundle DevTools source-map scopes with Fil-C
- `c0b7a83` Compile DevTools CodeHighlighter with Fil-C
- `6ecf88e` Package DevTools CodeHighlighter release with Fil-C
- `3e71c35` Compile DevTools Lit UI helpers with Fil-C
- `ad15b1e` Package the DevTools Lit UI release with Fil-C
- `afedbbc` Generate ANGLE revision headers with Fil-C
- `e910339` Generate network permissions-policy tables with Fil-C
- `142b210` Generate Blink public policy names with Fil-C
- `5117e74` Keep Chromium raw_ptr lint metadata out of Fil-C runtime
- `821198e` Generate the GRIT network resource pack with Fil-C
- `2b07f41` Generate untranslated GRIT metrics messages with Fil-C
- `d1e1bc7` Package generated GRIT tracing descriptors with Fil-C
- `d136791` Package GRIT Aura cursor animations with Fil-C
- `faa7909` Generate Chromium Linux locale settings with Fil-C
- `c19f539` Generate Chromium browser and platform locale packs with Fil-C
- `0308f54` Preserve GRIT fallback without native pack tools
- `787f151` Package Chromium components locale settings with Fil-C
- `6ac15a2` Package Qt WebEngine browser resources with Fil-C
- `7babf77` Parse attribution reporting Mojom enum modules with Fil-C
- `1a127aa` Generate shared C++ Mojo enum bindings with Fil-C
- `5a13cdd` Generate ordinary and Blink Mojo enum bindings with Fil-C
- `9547a87` Port extensible Mojom UI enums to Fil-C
- `ce43461` Generate Blink feature Mojom definitions with Fil-C
- `3967fdc` Parse accessibility Mojom enums with Fil-C
- `587ce78` Generate accessibility Mojom C++ bindings with Fil-C
- `3775b37` Generate Blink feature Mojo bindings with Fil-C
- `03a6f36` Generate the V8 build configuration with Fil-C
- `614ace5` Generate Blink internal runtime flags with Fil-C
- `d70d61f` Generate Blink internal settings with Fil-C
- `0e1f025` Generate Blink SettingsBase with Fil-C
- `c848a86` Generate Blink document policy features with Fil-C
- `a59690e` Verify the Qt Quick Effect Maker editor with Fil-C
- `bd5f245` Checkpoint the Qt to Fil-C port
- `8c0d140` Document the Qt to Fil-C port history

</details>

<details>
<summary>2026-12-03 and 2026-12-04</summary>

- `6478ff6` Save Qt to Fil-C port checkpoint through patch 0389
- `9c6b0b6` Save Qt to Fil-C port checkpoint through patch 0446

</details>
