# Qt 6.12.1 module status on Fil-C

This inventory tracks the open-source Qt 6.12.1 modules on x86-64 Linux. The driver pins the 41 archives published in the release index and the matching Git tags for CoAP, MQTT, and OPC UA. [Release archives](https://download.qt.io/official_releases/qt/6.12/6.12.1/submodules/) · [Qt supermodule inventory](https://raw.githubusercontent.com/qt/qt5/v6.12.1/.gitmodules)

## Runtime checks

| Upstream repository | Verified behavior |
| --- | --- |
| `qt3d` | Entity and transform operations, vertex buffer updates, and cuboid and background pixel readback through both the OpenGL and RHI renderers on Mesa softpipe and Intel Iris |
| `qt5compat` | Encoding and decoding with a legacy text codec |
| `qtbase` | Widgets on X11 and Wayland, explicit and inherited worker thread priorities, SQLite, D-Bus, TLS, and CUPS printing in the applicable profiles |
| `qtcanvaspainter` | SVG path parsing and coordinate transformations through the Canvas Painter library |
| `qtcharts` | Rendering a line series into an image through Qt Widgets and reading back its pixels |
| `qtcoap` | Confirmable CoAP GET and payload readback over UDP loopback |
| `qtconnectivity` | Bluetooth address and NFC record operations |
| `qtdatavis3d` | Scatter data insertion, removal, and position readback |
| `qtdeclarative` | QML interpretation and ahead-of-time compilation, JavaScript, bindings, and Qt Quick rendering and animation |
| `qtgraphs` | Updating 2D line data and inserting and removing 3D scatter data |
| `qtgrpc` | Fil-C C++ and Qt code generation, unary loopback RPCs from a generated client over cleartext HTTP/2 and TLS, certificate verification, QML HTTP/2 channel creation, Qt Core and Gui type registration, and serialization of a well-known `Any` message and a gRPC status |
| `qthttpserver` | HTTP request routing and response body readback on loopback |
| `qtimageformats` | TGA image decoding through the installed image plugin |
| `qtlanguageserver` | A framed JSON-RPC notification delivered in two stream fragments |
| `qtlocation` | Discovery of the offline mapping plugin and setting a QML Map's center coordinate |
| `qtlottie` | Loading a local Lottie animation through QML and reading back its frame rate and final frame |
| `qtmqtt` | MQTT 3.1.1 connection and QoS 0 publish over TCP loopback |
| `qtmultimedia` | Decoding a mono PCM WAV through the Fil-C FFmpeg 8.0.1 plugin |
| `qtnetworkauth` | Construction and configuration of the OAuth 2 authorization code flow |
| `qtopcua` | Loading the open62541 backend, starting the Fil-C datatype generator, and opening a real loopback session to read `ServerStatus.CurrentTime` |
| `qtopenapi` | A generated Qt C++ client compiled and ran with Fil-C |
| `qtpdf` | JPEG pixel readback through PDFium, loading a document in a Qt Widgets PDF view, and reading its page count through Qt Quick |
| `qtpositioning` | Coordinate construction, distance, and geodesic projection |
| `qtquick3d` | QML model and camera creation, scene position calculation, cube and background pixel readback through Mesa softpipe and Intel Iris, and view teardown |
| `qtquick3dphysics` | A QML rigid body moved under simulated gravity |
| `qtquickeffectmaker` | Editor startup under Xvfb, shader editing through the Fil-C effect manager, project save and reopen, and export of QML, GLSL, valid QSB packages, and a resource manifest |
| `qtquicktimeline` | QML component registration, creation, and frame property updates |
| `qtremoteobjects` | Dynamic replica initialization over a Unix socket and execution of the Fil-C `repc` generator |
| `qtscxml` | Loading a state machine, submitting an event, and reaching the final state |
| `qtsensors` | Sensor, reading, and filter objects |
| `qtserialbus` | CAN frame operations, virtual CAN plugin discovery, and Modbus register storage |
| `qtserialport` | Serial I/O through a Linux pseudoterminal |
| `qtshadertools` | Compilation of GLSL into SPIR-V and GLSL at runtime |
| `qtspeech` | Voice discovery and PCM synthesis through the mock engine and through the Fil-C Flite 2.2 engine |
| `qtsvg` | Pixel readback through the SVG renderer and image plugin, plus SVG widget loading |
| `qttasktree` | Sequential task execution and propagation of task results |
| `qttools` | Fil-C `lrelease` and `lupdate` run, and the Fil-C Help Generator created a compressed help database |
| `qttranslations` | Fil-C `lrelease` generated the catalogs, and `QTranslator` loaded the German catalog |
| `qtvirtualkeyboard` | Preedit and commit in Qt Widgets, Qt Quick input panel focus, key presses and repeats, password preview behavior, Shift, and symbol mode |
| `qtwayland` | Creation of the Wayland compositor and its Unix socket in a temporary runtime directory. The headless compositor did not initialize EGL |
| `qtwebchannel` | Object registration and initialization over a local test transport |
| `qtwebsockets` | Client and server handshake and text echo on loopback |

Fil-C Protobuf 36.1 round-tripped an arena-backed message, preserved inline and heap-backed repeated fields when moving messages, and generated code from schemas with options. The Qt Protobuf generator processed all ten well-known schemas. The Qt Core, Gui, and well-known type modules built and installed. [Abseil patch](../patches/abseil/0001-disable-refactoring-annotation-on-filc.patch) · [Protobuf patches](../patches/protobuf)

Chromium's `base` target built with Fil-C. On Fil-C, `base::ProtectedMemory` puts each payload and its writer count in a separate anonymous mapping. The last writer restores read-only permissions. A linked runtime check passed 20 runs covering CPU initialization, function pointer readback, nested and overlapping writers, and read-only permissions for unrelated mappings and for closed write scopes. [Protected memory patch](../patches/qtwebengine/0008-use-mapped-protected-memory-on-filc.patch)

V8's POSIX page allocator retains the original Fil-C mapping until the allocation is freed. Alignment padding and pages released during shrinking stay inaccessible. V8 also uses `zstack_top` for its per-thread stack bound. The linked `v8_filc_page_allocator_smoke` passed 20 runs covering page alignment, permission changes, zeroing on decommit, capability revocation on free, and stack bounds on the main and worker threads. [V8 page reservation patch](../patches/qtwebengine/0009-preserve-v8-page-reservations-on-filc.patch)

Oilpan passes its original reservation pointer into V8's bounded allocator. The allocator derives checked subregion pointers for allocation, growth, and release. Its regression checks fixed-address allocation and zeroing on reuse. A linked Oilpan probe initialized the cage, committed its age table, and allocated and freed a page. [Oilpan page capability patch](../patches/qtwebengine/0010-preserve-oilpan-page-capabilities-on-filc.patch)

The Fil-C target uses full pointers for Oilpan members. The caged heap, young generation, V8 JavaScript pointer compression, and V8 sandbox remain enabled. All seven `cppgc_base` objects compiled individually. The linked allocator and member smoke test passed 20 runs, and a linked Oilpan probe read and wrote the age table and followed a finalizer link with its capability intact. [Oilpan member capability patch](../patches/qtwebengine/0011-preserve-oilpan-member-capabilities-on-filc.patch)

Oilpan omits Clang plugin annotations on Fil-C because accessing an annotated field triggered an unsupported LLVM intrinsic. The Fil-C build disables Chrome's Clang plugins and still enforces stack-only allocation. With the annotations omitted, the tagged members Blink uses for DOM parent and shadow-host references passed 20 optimized and 20 unoptimized smoke runs. The checks covered pointer capabilities in accessors and visitor tracing, tag selection, and null members. A separately linked probe exercised changing both tags through the setter. [Oilpan annotation patch](../patches/qtwebengine/0012-skip-unsupported-oilpan-plugin-annotations-on-filc.patch)

Oilpan's conservative heap visitor preserves pointer capabilities when scanning partially constructed objects on Fil-C. It visits full pointer slots and skips integer words, nulls, and partial trailing slots. The linked probe reproduced capability loss in the original visitor. The patched visitor reported exactly one valid reference when the object contained both a pointer and an integer with the same address. The slot regression passed 20 optimized and 20 unoptimized runs. [Oilpan conservative visitor patch](../patches/qtwebengine/0013-preserve-oilpan-conservative-pointer-slots-on-filc.patch)

Oilpan's object-start bitmap derives header pointers from its page reservation. The regression reproduced capability loss in the original lookup. The patched bitmap passed 20 optimized and 20 unoptimized runs covering interior-pointer lookup, atomic reads, and iteration. A linked probe traced a managed object from an interior pointer through the actual heap lookup and ignored an integer with the same address. [Oilpan object-header patch](../patches/qtwebengine/0014-preserve-oilpan-object-header-capabilities-on-filc.patch)

V8's POSIX address subspaces derive Fil-C page pointers from their original mapping after checking the entire requested range. Before the fix, allocating a writable page in a nested subspace triggered a Fil-C capability error in `mprotect`. The linked regression covers permission changes, discard, decommit and reuse, and shared mappings while checking that the adjacent guard page stays inaccessible. It passed 20 runs each with the test and reservation code built at `-O3` and `-O0`. [V8 address subspace patch](../patches/qtwebengine/0015-preserve-v8-address-subspace-capabilities-on-filc.patch)

V8's page allocator adapter returns a pointer carrying the original mapping capability for a fully reserved subspace on Fil-C. The regression reproduced capability loss in the old adapter. It passed 20 runs each at `-O3` and `-O0` with usable pointers, inaccessible guard pages, and zeroed pages on reuse after shrink and free. [V8 page allocator adapter patch](../patches/qtwebengine/0016-preserve-v8-page-allocator-adapter-capabilities-on-filc.patch)

V8's top-level virtual address space retains the capabilities for its private and shared mappings until release. A single numeric allocation and permission change reproduced a Fil-C error in `mprotect`. The same operation through V8's pointer-based allocator passed with identical size and alignment. The fix lets peer address-space instances operate on checked ranges, keeps mappings alive across a Fil-C collection, and supports allocation and release in the mapped portion of an emulated subspace. The regression passed 20 times each with the test and address-space code built at `-O3` and `-O0`. [V8 top-level mapping patch](../patches/qtwebengine/0017-preserve-v8-root-mapping-capabilities-on-filc.patch)

V8's emulated subspace retains the capability for its backing reservation and passes through the capability for separate mappings. Before the fix, requesting one writable page through the page allocator returned null because the emulated subspace inherited the default pointer allocator. The GN regression passed 20 runs each at `-O3` and `-O0` and covered page reuse, guard permissions, and capability revocation. It used a controlled parent for placement outside the backing reservation because the Fil-C POSIX allocator ignores address hints. With the isolated Fil-C teardown patch, a linked probe initialized both the full and forced partial sandbox, allocated a writable page in each, and tore each down successfully 10 times. [V8 emulated subspace patch](../patches/qtwebengine/0018-preserve-v8-emulated-subspace-capabilities-on-filc.patch)

A linked probe reserved V8's configured 1 TiB sandbox span and both 64 GiB guards and read and wrote pages at each end of the usable range. Fil-C 0.687's `munmap` implementation hit an assertion during teardown. The experimental runtime patch retries its fixed anonymous remap with `MAP_NORESERVE` on Linux after `ENOMEM`. With the patched runtime loaded in isolation, the V8 probe completed teardown ten times and the page allocator smoke passed twenty runs. The direct mapping regression confirmed capability revocation on release, and ten upstream Fil-C mapping tests passed. This verifies reservation teardown on a Linux host that honors `MAP_NORESERVE`. [Fil-C runtime patch](../patches/filc/0001-retry-teardown-with-map-noreserve.patch) · [Fil-C 0.687 source](https://github.com/pizlonator/fil-c/tree/v0.687)

## Remaining module work

- Virtual Keyboard handwriting and additional keyboard layouts still need runtime checks.
- Qt Declarative's Quick Test, Quick Widgets, Quick Layouts, Quick Shapes, Quick Vector Image, Quick Controls 2, QML Network, `Qt.labs.folderlistmodel`, and the `QtCore` QML module are staged. The Fil-C configuration disables native QV4 JIT.
- Qt Speech's Speech Dispatcher backend still needs runtime verification.
- Qt Quick Effect Maker's editor interactions still need UI-level testing. Qt Tools was built with QDoc disabled. Build verification is pending for `qtdoc` and `qtwebview`.
- Qt PDF uses the pinned Qt WebEngine source and Chromium tree. The Qt source identifies itself as 6.12.0 alpha. The build used the experimental `QT_FILC_PDF_USE_PLATFORM_ALLOCATOR` option. A fresh source preparation, Qt PDF configure, and Fil-C GN run also passed. [Qt PDF patches](../patches/qtwebengine) · [Qt WebEngine revision](https://github.com/qt/qtwebengine/tree/d4735ce2f841ffbe7cbac9ee7fd954f00514825f) · [Chromium revision](https://github.com/qt/qtwebengine-chromium/tree/71a2fa55e2e2f5a5d6567aac93bda8775fc7b084)
- Qt WebEngine Core, Widgets, and Quick passed CMake configuration, and Fil-C GN generated the Core build with the staged NSS and NSPR libraries. PartitionAlloc and V8's base library compiled. The regular V8 heap build encountered the native register and stack walker. The standalone replacement probes passed, and full WebEngine linking and browser startup remain unverified. [PartitionAlloc toolchain patch](../patches/qtwebengine/0005-select-partition-alloc-stack-support-by-toolchain.patch) · [Stack-root experiment](#webengine-stack-root-experiment)
- The V8 platform library built, and the standalone BigInt library passed all eight upstream test groups after selecting V8's portable digit division for Fil-C. [BigInt patch](../patches/qtwebengine/0007-use-portable-v8-bigint-division-on-filc.patch) · [Pinned BigInt tests](https://github.com/v8/v8/blob/b7ed978e41b4bac7802b206404d0e2f3d09f31ac/test/bigint/bigint-shell.cc)
- Chromium's BoringSSL built with its portable implementations for the Fil-C toolchain. The resulting library matched the AES-128-GCM and SHA-256 known answers. The pinned Qt build leaves the full Chromium BoringSSL test suite disabled. [BoringSSL toolchain patch](../patches/qtwebengine/0006-select-portable-boringssl-for-filc.patch) · [BoringSSL AES-GCM test vectors](https://boringssl.googlesource.com/boringssl/+/e8c862cf1421/crypto/cipher/test/aes_128_gcm_tests.txt)
- Qt WebEngine needs NSS in addition to NSPR. NSPR 4.41 passes its upstream atomic operations test and a Fil-C regression for arena allocation, growth, and release. NSS 3.134 matches SHA-256 and AES-GCM known answers, reports TLS 1.3 support, and creates and reopens a SQLite certificate database. The AES-GCM test passed with hardware acceleration enabled and disabled. The full upstream NSS cryptographic suite is pending. [NSS patches](../patches/nss) · [Qt WebEngine platform notes](https://doc.qt.io/qt-6/qtwebengine-platform-notes.html)
- `qtactiveqt` targets Windows. `qtqa` and `qtrepotools` provide upstream QA and repository tools. [Qt module catalog](https://doc.qt.io/qt-6/qtmodules.html)

## Local build paths

The add-on install used for the smoke tests is `build/qt-addons-stage`. Build and test logs are in `build/qt-addons/logs`.

Qt Declarative uses `build/qtdeclarative-graphics-build`. The Protobuf compiler build uses `build/qt-grpc-deps/protobuf` and installs into `build/qt-grpc-deps/stage`. The installed Qt PDF build uses `build/qt-addons/qtpdf-filc-gn`, and the clean source and GN check use `build/qtwebengine-source` and `build/qt-addons/qtpdf-prepared-config`. The WebEngine Core GN build uses `build/qt-addons/webengine-config-resumed`.

The Qt gRPC and Protobuf smoke results are in `build/qt-addons/logs/resume-test-grpc-codegen.log`.

The generated Qt gRPC client completed calls against an independent loopback peer over cleartext and TLS. The custom TLS configuration advertised `h2` and trusted the temporary peer certificate explicitly. The default trust configuration rejected that certificate. Results are in `build/port-tests/grpc-loopback`. [Qt GRPC client guide](https://doc.qt.io/qt-6.12/qtgrpc-clientguide-example.html)

The Quick Effect Maker edit, save, reopen, and export check is recorded in `build/port-tests/qqem-export/edit-export.log`.

The `test-qt3d-render` and `test-quick3d-render` commands passed on Xvfb with Mesa softpipe and on X11 with Mesa 24.3.4 Iris on Intel Lunar Lake. The captures checked mesh and background pixels, and the tests checked the selected OpenGL renderer name. The logs are in `build/qt-addons/logs/continue-test-qt3d-render-*.log` and `build/qt-addons/logs/continue-test-quick3d-render-*.log`. [Quick 3D wrapper patch](../patches/qtquick3d/0002-preserve-js-wrapper-pointer.patch)

The Virtual Keyboard input panel check is recorded in `build/qt-addons/logs/continue-virtualkeyboard-driver.log`. The Fil-C QtCore build applies explicit thread priorities in the worker before its user code starts. The idle-priority check observed `SCHED_IDLE` in the worker. The static QtCore regressions passed and are recorded in `build/qt-addons/logs/continue-static-qtcore-tests.log`. [QtCore thread priority patch](../patches/qtbase/0007-apply-thread-priority-after-creation-on-filc.patch)

## WebEngine stack-root experiment

The current standalone probes use Fil-C 0.687 with the compiler and runtime patches through `0010` and the Qt WebEngine patches through `0022`. Set `v8_enable_filc_stack_root_probe=true` in the configured GN build and build `v8_filc_stack_root_smoke` with the patched compiler and `stdfil.h`. Run it with the corresponding `libpizlo.so`. The C regression scripts accept `FILC_PROBE_CC`, `FILC_RUNTIME_LIBDIR`, and `FILC_RUNTIME_INCLUDE` for those same artifacts. [Fil-C patch series](../patches/filc) · [WebEngine patch series](../patches/qtwebengine) · [Fil-C regression scripts](../tests/filc)

From the WebEngine Core GN output directory, `ninja -j1 obj/v8/v8_heap_base/v8_heap_base_jumbo_1.o` reproduced `Invalid directive: .globl` on `PushAllRegistersAndIterateStack` in three runs. Compiling the x64 trampoline file by itself with Fil-C 0.687 yields the same diagnostic, down to a source file containing only `asm(".globl PushAllRegistersAndIterateStack\n");`. Native Clang compiled the full trampoline, and Fil-C compiled a checked function-level `nop`. The logs and reduced probes are in `build/port-tests/v8-stack-walker`. [Fil-C inline assembly](https://fil-c.org/inlineasm)

Oilpan needs live references from the active stack and registered background stacks. A probe passed ten times each at `-O0` and `-O2`, verifying that `zstack_scan` reports frame metadata on the calling thread and that `zstack_pointer`, `zstack_limit`, and `zstack_top` return addresses without dereferenceable capabilities. Fil-C's collector tracks allocation bases in its frame metadata. The compiler fixture shows two distinct interior addresses live across a call with the same base in both frame root slots. Oilpan needs those distinct addresses to mark individual objects inside its arena. The public Fil-C 0.687 interface lacks a way to obtain them at the V8 stack-walker seam. [Compiler fixture](../tests/filc/stack-root-offsets.c) · [Fil-C stack API](https://fil-c.org/stdfil#zstack_scan) · [Oilpan library](https://v8.dev/blog/oilpan-library)

To inspect the frame root slots, run `/opt/fil/bin/filcc -O2 -S -emit-llvm tests/filc/stack-root-offsets.c -o build/stack-root-offsets.ll`. In the generated function body, the calls to `use_pointer` carry each interior address and its allocation base. The stores to the frame's lower-bound slots carry only the shared base. The separate-allocation control recorded two different bases.

A replacement needs to preserve object-level roots across the current thread's collection marker and the registered background-thread markers. The end-to-end regression should collect while separate objects in one arena are reachable only through those stacks, then verify that both survive and can be collected after their roots are cleared.

An opt-in Fil-C compiler experiment records pointer addresses alongside the existing frame roots. The baseline saw neither interior pointer in one arena. With the extra slots enabled, the probe saw both, ignored an integer with an address in the same arena, and confirmed that the roots disappeared from the scan after the owning frame returned. The worker captured its roots on its own thread and published the result before blocking. [Compiler experiment](../patches/filc/0002-experimental-record-stack-root-addresses.patch)

For an indexed stack array, the probe also needed the payload address that pairs with Fil-C's separate stack pointer metadata. Removing that one compiler store reproduced the missing roots at both optimization levels. The complete fixture passed 20 runs each at `-O0` and `-O2`. It uses a native test observer limited to the fixture frames. [Snapshot regression](../tests/filc/stack-root-snapshot)

Run `FILC_PROBE_CC=/path/to/patched/filcc tests/filc/stack-root-snapshot/run.sh` with a compiler built from the experimental patch. The native observer defaults to the isolated v0.687 headers in `build/port-tests/filc-large-reservation`. Set `FILC_RUNTIME_PROBE_BUILD` for a different header staging directory with the same layout. The compiler build and test logs are in `build/port-tests/v8-filc-precise-stack-roots`.

The next Fil-C patch gives instrumented frames an explicit layout tag and adds the experimental `zstack_root_offsets` runtime call. The tag fits in the existing origin descriptor padding and leaves its size and lower count unchanged. The original layout covered frames without `setjmp`. The runtime checks the supplied arena capability and range, then writes numeric offsets within the caller's output capacity. The fixture compiled with the earlier, untagged instrumentation missed both interior roots. With the tag, the regression passed 20 runs each at `-O0` and `-O2` with instrumented, stock, and native frames on both threads. It also checked indexed stack slots, output capability clearing, truncated output, and rejection of invalid arena and output arguments. [Runtime patch](../patches/filc/0003-experimental-stack-root-offsets-api.patch) · [Runtime regression](../tests/filc/stack-root-runtime)

An isolated linked Oilpan probe passed the returned offsets into its conservative trace visitor. The untagged build missed both interior roots. With the layout tag, the visitor traced the two distinct managed objects in the same cage.

The runtime returns recorded roots from the calling thread. Frame slots can retain earlier pointer values until reuse. To run the runtime fixture, set `FILC_PROBE_CC`, `FILC_RUNTIME_LIBDIR`, and `FILC_RUNTIME_INCLUDE` to the patched compiler, runtime library directory, and header directory, then run `tests/filc/stack-root-runtime/run.sh`. Set `FILC_PRE_MARKER_CC` to the previous experimental compiler to include the untagged control. The isolated builds and results are in `build/port-tests/v8-filc-stack-root-runtime`.

The opt-in `v8_filc_stack_root_smoke` target uses V8's actual `Stack` markers with the experimental Fil-C runtime. It snapshots the current thread at marker entry and lets a parked worker publish its own snapshot. V8 derives visitor pointers from the arena capability. The regression passed 100 runs each at `-O0` and `-O2` and another 20 as a GN-built executable. It covered nested marker restoration and removal of a worker's snapshot after it returns. A linked Oilpan probe traced both managed objects through the V8 marker in 10 runs. [V8 marker patch](../patches/qtwebengine/0019-probe-filc-stack-root-markers.patch)

The optimized nested fixture initially lost a constant-offset pointer because the compiler computed it again after the marker. The Fil-C compiler experiment now moves that address calculation before a branch when the base is already available, the paths converge, and a call between the branch and the join can observe roots. It excludes cyclic regions and bases loaded after the snapshot. The reduced fixture passed 20 runs per scenario at `-O0` and `-O2`, including an unused branch and a loop as controls. [Compiler patch](../patches/filc/0004-retain-root-addresses-across-branches.patch) · [Rematerialization regression](../tests/filc/stack-root-rematerialization)

The standalone GN target exercises the original constant-offset pointer. After compiler patch `0004`, the optimized linked fixture and the rebuilt GN executable each passed 30 runs. The compiler flags, LLVM IR, and probe logs are in `build/port-tests/v8-filc-rematerialized-root`. [V8 regression update](../patches/qtwebengine/0020-exercise-rematerialized-v8-stack-roots.patch)

A linked probe kept full `Tagged<Object>` and compressed `Tagged_t` values live across a snapshot call. V8 decoded the compressed value correctly, but the Fil-C runtime reported only the raw-pointer control. The opt-in V8 marker can now receive explicitly scoped strong tagged roots. It decodes compressed values with V8's field decoder, checks the result against the configured arena, and derives the visitor pointer from that arena's capability. The regression passed 20 runs each at `-O0` and `-O2` and 20 as a GN-built executable. It checks scope exit, nested scopes, isolation between `Stack` instances, and worker publication. It rejects Smis, weak or cleared references, and addresses outside the configured arena. [Tagged root patch](../patches/qtwebengine/0021-register-explicit-filc-tagged-stack-roots.patch)

Whole-WebEngine integration still needs a strategy for registering live numeric references at V8 call sites, for other rematerialized pointers, and for physical stack-position filters. The tagged and raw probe logs are in `build/port-tests/v8-filc-tagged-roots`.

A stock Fil-C caller kept an argument's allocation alive, while the instrumented callee's optimized snapshot missed the interior address. When the snapshot experiment is enabled, the callee now records incoming pointer addresses and their lower bounds after decoding its arguments. The mixed-compiler regression passed 20 runs per case at `-O0` and `-O2` for a direct argument, two pointer fields in a small aggregate, and a fixed argument to a variadic function. The original C++ probe recovered the raw root in 10 runs. The GN-built V8 marker smoke passed 30 runs with the patched compiler. Emitted IR matched the previous compiler when the experiment was disabled. Logs are in `build/port-tests/v8-filc-incoming-root`. [Compiler patch](../patches/filc/0005-record-incoming-stack-root-addresses.patch) · [Incoming-argument regression](../tests/filc/stack-root-incoming-arguments)

An inline copy to a non-escaping stack slot could preserve a pointer's capability while leaving its address absent from the snapshot. The compiler experiment now records the destination words alongside the copied capability metadata after the move. The mixed-compiler regression passed 20 runs per case at `-O0` and `-O2` for single and paired copies, an overlapping move, and an integer containing the same address bits. The partial-copy control passed 20 runs at `-O0`. At `-O2`, the frontend lowers that control to a scalar byte store, which follows Fil-C's scalar-store semantics and preserves the original capability. The rebuilt GN V8 marker smoke passed 30 runs, and the fixture's LLVM IR matched the previous compiler at both optimization levels with the experiment disabled. Set `FILC_BEFORE_COPIES_CC` to the compiler with patches through `0005` to include the failing baseline in the regression runner. Logs are in `build/port-tests/v8-filc-copied-roots`. [Compiler patch](../patches/filc/0006-record-copied-stack-root-addresses.patch) · [Copy regression](../tests/filc/stack-root-copies)

An integer store to a non-escaping pointer slot could change the pointer from arena offset 17 to offset 18 while the snapshot still reported 17. The compiler experiment now pairs the current payload word with its capability after the store. The mixed-compiler regression passed 20 runs per case at `-O0` and `-O2` for a byte store, a full-word store, and a store into a slot without a capability. At `-O2`, another frame slot can still hold the original address. The rebuilt GN V8 marker smoke passed 30 runs, and the fixture's LLVM IR matched the previous compiler at both optimization levels with the experiment disabled. Set `FILC_BEFORE_SCALAR_CC` to the compiler with patches through `0006` to include the failing baseline. Logs are in `build/port-tests/v8-filc-scalar-root-stores`. [Compiler patch](../patches/filc/0007-record-stack-root-addresses-after-scalar-stores.patch) · [Store regression](../tests/filc/stack-root-copies)

A scoped array left its addresses in the snapshot after LLVM ended its lifetime. The same array could reuse the frame slot of an incoming pointer that was still live. With the snapshot experiment enabled, the compiler now clears the array's recorded addresses at the lifetime marker and accounts for recorded arguments when assigning frame slots. The mixed-compiler regression passed 20 runs each at `-O1` and `-O2`, capturing all three roots inside the scope and only the live argument afterward. The `-O0` fixture emits no lifetime marker for this scope. The rebuilt GN V8 marker smoke passed 30 runs, and the fixture's LLVM IR matched the previous compiler at `-O1` and `-O2` with the experiment disabled. Set `FILC_BEFORE_LIFETIME_CC` to the compiler with patches through `0007` to include the failing baseline. Logs are in `build/port-tests/v8-filc-stack-root-lifetimes`. [Compiler patch](../patches/filc/0008-respect-stack-root-slot-lifetimes.patch) · [Lifetime regression](../tests/filc/stack-root-copies)

Tagged `setjmp` frames now save and restore recorded addresses alongside their capabilities. A control runtime that only recognized the new tag reported arena offset 18 after `siglongjmp`. Restoring the addresses recovered offset 17 and dropped the root from the unwound child frame. The new tag lets older runtimes skip these frames while continuing to read the original layout. The regression passed 20 runs at each of `-O0`, `-O1`, and `-O2` with a root passed at the observation call. Restoration across frame-slot reuse passed 20 runs each at `-O1` and `-O2`. LLVM IR matched the previous compiler with the experiment disabled, and the rebuilt GN V8 marker smoke passed 30 runs. Logs are in `build/port-tests/v8-filc-stack-root-setjmp`. [Compiler and runtime patch](../patches/filc/0009-restore-stack-root-addresses-across-longjmp.patch) · [Jump regression](../tests/filc/stack-root-setjmp)

The Fil-C stack-root experiment now marks fixed-size locals that the compiler lowers to GC allocations. When a recorded frame slot points to the base of a marked allocation of at most 10,000 bytes, the runtime checks its direct pointer slots. The regression recovered plain and atomic pointers and pointers copied by an overlapping move. It also checked an integer with identical address bits, ordinary heap storage, and the snapshot after the owning frame returned. Each case passed 20 runs at `-O0`, `-O1`, and `-O2`. The runtime regression also found the surviving root and dropped the child root after `longjmp` at `-O0` and `-O2`. Set `FILC_BEFORE_PROMOTED_CC` to the compiler with patches through `0009` to include the failing baseline. [Compiler and runtime patch](../patches/filc/0010-scan-pointer-slots-in-promoted-locals.patch) · [Copy regression](../tests/filc/stack-root-copies) · [Runtime regression](../tests/filc/stack-root-runtime)

The expanded scan exposed a scoped V8 registration to other `Stack` instances on the same thread. The scope now stores an arena offset, and its owning `Stack` derives the visitor pointer from the arena capability. The existing isolation check reproduced the leak with the patched runtime and passed 30 runs after the V8 rebuild. Logs for the promoted-local and V8 regressions are in `build/port-tests/v8-filc-promoted-root-slots`. [V8 patch](../patches/qtwebengine/0022-store-explicit-filc-stack-roots-as-offsets.patch)

A promoted local could keep reporting a root after LLVM ended its lifetime. The compiler experiment now clears the bounded allocation and its pointer metadata at the lifetime marker. The regression verifies that two distinct roots disappear at scope exit on consecutive loop iterations. It passed 20 runs at each of `-O1` and `-O2`. Set `FILC_BEFORE_PROMOTED_LIFETIME_CC` to the compiler with patches through `0010` to include the failing baseline. The GN-built V8 marker test reported a root both inside and after the scope with the baseline compiler. The patched build saw the root only inside the scope in 30 runs. [Compiler patch](../patches/filc/0011-clear-expired-promoted-stack-slots.patch) · [Copy regression](../tests/filc/stack-root-copies) · [V8 regression](../patches/qtwebengine/0023-test-promoted-filc-stack-root-lifetimes.patch)

Functions with a returns-twice call retain conservative behavior so a nonlocal jump can resume with the saved local values. A separate pointer temporary can still leave a conservative root in another frame slot after its last use. That case remains reproducible at `-O1` and `-O2`. Its reproducer and the validation logs are in `build/port-tests/v8-filc-promoted-root-lifetimes`.

## Other WebEngine test logs

The V8 BigInt runtime results are in `build/port-tests/v8-bigint/runtime-patched.log`.

From the WebEngine Core GN output directory, run `ninja v8_filc_page_allocator_smoke` and `./v8_filc_page_allocator_smoke`. The allocator and Oilpan probe logs are in `build/port-tests/v8-page-allocator` and `build/port-tests/v8-bounded-page-allocator`.

The full-pointer Oilpan results are in `build/port-tests/oilpan-member-storage/smoke.log` and `build/port-tests/oilpan-member-storage/finalizer-runtime.log`.

The tagged-member and annotation results are in `build/port-tests/oilpan-tagged-members`.

The conservative heap visitor results are in `build/port-tests/oilpan-conservative-visitor`.

The object-start bitmap and linked heap lookup results are in `build/port-tests/oilpan-object-lookup`.

The V8 address subspace regression and baseline failure are recorded in `build/port-tests/v8-address-subspace`.

The V8 page allocator adapter regression, sandbox-sized reservation probe, and Linux remap results are in `build/port-tests/v8-page-allocator-adapter`.

The top-level mapping regression, single-thread reproduction, and pointer-based control are in `build/port-tests/v8-root-address-space`.

The one-page emulated allocation repro, GN regression logs, and linked sandbox probe are in `build/port-tests/v8-emulated-subspace`.

The isolated Fil-C runtime build and verification logs are in `build/port-tests/filc-large-reservation`. The standalone regression touches two pages in a 1.125 TiB virtual reservation and checks that releasing it revokes both capabilities. Build it with `/opt/fil/bin/filcc -O2 -g tests/filc/large-mapping-lifetime.c -o build/large-mapping-lifetime`. To test a rebuilt dynamic runtime, run `/opt/fil/lib/ld-fil1-x86_64.so --library-path "$FILC_RUNTIME_DIR:/opt/fil/lib" build/large-mapping-lifetime` with `FILC_RUNTIME_DIR` set to the directory containing that build's `libpizlo.so`. [Mapping lifetime regression](../tests/filc/large-mapping-lifetime.c)

The Chromium `base` build and protected-memory runtime check are recorded in `build/qt-addons/logs/webengine-protected-memory-base-final.log` and `build/qt-addons/logs/webengine-protected-memory-runtime.log`. The BoringSSL smoke results are in `build/port-tests/boringssl/portable.log`.

The `build-nss` and `test-nss` commands use the NSS 3.134 source and install under `build/qt-addons/webengine-tool-sources`. The headers and libraries from `build-nspr` are in `build/qt-addons/webengine-deps`.
