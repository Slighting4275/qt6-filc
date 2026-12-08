# V8 builtins in Fil-C

Every part of V8 runs as Fil-C-compiled code: the engine, its builtins, and the `mksnapshot` tool that produces them. Nothing in the WebEngine build runs as unchecked native code, so there is no `-yolo-assembler`, no `zunsafe_call`, and no assembler pass over a finished `embedded.S`.

## Why the native snapshot cannot be kept

Upstream V8 compiles its builtins to x86-64 machine code inside `mksnapshot` and embeds the bytes as `embedded.S`. That blob is the only way JavaScript runs, even in jitless mode, because Ignition's bytecode handlers are builtins too. Three facts rule it out under Fil-C:

- Fil-C refuses executable mappings (`mmap` and `mprotect` with `PROT_EXEC` fail with `EINVAL`), so nothing can be generated and run at runtime.
- Unchecked builtins would run all JavaScript outside Fil-C's memory safety.
- Rewriting the finished blob with sarcasm cannot work. V8 locates each builtin through `LayoutDescription` offsets in the data section, and each builtin's metadata (safepoint tables, handler tables, code comments) holds PC offsets into the original bytes. Inserted checks and Fil-C frames change every builtin's size and frame layout.

## Builtin inventory (V8 14.0.365)

| Kind | Count | Route |
|---|---|---|
| `CPP` | 574 | Already C++; Fil-C compiles them today |
| `TFJ`, `TFS`, `TFC`, `TFH` | 454 hand-written CSA, 714 Torque | C++ backend |
| Bytecode handlers | several hundred (normal, wide, extra-wide) | C++ backend |
| `ASM` | 78 | Rewritten by hand in C++ |

The snapshot holds 2,137 builtin code objects in total.

## Design

**`mksnapshot` is a Fil-C program.** The profile's `v8_snapshot_toolchain` points at the Fil-C target toolchain instead of Qt's native `v8_toolchain`. `mksnapshot` runs with `--jitless`, so V8 reserves its code range without access and never asks for executable pages.

**Integer addresses.** V8 keeps heap, cage and table addresses as `Address` integers and casts them back to pointers where it uses them. A Fil-C pointer cast from an integer has no capability, so each such access traps. `src/base/filc-address-space.h` holds a small registry of the large reservations: the partially reserved sandbox and every `VirtualMemoryCage` (pointer cage, trusted cage, code range). `base::AddressToPointer` rebuilds a checked pointer with `zmkptr` from the smallest registered range that contains the address. An address outside every range comes back without a capability, so a stray access still traps. `base::Memory`, `ReadUnalignedValue`, `WriteUnalignedValue`, `MemoryChunk::FromAddress` and the tagged and atomic field accessors go through it. On Fil-C, `SlotBase` stores a byte pointer instead of an `Address`, so slots into root tables and handle blocks keep their capability as well. A second tier holds smaller buffers that V8 also addresses by integer: assembler buffers and the embedded blob. Code that turned a real pointer into an integer and back now does the arithmetic on `char*`.

**Two stages.** Upstream `mksnapshot` generates builtins and then runs JavaScript with them to build the startup heap snapshot. A Fil-C process cannot run code it generates, so:

1. Stage 1 runs the CSA and Torque generators through Turboshaft as upstream does, then emits each optimized graph as C++ instead of running instruction selection.
2. Fil-C compiles those sources, together with the hand-written `ASM` replacements, into V8.
3. Stage 2 is a `mksnapshot` linked with the stage 1 builtins. It runs JavaScript to produce the startup heap snapshot.

**C++ emission.** The emitter works on the lowered Turboshaft graph: blocks become labels, phis become variables assigned on each edge, and branches and switches become `if`, `switch` and `goto`. Loads and stores of compressed tagged values add the cage base, whose pointer keeps its capability (WebEngine patches `0027` and `0029`). Root and external-reference accesses go through the isolate's tables, which already hold typed pointers (patches `0031` to `0038`).

**Calling convention.** All builtins share one C++ signature so that builtin-to-builtin tail calls can use `[[clang::musttail]]`, which Fil-C honors at `-O0` and `-O2`. The signature is the x64 register file: 16 word arguments `r0`–`r15` and 8 doubles `x0`–`x7`, passed by value. Each argument goes in the register its call descriptor names, so caller and callee agree for every interface descriptor without a per-builtin mapping. Four registers have fixed roles, as in V8's x64 code: `r4` is the shadow stack pointer, `r5` the caller's frame pointer, `r13` the isolate root and `r14` the cage base. Returns come back in `fret {r0, r2, x0, x1}` (rax, rdx, xmm0, xmm1). The header is `src/builtins/filc/filc-builtin-abi.h`, and it is the only header the generated sources include.

**Shadow stack.** JavaScript stack arguments and frames live on a Fil-C-allocated shadow stack laid out as V8's machine stack would be. A caller stores stack arguments at `sp` and restores its own `sp` after the call. The callee's prologue writes a return slot, which holds the address of the builtin's `FilcFrameInfo` in place of a return address. It then saves the caller's frame pointer and writes the fixed slots: context, function and argument count for JavaScript linkage, or the `STUB` frame marker otherwise. A caller frame slot `k` is therefore at `fp + 16 + 8k`, exactly as on x64, and `LoadFramePointer` and `CodeStubArguments` work unchanged. A tail call writes its stack arguments over the caller's incoming area and passes the caller's own `r5`.

**Words keep capabilities.** Word values are `char*`. Additions keep whichever operand carries a capability. Masks use `zandptr`, `zorptr` and `zxorptr`. So the cage base plus a compressed value stays a checked pointer, and so does a root-relative address. Multiplication, division and shifts yield integers. A memory access goes through the pointer directly when it is in bounds of its capability; otherwise `filc_v8_recover` asks the address registry, which traps for an address outside every registered range.

