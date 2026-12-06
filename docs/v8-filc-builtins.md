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

**Calling convention.** All builtins share one C++ signature so that builtin-to-builtin tail calls can use `[[clang::musttail]]`, which Fil-C honors at `-O0` and `-O2`. Register parameters from the interface descriptors become ordinary arguments. JavaScript stack arguments live in a Fil-C-allocated argument area that the frame records.

**Frames and GC roots.** V8's moving collector must find and update tagged values held by running builtins. Each generated builtin keeps a frame record on a V8-visible shadow stack. The emitter spills tagged values live across a call that can collect garbage into that record and reloads them afterward. Turboshaft already knows which values are tagged and which calls are safepoints. `StackFrameIterator` walks the shadow records instead of the machine frame-pointer chain.

**Exceptions.** A call with a catch successor in the graph checks for the exception sentinel on return and branches to the handler block. Otherwise the builtin returns the sentinel to its caller, replacing handler-table unwinding.

## Order of work

1. Build `mksnapshot` with Fil-C and run its builtin generation under `--jitless`. Fix the Fil-C faults in V8's compiler and assembler as they appear. Done in patch `0546`: all builtins generate, and the run reaches the embedded blob.
2. Emit one simple builtin as C++, compile it with Fil-C, and call it from V8 through the new convention.
3. Define the shadow frame record, the stack walker and the exception protocol on that builtin.
4. Generalize the emitter over every Turboshaft operation the builtins use, then the bytecode handlers.
5. Rewrite the 78 `ASM` builtins in C++, starting with `JSEntry`, CEntry and the interpreter entry trampoline.
6. Add stage 2, link `QtWebEngineCore`, and run JavaScript.