**Constants.** Heap constants and external references are resolved as `MacroAssemblerBase::IndirectLoadConstant` and `IndirectLoadExternalReference` do for isolate-independent code. That means a root slot, a builtin slot or a builtins constants table entry, each loaded relative to `r13`. An external reference becomes either `r13` plus an offset or a load from the external reference table. A call to another builtin is a direct call to `filc_builtin_<Name>`. A call to a C function goes through a function pointer of the call's machine signature, which Fil-C checks at the call.

**Frames and GC roots.** V8's moving collector must find and update tagged values held by running builtins. Each generated builtin keeps a frame record on a V8-visible shadow stack. The emitter spills tagged values live across a call that can collect garbage into that record and reloads them afterward. Turboshaft already knows which values are tagged and which calls are safepoints. `StackFrameIterator` walks the shadow records instead of the machine frame-pointer chain.

**Exceptions.** A call with a catch successor in the graph checks for the exception sentinel on return and branches to the handler block. Otherwise the builtin returns the sentinel to its caller, replacing handler-table unwinding.

## Order of work

1. Build `mksnapshot` with Fil-C and run its builtin generation under `--jitless`. Fix the Fil-C faults in V8's compiler and assembler as they appear. Done in patch `0546`: all builtins generate, and the run reaches the embedded blob.
2. Emit one simple builtin as C++, compile it with Fil-C, and call it through the new convention. Done in patch `0547`: `mksnapshot --filc-emit-builtins-dir=DIR` writes each CSA, Torque and bytecode-handler builtin to `DIR/<Name>.cc` and records coverage in `DIR/coverage.txt`. `ReturnReceiver` compiled by Fil-C returns its receiver with the capability intact and builds its shadow frame where V8 expects it. Calling from inside V8 waits for step 6.
3. Define the shadow frame record, the stack walker and the exception protocol on that builtin. Done in patch `0550`: `FilcFrameInfo` carries `kFilcFrameInfoMagic`, `fixed_slots`, `raw_slots`, and `gc_spill_slots`; `filc-cpp-emitter.cc` performs backward liveness on tagged SSA values and spills/reloads them around calls; `frames.cc` walks and visits shadow frames via `LookupFilcFrameInfo` and `IterateFilcShadowFrame`; and `tests/webengine/v8-filc-shadow-frame.cpp` verifies moving-GC relocation and exception unwinding on the emitted `ReturnReceiver.cc` at `-O0` and `-O2`.
4. Generalize the emitter over every Turboshaft operation the builtins use, then the bytecode handlers. Mostly done in `0547`: 1,688 of the 1,706 emitted builtins translate with no unsupported operation. Bytecode handlers dispatch by calling the dispatch table entry as a `BuiltinFn`, so the Fil-C dispatch table must hold the C++ entry points. The rest are 18 Wasm builtins that switch stacks (`LoadStackPointer`, `SetStackPointer`), which jitless V8 does not run, and one builtin that returns in a third XMM register.
5. Rewrite the 78 `ASM` builtins in C++, starting with `JSEntry`, CEntry and the interpreter entry trampoline. Done in patches `0551`–`0553`: all 78 / 78 `ASM` builtins are implemented in `src/builtins/filc/filc-asm-builtins.cc` (verified 100% against `builtins-definitions.h`, compiling cleanly at `-O0` and `-O2`, and passing `tests/webengine/v8-filc-asm-builtins.cpp`).
6. Add stage 2, link `QtWebEngineCore`, and run JavaScript. In progress: patch `0554` adds the master 2,137-entry `filc_builtin_table` (`src/builtins/filc/filc-builtin-table.cc`), hooks `Execution::Invoke` -> `filc_v8_js_entry` / `filc_v8_js_run_microtasks`, wires `Interpreter::filc_dispatch_table_`, and adds pure-C++ `.rodata` `.cc` embedded-blob emission in `EmbeddedFileWriter` (verified at `-O0` and `-O2` by `tests/webengine/v8-filc-builtin-table.cpp`). Patch `0555` compiles all 1,706 emitted C++ builtins, links them with pure-C++ `embedded-filc.o` and `snapshot-filc.o`, and passes `tests/webengine/v8-filc-js-smoke.cpp` (real JS arithmetic, closures, arrow functions, `Array.prototype.map`, and `Array.prototype.reduce` with clean teardown, `rc=0`). Patch `0556` wires the 64-shard `v8_filc_builtins` + `embedded.cc` pipeline into `v8/BUILD.gn`, fixes `Internals::ReadRawField`, `ExternalReferenceTable::AddAccessors`, `Managed<T>`, and `CallApiCallback` argument alignment, and runs the full V8 `d8` shell (`fib(15) = 610`, `Array.length`, `map`/`reduce`, `print(...)`, `rc=0`). Patch `0557` fixes `PointerWithPayload`, `BuiltinArguments` extra slots, `HandlerTable` `try`/`catch`/`finally` dispatch, `Error` stack trace walking, tagged C-call arguments, `MicrotaskQueue` capability recovery, `RegExp` exec vectors, and `libc_mem*`/`StringWriteToFlat*` capability recovery so `d8` passes classes, object literals, `JSON.stringify`/`JSON.parse`, `Array.prototype.join`, `Map`/`Set`, `try`/`catch`/`finally`, `RegExp.exec`, and `Promise.resolve().then(...)` (`rc=0`). Next: finish linking `QtWebEngineCore` and fix `ResumeGeneratorTrampoline` for generators / `async`/`await`.
