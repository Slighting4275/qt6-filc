# Qt to Fil-C checkpoint

The port resumed on 2026-12-02 from the WebEngine checkpoint at patch `0214`. The Linux inventory has smoke coverage for all 43 runtime repositories. Qt WebEngine loads pages and runs their scripts, DOM events, timers, `fetch` and a second navigation in a Fil-C renderer (patch `0576`). The Widgets, Quick and WebView browser views render under Xvfb (patch `0578`). Installed QDoc passed its C++ documentation fixture against rebuilt libclang. The native QML JIT stays disabled by design, because Fil-C rejects executable mappings. [Qt module status](qt-module-status.md)

Work resumed on 2026-12-03 from the checkpoint through `0389`. Both profiles verify the native CSS property class generator, pass the linked CSS keyword mappings, and compile the stylesheet and speech observable-array bindings. The computed-style initial-value header compiles in both profiles.

The published checkpoint runs through WebEngine patch `0580` and Fil-C patch `0024`. Patches `0526`–`0529` were published as `b5c4538` on 2026-12-04, and `0530`–`0540` followed the same evening. Patches `0542` to `0545` followed on 2026-12-05, `0546`–`0548` on 2026-12-06, `0549`–`0557` on 2026-12-07, `0558` on 2026-12-08, and `0559`–`0580` on 2026-12-10.

## Chromium extension startup through patch 0633

A title-only sandboxed page logged a rejected `extensions.mojom.Renderer.LoadExtensions` message on each baseline run. The generated Mojo reader passed a pointer to an absent inline union, so deserialization engaged the optional API permission value and Chromium rejected it. Patch `0633` passes a null pointer for the absent union and preserves the struct version check, matching Chromium's C++ generator. The `mojom-union-variants` regression failed with the previous generator and passed with the patched generator. Both the ordinary and Blink wrappers compiled, and fresh source preparation passed through `0633`. [Patch](../patches/qtwebengine/0633-preserve-absent-inline-mojo-unions-with-filc.patch)

The patched generator regenerated the permission bindings from Chromium's GN inputs. Relinking the renderer and permission objects with that generated header eliminated the message rejection in two runs of the original browser probe. The isolated candidate also passed the sandboxed WebRTC numeric and mDNS data-channel tests and the WebAssembly smoke. The candidate, its stage, and the before-and-after logs are in `build/port-tests/webengine-filc-rtc-browser/peer-connection-diagnosis/extension-ipc-diagnosis`.

Use `test-addon qtwebengine --extensions` to verify that a local Manifest V3 extension changes a loopback page only while enabled. The original browser rejected `LoadExtensions` and left the page unchanged after enablement. The targeted `0633` candidate passed the disabled, enabled, and disabled checks with the renderer sandbox active.

The smoke uses `QWebEngineProfileBuilder` to set the profile paths at creation. An earlier run that changed the persistent storage path after profile creation hit a separate lifetime error when enabling the extension. Qt replaced the profile's `ExtensionPrefs` while Chromium's `ExtensionRegistrar` retained its pointer. The initial failure and both content-script runs are logged in `build/port-tests/webengine-filc-0633-full`. [Extension fixture](../tests/webengine/extension-smoke.cpp)

The full WebRTC bindings rebuild and the standalone Dawn native library build finished on December 16. The full WebRTC build passed the sandboxed numeric ICE, mDNS, Wasm, and extension smokes. The build logs are `build/port-tests/webengine-filc-0633-full/rtc/build.log` and `build/port-tests/webengine-filc-0633-full/gpu/dawn-preflight-build.log`. The smoke logs are next to the WebRTC build log.

## Sandboxed WebGPU compute readback through patch 0638

The combined WebRTC and WebGPU build dispatched a WGSL compute shader on Intel Lunar Lake with the Fil-C Vulkan loader and Mesa 24.3.4 ANV driver. Four browser runs, including X11 and the `test-addon qtwebengine --webgpu` entry point, read back `42` and verified the renderer PID namespace, no-new-privileges, and seccomp filter. Fresh source preparation passed through `0638`. The tested Core stage is `build/port-tests/webengine-filc-0633-full/gpu/dawn-toggle-order.6abOUb/stage`. The refreshed ANV driver, its ICD manifest, and the passing logs are in `gpu/mesa-anv-refresh.6KQdY2` under that run directory.

The same Core stage passed `test-addon qtwebengine --webrtc`, `--webrtc-mdns`, `--extensions`, and `--wasm`, each with the renderer sandbox verified. The generated `QtWebEngineCore` and `qtwebengine_resources` command lists had zero Python interpreter actions.

Patch `0637` lets the Linux Fil-C profile try Dawn's hardware Vulkan backend when the preferred OpenGL ES backend yields no adapter. The same adapter checks apply to both backends. This allowed the browser to create an adapter with the Chromium compositor's Vulkan option off. Patch `0638` puts Dawn's toggle metadata in enum order. All 132 positions match, and the browser passed device creation on the next run. The old staged ANV binary then stopped during shader compilation because its `ralloc.c.o` predated the existing Mesa freelist alignment patch `0001`. Rebuilding that object and relinking ANV against the existing Mesa build outputs cleared the failure. [Backend patch](../patches/qtwebengine/0637-try-dawn-vulkan-after-opengles-on-filc.patch) · [Toggle patch](../patches/qtwebengine/0638-match-dawn-toggle-metadata-to-enum-order.patch) · [Mesa patch](../patches/mesa/0001-align-freelist-pointers.patch)

The default desktop stage could not initialize an EGL context for WebGPU on this host. The Iris EGL libraries and the refreshed ANV driver provide the verified hardware configuration. To repeat the check from the repository root, use the rebuilt `0638` driver and point the test at both stages. `QT_FILC_VULKAN_PREFIX` selects the Fil-C Vulkan loader and defaults to `build/vulkan-deps`.

```sh
gpu="$PWD/build/port-tests/webengine-filc-0633-full/gpu"
iris="$PWD/build/mesa-intel-24.3.4/iris-support/stage"
FILC_ROOT="$PWD/build/port-tests/webengine-filc-wasm-default/toolchain" \
  QT_FILC_DESKTOP_INSTALL_PREFIX="$gpu/dawn-toggle-order.6abOUb/stage" \
  QT_FILC_DESKTOP_DEPS_PREFIX="$iris" LIBGL_DRIVERS_PATH="$iris/lib/dri" \
  VK_DRIVER_FILES="$gpu/mesa-anv-refresh.6KQdY2/intel_icd.json" \
  env -u QTWEBENGINE_DISABLE_SANDBOX build/qt-filc-0638 test-addon qtwebengine --webgpu
```

The combined WebRTC and WebGPU build selected an older Fil-C header generator that lacks the `dawn-opengl` command. The updated generator reproduced all three Dawn OpenGL preflight outputs byte for byte and the generator action passed on retry. See `build/port-tests/webengine-filc-0633-full/pipeline.log` for the initial build and `gpu/opengl-retry.log` under that directory for the retry.

The retry stopped when Chromium's Dawn/Ozone image representation could not find `vulkan/vulkan.h`. Dawn's Vulkan backend is enabled in this profile while Chromium's Vulkan compositor is disabled. Patch `0634` declares the bundled Vulkan headers as a dependency where the Dawn/Ozone sources are added. The previously failing object compiled under Fil-C, fresh source preparation passed through `0634`, and the combined build compiled and linked. See `gpu/vulkan-header-build.log` for the build output. [Patch](../patches/qtwebengine/0634-add-vulkan-header-dependency-for-dawn-ozone.patch)

On December 17, the combined build trapped in `dawn::RefCount::Increment` when creating a WebGPU instance. The browser smoke reproduced the trap twice. A standalone test passed a direct Dawn reference move and increment, then trapped when incrementing a reference recovered from a Dawn `Result`. Patch `0635` stores the result tag separately from the pointer for Fil-C. The standalone test passed the reference, mutable pointer, const pointer, error, and null success cases with both Fil-C and native GCC. The combined browser then rebuilt and cleared the Dawn startup trap. See `gpu/webgpu-0634-runtime.log`, `gpu/dawn-result-before.log`, `gpu/dawn-result-after.log`, and `gpu/dawn-result-build.log` under the combined build logs. [Patch](../patches/qtwebengine/0635-preserve-dawn-result-pointer-capabilities.patch)

The `0635` browser stopped at the first WebGPU command in the renderer because Gin converted V8's numeric shared mapping address directly to a pointer. Patch `0636` derives the pointer from the fully reserved V8 sandbox's mapping after checking the complete range. A partially reserved V8 sandbox returns a mapping failure in this Fil-C path. Fresh source preparation passed. The relinked browser runs through adapter discovery and reports `No available adapters` in both the offscreen and X11 Iris configurations. The same build passes the sandboxed numeric and mDNS WebRTC, extension, and WebAssembly smokes. Logs are under `build/port-tests/webengine-filc-0633-full/gpu/gin-shared-mapping.2RCxnB`. [Patch](../patches/qtwebengine/0636-preserve-gin-shared-mapping-capabilities.patch)

### Clean rebuild verification

The clean-build recipe in `scripts/build-webengine.sh` verifies installed dependency inputs against a checksum manifest, prepares the pinned sources, and builds the combined profile in a separate checkout. It selects the patched V8 compiler for the 64 generated builtin shards and the generated JavaScript call builtins. A fresh checkout of `d6b524a` rebuilt the host generators and generated the 23,508-command Chromium build. The CMake and Chromium audits found zero Python interpreter commands. The five smokes also passed through the updated driver with the previous `0638` WebEngine artifacts in a WebEngine-only stage and QtBase in its separate prefix.

Comparing the clean sources with the workspace that produced the verified stage exposed two missing direct includes in Blink and a local worker stack-limit change. Patches `0639` and `0640` capture those changes, and fresh source preparation passed through both. The clean checkout also contains the opt-in stack-root changes from `0606` and `0607`, which account for the additional JavaScript call builtin translation unit in the clean graph. The regenerated graph selected the patched compiler on all 65 builtin commands. [Blink includes](../patches/qtwebengine/0639-include-required-blink-types-for-clean-builds.patch) · [Worker stack limit](../patches/qtwebengine/0640-use-filc-runtime-stack-limit-for-blink-workers.patch)

The clean build reached `base/process/launch_posix.cc` and found that the stock compiler headers lacked the declarations for the patched runtime's namespace API. The affected Chromium translation unit compiled with the matching runtime headers. Patch `0641` passes those headers into the GN toolchain. The recipe checks the namespace declarations, large-mapping regression, and builtin tail calls before compiling Chromium. [GN header configuration](../patches/qtwebengine/0641-pass-patched-filc-runtime-headers-to-gn.patch)

The subsequent clean build reached action 16,885 of 23,096 before stopping in Blink core. `CSSReflectValue::CustomCSSText()` calls `StrCat`, and the generated jumbo group lacked its declaration. Patch `0642` includes Blink's `strcat.h` directly in the source file. The failed jumbo object rebuilt, fresh source preparation passed through `0642`, and the full build resumed with its existing outputs. [Blink reflection patch](../patches/qtwebengine/0642-include-strcat-in-blink-css-reflection.patch)

The resumed build completed all 6,211 remaining Chromium actions. The Qt WebEngine Core link then reported four unresolved sandbox runtime symbols. The patched Fil-C runtime exports all four, and patch `0643` adds its library directory to the Core link. The clean-build preflight now also links the existing namespace worker fixture against the selected runtime. [Runtime link patch](../patches/qtwebengine/0643-link-webengine-core-against-the-patched-filc-runtime.patch)

Core linked after `0643`. The `QtWebEngineProcess` link then needed the same Fil-C runtime and the NSS and NSPR libraries used by Core. Patch `0644` supplies those build-time search paths through Core to its consumers. [Dependent link patch](../patches/qtwebengine/0644-make-filc-webengine-link-dependencies-visible-to-consumers.patch)

On December 17, the clean checkout built and installed Qt WebEngine from sources through `0644` using the checksum-verified dependency prefixes. Fresh source preparation through `0644` also passed. The fresh installation passed all five smokes, with the renderer sandbox active in each. WebRTC passed numeric ICE and mDNS, the extension content script passed enable and disable checks, DrumBrake WebAssembly passed, and WebGPU read back `42` on Intel Lunar Lake. The checkout kept the objects it compiled before each incremental fix. The build and test logs are in `build/webengine-logs` under the verification checkout.

## Dawn native generation through patch 0632

Patch `0632` routes Dawn's `native_utils` action through the existing Fil-C executable. It reads the pinned `dawn.json` and generates all 15 native outputs, including the procedure table, C-compatible frontend structures, extension chains, feature metadata, validation, formatting, and cache-key streaming. The combined WebRTC and Dawn GN graph generates with `/usr/bin/false` as its script interpreter. The `QtWebEngineCore` and `qtwebengine_resources` command lists contain zero Python interpreter actions. The standalone Fil-C generator produced byte-identical output twice and matched GN's 15-file manifest. Fresh source preparation passed through `0632`, and the new patch replayed with zero fuzz. [Patch](../patches/qtwebengine/0632-generate-dawn-native-utils-with-filc.patch)

The preflight build directory is `build/port-tests/webengine-filc-next/qt/src/core/Release/x86_64`. Ninja built all seven generated C++ units and `Features.cpp`, which consumes the generated feature metadata. A Fil-C smoke exercised an input extension chain, descriptor defaulting, object names, and feature conversion. The procedure table has the same 256 fields as Dawn's generated API table, and its 251 member lookup keys are sorted. Compiler, smoke, and graph audit logs are in `build/port-tests/webengine-filc-dawn-native`.

The WebRTC-only build failed in V8 snapshot generation on December 16. `mksnapshot` selected `/opt/fil/lib/libpizlo.so` and exited 133 in `filc_unmap` while releasing a large virtual reservation. The original snapshot command and the existing `tests/filc/large-mapping-lifetime.c` fixture reproduced the assertion on stock Fil-C. Changing only `libpizlo.so` to the staged copy fixed both. Both also passed with the full `build/filc-runtime-0035/lib` runtime, including the snapshot, embedded data, and all 64 generated builtin shards. The staged library includes Fil-C patch `0001`, which retries the fixed-address mapping with `MAP_NORESERVE` when restoring allocator backing exceeds the kernel's commit limit.

Ninja completed snapshot generation with the staged runtime, then the stock Fil++ rejected `musttail` in the generated builtins. The failure reduced to `AdaptorWithBuiltinExitFrame0.cc`. The isolated compiler was rebuilt by replacing only LLVM's `FilPizlonator` object with the native build of Fil-C patch `0024`. The single builtin and shard 05 both compiled with that compiler, and the ten-million-call `musttail` regression passed. The alternate Ninja manifest selects it for exactly the 64 builtin shards and keeps the existing rules for other targets.

The WebRTC finish script uses the staged runtime and the alternate manifest. Service `qt-filc-webrtc-patched-toolchain.service` completed all 234 remaining Ninja actions and linked Core into the isolated stage. The first browser smoke failed when constructing `RTCPeerConnection`. The snapshot replays, compiler commands, and manifest preparation script are in `build/port-tests/webengine-filc-rtc-browser/snapshot-diagnosis`.

The Core staging step initially updated the versioned filename while the loader's SONAME, `libQt6WebEngineCore.so.6`, still resolved to the older Core without WebRTC. A constructor-only `RTCPeerConnection` smoke reproduced the error. Overriding only that SONAME resolved the failure, and the Linux renderer sandbox check passed. The finish script now points the unversioned filename and SONAME to the same versioned candidate. The constructor test passed again with the corrected stage. Logs and the reduced fixture are in `build/port-tests/webengine-filc-rtc-browser/peer-connection-diagnosis`.

The full echo initially timed out when Chromium failed to resolve its `.local` ICE candidates on the host network. Native Linux and Fil-C UDP probes both timed out on the host's default multicast path and passed on an isolated virtual link. The default multicast route selected the VPN interface during diagnosis. The same browser binary completed the echo over the isolated link with mDNS enabled. A packet capture in that namespace recorded `.local` queries and IPv4 answers.

`test-addon qtwebengine --webrtc-mdns` runs that check in a private Linux network namespace. Both peers must advertise mDNS host candidates before the data channel can pass, and the test checks the renderer sandbox. `--webrtc` continues to exercise the numeric-candidate path. Logs are under `build/port-tests/webengine-filc-rtc-browser/peer-connection-diagnosis/mdns-diagnosis`.

A follow-up host probe selected `wlan0` explicitly. Five 759-byte IPv4 multicast packets reached the kernel's multicast input counters with socket loopback enabled, but the receiving UDP socket timed out on all five. Turning socket loopback off gave the same output count and zero input packets. The native loopback-interface control passed. The host's default multicast route selected the VPN tunnel, and explicit WLAN selection produced the same failure. The counter deltas are in `mdns-diagnosis/host-multicast-diagnosis`.

The subsequent probe varied both the destination group and UDP port. Native and Fil-C builds timed out on `224.0.0.251` at port 5353 and at an ephemeral port, and on `239.255.242.96` at an ephemeral port. Unicast to the host's own WLAN address passed. All eight variants passed on the isolated virtual link. See `matrix-host.log` and `matrix-isolated.log` in the same diagnostic directory.

Read-only administrator inspection found a default `drop` policy in the live `inet filter input` chain. The host kernel recorded `NETFILTER_DROP` for the WLAN probe. A copy of the input chain in a private network namespace reproduced the timeout, and `nft monitor trace` showed the packet falling through to `policy drop`. Allowing UDP destination `224.0.0.251:5353` on the isolated WLAN interface restored both the packet probe and the sandboxed WebRTC mDNS echo. The ephemeral-port multicast control still timed out. See `clone-firewall-results.log`, `clone-input-trace.log`, and `clone-browser-results.log` in the same diagnostic directory.

## WebRTC browser build through patch 0631

Patch `0631` uses the Fil-C Mojo, WebUI, and GRIT tools for Media Engagement, WebRTC Logs, and WebRTC Internals. Normal Ninja targets built both resource packs and compiled their C++ resource maps. The generated JavaScript passed syntax checks, and the packs expose the expected HTML and JavaScript resource IDs. Fresh source preparation passed through `0631`.

The WebRTC-only Qt WebEngine graph enables WebRTC and screen capture with Dawn disabled. An audit of `QtWebEngineCore` and `qtwebengine_resources` found zero script-interpreter actions. The full compile uses the private WebEngine feature header from the WebRTC-enabled Qt configure. Build and verification logs are under `build/port-tests/webengine-filc-rtc-browser`.

## WebRTC, WebGPU, and DrumBrake development through patch 0630

Patches `0625` and `0626` preserve buffer capabilities during Wasm module serialization and let callers catch exceptions thrown by imported JavaScript. The rebuilt Fil-C `d8` passed the upstream `compiled-module-serialization.js`, `print-code.js`, and `exceptions.js` tests. A focused import test caught the original exception without an uncaught-exception diagnostic. The relinked WebEngine Core passed the sandboxed Wasm smoke test with the default flags. The broader `test/mjsunit/wasm` sweep selected 412 tests and recorded 214 passes, 120 failures, 5 timeouts, 10 traps, and 63 skips. Several tests require JIT compilation or profiling, and the experimental memory-control test also trapped.

Patch `0627` configures the Linux Fil-C WebEngine profile with GN's script interpreter set to `/usr/bin/false`. Qt's CMake configure and GN generation ran with `-DFEATURE_webengine_webrtc=ON -DQT_FILC_WEBENGINE_WEBGPU=ON`. GN enabled WebRTC, screen capture, and Dawn. The QtWebEngineCore command graph still has script actions for Mojo, GRIT, TypeScript, and linting in the WebRTC-only configuration. The combined graph also has the Dawn native-metadata action.

Patch `0628` generates Dawn's three OpenGL loader files with the existing Fil-C generator and the pinned Khronos GL registry. The normal GN/Ninja action produced the same output as the standalone generator, and the generated platform header compiled with Fil-C. The Dawn native build still needs a Fil-C generator for the 15 outputs of Dawn's `native_utils` target, including its validation, features, object structures, and stream metadata.

Patches `0629` and `0630` preserve Fil-C capabilities when setting a WebRTC thread's name and storing callbacks. The rebuilt Fil-C peer connection factory passed three native loopback runs exercising ICE, DTLS, and an SCTP data-channel payload between two peers. A focused regression verified that small WebRTC callbacks can capture a live pointer and use it after a move.

Use `test-addon qtwebengine --webrtc` to check a two-peer data-channel echo and `test-addon qtwebengine --webgpu` to check WebGPU adapter creation, compute dispatch, and readback. Both fixtures require the Linux renderer sandbox. The latest installed browser stage still reports both features unavailable. Build logs, the isolated Wasm relink, and the native feature probes are under `build/port-tests/webengine-filc-next`.

## WebEngine interpreter startup through patch 0624

Patch `0623` built DrumBrake into Qt WebEngine. An ordinary launch still tried to reserve executable memory and the renderer exited 133. A launch with only `--jitless` loaded the page and returned `ReferenceError: WebAssembly is not defined`.

Patch `0624` selects `--jitless` in Chromium's Gin initialization after the feature and command-line flags. When the GN build includes WebAssembly and DrumBrake, it selects `--wasm-jitless` and clears `--wasm-code-coverage`. V8's Wasm coverage instrumentation requires compilation and would otherwise disable DrumBrake during flag implication processing. The `test-addon qtwebengine --wasm` fixture checks WebAssembly exports, JavaScript imports, and linear memory. It also requires the renderer to be in a deeper PID namespace, have no-new-privileges set, and have a seccomp filter beyond any inherited by the browser. [Patch](../patches/qtwebengine/0624-start-filc-webengine-in-interpreter-mode.patch) · [Browser fixture](../tests/webengine/wasm-smoke.cpp)

The isolated x86-64 Linux Release relink reused the `0623` DrumBrake objects and the staged Fil-C runtime. The rebuilt Gin object used the compiler settings from the generated DrumBrake graph. Its WebEngine Core SONAME and declared dependencies matched `0623`.

The revised Wasm fixture passed with the default flags, the previous explicit flags, explicit negations of the interpreter flags, and requests for Wasm coverage through either flag path. With the sandbox disabled, the fixture produced the expected sandbox assertion failure and exited 5. The page smoke confirmed `NSpid=3/1`, `NoNewPrivs=1`, and `Seccomp=2`. Hardware WebGL on Intel Iris read back RGBA `64,128,191,255`.

The shared driver passed the default Wasm invocation and all six HTTPS cases. The first HTTPS run had connection resets on two certificate-test sites. The `0623` baseline and the candidate retry both passed all six cases.

GN generated all three profiles. The Gin define appeared only in the profile with WebAssembly and DrumBrake enabled. The other two profiles were checked at generation time. Fresh source preparation passed through `0624` with the existing fuzz match in `0072`. Patch `0624` replayed in both directions with zero fuzz.

The candidate and logs are under `build/port-tests/webengine-filc-wasm-default/review-fixes`. Run the commands from the repository root.

```sh
probe=$PWD/build/port-tests/webengine-filc-wasm-default
out=$probe/review-fixes
stage=$out/stage
FILC_ROOT="$probe/toolchain" QT_FILC_DESKTOP_INSTALL_PREFIX="$stage" \
    build/qt-filc-0624-reviewed test-addon qtwebengine --wasm
FILC_ROOT="$probe/toolchain" QT_FILC_DESKTOP_INSTALL_PREFIX="$stage" \
    build/qt-filc-0624-reviewed test-addon qtwebengine --network

libs="$probe/toolchain/lib:$stage/lib:$PWD/build/qt-addons/webengine-deps/lib"
libs="$libs:$PWD/build/qt-addons/webengine-tool-sources/nss-3.134/dist/Release/lib"
libs="$libs:$PWD/build/desktop-deps/lib:/opt/fil/lib"
export QT_QPA_PLATFORM=offscreen QT_PLUGIN_PATH="$stage/plugins"
export QTWEBENGINEPROCESS_PATH="$stage/libexec/QtWebEngineProcess"
export QTWEBENGINE_RESOURCES_PATH="$stage/resources"
export QTWEBENGINE_LOCALES_PATH="$stage/translations/qtwebengine_locales"
unset QTWEBENGINE_DISABLE_SANDBOX
flags="--disable-gpu --enable-logging=stderr"

(
    set -e
    for extra in '' '--js-flags=--jitless' '--js-flags=--jitless,--wasm-jitless' \
        '--js-flags=--no-jitless,--no-wasm-jitless' '--js-flags=--wasm-code-coverage' \
        '--enable-features=V8Flag_wasm_code_coverage'; do
        timeout 35s env LD_LIBRARY_PATH="$libs" QTWEBENGINE_CHROMIUM_FLAGS="$flags $extra" \
            "$out/wasm-smoke"
    done
)

# Expected exit 5 with a renderer sandbox FAIL diagnostic.
timeout 35s env LD_LIBRARY_PATH="$libs" QTWEBENGINE_DISABLE_SANDBOX=1 \
    QTWEBENGINE_CHROMIUM_FLAGS="$flags" "$out/wasm-smoke"

timeout 50s env LD_LIBRARY_PATH="$libs" QTWEBENGINE_CHROMIUM_FLAGS="$flags" \
    "$out/page-smoke" --require-sandbox

iris=$PWD/build/mesa-intel-24.3.4/iris-support/stage
timeout 40s env LD_LIBRARY_PATH="$iris/lib:$libs" QT_QPA_PLATFORM=xcb \
    LIBGL_DRIVERS_PATH="$iris/lib/dri" MESA_LOADER_DRIVER_OVERRIDE=iris \
    QTWEBENGINE_CHROMIUM_FLAGS=--enable-logging=stderr \
    build/port-tests/webengine-sandbox-sigsys/tests/webgl-smoke
```

The GN profiles preserve their complete arguments in each output directory. Check the Gin define and replay the patch against the archived originals with these commands.

```sh
chromium=$PWD/build/qt-webengine-6.12/src/3rdparty/chromium
(
    set -e
    for profile in gn gn-without-drumbrake gn-without-wasm; do
        "$probe/gn-host/Release/gn" --root="$chromium" \
            --ignore-asserts=enable_extensions_core,enable_extensions \
            --script-executable=/usr/bin/false gen "$out/$profile"
    done
)
rg -l GIN_FILC_USE_DRUMBRAKE "$out"/gn*/obj/gin/gin.ninja

build/qt-filc prepare-webengine --check
patch_file=$PWD/patches/qtwebengine/0624-start-filc-webengine-in-interpreter-mode.patch
replay=$(mktemp -d "$out/patch-replay.XXXXXX")
mkdir -p "$replay/src/3rdparty/chromium"
cp -a "$probe/chromium/gin" "$replay/src/3rdparty/chromium/"
patch -d "$replay" -p1 --fuzz=0 < "$patch_file"
cmp "$replay/src/3rdparty/chromium/gin/BUILD.gn" "$chromium/gin/BUILD.gn"
cmp "$replay/src/3rdparty/chromium/gin/v8_initializer.cc" "$chromium/gin/v8_initializer.cc"
patch -d "$replay" -p1 --fuzz=0 -R < "$patch_file"
diff -r "$replay/src/3rdparty/chromium/gin" "$probe/chromium/gin"
```

## Milestone 2B-2B Part 1 — production build and link

Fresh source preparation exited 0 with patch `0606` in the series. The isolated production source copy applied `0606` with zero fuzz and matched the reviewed change byte for byte. The full preparation still reports the single fuzz match on patch `0072` seen at 0605. Fresh GN output enables `v8_enable_filc_cppgc_stack_roots`, indirect handles, and shared-cage pointer compression. All 3,646 manifest commands retain their GN optimization settings and emit Fil-C stack-root addresses.

The isolated toolchain and production output are under `build/port-tests/filc-stack-root-milestone-2b-2b`. The original `/opt/fil` is the rollback path, with its compiler, header, and runtime checksums recorded in `rollback.sha256`. The bounded build graph is `production-gn/.part1/part1.ninja`. It covers the exact manifest, target-side generators, affected archives, Qt CMake objects and PCH, and the relinks of d8, mksnapshot, WebEngine Core, and QtWebEngineProcess. Build and link logs are under `/tmp/qt-filc-612-resume/milestone-2b-2b-part1`.

The original 2A compiler, `stdfil.h`, and `libpizlo.so` match the recorded checksums. The existing 2B-2A summary has three passes, and a compile-only check with that Fil++ confirmed the 16-byte root record and the 40-byte pthread mutex layout. Direct promotion remains blocked. The fixture runtime exports `zstack_root_records` and predates patch `0023` deferred signal-context support. The 0605 signal-context runtime has the deferred context layout and lacks the root-record export. The 2A compiler also predates patch `0024`. The separate 0024 compiler lacks root-address emission, and the generated V8 builtins use `musttail`.

The build graph runs the Fil-C ABI probe before the first object compile. The probe depends on the staged compiler, header and runtime. Use `ninja -f .part1/part1.ninja d8` from `production-gn` to build V8 and regenerate its snapshot. The 0605 Core comparison target declares 28 shared-library dependencies. Part 2 covers the V8 suite, the Oilpan and V8 fixtures, and sequential offscreen render checks.

### Clean replay of the 0607 production build

Use `scripts/replay-webengine.cpp` to prepare a new sibling of a verified 0607 production directory. Compile it with Fil++ and pass the verified directory, an unused output path, a separate log directory, and the Chromium `gen` path from the original Qt CMake configuration in that order. The four paths can be relative to the checkout.

```sh
"${FILC_ROOT:-/opt/fil}/bin/fil++" -std=c++20 -O2 scripts/replay-webengine.cpp -o build/replay-webengine-filc
milestone=build/port-tests/filc-stack-root-milestone-2b-2b
output=$milestone/production-gn-0607-review
logs=/tmp/qt-filc-612-resume/milestone-2b-2b-part1-hrKCFa/review-replay
cmake_gen=build/qt-addons/webengine-config-resumed/src/core/Release/x86_64/gen
build/replay-webengine-filc "$milestone/production-gn-hrKCFa" "$output" "$logs" "$cmake_gen"
ninja -C "$output" -f .part1/part1.ninja -j 5 d8 mksnapshot qt-links > "$logs/build.log" 2>&1
```

The replay keeps the staged Fil-C compiler, generated Chromium prerequisites, and external dependency archives from the bounded recipe. Ninja rebuilds the recipe's V8 and Qt objects, archives, tools, snapshot, and linked binaries in the new directory. The replay removes the explicit `/opt/fil/include` from compile commands and makes the Qt commands use the new output's generated Chromium headers. Its generated include directory exposes the Qt API and permission feature headers from that output. Verify the source patch series separately with `build/qt-filc prepare-webengine --check`.

The milestone's `finish-production-hrKCFa.bash` verifier has a fixed output path. Pass the new output and the directory with `0605-top/results.txt` and `safe_summary.sh` when feeding the existing verifier to Bash.

```sh
baseline_logs=/tmp/qt-filc-612-resume
verifier=$baseline_logs/milestone-2b-2b-part1-hrKCFa/finish-production-hrKCFa.bash
sed -e "s|^out=.*|out=$PWD/$output|" -e "s|^previous=.*|previous=$baseline_logs|" "$verifier" |
    bash -s -- "$PWD" "$logs" > "$logs/finish-production.log" 2>&1
```

Build the attached Oilpan, stack-marker, standalone Oilpan, and callable fixtures with the replay V8 compile flags. Link the attached and callable fixtures with the replay's `.part1/response/d8.rsp` inputs after excluding the d8 shell objects. Link the standalone Oilpan and stack-marker fixtures with the replay's `cppgc_base`, `v8_heap_base`, `libv8_libbase.a`, and `libv8_libplatform.a` inputs and their dependencies. Run the fixtures with the replay toolchain's `lib` directory first on the loader search path.

`production-gn-0607-replay` completed all 3,892 build actions. The V8 comparison matched all 1,032 outcomes from 0605. The Core dependency diff, helper loader, four browser smokes, and four Oilpan, stack-root, and callable fixtures passed. The two-argument recursion probe reached 2,561 frames. Logs are under `/tmp/qt-filc-612-resume/milestone-2b-2b-part1-hrKCFa/replay/`.

### Staged compiler crash

The ABI probe reduced to `void f() {}`. The old bootstrap compiled `FilPizlonator.cpp` with Fil++, then linked the lowered object and Fil-C shims into the native LLVM build. The compiler crashed in `calleeEntrypointThunk` while inserting an instruction. Recompiling the same pass source with the original native Clang command and relinking against the existing LLVM archives fixed both the empty function and the full ABI probe. The candidate is under `build/port-tests/filc-stack-root-milestone-2b-2b/compiler-candidate`. Its `checks/compile-abi.bash` accepts `FILC_DIAG_COMPILER` to select the compiler. Pass `checks/compiler-thunk.cpp` by absolute path for the small case, or omit the argument for the original probe. Commands, logs and compiler, header and runtime checksums are under `/tmp/qt-filc-612-resume/milestone-2b-2b-part1/native-compiler`.

With the staged runtime, newly compiled stack-root and deferred signal-context fixtures each passed five runs at both `-O0` and `-O2`. The three 2B-2A Oilpan and V8 fixtures also passed after relinking the existing fixture objects against that runtime. The `musttail` regression passed with root recording at `-O1`, `-O2`, and `-O3`.

The isolated build graph now uses the candidate. The previous compiler is saved beside it as `stage/bin/filcc-clang-20.before-native-rebuild`.

### Unoptimized tail calls

The staged compiler's `-O0` build of the two-translation-unit tail-call fixture overflowed the stack with root-address recording on and off. Clang spilled the incoming pointer to the stack, and the Fil-C pass lowered the guaranteed tail call to an ordinary call because it could not prove the pointer remained rooted by the caller. Fil-C patch `0025` recognizes a reload from an unescaped entry-block slot with a single dominating store of the incoming argument. Reassigned, escaped, and volatile slots retain the frame. [Compiler patch](../patches/filc/0025-preserve-musttail-through-unoptimized-parameter-spills.patch) · [Regression](../tests/filc/musttail-after-call.cc)

The isolated patched compiler passed the ten-million-hop regression at `-O0` through `-O3` with root-address recording on and off. The ABI probe passed, and the stack-root and deferred signal-context fixtures each passed five runs at `-O0` and `-O2`. Forward and reverse patch replay passed with zero fuzz and byte-for-byte comparisons. The binary and logs are in `compiler-candidate/tail-spill`. The 0606 production graph continues with its original staged compiler and uses `-O1` through `-O3`.

### Production build resumed on December 12

`qt-filc-0606-d8.service` resumed the bounded Ninja graph after the previous Ninja process stopped at action 214 of 331. It resumed with 117 pending actions. The interrupted run had left a duplicate compiler process, which was stopped after confirming both instances targeted the same object. The resumed log is `d8-resumed-build.log` in the Part 1 log directory.

`qt-filc-0606-verify.service` runs `checks/finish-production.bash` from the milestone directory. After the d8 build, it checks snapshot artifacts, startup and staged runtime resolution, then compares the top-level V8 results to 0605. A clean comparison starts the Core and helper build, checks Core's SONAME and shared-library dependencies against 0605, verifies the helper's loader paths, and runs the four browser checks sequentially. Its progress is in `finish-production.log`. The Core and helper link, the 1,032-case V8 comparison, and the browser results are pending.

All 117 resumed build actions completed, including the `mksnapshot` link, snapshot generation and the d8 link. The first verification attempt's startup probe omitted the V8 runner's `--no-wasm-trap-handler` flag and reached unsupported inline assembly. With the same flags as the runner, d8 passed the startup probe and the verifier began the top-level V8 comparison.

The precise-handle fixture was relinked to the staged runtime and passed. The previously relinked attached Oilpan, standalone Oilpan and V8 stack-marker fixtures also passed on rerun. The loader resolved all four to the staged `libpizlo.so`. Logs are in `root-fixtures-resume.KLB2yS` in the Part 1 log directory.

## Milestone 2B-2A — attached Oilpan cage registration

WebEngine patch `0606` adds the process-wide Oilpan reservation to V8's shared stack scanner during heap setup, before worker threads can capture stack-root records. It uses the same reservation capability and bounds as standalone Oilpan. Forward and reverse patch replay passed with zero fuzz and exact source comparisons. [Patch](../patches/qtwebengine/0606-register-oilpan-cage-with-filc-stack-scanner.patch)

The attached fixture requests `kMayContainHeapPointers` for both collections. A separate frame holds the raw interior roots and main-thread handles so the second collection runs after that frame exits and the parked worker joins. [Attached fixture](../tests/webengine/v8-filc-attached-oilpan-roots.cpp)

| Isolated verification | Result |
| --- | --- |
| Attached V8 and populated Oilpan | Pass. The first collection retained both raw interior roots, the Oilpan-traced JavaScript reference, and the main-thread and parked-worker scoped handles. It reclaimed the unreachable Oilpan object. The second collection finalized both survivors and cleared all three JavaScript weak observers. |
| Standalone Oilpan interior roots | Pass. The first collection retained both interior roots and reclaimed the unreachable object. The second collection reclaimed both survivors after scope exit. |
| V8 stack-marker smoke | Pass. Current-thread and parked-worker snapshots reported the expected raw and explicitly registered tagged roots. |

All 3 fixtures passed with 0 failures and 0 timeouts. Fil++ rebuilt 156 isolated link inputs at `-O1` with stack-root address emission using the Milestone 2A compiler, headers, and runtime. The fixture itself used the original `-O3` profile. All three fixtures resolved the same staged runtime and ran from `build/port-tests/filc-stack-root-milestone-2b-2a`. Read the run with `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/milestone-2b-2a/final-run`.

### Milestone 2B-2B local 0607 promotion

`build/qt-webengine-0607` selects the verified workspace install. Set `FILC_ROOT` to its `toolchain` directory and `QT_FILC_DESKTOP_INSTALL_PREFIX` to its `qt` directory when using `build/qt-filc-0607`. The staged browser helper selects the same Fil-C runtime as the browser smokes. The install uses the workspace's existing Chromium and desktop dependency directories.

- The compiler and runtime passed the stack-root ABI, signal-context, incoming-root, and `musttail` checks. The hashes for the compiler, headers, runtime, and linked WebEngine and V8 artifacts are in `staged.sha256` under `/tmp/qt-filc-612-resume/milestone-2b-2b-part1-hrKCFa/promotion/`. The recorded `/opt/fil` hashes still match the rollback baseline.
- Fresh source preparation applied `0606` and `0607` without fuzz. GN enabled `v8_enable_filc_cppgc_stack_roots`, shared-cage compression, and indirect V8 handles. All 3,646 objects in `build/port-tests/filc-stack-root-milestone-2b-1/manifests/promotion-root-record-objects.txt` were present in the clean replay graph. The 64 regular generated builtin shards retain root-address recording.
- The staged `mksnapshot` regenerated the builtin sources and embedded snapshot. The Core SONAME and declared dependencies matched 0605. The loader resolved the staged runtime for d8, `mksnapshot`, and `QtWebEngineProcess`.
- All 1,032 V8 outcomes matched 0605, with 867 passes and zero timeouts. The precise-handle, attached and standalone Oilpan, V8 stack-marker, and callable fixtures passed. Page, Widgets, Quick, and WebView rendering passed. The normal `test-addon` command also passed all three browser modes with the staged runtime.

The staged HTTPS smoke passed all six sites on two runs. Three sites loaded and passed their page checks, and three returned the expected certificate errors. Chromium's network log recorded TLS 1.2, TLS 1.3, and HTTP/2. An earlier run received a connection reset while loading the expired-certificate site.

The `es6`, `es7`, `es8`, `es9`, `harmony`, and `ignition` runs matched 0605 case for case. Both runs had 863 passes, 7 failures, 2 Fil-C traps, 38 skips, and 2 timeouts in 912 cases. The strict comparator flags both shared timeouts, `big-weakmap.js` and `promise-all-overflow-1.js`. The top-level triage found two applicable upstream skips, `cross-realm-filtering.js` and `packed-elements.js`, and the intentional crash in `verify-check-false.js`. The regular `stack-traces-overflow.js` run still fails its inherited `Error.stack` assertion. Logs are under `promotion/next/` in the Part 1 log directory.

### Chromium Linux process sandbox

Removing `--no-sandbox` from the staged 0607 page smoke reaches Chromium's user-namespace probe, which aborts at Fil-C glibc's `clone` stub with exit 133. The host passed both the user-namespace and the combined user, PID, and network namespace probes. A Fil-C C fixture reproduced the `clone` abort and Chromium's unsupported `seccomp` syscall. Plain Fil-C `fork` followed by `unshare(CLONE_NEWUSER)` returned `EINVAL`. Fil-C's supported `prctl` path installed a filter and denied the fixture's `getpid` call.

`page-smoke --require-sandbox` checks the renderer's PID namespace depth, `NoNewPrivs`, seccomp mode, and filter count against the browser's inherited state. The standard page smoke exits 0. The same unsandboxed run with the assertion exits 6. The sandbox-enabled run still exits 133 before creating a renderer. Logs and the reduced C fixture are in `/tmp/qt-filc-612-resume/milestone-2b-2b-part1-hrKCFa/sandbox/`.

Fil-C patch `0028` adds a typed filter installer that validates and copies the BPF program, sets no-new-privileges, and installs the filter with kernel thread synchronization. WebEngine patch `0608` selects that installer and probes kernel support through the same interface. The Fil-C C regression verifies filter enforcement and no-new-privileges on the caller and an existing worker at `-O0` and `-O2`. The isolated Core relink uses the new runtime. With the browser sandbox disabled, all four browser smokes, all six HTTPS cases, and all four Oilpan, stack-root, and callable fixtures passed. With the browser sandbox enabled, startup still exits 133 at the `clone` stub.

Fil-C patch `0029` adds a private entry point to the native glibc fork path. It accepts user, PID, and network namespace flags and retains glibc's existing fork callbacks, locks, child TID setup, and cleanup. FilCC emitted the two patched libc objects. The control linked them to glibc 2.44's static archive and passed ordinary fork, user-only, combined user/PID/network, and PID-only fork inside a user namespace. It checked namespace identity, fork callbacks with a live worker, and rejection of a shared-address-space flag. The glibc version map places the entry point under `GLIBC_PRIVATE`.

`scripts/glibc-asm-constants.cpp` generated 16 assembly-constant headers through the glibc Make rules using FilCC to evaluate the C expressions. Build the generator with Fil++ and pass its path as the Make variable `PYTHON` for the header targets. For those targets, the legacy script name is an argument to the generator. This path invokes no interpreter.

Fil-C patch `0030` connects the checked libc fork API to Fil-C's file table, GC, and thread bookkeeping, then calls the native glibc entry point from `0029`. WebEngine patch `0609` routes Chromium's namespace launches through that API and uses libc's child TID setup. The PID-namespace child checks that it is single-threaded before dropping capabilities. Both checked libc fork objects and both Chromium objects compile.

The full runtime relink using FilCC-generated native objects exits 133 at `zcpuid_count`. Disassembly shows that the rebuilt callee expects one member of a pointer pair in an argument register where the staged native forwarder passes the pair on the stack. The isolated control with the original trusted object and a FilCC-built forwarding bridge passes ordinary fork, zero flags, invalid flags, and a missing namespace backend. Both seccomp controls pass with that bridge.

Compiler patch `0031` adds `-mllvm -filc-x86-native-abi` for the trusted x86-64 IR build. The option restores the register limits used by the native ABI. The `zcpuid_count` pointer pairs now occupy the same stack slots expected by the staged forwarders. The default Fil-C lowering produced the same signature before and after the patch. The full runtime rebuilt with the option passes four fork controls and both seccomp profiles.

`scripts/glibc-asm-constants.cpp` also handles the C-locale transliteration input. The 1,659 entries produced four arrays that match the staged libc byte for byte. The checked libc build exits 0 with the generator and the GDB helpers excluded through `gen-py-const-headers=`, `pretty-printers=`, and `tests-printers=`. The freshly linked checked libc exports `pizlonated_zfork_in_namespaces@@GLIBC_PRIVATE`. Checked fork passed ordinary fork with atfork callbacks, invalid flags, and `ENOSYS` when the native backend symbol is absent. Both seccomp profiles passed with the rebuilt libc and runtime loaded.

The isolated WebEngine Core relink and loader check pass, and its SONAME and declared dependencies match the previous Core. The attached and standalone Oilpan, V8 stack-root, and callable fixtures pass with the rebuilt runtime and libc. The page smoke exits 0 with the sandbox disabled. With the sandbox enabled, Chromium reaches its namespace credential check and exits 133 after the native fork lookup returns `ENOSYS` (38). The loader uses the staged `libyolocimpl.so`, which lacks the `0029` native fork export. The sandbox log directory contains the `native-abi-*`, `locale-*`, and `fork-wiring-*` logs and the isolated build path in `fork-wiring.path`.

Compiler patch `0032` adds `-mllvm -filc-trusted-native-codegen` for the x86-64 native libc and loader build. The mode uses native ELF argument passing and version scripts. It restores the native variadic lowering for calls such as `semctl`, which reads a union through `va_arg`. The native libc compile uses `-U__FILC__` and `-U__PIZLONATOR_WAS_HERE__` so the CPUID header emits native instructions. [LLVM 20.1.8 x86-64 variadic lowering](https://raw.githubusercontent.com/llvm/llvm-project/llvmorg-20.1.8/clang/lib/CodeGen/Targets/X86.cpp)

The native libc build exits 0 with the C/C++ generators and GDB helpers excluded. The isolated `libyolocimpl.so` exports `__libc_fork_in_namespaces@@GLIBC_PRIVATE`. The checked fixture passes ordinary fork, user-only fork, combined user/PID/network fork, and PID-only fork inside a mapped user namespace. Both seccomp profiles and all four Oilpan, stack-root, and callable fixtures pass with the native libc loaded.

WebEngine loads the new native libc and the page smoke exits 0 with the sandbox disabled. Sandbox startup proceeds past the namespace fork and exits 133 in Chromium's credential setup. The user-namespace probe child has three OS threads before the capability drop, which requires a single-threaded process. The sandbox log directory contains the `yolo-native-*` logs and the isolated build path in `yolo-native-work.path`.

Fil-C patches `0033`–`0034` and WebEngine patches `0610`–`0612` pause the Fil-C collector and scavenger around single-threaded namespace credential setup, confine the process root via an exited helper (`zchroot_to_empty_dir`), and resume workers before installing the seccomp-BPF filter. Patch `0033`'s `stdfil.h` declaration was updated to use `filc_bool` so C11 translation units (`filc/src/runtime.c` and `user-glibc-2.44`) compile cleanly without `<stdbool.h>`.

With `0033`–`0034` and `0610`–`0612` active, the sandboxed renderer reached `/page1.html` inside its PID namespace (`PID 1`) and terminated with exit code `159` (`SIGSYS`). Rebuilding the patched Fil-C runtime triad (`libyolocimpl.so`, `libpizlo.so`, `libc.so.6666`) and isolating Chromium's `RendererProcessPolicy` in `build/port-tests/webengine-sandbox-sigsys` reproduced the exact `SIGSYS` on `pthread_create()` and bisected it to syscall `204` (`__NR_sched_getaffinity`). During `start_thread`, Fil-C masks all signals and calls `pthread_getattr_np`, which invokes `sched_getaffinity(pd->tid, ...)`. Chromium's `RestrictSchedTarget` returned `RewriteSchedSIGSYS()` (`SECCOMP_RET_TRAP`) for `pid != 0 && pid != target_pid`; because `SIGSYS` was blocked (and Fil-C delivers signals with copied register state rather than synchronous `ucontext_t` writeback), the kernel terminated the process with `SIGSYS`.

WebEngine patch `0613` avoids `SIGSYS` rewriters on Fil-C in `RestrictSchedTarget` (allowing read-only scheduling queries directly and returning `EPERM` for mutating calls targeting other TIDs) and in `baseline_policy.cc` for `__NR_fstatat_default` (returning `fs_denied_errno`, since Fil-C's `fstat()` uses `__NR_fstat` directly). Forward and reverse patch replay passed with zero fuzz. The isolated `renderer-seccomp-smoke` fixture passed end-to-end inside a real user/PID/net namespace (`pid=1`), chroot, and `RendererProcessPolicy` seccomp-BPF filter with four concurrent pthreads and Fil-C GC cycles (`exit 0`), alongside `seccomp-thread-group` and `namespace-worker-pause`. [Patch 0613](../patches/qtwebengine/0613-avoid-sigsys-rewriters-in-filc-seccomp-policy.patch) · [Renderer seccomp fixture](../tests/webengine/renderer-seccomp-smoke.cpp)

Rebuilding `QtWebEngineCore` in `build/qt-addons/webengine-config-resumed` with patches `0608`–`0613` and relinking `libQt6WebEngineCore.so.6.12.1` against the patched Fil-C runtime triad eliminated the `SIGSYS` (`159`) completely. The sandboxed renderer entered `v8::internal::Sandbox::Initialize` inside its PID namespace (`PID 1`) and hit `filc safety error: out of memory` in `zsys_mmap` because `SandboxLinux::LimitAddressSpace()` lowered `RLIMIT_DATA` below Fil-C + V8's virtual address space reservation. WebEngine patch `0614` skips the `RLIMIT_DATA` cap on Fil-C alongside ASan/MSan/TSan/LSan (while still caching `AmountOfVirtualMemory()`). Forward and reverse patch replay passed with zero fuzz. With `0614` relinked, `page-smoke --require-sandbox` passed **3 of 3 consecutive runs** (`exit 0`, `NSpid=3/1 NoNewPrivs=1 Seccomp=2 filters=1/0`), completing all 33 JS/DOM/fetch/navigation checks inside the full Chromium Linux process sandbox. [Patch 0614](../patches/qtwebengine/0614-skip-rlimit-data-address-space-cap-on-filc.patch)

### WebEngine GPU acceleration (ANGLE, Skia Ganesh, Intel Lunar Lake Iris)

Removing `--disable-gpu` with the Chromium Linux process sandbox enabled uncovered five Fil-C compatibility issues across ANGLE, Qt WebEngine's Ozone EGL helper, Skia, bundled zstd, and Fil-C's syscall table:

- **ANGLE `EGLAttrib` pointer capabilities (`0615`):** `ui/gl/gl_display.cc` cast `const char**` feature-override arrays to integer `EGLAttrib` (`long`), stripping their Fil-C capabilities before `third_party/angle/src/libANGLE/Display.cpp` hashed and read them in `EGLStringArrayHash`. Encoding/decoding pointer-valued `EGLAttrib`s via `zptrtable` fixed both Xvfb Mesa softpipe and Intel Iris ANGLE initialization. [Patch 0615](../patches/qtwebengine/0615-preserve-angle-egl-attrib-pointer-capabilities-on-filc.patch)
- **Ozone `EGLHelper` null device extensions (`0616`):** `EGLHelper::getDrmRenderNodeFilePath` passed a null `eglQueryDeviceString(..., EGL_EXTENSIONS)` result directly to `strstr`. Guarding null `deviceExtensions` falls back cleanly to `/dev/dri/renderD128`. [Patch 0616](../patches/qtwebengine/0616-guard-null-egl-device-extensions-in-egl-helper.patch)
- **Fil-C `SYS_kcmp` (`KCMP_FILE`) syscall (`0035`):** Mesa Iris's `os_same_file_description` invokes `syscall(SYS_kcmp, pid, pid, KCMP_FILE, fd1, fd2)` during GBM DMA-BUF export (`gbm_bo_create_with_modifiers`). Adding `zsys_kcmp` (restricted to `KCMP_FILE == 0`, pure scalar arguments) to `libpizlo.so` unblocked Intel Iris GBM shared-image creation. [Patch 0035](../patches/filc/0035-support-kcmp-file-syscall.patch)
- **Skia `SkArenaAlloc` capability preservation (`0617`):** `SkArenaAlloc::allocObjectWithFooter` aligned pointers through `uintptr_t` bitmasking, and `SkArenaAlloc` stored `FooterAction*` and `previousDtor` at unaligned offsets inside the 9-byte `Footer`, losing Fil-C capabilities during `GrOpFlushState::reset()`. Switching alignment to provenance-preserving offset arithmetic and encoding `FooterAction*` / `previousDtor` via `zptrtable` fixed Skia Ganesh hardware rasterization. [Patch 0617](../patches/qtwebengine/0617-preserve-skia-arena-alloc-capabilities-on-filc.patch)
- **Bundled zstd loop-alignment inline asm (`0618`):** `zstd_decompress_block.c` emitted `.p2align` inline assembly on x86-64, which tripped Fil-C when Mesa Iris decompressed its shader disk cache via `libQt6WebEngineCore.so.6`'s `ZSTD_decompress`. Guarding the three x86-64 alignment blocks with `!defined(__FILC__)` fixed shader disk-cache loading without `MESA_SHADER_CACHE_DISABLE`. [Patch 0618](../patches/qtwebengine/0618-disable-zstd-loop-alignment-asm-on-filc.patch)
- **Chromium `base::StrictNumeric` pointer arithmetic (`0619`):** `base::internal::operator+(L*, StrictNumeric<R>)` and `operator-(L*, StrictNumeric<R>)` in `base/numerics/checked_math.h` converted `lhs` to `uintptr_t`, ran the overflow check, and returned `reinterpret_cast<L*>(result)`, stripping the Fil-C capability on every `ptr + checked_numeric.ValueOrDie()` expression (including `WebGLRenderingContextBase::ReadPixelsHelper`'s `Uint8Array` destination pointer). Reattaching `lhs`'s capability via `zmkptr` on `__FILC__` fixed `gl.readPixels` end-to-end. [Patch 0619](../patches/qtwebengine/0619-preserve-checked-math-pointer-capabilities-on-filc.patch)

All six patches (`0035`, `0615`–`0619`) passed forward and reverse replay with zero fuzz. With the full Chromium Linux process sandbox and Mesa shader disk cache both enabled, `browser-smoke widgets`, `browser-smoke quick`, `page-smoke --require-sandbox`, and `webgl-smoke` (including `gl.readPixels` into a JS `Uint8Array`, verifying `rgba=64,128,191,255` from `gl.clearColor(0.25, 0.5, 0.75, 1.0)`) all passed (`exit 0`) on Intel Lunar Lake Iris (`DISPLAY=:0`, Mesa 24.3.4), reporting `WebGL 2.0 (OpenGL ES 3.0 Chromium) | Google Inc. (Intel) | ANGLE (Intel, Mesa Intel(R) Graphics (LNL), OpenGL ES 3.2)`. [WebGL smoke](../tests/webengine/webgl-smoke.cpp)

### Upstream Qt 6.12.1 `qtbase` autotests and Fil-C fixes (`0036`, `qtbase/0008`–`0010`)

Running standalone upstream `qtbase` autotests against `build/qt-desktop-stage` and `build/filc-runtime-0035/lib` exposed four general Fil-C blockers, all fixed and verified with zero-fuzz forward and reverse patch replay:

- **Fil-C `FUTEX_WAKE_OP` (`filc/0036`):** `QSemaphore::release` calls `syscall(SYS_futex, ..., FUTEX_WAKE_OP | FUTEX_PRIVATE_FLAG, ...)` (`op=133`), which previously trapped in `filc/src/runtime.c` as an unsupported futex op. Implementing `FUTEX_WAKE_OP` / `FUTEX_WAKE_OP | FUTEX_PRIVATE_FLAG` in `zsys_syscall` (bounds-checked atomic op on `uaddr2` + `zsys_futex_wake` on `uaddr` and conditionally `uaddr2`) unblocked `tst_qhash` (76 passed, 0 failed) and `tst_qlist` (290 passed, 0 failed). [Patch 0036](../patches/filc/0036-support-futex-wake-op.patch)
- **`QDateTime::Data` pointer-union capabilities (`qtbase/0008`):** `QDateTime::Data` is a `union { QDateTimePrivate *d; ShortData data; }`. Its `swap()`, copy constructor, and move constructor copied/swapped the integer `ShortData` member instead of the pointer member `d`, leaving stale Fil-C capabilities attached to `QDateTimePrivate*` and trapping in `QDateTime::~QDateTime()` with `ptr < lower`. Copying/swapping `d` instead of `data` fixed `tst_qdatetime` (772 passed, 0 failed, 8 skipped). [Patch qtbase/0008](../patches/qtbase/0008-preserve-qdatetime-data-pointer-capabilities-on-filc.patch)
- **Timed `futexWait` `timespec` capability (`qtbase/0009`):** `QtLinuxFutex::_q_futex` in `src/corelib/thread/qfutex_linux_p.h` took `quintptr val2`, so `futexWait(..., deadline)` cast `&ts` to `quintptr(&ts)` and stripped its Fil-C capability before `syscall(__NR_futex, ...)`. Changing `val2` to `const void *` and passing `&ts` directly preserves the capability. [Patch qtbase/0009](../patches/qtbase/0009-preserve-futex-timespec-capability-on-filc.patch)
- **`QBasicMutex` futex atomic-pointer boxing deadlock (`qtbase/0010`):** On Linux (`FutexAlwaysAvailable == true`), `QBasicMutex::d_ptr` only ever holds integer sentinels (`0`, `1`, `3`), yet was typed as `QBasicAtomicPointer<QMutexPrivate>`. On Fil-C, atomic pointer operations update an `aux` atomic box and separately mirror the raw 8-byte payload, allowing a contended waiter's delayed raw-payload mirror (`3`) to overwrite an unlock's `0` after `futexWakeOne` and deadlock `futex(FUTEX_WAIT, 3)` forever. Switching `d_ptr` to `QBasicAtomicInteger<quintptr>` under `#if defined(__FILC__) && defined(Q_OS_LINUX)` (same 8-byte layout, native integer `lock xchg`/`cmpxchg` directly on the futex word) and rebuilding all 70 `QtCore` objects depending on `qmutex.h` plus `QtConcurrent` eliminated the deadlock (`qmutex_stress` 5/5 × 200k locks, `tst_qtconcurrentmap` 15/15 full runs, `tst_qregularexpression` 5/5 full runs). [Patch qtbase/0010](../patches/qtbase/0010-use-integer-atomic-for-qbasicmutex-futex-on-filc.patch)

Rebuilding `qthread_unix.cpp.o` in `qt-desktop-build` (picking up `qtbase/0007`) fixed `tst_qthread::start()`, rebuilding the `qmutex.h`-dependent objects in `QtNetwork` (28) and `QtGui` (13) unblocked `tst_qlocalsocket` and `tst_qpainter`, and stripping leaked `-isystem /usr/include` from standalone GUI/Widgets test `build.ninja` files unblocked `tst_qimage`, `tst_qpushbutton`, `tst_qlineedit`, `tst_qpainter`, and `tst_qtableview` on `DISPLAY=:0`. Twenty-one of twenty-two upstream `qtbase` autotests now pass 100% cleanly (18,906 assertions, 0 failures): `tst_json` (597), `tst_qbytearray` (481), `tst_qstring` (3,220), `tst_qurl` (1,217), `tst_qfile` (713), `tst_qsettings` (79), `tst_qdom` (205), `tst_qsqlquery` (60), `tst_qnetworkrequest` (161), `tst_qhostaddress` (386), `tst_qlocalsocket` (81), `tst_qhash` (76), `tst_qlist` (290), `tst_qdatetime` (772), `tst_qimage` (3,127), `tst_qpainter` (6,411), `tst_qpushbutton` (23), `tst_qlineedit` (378), `tst_qtableview` (312), `tst_qtconcurrentmap` (30), and `tst_qregularexpression` (287). The 22nd (`tst_qthread`) passes everything except `terminate()` (`pthread_cancel` requires `libgcc_s.so.6661`, unsupported on Fil-C). `qtdeclarative` (`jsvalues`, `qmlbinding`, `quickbehavior`) and `webgl-smoke` (`rgba=64,128,191,255`) all pass against the updated runtime and stages.

### Post-`0619` V8 `d8` and `mjsunit` sweep (`qtwebengine/0620`)

Linking a fresh `d8` binary from the post-`0619` GN objects (`673` inputs) and running `mjsunit-runner-0599` across `es6`, `es7`, `es8`, `es9`, `harmony`, and `shared-memory` (`961` tests) against `filc-runtime-0035` dropped Fil-C traps from `79` (23 distinct on Dec 10 `d8-baseline`) to `4` (3 distinct), raising passes from `746` to `851` with `0` timeouts.

Patch `qtwebengine/0620` eliminates the final two real V8 capability traps:

- **`HasUnpairedSurrogate` & `ReplaceUnpairedSurrogates` (`v8/src/codegen/external-reference.cc`):** Recover capabilities on `code_units`, `source_code_units`, and `dest_code_units` via `FilcRecoverExternalRefPointer`, fixing the null-object read inside `simdutf::haswell::implementation::validate_utf16le` (`harmony/string-iswellformed-flat-indirect.js`).
- **`Runtime_CopyDataPropertiesWithExcludedPropertiesOnStack` (`v8/src/runtime/runtime-object.cc`):** Materialize `excluded_property_base` via `base::AddressToPointer<Address>(args[2].ptr())` instead of `reinterpret_cast<Address*>(args[2].ptr())`, fixing object rest destructuring (`es9/object-rest-basic.js`). [Patch 0620](../patches/qtwebengine/0620-recover-v8-surrogate-and-rest-stack-capabilities-on-filc.patch)

Patch `0620` passed zero-fuzz forward and reverse `patch --dry-run`. Re-running the full 961-test `mjsunit` sweep with `0620` applied gave **853 / 863 executed PASS (98.8%)**, `8` non-trap failures, `0` timeouts, `98` skips, and `2` traps — both intentional deep-recursion overflow tests (`es6/promise-all-overflow-1.js`, `harmony/promise-any-overflow-1.js`) hitting Fil-C's native stack guard, with **zero capability traps**.

Expanding the V8 sweep across `test/intl`, `temporal`, `protector-cell`, `ignition`, `async-hooks`, `decorators`, `bugs` (`545` tests: **0 traps**, **0 timeouts**, `test/intl` 291/301 pass, `protector-cell` 84/84, `ignition` 12/12, `async-hooks` 8/8) and the full `test/mjsunit/regress` suite (`3,465` tests: non-Wasm/non-asm JS **2,559 / 2,594 executed PASS (98.7%)**, 12 traps across 6 distinct signatures) uncovered one remaining production V8 capability bug:

- **`LazyCompileDispatcher` `Job*` capability (`qtwebengine/0621`):** `LazyCompileDispatcher::Enqueue` stored `Job*` as a raw `Address` in `UncompiledData*WithJob::set_job()`, and `GetJobFor()` decoded it via `reinterpret_cast<Job*>`, dropping its capability before `WaitForJobIfRunningOnBackground()` (`regress-1497251.js`). Registering/decoding `Job*` via `base::FilcRegisterExternalPointer` / `base::FilcExternalPointerFromAddress` fixed `regress-1497251.js` (`1/1 pass`), passed zero-fuzz forward and reverse `patch --dry-run`, and left **zero production V8 capability traps across 4,971 upstream V8 tests**. [Patch 0621](../patches/qtwebengine/0621-preserve-lazy-compile-dispatcher-job-capability-on-filc.patch)

### Wave 3 `qtbase` and Qt addon upstream autotests

Ten additional upstream Qt 6.12.1 autotests across `qtbase` (SSL/TLS, crypto, event loop, timers, CBOR) and Qt addons (`qtwebsockets`, `qtwebchannel`, `qthttpserver`) all passed 100% cleanly (`3,572` assertions, `0` failures, `0` Fil-C traps):

- **`qtbase` Wave 3 (`3,109` assertions, `0` failures):** `tst_qsslcipher` (3), `tst_qsslkey` (811), `tst_qcryptographichash` (151), `tst_qeventloop` (14), `tst_qtimer` (125), `tst_qcborvalue` (2,005).
- **Qt Addons (`3,794` assertions, `0` failures):** `tst_qwebsocketserver` (33), `tst_qwebsocket` (104), `tst_webchannel` (70), `tst_qhttpserver` (256 — covering HTTP/1.1, HTTPS/1.1 TLS, and HTTP/2), `tst_qgeoaddress` (93), `tst_qgeocoordinate` (245), `tst_qtextcodec` (1,943), `tst_qregexp` (1,044), `tst_scxmlcoutput_default` (3), and `tst_scxmlcoutput_namespace` (3).

Cumulative upstream Qt 6.12.1 autotests verified: **38 / 38 passing 100% cleanly (`25,875` assertions, `0` failures, `0` Fil-C traps)**.

### `QThread::terminate()` / `pthread_cancel` support (`filc/0037`, `qtbase/0011`)

Fil-C's `libpizlo.so` already exports every `_Unwind_*` symbol (`_Unwind_ForcedUnwind`, `_Unwind_Backtrace`, `_Unwind_GetCFA`, `_Unwind_GetIP`, `_Unwind_Resume`) and `__gcc_personality_v0` needed by glibc's `misc/unwind-link.c`. Adding a `libgcc_s.so.6661 -> libpizlo.so` symlink in the runtime stage alongside two small patches makes `pthread_cancel` and `QThread::terminate()` work end-to-end:

- **Remap `SIGCANCEL` (`filc/0037`):** `filc_runtime.c` remaps `user-glibc`'s `SIGCANCEL` (32) to unused host `SIGRTMAX` (64) in `filc_native_zsys_sigaction`, `signal_pizlonator`, `filc_native_zthread_kill`, and `filc_from_user_sigset`, avoiding collision with host `yolo-glibc`'s internal signal 32. [Patch 0037](../patches/filc/0037-remap-sigcancel-for-pthread-cancel.patch)
- **Event dispatcher cancellation points (`qtbase/0011`):** Added `pthread_testcancel()` in `qt_safe_poll` (`qcore_unix.cpp`) and `QEventDispatcherGlib::processEvents` (`qeventdispatcher_glib.cpp`) so `SIGCANCEL`-interrupted `ppoll`/`poll` loops cancel cleanly under Fil-C's `user-glibc`. [Patch qtbase/0011](../patches/qtbase/0011-test-pthread-cancel-in-event-dispatchers-on-filc.patch)

Both patches passed zero-fuzz forward and reverse `patch --dry-run`. With `0037` + `qtbase/0011` promoted, the full `tst_qthread` suite passes **66 / 66 (0 failed, 1 skipped)** — including `terminate()`, `terminated()`, `terminateAndPrematureDestruction()`, `terminateAndDoubleDestruction()`, and `terminateSelfStressTest()` — and both `page-smoke --require-sandbox` and `webgl-smoke` continue to pass (`rc=0`).

## Milestone 2B-1 — precise V8 roots verified in isolation

The active 0605 GN output and the Qt CMake GN output both select `use_filc=true`, pointer compression with a shared cage, and `direct_handle=false`. The root-record feature is off in those builds. Ordinary V8 collection uses indirect handle slots from main-thread HandleScopes, local heaps at safepoints, archived threads, and the persistent handle tables. Fil-C JavaScript shadow frames also have explicit root descriptors for tagged interpreter slots and builtin spills. Precise object pinning is a separate setting from handle visitation. The default major GC scan mode is `kNone` for conservative scanning, which the fixture checked while the worker was parked. The source audit found the selective pinning scope in V8 and its analysis tools, with zero call sites in the production Chromium C++ sources. Keep indirect handles and the precise frame visitors for 2B-2.

| Isolated verification | Result |
| --- | --- |
| V8 full GC with attached, populated Oilpan | Pass. Main-thread HandleScope and parked-worker LocalHandleScope slots kept their JavaScript objects alive. A traced reference from a rooted Oilpan object also survived. Weak observers cleared after the scopes and traced reference expired. The same collections finalized an unrooted Oilpan object first and its rooted peer after release. The fixture used the production handle ABI and `kNoHeapPointers` for the embedder. |
| Populated Oilpan with interior stack roots | Pass. The Milestone 2A binary used the staged root-record runtime and reclaimed both retained objects on the second collection after scope exit. |

Two fixtures passed with zero failures and zero timeouts. Run summaries are under `/tmp/qt-filc-612-resume/milestone-2b-1/final-run`. Read them with `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/milestone-2b-1/final-run`. The Fil++ fixture and promotion-only GN output are under `build/port-tests/filc-stack-root-milestone-2b-1`.

## Milestone 2A — isolated stack-root ABI verified

On 2026-12-11, paired the experimental Fil++ from `build/port-tests/v8-filc-dead-direct-roots/compiler-build/compiler/bin` (root emission through Fil-C patch `0012`) with the experimental `stdfil.h` and `libpizlo.so` from `build/port-tests/v8-filc-js-heap/runtime` (root records through `0013`). The existing compiler and runtime implementations agree on the root metadata layout. The isolated profile in `build/port-tests/filc-stack-root-milestone-2a` pins the header at compile time and places the staged runtime first in the linker's library search and the executables' RPATH. The loader resolved all three binaries to that runtime with library overrides cleared.

| ABI boundary | Installed or earlier layout | Milestone 2A layout |
| --- | --- | --- |
| Frame slots and origin | Standard parent/origin header and `N` capability lower slots. The 48-byte function origin ends in padding at byte 44. | `-mllvm -filc-probe-root-addresses` appends `N` paired address words after the lower slots. Byte 44 holds the layout tag and the lower count stays `N`. |
| Origin extensions | Standard frame origin and optional exception-handling suffix. | V1 scans recorded addresses. V2 also saves and restores the address lane across `setjmp`/`longjmp`. V3 puts a pointer to a 64-bit-word liveness bitmap eight bytes before the usual origin. A null bitmap permits conservative scanning. |
| Snapshot output | Installed `stdfil.h` and runtime provide `zstack_scan` for frame descriptions. | `zstack_root_records` emits 16-byte, 8-byte-aligned records with an arena offset at byte 0 and a numeric frame address at byte 8. Both fields carry no capability. |
| C++ object layout | Before V8 patch `0546`, the release build used the 8-byte `absl::Mutex` state word. Mixing those objects with newer ones shifted `MarkingWorklists` fields and left `Marker` undersized. | All rebuilt V8 and Oilpan objects use the 40-byte pthread-backed `std::mutex` and the same stack probe configuration. |

Fil++ rebuilt 20 translation units, including all seven CppGC jumbo objects, `v8_heap_base`, `v8_libbase`, `v8_libplatform`, and all fixture sources. The prebuilt third-party and system libraries use the compatible standard frame layout.

| Fixture | Result |
| --- | --- |
| Populated Oilpan interior roots | Pass. The first atomic collection retained two interior roots, and the second reclaimed their objects after scope exit. |
| V8 stack-marker and tagged-root smoke | Pass. The current-thread and parked-worker paths reported the expected raw and explicitly registered tagged roots. |
| Tagged roots through collection | Pass. An isolated C++ fixture ran Fil-C and Oilpan collections with a full tagged root on the main thread and a compressed tagged root on a parked worker. Oilpan's scan hook fed the parked snapshot to its marking visitor. An unregistered numeric tag did not retain its object. Both registered objects were reclaimed after scope exit and worker join. |

Three fixtures passed with zero failures and zero timeouts. Logs and the artifact manifest are under `/tmp/qt-filc-612-resume/milestone-2a`. Read the results with `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/milestone-2a/final-run`. Production WebEngine integration and automatic numeric tagged-root coverage remain Milestone 2B.

## Local checkpoint through patch 0605

Fil-C interpreter entry resets the function’s bytecode age and dispatches to lazy compilation when GC has flushed the bytecode. `GetActiveBytecodeArray` retains its type checks. Forward and reverse patch checks passed with zero fuzz, and fresh source preparation with `build/qt-filc prepare-webengine --check` exited 0. [Patch](../patches/qtwebengine/0605-reenter-filc-lazy-compilation-after-bytecode-flushing.patch)

The four-thread LLD relinks of `d8-filc-0605-lld` and WebEngine Core passed. `0605-d8-link.rsp` and `0605-core-objects.rsp` use the Fil++-compiled `v8_snapshot_jumbo_1.o` directly and retain the 0602 and 0604 object inputs. The isolated Core in `build/port-tests/webengine-filc-bytecode-flushing` matched the 0604 SONAME (`libQt6WebEngineCore.so.6`) and all 28 declared shared-library dependencies. Page, Widgets, Quick and WebView each passed with exit 0. Quick and WebView reached the render pass marker on the concurrent run and exited 0 on sequential reruns.

The three focused fixtures passed in both the targeted and top-level runs. The top-level V8 run exited 4 with 867 passes, 2 test failures, 2 ABI checks, 161 skips and zero timeouts across 1,032 cases. The sanitized comparison against 0604 showed zero new non-pass outcomes and three additional passes. The four remaining results are the known configuration and toolchain deltas for the cross-realm fixture, the stack-trace fixture, the young-generation requirement and the intentional `CHECK` fixture.

Logs are under `/tmp/qt-filc-612-resume`. Inspect the top-level run only with `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/0605-top`.

## Populated Oilpan fixture verified at 0605

The 0600 marker-only relink mixed two C++ layouts. Patch `0546` changed `v8::base::Mutex` from `absl::Mutex` to a pthread-backed `std::mutex` under Fil-C. The rebuilt `BasicMarkingState` used the resulting `MarkingWorklists` offsets, while the older `Heap::StartGarbageCollection` object still allocated the smaller `Marker`. Fil-C caught the mismatch during marking initialization.

Rebuilt `v8_filc_cppgc_stack_roots_smoke`, all seven `cppgc_base` jumbo objects, `v8_heap_base`, `v8_libbase` and `v8_libplatform` with the existing experimental Fil-C profile. Used the probe GN compile flags and the current `v8_libbase` source list, which includes `filc-address-space.cc`. Recreated the two support archives and linked with four-thread LLD. The compile commands, link response file and verification logs are in `/tmp/qt-filc-612-resume/oilpan-0605`.

`build/port-tests/v8-filc-heap-integration/gn-out/v8_filc_cppgc_stack_roots_smoke_0605` exited 0 with the matching experimental runtime from `build/port-tests/v8-filc-js-heap/runtime/stage/lib`. The first atomic collection kept two objects reachable through live interior pointers and reclaimed an unreachable object. The second reclaimed the two survivors after their roots left scope. This verifies the opt-in Oilpan path on a populated heap.

## Local checkpoint through patch 0604

The Fil-C root visitor now scans the tagged interpreter header slots during marking and evacuation so the cached feedback vector follows compaction. The keyed-store handler reloads its feedback vector from this header before passing it through CEntry. The interpreter entry, profiling entry and generator resume share this layout. Forward and reverse patch checks passed with zero fuzz. Fresh source preparation with `build/qt-filc prepare-webengine --check` exited 0. [Patch](../patches/qtwebengine/0604-visit-filc-interpreter-header-roots.patch)

Fil++ rebuilt `v8_base_without_compiler_jumbo_16.o` in `/tmp/qt-filc-612-resume/0604-clean-objects`. Both four-thread LLD relinks passed. `0604-clean-d8-link.rsp` and `0604-core-objects.rsp` use the 0604 frame object directly and retain the 0602 and 0603 object substitutions. The isolated Core in `build/port-tests/webengine-filc-interpreter-header-roots` matched the 0603 SONAME (`libQt6WebEngineCore.so.6`) and all 28 declared shared-library dependencies. The page, Widgets, Quick and WebView offscreen checks each passed with exit 0.

`test/mjsunit/migrations.js` passed three consecutive focused runs with compaction enabled. The top-level V8 run exited 4 with 864 passes, 2 test failures, 5 ABI checks, 161 skips and zero timeouts across 1,032 cases. The pass count rose from 863 at 0603 as `migrations.js` moved from an ABI check to a pass. The sanitized comparison showed no new non-pass test paths. Three existing test failures now report the same ABI check, for a total of three distinct ABI checks across the suite.

Logs are under `/tmp/qt-filc-612-resume`. Inspect the top-level run only with `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/0604-top` and use the same helper for `0604-migrations-1` through `0604-migrations-3`.

## Local checkpoint through patch 0603

Updated the V8 snapshot deserializer lookup for Fil-C metadata compatibility. Fresh source preparation with `build/qt-filc prepare-webengine --check` passed with patch 0603 installed. [Patch](../patches/qtwebengine/0603-restore-managed-external-reference-capabilities.patch)

The Fil++ compile and four-thread LLD relinks of `d8-filc-0603-lld` and WebEngine Core passed. Both response files, `0603-d8-link.rsp` and `0603-core-objects.rsp`, use the compiled 0603 snapshot object and carry over both 0602 object substitutions. The isolated Core in `build/port-tests/webengine-filc-snapshot-metadata` matched the 0602 SONAME and declared shared-library dependencies. The offscreen page, Widgets, Quick and WebView rendering checks all passed with exit 0.

The focused snapshot test passed, and the six-case run finished with 5 passes, 1 skip, and zero failures, ABI checks or timeouts. The top-level V8 run exited 4 with 863 passes, 5 test failures, 3 ABI checks, 161 skips and zero timeouts across 1,032 cases. `test/mjsunit/serialize-deserialize-now.js` passed, improving on 862 passes and 4 ABI checks at 0602. The sanitized comparison showed no new failures or ABI checks.

Build and test logs are under `/tmp/qt-filc-612-resume`. Inspect the top-level run only with `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/0603-top`.

## Local checkpoint through patch 0602

The main and concurrent major marking visitors both call `SharedFunctionInfo::CompareExchangeAge` when aging bytecode. Its direct cast from the numeric heap address dropped the Fil-C capability before the 16-bit atomic write. The accessor now resolves the field through `base::AddressToPointer` and keeps the existing relaxed compare-and-swap. [Patch](../patches/qtwebengine/0602-preserve-the-v8-function-age-field-capability.patch)

Fresh source preparation with `build/qt-filc prepare-webengine --check` exited 0. Both affected Fil-C jumbo compiles and the four-thread LLD relinks of `d8-filc-0602-lld` and WebEngine Core exited 0. Both link response files (`0602-d8-link.rsp` and `0602-core-objects.rsp`) use `v8_base_without_compiler_jumbo_21.o` and `v8_base_without_compiler_jumbo_25.o` directly from `/tmp/qt-filc-612-resume/0602-objects`. Reuse these substitutions for subsequent incremental relinks. The isolated Core in `build/port-tests/webengine-filc-function-age` passed the offscreen page, Widgets, Quick and WebView rendering checks, each with exit 0.

The six-test runner exited 4 with 3 passes, 2 test failures, 1 ABI check, zero skips and zero timeouts. All six cleared the major marking ABI check. `test/mjsunit/empirical_max_arraybuffer.js`, `test/mjsunit/regexp-match-global-atom-cache.js` and `test/mjsunit/unbox-double-arrays.js` passed. `test/mjsunit/array-buffer-limit.js` and `test/mjsunit/huge-typedarrays.js` reached test check mismatches. `test/mjsunit/serialize-deserialize-now.js` reached an ABI check in `Deserializer::ReadRawExternalReference`. Inspect the subset through `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/0602-marking-subset`.

The top-level V8 run exited 4 with 862 passes, 5 test failures, 4 ABI checks, 161 skips and zero timeouts across 1,032 cases. The three subset passes also passed in the top-level run, up from 859 passes at 0601. The safe summaries showed no new non-pass test paths and zero major marking ABI checks. Inspect this run only with `bash /tmp/qt-filc-612-resume/safe_summary.sh /tmp/qt-filc-612-resume/0602-top`.

## Local checkpoint through patch 0601

V8 uses each Fil-C shadow frame's own descriptor to enumerate its tagged roots. Typed frames with JavaScript linkage also use the descriptor when present. Rebuilt `v8_base_without_compiler_jumbo_16.o` and incrementally relinked `d8-filc-0601-lld` and WebEngine Core with four-thread LLD. The isolated Core in `build/port-tests/webengine-filc-frame-descriptors` passed all four offscreen render checks (page, Widgets, Quick and WebView). [Patch](../patches/qtwebengine/0601-use-own-filc-frame-descriptors-for-root-iteration.patch)

The top-level V8 run covered 1,032 cases with 859 passes, 3 test failures, 9 ABI checks, 161 skips and zero timeouts. `test/mjsunit/object-literal-gc.js` moved from failure to pass, and every previous pass remained a pass.

Six ABI checks reach major marking through `MarkCompactCollector::ProcessMarkingWorklist` or `ConcurrentMarking::RunMajor`. Inspect V8 run directories only with `bash /tmp/qt-filc-612-resume/safe_summary.sh <run-dir>`. The verified top-level run is `/tmp/qt-filc-612-resume/0601-top`.

## Local checkpoint through patch 0600

Oilpan skips stack enumeration when its allocated page memory is zero. The page accounting covers normal and large pages, and the marker still visits its persistent roots before checking page memory. Rebuilt `cppgc_base_jumbo_4.o` and relinked `d8-filc-0600` and WebEngine Core. Fresh source preparation and all four WebEngine render tests passed. The isolated Core library is in `build/port-tests/webengine-filc-empty-oilpan`. [Patch](../patches/qtwebengine/0600-skip-stack-root-scan-for-empty-oilpan-heaps.patch)

The 28-case subset finished with 18 passes, one test failure, eight other runtime validation results, and one skip. `regress-1400809.js` passed. All 28 cases advanced past the original Oilpan stack-root validation. The top-level run finished with 858 passes, four test failures, nine runtime validation results, and 161 skips across 1,032 cases. Every previous pass remained a pass.

The opt-in stack-root smoke fixture passed 10/10 on the experimental Fil-C toolchain. The populated-Oilpan baseline executable passed. Recompiling its marker target from the current tree reached the same initialization validation failure with both the earlier and patched marker source, so the rebuilt populated fixture remains pending.

- V8 registers handle-table roots and enumerates tagged values in Fil-C JavaScript shadow frames, including builtin spill slots.
- Oilpan visits its persistent roots separately and needs C++ stack roots for objects reachable through local pointers on a populated heap.
- With V8 conservative scanning off and precise handle pinning on, the same 28 baseline cases reached Oilpan stack enumeration.
- Oilpan can store multiple objects in one Fil-C allocation, so root discovery needs the live interior offsets and the corresponding frames.
- Explicit tagged-root scopes cover the values registered at each site. Complete coverage also needs registration across C++ call sites, collection boundaries, and parked worker threads.
- The installed Fil-C runtime exposes frame descriptions. The experimental root-record ABI supplies the interior offsets and frame positions needed by the opt-in visitor.

Chromium's `Error.stack` implementation uses own-property lookup. The version-tagged fixture still checks inherited behavior. The branch-matched upstream fixture removed those checks and passed with `--stack-size=300`. At its original 100 KiB setting, it reaches a separate stack-depth assertion. The three related fixtures `error-stack.js`, `stack-traces.js`, and `stack-traces-2.js` passed at their declared settings. The branch-matched fixture is in `/tmp/qt-filc-612-resume/0600-branch-test`. [V8 fixture update](https://github.com/v8/v8/commit/9cfa2ca3fee87bd2919978d73d0ea28b93493be8)

Build and test logs are in `/tmp/qt-filc-612-resume`.

## Local checkpoint through patch 0599

Linux builds configured with `QT_FILC_WEBENGINE=ON` link WebEngine Core with LLD and a four-thread limit. Keep `ld.lld` on `PATH`. Fresh source preparation, CMake generation, and a Core relink using the generated rule passed. The offscreen page, Widgets, Quick, and WebView rendering tests passed against the library in `build/port-tests/webengine-filc-lld`. [Patch](../patches/qtwebengine/0599-use-lld-for-filc-webengine-core.patch)

The 29 runtime validation results from `0598` group into 27 stack-root ABI failures, one intentional runtime assertion, and one fixture that requires a young generation. Of the three fixture failures, the upstream status file skips `cross-realm-filtering.js`, `stack-traces-overflow.js` has an `Error.stack` comparison failure, and `regress-1400809.js` needs its quoted temporary-log option passed as one argument. The Fil-C runner now decodes the upstream flag quoting. The 32-case rerun recorded 28 stack-root ABI failures, the two other runtime outcomes, and two fixture failures. [Runner](../tests/v8/mjsunit-runner.cpp)

The opt-in stack-root probe rebuilt the heap-base, stack-smoke and tagged-root targets and passed 10 runs. It uses the experimental compiler in `build/port-tests/v8-filc-dead-direct-roots` and the runtime in `build/port-tests/v8-filc-js-heap`. The active `d8` runtime lacks `zstack_root_records`, and the active builtin compiler rejects `-filc-probe-root-addresses`. The production stack-root work remains open. It needs a compiler and runtime with the same root-record ABI, plus coverage for live numeric tagged roots across collection points before enabling it in the production profile. [Stack-root experiment](qt-module-status.md#webengine-stack-root-experiment)

Build and test logs are in `/tmp/qt-filc-612-resume`.

## Local checkpoint through patch 0598

The Fil-C V8 emitter sets the IEEE 754 quiet bit for NaN inputs explicitly. Fil-C can fold the previous subtraction by zero at optimization time, which let an array value retain the reserved bit pattern used for empty elements. The emitted expression preserves the sign and payload and passes through other values, including signed zero. A Fil-C C++ probe verified the bit patterns for both float widths. [Patch](../patches/qtwebengine/0598-quiet-nan-payloads-explicitly-in-filc-builtins.patch)

Fresh source preparation passed through `0598`. The Fil-C `mksnapshot` regenerated 35 affected builtin sources across 27 compile targets, and all 27 compiled. The relinked `d8-filc-0598` passed `array-push-hole-double.js` and the related numeric and profiler fixtures.

With `TZDIR=/usr/share/zoneinfo`, the top-level V8 run finished with 840 passes, 3 test failures, 29 runtime validation failures and 160 skips across 1,032 cases. The NaN regression and the two timezone fixtures were the only outcome changes from the `0597` baseline. The remaining test failures were `cross-realm-filtering.js`, `regress-1400809.js`, and `stack-traces-overflow.js`. A direct invocation of `regress-1400809.js` with `--logfile=+` reached the known stack-root ABI validation failure.

WebEngine Core relinked with LLD into `build/port-tests/webengine-filc-nan-quiet`. Against the existing Qt 6.12.1 stage, the offscreen page and the Xvfb Widgets, Quick and WebView rendering tests all passed. Build and test logs are in `/tmp/qt-filc-612-resume`.

## Local checkpoint through patch 0597

- `0596` stores V8 queue links as typed atomic pointers and uses release stores and acquire loads to publish each queued record. [Patch](../patches/qtwebengine/0596-keep-v8-locked-queue-links-as-atomic-pointers.patch)
- `0597` samples the Fil-C interpreter frames for CPU profiles. The top-level V8 run passed the profiler regression `regress-332570754.js`. [Patch](../patches/qtwebengine/0597-sample-v8-interpreter-shadow-frames-under-filc.patch)

The baseline `d8-filc-0597` run covered 1,032 top-level V8 cases with 837 passes, 6 test failures, 29 runtime validation failures and 160 skips. The offscreen page and the Xvfb Widgets, Quick and WebView render tests passed against the isolated Core library in `build/port-tests/webengine-filc-profiler`. Logs are under `/tmp/qt-filc-612-resume`.

Both non-ICU timezone fixtures pass when the Fil-C C library receives the host timezone database through `TZDIR=/usr/share/zoneinfo`. Use that setting when comparing top-level suite runs.

## Local checkpoint through patch 0595

- `0594` dispatches callable objects created by V8 embedders through the caller's native-context API delegates. It checks the callable and constructor bits before dispatching to the corresponding proxy builtins. The Fil-C embedding fixture covers argument, receiver and constructor semantics and checks that ordinary objects and proxies reject calls and construction with `TypeError`. Both upstream callable-object tests and the focused proxy and `Reflect.construct` tests pass. [Patch](../patches/qtwebengine/0594-dispatch-v8-api-callable-objects-under-filc.patch) · [Embedding fixture](../tests/webengine/v8-filc-callable-object.cpp)
- `0595` increments an existing feedback vector's invocation count on interpreter entry. The Fil-C entry had omitted that counter, which V8 uses when collecting coverage. Five upstream tests for precise, block, asynchronous and class-field coverage now pass. [Patch](../patches/qtwebengine/0595-count-v8-interpreter-invocations-for-coverage-under-filc.patch)

The existing GN build is in `build/port-tests/webengine-filc-dawn-version/core`. Rebuild `obj/v8/v8_snapshot/v8_snapshot_jumbo_1.o` with the GN compile command and relink `d8` with `d8-filc-ctx.rsp`. To link the embedding fixture, compile it with the same Fil-C flags as `obj/v8/d8/d8.o`, then replace the `obj/v8/d8/` entries in the response file with the fixture object. The fixture binary runs beside `icudtl.dat` with the signal-context runtime first in `LD_LIBRARY_PATH`. The relinked WebEngine Core and build logs are in `build/port-tests/webengine-filc-callable`.

Fresh source preparation applied the full series through `0595`. The isolated WebEngine Core passed the offscreen page, Widgets and WebView smoke tests and three Quick runs under Xvfb.

The top-level V8 run in `build/v8-upstream-tests/0595-top` finished with 836 passes, 6 failures, 30 traps and 160 skips across 1,032 tests. The seven previous failures that passed were the two callable-object tests and the five coverage tests. Conservative GC stack scanning accounted for 27 traps. The raw runner also includes `packed-elements`, which upstream marks skipped for single-generation builds.

## Local checkpoint through patch 0593

The working tree carries patches `0581`–`0593`. The active Chromium source is in `build/qt-webengine-6.12/src/3rdparty/chromium`. The existing GN build is in `build/port-tests/webengine-filc-dawn-version/core`.

- `0590` preserves the subject pointers when the regexp interpreter compares UTF-16 backreferences. The interpreter calls the typed comparison methods directly. The address-based entry points still serve generated code. [Patch](../patches/qtwebengine/0590-retain-utf16-subject-pointers-in-regexp-backreferences.patch)
- `0591` escapes UTF-16 code units outside the byte range before passing the remaining values to `std::isprint`. The upstream `debugPrint.js` fixture prints its three `\x2028` strings and reaches its explicit GC. The GC still traps in the known conservative stack scan. [Patch](../patches/qtwebengine/0591-check-the-byte-range-before-printing-utf16.patch)
- `0592` records the previously local Fil-C stack-limit work and fixes its overflow exception path. The main isolate, background isolates and compiler tasks use the Fil-C stack floor with 1 MiB reserved for runtime calls. A probe showed that `Isolate::Throw` reached a valid native stack frame about 1 MiB above the runtime floor and outside V8's fixed-size central stack window. The current-frame check now uses the thread bounds from Fil-C. [Patch](../patches/qtwebengine/0592-align-v8-stack-checks-with-filc-thread-bounds.patch)
- `0593` keeps Skia's trace-category cache in a typed atomic pointer. The integer cache lost the capability on the second read at a trace site, which intermittently trapped in `SkCanvas::drawRect` during Quick browser testing. A focused Fil-C fixture that calls the same trace site twice trapped with the original header and passed with the patched header. [Patch](../patches/qtwebengine/0593-cache-skia-trace-category-pointers-with-capabilities.patch)

Fresh preparation applied the full series through `0593`. The rebuilt `d8-filc-0592` uses the saved `d8-filc-ctx.rsp` and the signal-context runtime in `build/port-tests/filc-signal-context-snapshot/runtime/lib`. The top-level `mjsunit` run finished with 829 passes, 13 failures, 30 traps and 160 skips across 1,032 tests. Four focused regexp tests and five stack-overflow cases passed. The smaller and oversized stack limits and background compilation also passed their focused tests. `stack-traces-overflow.js` still fails an assertion about the captured error stack. Logs are in `build/v8-upstream-tests/0592-*`.

The relinked WebEngine Core and browser logs are in `build/port-tests/webengine-filc-utf16/0593`. The offscreen page smoke test, Widgets and WebView passed. Quick passed ten consecutive runs under Xvfb. The browser tests loaded the relinked library through `LD_LIBRARY_PATH` and used the staged plugins, resources and subprocess.

## Resume from patch 0579

`d8 --print-bytecode` and `d8` with a script file now run. Test `d8` is `build/port-tests/webengine-filc-dawn-version/core/d8-filc-bc`, linked from the saved `d8-filc-ctx.rsp` with Ninja's `d8` link line. Run it with the patched runtime first in `LD_LIBRARY_PATH`.

**Patch `0579`** (3 files): bytecode arrays were read through pointers rebuilt from integer addresses.

- `interpreter/bytecode-array-iterator.cc`: both constructors and `UpdatePointers()` build `start_` with `base::AddressToPointer<uint8_t>`. Before, `BytecodeArrayIterator` trapped on its first byte.
- `objects/bytecode-array.cc`: both `Disassemble()` overloads pass the decoder a checked pointer.
- `interpreter/bytecode-decoder.cc`: one-byte signed and unsigned operands use `base::ReadUnalignedValue`, as two- and four-byte operands already did.
- Jitless execution never ran this code, which is why only `--print-bytecode` trapped. Rebuilt: `v8_base_without_compiler_jumbo_30.o`, `_31.o` and `_34.o`.

**Patch `0580`** (1 file, `base/platform/platform-posix.cc`): `MemoryMappedFile::open()` and `create()` passed `OS::GetRandomMmapAddr()` as the `mmap` hint. Fil-C accepts a non-null address only for an existing mapping, so `d8 file.js` trapped in `zsys_mmap`. Under Fil-C the hint is null, as in `OS::Allocate()`. Rebuilt: `v8_libbase_jumbo_6.o`.

Verified: `d8-filc-bc --jitless --print-bytecode` on a script file prints the bytecode for 9 functions, including `SwitchOnSmiNoFeedback`, `JumpLoop`, `SwitchOnGeneratorState`, `SuspendGenerator` and two handler tables. It prints `c 20 e 1,2 6 9 123456789012` and `async 42`. After relinking Core, the three browser tests pass, and the page smoke test passes 5 of 5 runs.

**QV4 JIT.** This stays disabled. Stock Fil-C rejects `mmap` and `mprotect` with `PROT_EXEC` (see the QML allocator probe below), and machine code generated at run time would not carry Fil-C checks. QML uses the QV4 interpreter or `qmlcachegen` C++ compiled with Fil-C.

## Resume from patch 0577

WebEngine Core, Widgets and Quick are now installed in the shared stage `build/qt-addons-stage`, and the Fil-C browser views pass `test-addon` under Xvfb. Work and logs are in `build/port-tests/webengine-filc-quick`.

**Building Quick and the plugins without Ninja.** The `.ninja_log` in `build/qt-addons/webengine-config-resumed` is corrupt, so Ninja treats every output as dirty. Running it would rerun GN, the Chromium build, the Core relink and the `src/host` sub-build. Instead, the commands for each product come from `ninja -t commands <target>`, filtered to the product, excluding `src/host`, and dropping commands whose `-o` output already exists. They run in order: code generation, the PCH, then the remaining compiles and the links. Every compile and link is `fil++` (through `link-qt-filc`). This built `libQt6WebEngineQuick`, `libQt6WebEngineQuickDelegatesQml`, the `QtWebEngine` and `ControlsDelegates` QML plugins and the designer plugin. The `.prl`, `.pc` and `.pri` files come from the same commands (`QtFinishPrlFile`, `QtFinishPkgConfigFile`, `QtGenerateLibPri`).

**Install.** `cmake --install .` needs the resource packs and locales in `src/core/Release/x86_64`. They were linked there from `webengine-filc-dawn-version/core` for the install, and the links were removed afterward. CMake copies a symlink as a symlink, so the stage copies were then replaced with the real files.

**Test driver.** `test-addon qtwebengine` and `qtwebview` now link with `-rpath-link` to NSS and NSPR. At run time they set `LD_LIBRARY_PATH` with the patched `libpizlo.so` first, `QTWEBENGINE_RESOURCES_PATH`, `QTWEBENGINE_LOCALES_PATH` and `QTWEBENGINE_CHROMIUM_FLAGS=--no-sandbox --disable-gpu --js-flags=--jitless --enable-logging=stderr`. The time limit per view is 180 seconds. Run them with `QT_FILC_DESKTOP_INSTALL_PREFIX=$PWD/build/qt-addons-stage`. Qt WebView was rebuilt into that stage with `build-addon qtwebview`, which now also builds its WebEngine backend.

**Patch `0577`** (1 file, `base/debug/stack_trace.cc`): `TraceStackFramePointers()` returns an empty trace under Fil-C. It rebuilt frame pointers from saved stack integers, which have no capability. The Quick renderer trapped there when `WebViewImpl::MojoDisconnected()` recorded a `StackTrace`. Only `base_jumbo_40.o` was recompiled.

**Patch `0578`** (1 file, `third_party/protobuf/src/google/protobuf/port_def.inc`): `PROTOBUF_PREFETCH_WITH_OFFSET` is empty under Fil-C. The `prefetcht0` inline asm takes a pointer operand, which Fil-C rejects at run time. Generated `ByteSizeLong()` functions inline it through `Prefetch5LinesFrom7Lines`, and the WebView browser trapped in `NetworkIDProto::ByteSizeLong()` while reading its saved network quality prefs. The 779 target objects whose deps include `port_def.inc` were recompiled (`run-rebuild.sh pbpf`, `fail=0`). Host-toolchain objects were skipped.

Verified after relinking Core: `test-addon qtwebengine` (Widgets and Quick) and `test-addon qtwebview` exit 0, and the offscreen page smoke test passes 5 of 5 runs with no Fil-C traps.

## Resume from patch 0569

Patches `0569` to `0576` make `Function.prototype.apply` accept array-likes and extend the WebEngine smoke coverage past one inline script. The new page smoke test (`tests/webengine/page-smoke.cpp`, Fil-C C++, built into `build/port-tests/webengine-filc-page-smoke/page-smoke`) serves three resources from a `filc-smoke://` scheme handler and checks 33 results over three stages:

- Stage 1 (`page1.html`): spread calls, `apply` with an array-like, `Reflect.apply` and `Reflect.construct`, string and number sort, a typed array, the `TypeError`s for calling a class and a non-function, DOM creation and `innerHTML`, bubbling `click` and `CustomEvent` dispatch, the order of synchronous code, promise and `queueMicrotask` callbacks and `setTimeout`, `setInterval`/`clearInterval`, `clearTimeout`, `await`, and `fetch` of JSON, text and a missing resource.
- Stage 2: a second navigation to `page2.html` (`location.href`). It checks `DOMContentLoaded`, `history.length` and that page 1's globals are gone.
- Stage 3: `history.back()` to `page1.html`.

The test exits 0 on success, 3 on a failed check, 4 on a 60 second timeout and 5 if the renderer dies. Work is in `build/port-tests/webengine-filc-resume-0559` and `build/port-tests/webengine-filc-page-smoke`. Each original file is in `before/`. The base for `filc-asm-builtins.cc` after `0568` is kept separately, because `before/` holds its pre-`0559` copy.

**Patch `0569`** (1 file, `src/builtins/filc/filc-asm-builtins.cc`):

- `CreateListFromArrayLike` is a runtime function, not a builtin, so the weak symbol that `FunctionPrototypeApply` called was always null. `FunctionPrototypeApply` and `ReflectApply` now tail-call `CallWithArrayLike`, and `ReflectConstruct` tail-calls `ConstructWithArrayLike`, as x64 does. A null or undefined argument list keeps its fast path.
- The spread forms of `InterpreterPushArgsThenCall` and `InterpreterPushArgsThenConstruct` drop the spread from `argc` and pass the spread value, not its register address, to `CallWithSpread`/`ConstructWithSpread`.
- `FilcInvokeJSFunction` throws `kThrowConstructorNonCallableError` when a class constructor is called without `new`.
- `FilcCallImpl` calls `Runtime::kThrowCalledNonCallable` for a non-callable target instead of aborting.
- `d8`: `apply` with `arguments`, arrays, `{length: n}` objects and 1,000 elements, `Reflect.apply`/`construct`, `new.target`, spread calls and spread `new`, and the expected `TypeError`s.

**Patch `0570`** (3 files): a Torque `BuiltinPtr` is a Smi builtin id, which x64 `CallBuiltinByIndex` untags. The emitter called `filc_v8_builtin_entry(r13, id)` with the tagged value. It now emits `filc_v8_builtin_pointer_entry(r13, word)`, which checks the Smi tag and untags it. `mksnapshot` re-emitted 22 builtins (29 call sites): `ArrayPrototypeJoinImpl`, `ArrayTimSort`, `ArrayTimSortIntoCopy`, `ArrayPrototypeToLocaleString` and 18 TypedArray builtins. The 21 affected shards were recompiled. Joining an array of strings had trapped at address `0x1`.

**Patch `0571`** (1 file, `src/objects/js-array-buffer-inl.h`): `JSTypedArray::DataPtr()`, `JSArrayBuffer::backing_store()` and `JSDataView::data_pointer()` turn their integer field into a pointer with `base::AddressToPointer`, which recovers the sandbox capability. `extension_handle_location()` and `extension_location()` do the same. `set_extension()` registers the `ArrayBufferExtension` and `extension()` decodes it through the exact registry. `TypedArray.sort`, `fill`, `set`, `copyWithin` and `ArrayBuffer.prototype.transfer` had trapped.

**Patch `0572`** (1 file, `base/threading/sequence_local_storage_map.h`): `InlineValue` was a struct of only `char bytes[8]`. Passed or returned by value, such a struct travels as an `i64` and drops a stored pointer's capability. The browser trapped in `mojo::GetBadMessageCallback` when a page bound `sessionStorage`. Under Fil-C a union adds a `void*` overlay, so the struct travels as a pointer. The probe `sls-union-probe/` shows the loss with the original layout and none with the overlay at `-O2` and `-O0`. 27 objects were rebuilt.

**Patch `0573`** (2 files): `ToCData` and `FromCData` in `src/api/api-inl.h` registered function pointers but cast data pointers. A `Foreign` keeps its pointer as an integer, so the data came back without a capability. Data pointers now go through `FilcRegisterExternalPointer` and `FilcExternalPointerFromAddress`. `MicrotaskQueue::EnqueueMicrotask(callback, data)` registers both. The renderer had trapped in `Runtime_RunMicrotaskCallback` running a Blink microtask after `fetch`.

**Patch `0574`** (2 files):

- `src/sandbox/sandbox.cc`: only the partially reserved sandbox registered its range with `FilcRegisterAddressRange`. The full sandbox, which `d8` and the renderer use, now registers its subspace reservation (`ReservationBasePointer()`), and `TearDown()` unregisters it. Before, an address inside the sandbox but outside the pointer cage, such as an `ArrayBuffer` backing store, could not get its capability back.
- `src/init/isolate-group.cc`: `SandboxedArrayBufferAllocator::Allocate()` builds its result with `base::AddressToPointer`. Before, the memset after growing the accessible region trapped.
- A first attempt registered mappings in the emulated subspace. Tracing showed that this sandbox is not emulated, so that change was reverted.

**Patch `0575`** (1 file, `src/builtins/filc/filc-asm-builtins.cc`): generators and `await`.

- Cause: the Fil-C interpreter entry stands in for x64's return address `InterpreterEnterAtNextBytecode`. When a handler returns, it continues at the next bytecode unless the current one is `Return`. `SuspendGenerator` also leaves the frame, so the entry ran the generator body past its suspension point. `g()` returned `undefined`, `await 5` continued at once with the stale bytecode offset (67) as its value, and a later resume hit `SwitchOnGeneratorStateHandler reached unreachable code` in the renderer.
- The dispatch loop is now `FilcInterpreterDispatchLoop()`, which leaves the frame on `Return` and `SuspendGenerator`.
- `ResumeGeneratorTrampoline` stores the sent value into `input_or_debug_pos`, as x64 does. It then enters through `FilcInterpreterEntryImpl` with the generator as `new.target`, like x64's jump to the function's code. Before, it built the frame itself, stored the raw feedback cell value and called the first handler without the dispatch loop.
- `d8`: `next` with sent values, spread of a generator, `return` through `finally`, `throw` into a `catch`, `await` of values, promises and timers, async generators with `for await`, and `await` of a rejected promise.

**Patch `0576`** (1 file, `third_party/abseil-cpp/absl/synchronization/mutex.cc`): `absl::Mutex` and `absl::CondVar` pack the waiter's `PerThreadSynch*` with flag bits into an `intptr_t`. Only a contended unlock with waiters decodes it, so page-smoke trapped in `absl::Mutex::UnlockSlow` (ipcz `BufferPool::FreeBlock`) in about one run in five. `Synch_GetPerThread()` registers each `PerThreadSynch` in a strong `zexact_ptrtable`, and `GetPerThreadSynch()` and the new `GetCvPerThreadSynch()` decode through it. The `PerThreadSynch` lives in its `ThreadIdentity`, which is never freed.

**State:**

- `page-smoke`: `run2.log` trapped in `RunMicrotaskCallback` (`0573`). `run3.log` reached `loadFinished` and hit the generator trap (`0575`). `run4.log` passed every check but one. That check expected a `TypeError` for the missing resource, but Qt answers a custom-scheme `UrlNotFound` with an HTTP 404 (`custom_url_loader_factory.cpp`), so the test now expects `status 404`. `run5.log` hit the mutex trap (`0576`). `run6.log` and `run7.log` passed all 33 checks. After `0576`, `run10.log` to `run19.log` passed 10 of 10.
- The original smoke test passes (`smoke/run30.log` to `run32.log`).
- Rebuilds: `abx` (185 objects, `fail=0`) covered `0571`'s extension and `DataPtr` changes and `0573`. `bsg` rebuilt the same 185 objects for the `backing_store()`/`data_pointer()` getters (`ok=183 skip=2 fail=0`; the two skipped objects were already newer than the header). On the relinked `d8` and library, the `d8` checks pass, `page-smoke` `run40.log` to `run49.log` pass 10 of 10, and `smoke/run40.log` to `run42.log` pass. `mutex.o`, `v8_libbase_jumbo_2.o`, `v8_base_without_compiler_jumbo_29.o`/`_55.o`/`_3.o` and `v8_snapshot_jumbo_1.o` were compiled individually.
- Known gap at this checkpoint: `--print-bytecode` trapped in `BytecodeArrayIterator`. Fixed in `0579`.

**Series check:** applying `0559` to `0576` to `before/` reproduces all 70 changed files byte for byte. `0569` applied to its separate base reproduces the pre-`0575` builtins file. `prepare-webengine --check` passed through `0576` (log `prepare-check-0576.log`).

**Next steps:**

- Build Qt WebEngine Widgets and Quick, install them in the shared stage, and run `build/qt-filc test-addon qtwebengine` and `qtwebview` under Xvfb (done through `0578`).
- Fix `--print-bytecode` in `BytecodeArrayIterator` (done in `0579`).

## Resume from patch 0559

Patch `0559` (`0559-keep-pointer-capabilities-across-base-mojo-ipcz-and-histograms.patch`, 31 files) keeps pointer capabilities that Chromium stores as integers, and it avoids signals the Fil-C runtime owns. Both problems trapped the first live `QWebEnginePage` smoke test (`build/port-tests/webengine-filc-smoke`). Work is in `build/port-tests/webengine-filc-resume-0559`. The original files are in its `before/` directory. Applying the patch to `before/` reproduces the working tree byte for byte.

**Key changes in `0559`:**

- `base/lazy_instance_helpers.{h,cc}`, `base/lazy_instance.h`, `base/memory/singleton.h`, `base/task/lazy_thread_pool_task_runner.{h,cc}`: store `LazyInstance` and `Singleton` state as `std::atomic<void*>` under `__FILC__`. The 1,054 dependent objects were recompiled. The smoke test then passed `ContentMainDelegateQt::BasicStartupComplete`.
- `base/memory/weak_ptr.{h,cc}`: `WeakPtrFactoryBase` keeps the owner as `void*` under `__FILC__` (through `StoredPtr`, `ToStoredPtr` and `FromStoredPtr`), instead of `uintptr_t`. This fixes the null-capability read in `TaskQueue::QueueEnabledVoter` while `BrowserTaskExecutor::Create()` runs. Other builds keep the original `uintptr_t` code.
- `base/process/launch_posix.cc`: Fil-C uses the portable `signal()` reset in `ResetChildSignalHandlersToDefaults()`, because Fil-C rejects raw syscall 13 (`rt_sigaction`) in the forked zygote child.
- New `third_party/ipcz/include/ipcz/filc_ptr.h`: `ipcz::filc::PtrToBits` and `BitsToPtr` record pointers in a Fil-C `zexact_ptrtable` (from `stdfil.h`) and recover the capability on decode. The encoded value is the pointer's own address, so handle values, comparisons and ipcz's `tracked_objects_` set are unchanged. Other compilers keep the plain casts. It is used by:
  - ipcz `APIObject` handles (`api_object.h`);
  - the Mojo ipcz driver object and message handles and trap trigger contexts (`ipcz_driver/object.h`, `mojo_message.h`, `mojo_trap.cc`);
  - the rejected-message error string (`core_ipcz.cc` and `ipcz_driver/driver.cc`);
  - the Mojo public trigger and event contexts in `simple_watcher.cc`, `wait.cc`, `wait_set.cc`, `invitation.cc`, `bindings/lib/message.cc` and `bindings/direct_receiver.cc`.

  The browser had trapped in `OpenPortals` from `MojoCreateMessagePipe`. ipcz transactions are only compared or used as lookup keys, so they still use plain casts.
- `content/app/content_main.cc`: `SetupSignalHandlers()` skips SIGILL, SIGFPE, SIGSEGV, SIGBUS and SIGTRAP under Fil-C. The Fil-C runtime owns them, and `sigaction()` fails with `ENOSYS`. That failure broke the `CHECK_EQ` and caused the `int3` `IMMEDIATE_CRASH` in every `QtWebEngineProcess`. The C probe `sigaction-probe/probe.c` confirms which signals Fil-C refuses.
- New `base/metrics/atomic_histogram_pointer.h`: `base::internal::AtomicHistogramPointer` is `std::atomic<HistogramBase*>` under Fil-C and `std::atomic_uintptr_t` otherwise, with overloaded load and store helpers. `HISTOGRAM_POINTER_USE`, `STATIC_HISTOGRAM_POINTER_BLOCK`, `STATIC_HISTOGRAM_POINTER_GROUP` and `PersistentSampleVector` use it. `skia/ext/skia_histogram.{h,cc}` uses `skia::AtomicHistogramPointer` (`std::atomic<void*>` under Fil-C). This fixes the trap in `net::NetworkQualityEstimator::AddAndNotifyObserversOfRTT`.
- `gin/thread_isolation.cc`: `PkeyAlloc()` returns -1 under Fil-C, so thread isolation stays off, as on hardware without protection keys. Without this, `gin::ThreadIsolatedAllocator` initializes PartitionAlloc's reserved address space and `mmap` traps on its fixed address hint.

**State:**

- `smoke/run1.log`: trapped on zygote `rt_sigaction` and on `QueueEnabledVoter`. Fixed.
- `smoke/run2.log`, after 5,666 `weak_ptr.h` objects were rebuilt with no failures: trapped in ipcz `OpenPortals`, and the children hit the `SetupSignalHandlers` `CHECK`. Fixed, with 47 objects rebuilt.
- `smoke/run3.log`: prints `[smoke] QWebEnginePage created`. Mojo IPC works end to end, and the network service receives `SetParams` through `SimpleWatcher`, `Connector` and stub dispatch. The run trapped in the NQE histogram cache and, in the children, in `gin::ThreadIsolatedAllocator`. Both are fixed. `run-rebuild.sh hist <gin/thread_isolation.cc>` recompiled the 3,886 histogram-dependent objects (`ok=3882 skip=4 fail=0`). The script skips objects newer than the reference file, so rerunning it resumes a stopped rebuild.
- `smoke/run4.log`, after the relink: the histogram and thread-isolation traps are gone, and the browser reaches `QWebEnginePage::setHtml`. Two new traps, both fixed by patch `0560`:
  - BoringSSL `init_fork_detect()` called `madvise(addr, len, -1)` in every child process. That call checks for qemu, which ignores `madvise`. Fil-C rejects unknown advice by stopping the process, not by returning `EINVAL`.
  - `cc::LayerTreeImpl` read `discardable_image_map_updater_`, a field marked `STACK_ALLOCATED_IGNORE`. The annotation attribute emits `llvm.ptr.annotation`, which the Fil-C runtime reports as an unhandled intrinsic. The linked library had 711 such call sites, mostly from Blink's `ALLOW_DISCOURAGED_TYPE` and `GC_PLUGIN_IGNORE`.
- Select objects by full path from `ninja -t deps`. Matching jumbo object basenames also selects same-named objects in other targets. That error once left `obj/media/base/base/base_jumbo_9.o` stale, and the link then reported an undefined `WeakPtrFactoryBase` constructor.

**Patch `0560`** (`0560-drop-clang-plugin-annotations-and-boringssl-madvise-probe-under-filc.patch`, 5 files). Its original files are also in `before/`, and applying `0559` and then `0560` to `before/` reproduces the working tree byte for byte.

- `base/memory/stack_allocated.h` (`STACK_ALLOCATED_IGNORE`), `third_party/blink/renderer/platform/allow_discouraged_type.h` (`ALLOW_DISCOURAGED_TYPE`), `third_party/blink/renderer/platform/wtf/gc_plugin.h` (`GC_PLUGIN_IGNORE`) and pdfium `core/fxcrt/unowned_ptr_exclusion.h` (`UNOWNED_PTR_EXCLUSION`): these macros are empty under `__FILC__`. The attributes only feed Chromium's Clang plugins. Earlier patches already did the same for `RAW_PTR_EXCLUSION`, the cppgc macros and `ABSL_DEPRECATE_AND_INLINE`.
- `third_party/boringssl/src/crypto/rand/fork_detect.cc`: under Fil-C, skips the `madvise(-1)` qemu probe and keeps `MADV_WIPEONFORK` fork detection. The C probe `madvise-probe/probe.c`, built with `filcc`, confirms that Fil-C accepts `MADV_WIPEONFORK` and that a forked child sees the page wiped.
- Rebuild: only the 226 objects that contain `llvm.ptr.annotation` (found with a serial `grep -l` over `obj/`; parallel output interleaved the paths), plus `fork_detect.o`, are recompiled by `run-rebuild.sh annot <fork_detect.cc>`. Other objects compile to the same code with or without the attribute.

- Result: `annot` rebuilt 227 objects (`ok=227 fail=0`). The relinked library has no `llvm.ptr.annotation` sites, down from 711.

**Patch `0561`** (`0561-use-filc-supported-libc-calls-and-xgetbv-in-sandbox-cpuinfo-webp-highway.patch`, 5 files):

- `smoke/run5.log`: the browser process now survives: `setHtml` returns, the event loop runs, and `loadFinished` arrives with `ok=0` because children die. Each child trapped in `sandbox::InitLibcLocaltimeFunctionsImpl()`, because Fil-C's `dlsym()` cannot take the `RTLD_NEXT` pseudo-handle `(void*)-1`. `sandbox/linux/services/libc_interceptor.cc` now looks the functions up through `dlopen("libc.so.6666", RTLD_LAZY | RTLD_NOLOAD)` under Fil-C. The C probe `dlsym-probe/` confirms that this returns libc's `localtime_r` and not the binary's override, that a missing symbol (`localtime64`) returns null, and that `RTLD_NEXT` traps.
- `smoke/run6.log`: children trapped on cpuinfo's `xgetbv`, written as `.byte 0x0F, 0x01, 0xD0`. Fil-C's safe inline asm accepts the `xgetbv` mnemonic but not raw bytes (probe `xgetbv-probe/`; XCR0=0x207). `third_party/cpuinfo/src/src/x86/cpuid.h`, `third_party/libwebp/src/src/dsp/cpu.c` (also included by `sharpyuv_cpu.c`) and `third_party/highway/src/hwy/targets.cc` use the mnemonic under Fil-C. The only `.byte` asm left in the library is PartitionAlloc's `rdpkru`/`wrpkru` in `pkey.o`, which cannot run because `PkeyAlloc()` returns -1.
- `smoke/run7.log`: the zygote trapped in `Credentials::ForkAndDropCapabilitiesInChild()` on raw syscall 126 (`capset`). Fil-C's `syscall()` accepts only a short list (futex, getdents64, gettid, getpid, write, getrandom, the landlock calls and a few more). Under Fil-C, `sandbox/linux/services/syscall_wrappers.cc` calls the libc functions instead:
  - `capget()` and `capset()` (exported by glibc, declared in the file);
  - `getresuid()`, `getresgid()`, `chroot()`, `unshare()`, `sigprocmask()` and `_exit()`;
  - `getrlimit64()`/`setrlimit64()` for `prlimit64` with pid 0. Fil-C's libc `prlimit64()` itself uses a raw system call and traps.

  `clone`, `seccomp` and the `stat` wrappers are unchanged because they only run with the real sandbox enabled. The probes in `capset-probe/` cover every replacement.

**Patch `0562`** (`0562-forward-partitionalloc-roots-to-the-filc-libc-heap.patch`, 2 files):

- `smoke/run8.log`: the zygote forks the renderer, which traps in `blink::Partitions::Initialize()`. `PartitionAddressSpace::Init()` reserves its pools with a fixed `mmap` hint (`0x110000000000`), which Fil-C refuses. PartitionAlloc also places objects by integer address arithmetic, which would lose capabilities anyway.
- `partition_root.h`: under Fil-C, the new `PartitionRoot::FilcAlloc<flags>()` serves every allocation from the Fil-C libc heap through `malloc`, `calloc` or `posix_memalign`, whatever the flags. This also covers `kNoHooks` and `kNoMemoryToolOverride`, which the internal allocator, gin's `ArrayBuffer` partition and `safety_checks.h` use. `AllocInternal`, `AlignedAllocInline`, `FreeProlog` (`free`), `GetUsableSize` (`malloc_usable_size`), `ReallocInline` (`realloc`) and `AllocationCapacityFromRequestedSize` follow it. Fil-C's largest alignment is 256 KiB (probe `malloc-probe/`), against PartitionAlloc's 1 MiB, so larger requests fail as out of memory. `MEMORY_TOOL_REPLACES_ALLOCATOR` itself is not defined, because Blink's `vector.h` and `hash_traits.h` size tables from it, and those sizes must match in every translation unit.
- `partition_root.cc`: under Fil-C, `PartitionRoot::Init()` skips `PartitionAddressSpace::Init()` and the metadata offset, and turns the thread cache off.
- Rebuild: all 1,005 objects whose deps include `partition_root.h`, via `run-rebuild.sh proot <partition_root.cc>`. The inline functions changed, and old and new copies must not be mixed at link time.
- Result: `proot` rebuilt 1,003 objects (`ok=1003 skip=2 fail=0`). The library was relinked with `ninja -t commands`, using the `QtWebEngineCore_*` link files from `dawn-version/core` and `-fuse-ld=lld`.
- `smoke/run9.log`: the renderer gets past `blink::Partitions::Initialize()`, so `0562` works. It then trapped in `cppgc::InitializeProcess()`. `GCInfoTable` asks `gin::PageAllocator` for pages, and that goes through PartitionAlloc's `AllocPages()`, which picks a random `mmap` address hint and returns addresses as integers.

**Patch `0563`** (`0563-use-v8-page-allocator-and-pointer-alignment-that-keep-filc-capabilities.patch`, 3 files):

- `gin/v8_platform.cc`: under Fil-C, `V8Platform::GetPageAllocator()` returns null, and the `gin::PageAllocator` instance is not defined. With no platform allocator, V8 (`PageAllocatorInitializer`) and cppgc (`CreateAllocatorIfNeeded`) use `v8::base::PageAllocator`, whose `OS::Allocate` already keeps the `mmap` capability under Fil-C (patch `0546` and later; the same path that `d8-filc` runs).
- `smoke/run10.log`, after recompiling `v8_platform.o` (`libgin.a` is a thin archive, so the relink picks it up): cppgc and `blink::Initialize()` complete, and the renderer reaches `CSSDefaultStyleSheets`, which parses the user-agent stylesheet. It trapped in the `CSSSelector` copy constructor. `StyleRule::SelectorArray()` finds the selectors after the rule with `base::bits::AlignUp(uint8_t*, ...)`, which casts the pointer to `uintptr_t` and back, so the result has no capability.
- `base/bits.h`: under Fil-C, the pointer forms of `AlignUp` and `AlignDown` move the original pointer by the distance to the aligned address. `partition_alloc_base/bits.h` gets the same change for any pointee type. The probe `align-probe/` (Fil-C C and C++) shows that clang's `__builtin_align_up` also drops the capability, while the pointer offset keeps it for byte, `const` and `void` pointers.
- Rebuild: a full rebuild of the `bits.h` users would touch about 7,000 objects. Only code that calls the pointer forms changes, so `run-rebuild.sh bits <base/bits.h>` recompiles the 797 objects whose deps include one of those callers: Blink's `style_rule.h` and `physical_box_fragment.h`, `cc/paint/paint_op_writer.h`, and the `.cc` callers in `base`, `cc`, `gpu`, `media`, Blink's `array_buffer_contents.cc` and `gin/v8_platform.cc`. PartitionAlloc only calls the integer forms. Host-toolchain objects are skipped.

- Result: `bits` rebuilt 797 objects (`ok=797 fail=0`).
- `smoke/run11.log`: the same `CSSSelector` trap. Temporary `zprintf("%P")` tracing (runs `run12-debug` to `run14-debug`, since removed and rebuilt) showed that `AlignUp` now keeps the capability. The capability-less pointer was a selector's `AtomicString` (`:disabled`). It was intact when `CSSSelector::UpdatePseudoType()` stored it, and already lost in the parser's `HeapVector<CSSSelector>`, before `AdoptSelectorVector()`.

**Patch `0564`** (`0564-copy-blink-heap-words-as-pointers-under-filc.patch`, 2 files):

- Cause: Blink's heap collections move elements with `AtomicReadMemcpy` and `AtomicWriteMemcpy` (`third_party/blink/renderer/platform/wtf/atomic_operations.{h,cc}`), which copy word by word as `uintptr_t` relaxed atomics. Every pointer inside a moved element lost its capability.
- `atomic_operations.h`: the new `internal::AtomicCopyWord<AlignmentType>` is `void*` under Fil-C for pointer-sized words. The inline `AtomicReadMemcpyAligned`/`AtomicWriteMemcpyAligned` and the out-of-line copies in `atomic_operations.cc` move words of that type. `AtomicMemzero` is unchanged, since zeroing needs no capability. The probe `atomic-copy-probe/` (Fil-C C++) shows that a `void*` word copy keeps pointers and leaves integer fields unchanged, while a `uintptr_t` copy drops the capability.
- Rebuild: the 1,270 objects whose deps include `atomic_operations.h` or `.cc` (1,056 of them in Blink's renderer), via `run-rebuild.sh atomic <atomic_operations.h>`. This also rebuilds `core_jumbo_30.o` and `core_jumbo_45.o` without the tracing.
- Result: `atomic` rebuilt 1,269 objects (`ok=1269 skip=1 fail=0`). The skipped `wtf_jumbo_1.o` had already been compiled after both edits.
- `smoke/run15.log`: the user-agent stylesheet parses and the renderer commits the first navigation, so `0564` works. It then trapped in V8 while creating the main world's context (`v8::Context::New` -> `Genesis::InstallExtensions` -> `Factory::NewExternalStringFromOneByte`), in `ExternalOneByteString::update_data_cache()`. An external string keeps its C++ resource as an integer `Address`, so `resource()` returned a pointer without a capability, and the virtual `data()` call trapped while reading the vtable.

**Patch `0565`** (`0565-register-embedder-pointers-that-v8-keeps-as-integers-under-filc.patch`, 10 files). This covers every C++ pointer that V8 stores in a heap object as an integer and hands back to the embedder. It uses the existing exact registry (`FilcRegisterExternalPointer` and `FilcExternalPointerFromAddress` in `src/base/filc-address-space.h`), as `Managed` and the external pointer accessor macros already do. The registered address is the pointer's own value, so comparisons and tag bits are unchanged.

- External strings (`objects/string-inl.h`): the new `ExternalStringPointerToAddress` and `ExternalStringAddressToPointer` helpers register the resource and its data pointer in `set_resource()` and `update_data_cache()`, and look them up in `resource()`, `mutable_resource()` and `DisposeResource()`. `string-forwarding-table-inl.h` does the same for shared strings' resources, before the one-byte tag bit is added and after it is masked off.
- Embedder data (`objects/embedder-data-slot-inl.h`): `store_aligned_pointer()` registers the pointer and `ToAlignedPointer()` looks it up. Blink keeps per-context data and internal fields here.
- C++ wrappables (`objects/cpp-heap-object-wrapper-inl.h`): `SetCppHeapWrappable()` registers the wrappable and `GetCppHeapWrappable()` looks it up. This covers `Object::Wrap` and `Unwrap` in `api.cc` and the GC's marking.
- Public inline API: the new `Internals::EmbedderPointerFromAddress<T>()` in `include/v8-internal.h` is used by `String::GetExternalStringResource()` and `GetExternalStringResourceBase()` (`v8-primitive.h`), `Object::GetAlignedPointerFromInternalField()` (`v8-object.h`), `Context::GetAlignedPointerFromEmbedderData()` (`v8-context.h`), `ReadCppHeapPointerField()` (`v8-sandbox.h`, used by `Object::Unwrap`) and the slow paths in `api.cc`.
- The probe `extstring-probe/` (Fil-C C++) shows that a strong exact ptrtable returns the full capability for a resource object (including its vtable call), an interior pointer into a heap buffer and a read-only literal, at the same address, and none after the resource is freed.
- Rebuild: 1,161 objects, via `run-rebuild.sh emb <cpp-heap-object-wrapper-inl.h>`. Adding an inline function that is never called changes no code, so the set is the objects whose deps include a file that calls one of the changed inline functions (20 files, mainly Blink's `script_wrappable.h`, `script_state.h`, `wrapper_type_info.h`, `v8_interface_bridge.h`, `to_blink_string.cc`, gin's wrappable and per-context code, and `v8-fast-api-calls.h`), or one of the four changed V8 `-inl.h` headers. `api.o`, `platform_jumbo_10.o` and `torque_generated_definitions_jumbo_1.o` were compiled first as a check, with no warnings.
- Known limit: the strong table holds wrappables in cppgc's cage, which is never freed, so the table keeps one entry per distinct wrappable address.
- Build configuration: V8 and Blink compile with `V8_COMPRESS_POINTERS`, `V8_COMPRESS_POINTERS_IN_SHARED_CAGE` and `V8_ENABLE_SANDBOX`. The first version of `0565` changed only the uncompressed branch of `ReadCppHeapPointerField()` (`v8-sandbox.h`) and the non-sandbox branch of `EmbedderDataSlot::ToAlignedPointer()`, which this build does not compile. The current `0565` changes both branches. The other changes decode at the call site, so they apply in every configuration.
- Result: `emb` rebuilt 1,159 of 1,161 objects (`ok=1156 skip=3 fail=0`) before the system stopped the run for low memory. The last two objects, `torque_generated_initializers_jumbo_31.o` and `v8_initializers_jumbo_5.o`, were then compiled one at a time.
- `smoke/run16.log`: the external string trap is gone. The renderer creates the main world's context and runs the extension system's `extensions::SafeBuiltins` script, then V8 aborts in `LookupIterator::GetRootForNonJSReceiver()`: `obj[propertyName]` in a `forEach` callback was given an `EmbedderDataArray`. The callback read `obj` from the `NativeContext` instead of `makeCallable()`'s function context.

**Patch `0566`** (`0566-publish-the-caller-context-in-the-filc-centry-builtin.patch`, 1 file):

- Cause: x64 `EnterExitFrame` stores the context register (`rsi`) as the isolate's current context before a runtime call. `FilcCEntryImpl` (`src/builtins/filc/filc-asm-builtins.cc`) ignored `r6`, so runtime functions that read `isolate->context()` saw a stale context, usually the native context from JS entry. `FastNewClosure` creates the first closure of a function itself, and from the second one on (the feedback cell's one-to-many transition under leap tiering) it tail-calls `Runtime_NewClosure`, which builds the closure with `isolate->context()`. Every closure after the first therefore had the native context, and its context slots read the native context's slots: the global object (slot 2), the embedder data array, and so on.
- Fix: `FilcCEntryImpl` stores `r6` into `ThreadLocalTop::context_` before the call and leaves it there, as x64 does. A null `r6` is Smi zero, `Context::kNoContext`.
- Probe `closure-probe/`: in a fresh `d8` (`d8-filc-ctx`, linked from `d8`'s inputs with a regenerated response file), `["a","b","c"].map(n => { var v = o[n]; return () => v; })` and the same pattern in a `for` loop return `1 2 3`. The previous `d8-filc` returns `1 [object Object] 3`, the global object for the second closure.
- Also seen in `d8`: `Function.prototype.apply` with an `arguments` object stops in `FunctionPrototypeApply` because `CreateListFromArrayLike` is not translated by the Fil-C builtin emitter yet. Reading a script file from disk in this old `d8` build traps in `OS::MemoryMappedFile::open`, so the probes pass the script with `-e`.
- `smoke/run17.log` (after recompiling `v8_snapshot_jumbo_1.o` and relinking): `SafeBuiltins` runs, and the extension system starts installing bindings. It trapped in `WindowProperties::AnonymousNamedGetter()`, whose receiver came back from `v8::Object::Unwrap()` without a capability. Temporary `zprintf` tracing (`run18-debug`, `run19-debug`, since removed) showed that `Object::Wrap()` receives the `DOMWindow` with its capability and that V8's own read-back returns it, while Blink's inline `Unwrap()` used the compressed branch of `ReadCppHeapPointerField()` (see the `0565` build configuration note).
- Probe `mmap-ptrtable-probe/` (Fil-C C): a strong exact ptrtable returns the full capability for pointers into a `PROT_NONE` reservation, both in a part made read-write with `mprotect` and in a part that is still `PROT_NONE`, as V8's `OS::Allocate` lays out the cppgc cage.
- Rebuild: 1,159 objects for the two sandbox-branch fixes in `0565`, via `run-rebuild.sh sbx <embedder-data-slot-inl.h> 3` (3 jobs to stay within memory). The set is the objects whose deps include a caller of `Object::Unwrap`, `ReadCppHeapPointerField` or `ToAlignedPointer`, or `embedder-data-slot-inl.h`. It also rebuilds `api.o` and `core_jumbo_125.o` without the tracing.
- Result: `sbx` rebuilt all 1,159 objects (`ok=1159 fail=0`).
- `smoke/run20.log`: the window bindings install, and the renderer compiles the page's own `<script>`. It trapped in `blink::StringCache::V8ExternalString()` while building the script origin.

**Patch `0567`** (`0567-register-persistent-map-handle-slots-under-filc.patch`, 2 files):

- Cause: `v8::PersistentValueMap` and `GlobalValueMap` (`include/v8-util.h`) keep each value's global handle slot as an integer (`PersistentContainerValue` is `uintptr_t`). Blink's `StringCache` is a `GlobalValueMap`, so a cached string's slot came back without a capability.
- Fix: `PersistentValueMapBase` gets `SlotToVal()`, which registers the slot with `FilcRegisterExternalPointer` (now declared in `v8-internal.h`), and `ValToSlot()`, which looks it up with `EmbedderPointerFromAddress`. `Leak()` and `ClearAndLeak()` register. `FromVal()`, `Release()`, `RemoveWeak()`, `SetReturnValueFromVal()` and `PersistentValueReference::NewLocal()` look up. Blink's `V8GlobalValueMapTraits` only stores and moves the integer, so it is unchanged.
- Rebuild: 1,065 objects include `v8-util.h`, but only three instantiate the map templates: `platform_jumbo_11.o` (`v8_per_isolate_data.cc`), `platform_jumbo_12.o` (`v8_value_cache.cc`) and `renderer_jumbo_14.o` (`extensions/renderer/v8_schema_registry.cc`). An `llvm-nm` scan of the 1,065 found exactly these, and the jumbo sources agree. All three were recompiled (`run-rebuild.sh util`, `fail=0`) and now reference the registry.
- `smoke/run21.log`: the string cache works, and the script compiles and runs. It then trapped in `blink::ToBlinkString()` from `V8ScriptRunner::RunCompiledScript()`.

**Patch `0568`** (`0568-load-the-shared-external-pointer-table-as-a-pointer-under-filc.patch`, 1 file):

- Cause: external string resources use the shared external pointer table. The inline `Internals::GetSharedExternalPointerTableBase()` in `v8-internal.h` loaded the table's address out of the isolate as an integer (`IsolateData::shared_external_pointer_table_`, an `ExternalPointerTable*`), added the field offset and dereferenced the result. A pointer loaded as an integer has no capability. The per-isolate table read was fine, because Fil-C keeps the capability through integer arithmetic on a pointer the function already holds.
- Fix: under Fil-C, load the field as a `char*` and offset that.
- Probe `shared-table-probe/` (Fil-C C): integer arithmetic on a held pointer keeps the capability, and a pointer field loaded as a pointer keeps it. The same field loaded as an integer gives `<null>`, and dereferencing it reports the smoke test's error, `cannot read pointer with null object`.
- Rebuild: only code that inlines a shared-table read changes. Its callers are `to_blink_string.cc` (`platform_jumbo_10.o`), `api.cc` and `heap-snapshot-generator.cc`. All three were recompiled (`run-rebuild.sh shtab`, `fail=0`).
- `smoke/run22.log`: **passes.** `loadFinished ok=1 title=Fil-C WebEngine` and `JS result: Fil-C 42 | 10,20,30`, exit code 0, with no Fil-C traps. `run23.log` and `run24.log` repeat the result. The only errors left are environmental: the offscreen platform has no OpenGL context, and Chrome's Widevine CDM (a system library that was not built with Fil-C) cannot load.

**Series check:** `before/` was missing when this work resumed, and nothing in the rebuild scripts explains it. It was rebuilt by applying `0566` back to `0559` in reverse to copies of the working files. Applying `0559` to `0566` forward to the rebuilt originals reproduced all 59 files, and `v8-util.h` was copied before `0567`. Applying `0559` to `0568` to `before/` reproduces all 60 changed files byte for byte. `prepare-webengine --check` passed through `0568` (log `prepare-check-0568.log`) and left `build/.qtwebengine-prepare` empty.

**Next steps:**

- Translate `CreateListFromArrayLike` in the Fil-C builtin emitter (`Function.prototype.apply` with an array-like).
- Extend the smoke test past one inline script: DOM events, timers, `fetch`, and a second navigation.

## Resume from patch 0558

Patch `0558` achieves the **first clean Fil-C link of `libQt6WebEngineCore.so.6.12.1`** (2.4 GB, `SONAME libQt6WebEngineCore.so.6`) with zero undefined symbols, zero duplicate symbols, zero executable JIT, zero V8 assembly builtins, and zero media-codec assembly. Work is in `build/port-tests/webengine-filc-resume-0558`, `build/port-tests/webengine-filc-dawn-version/core`, and `build/qt-addons/webengine-config-resumed`.

**Key changes in `0558`:**

- `third_party/dav1d/BUILD.gn`, `third_party/libvpx/BUILD.gn`, `third_party/libaom/BUILD.gn`, `third_party/ffmpeg/ffmpeg_options.gni`: enabled Chromium's existing `is_msan` pure-C (`linux-noasm` / `generic`) paths under `use_filc`.
- `third_party/blink/renderer/platform/wtf/stack_util.cc`: guarded `__libc_stack_end` with `!defined(__FILC__)`.
- `services/resource_coordinator/public/cpp/memory_instrumentation/os_metrics_linux.cc`: guarded `__ehdr_start` in `GetMainModuleData()` with `!defined(__FILC__)`.
- `third_party/blink/public/mojom/BUILD.gn`: omitted duplicate `traits_sources` from `policy_value_blink` and `preferences_blink` (`policy_value_blink_typemap`, `blink_preferences_blink_typemaps`).

**Verification:**

- `QtWebEngineCore.stamp` built 100% cleanly in `dawn-version/core` (all 5,072 objects and 1,304 archives, including `v8_snapshot_jumbo_1.o` and all 64 `v8_filc_builtins` shards compiled with the staged Fil-C patch `0024` compiler).
- All 41 Qt API `.o` files compiled in `webengine-config-resumed`, and `lib/libQt6WebEngineCore.so.6.12.1` linked cleanly with `ld.lld` (`-Wl,--no-undefined`, no `--allow-multiple-definition`, `rc=0`).
- `readelf -d` confirmed Fil-C linkage (`libc.so.6666`, `libm.so.6666`, `libpizlo.so`, `ld-fil1-x86_64.so`, `SONAME libQt6WebEngineCore.so.6`).
- `prepare-webengine --check` verified the full series through `0558`.

**Next steps:**

- Build `QtWebEngineProcess`, `libQt6WebEngineWidgets.so`, and `libQt6WebEngineQuick.so`, and run the first end-to-end Qt WebEngine smoke test (`QWebEnginePage` / `QWebEngineView` rendering HTML + executing JavaScript under Fil-C).
- Fix `ResumeGeneratorTrampoline` for JS generators / `async`/`await` as a follow-up.

## Resume from patch 0557

Patch `0557` fixes the core JS runtime, parser, exception, microtask, RegExp, and C-call capability bugs in V8 14.0.365 under Fil-C (`--jitless --no-wasm-trap-handler`). Work is in `build/port-tests/webengine-filc-resume-0557` and `build/port-tests/webengine-filc-dawn-version/core`.

**Key changes in `0557`:**

- `v8/src/base/pointer-with-payload.h`: stored `pointer_with_payload_` as `char*` with Fil-C `zandptr`/`zorptr`, keeping capabilities across V8 AST/parser/compiler `PointerWithPayload`s (fixes `ObjectLiteral::CalculateEmitStore` and `ClassBoilerplate::New`).
- `v8/src/builtins/filc/filc-asm-builtins.cc`: fixed `FilcCEntryImpl` (`kBuiltinExit == true`) `BuiltinArguments` extra slots and highest-slot `argv_ptr` (fixing all 339 `CPP` builtins including `JSON.stringify` and `ErrorConstructor`), added `is_construct` to `FilcInvokeJSFunction` so `ConstructFunction` preserves `new.target`, and added `HandlerTable`-based `try`/`catch`/`finally` dispatch in `FilcInterpreterEntryImpl`.
- `v8/src/execution/frames.cc`: looked up each frame's `FilcFrameInfo` at `fp + kCallerPCOffset` first in `GcSafeLookupCodeAndOffset` and `ComputeStackFrameType`, and guarded `MarkerToType` with `StackFrame::IsTypeMarker`, fixing `Error` stack trace capture and formatting.
- `v8/src/compiler/turboshaft/filc-cpp-emitter.cc`: stopped truncating `IsAnyTagged` C-call arguments to `uint32_t` under `V8_COMPRESS_POINTERS` (re-emitted and recompiled all 63 affected shards).
- `v8/src/execution/microtask-queue.cc` & `v8/src/builtins/filc/filc-builtin-runtime.cc`: registered `MicrotaskQueue` in `FilcRegisterBuffer`/`FilcUnregisterBuffer`, decoded `microtask_queue_pointer` in `CallEnqueueMicrotask`, and routed `filc_v8_recover` through `FilcExternalPointerFromAddress`.
- `v8/src/execution/isolate-data.h`: changed `regexp_exec_vector_argument_` to `void*` under `__FILC__`.
- `v8/src/codegen/external-reference.cc`: recovered capabilities via `FilcRecoverExternalRefPointer` in `libc_mem{chr,cpy,move,set}`, `relaxed_mem{cpy,move}`, and `StringWriteToFlat{One,Two}Byte`.

**Verification:**

- `./d8-filc --jitless --no-wasm-trap-handler` passed `fib(15) = 610`, `new Point(3, 4).dist2() = 25`, `[10, 20, 30, 40].length = 4`, `[10, 20, 30, 40].join("-") = "10-20-30-40"`, `JSON.stringify({a: 1, b: [2, 3]})`, `JSON.parse(...)`, `Map`/`Set`, `try`/`catch`/`finally`, `/hello (\w+)/.exec("hello filc")[1] = "filc"`, and `Promise.resolve(42).then(...)` with clean teardown (`rc=0`).
- `prepare-webengine --check` verified the full series through `0557`.

**Next steps:**

- Resume the full `QtWebEngineCore` build & link, and fix `ResumeGeneratorTrampoline` for generators / `async`/`await` as a follow-up.

## Resume from patch 0556

Patch `0556` wires the Fil-C C++ builtin pipeline into `v8/BUILD.gn` and brings up the full V8 **`d8`** shell under Fil-C (`--jitless --no-wasm-trap-handler`). Work is in `build/port-tests/webengine-filc-resume-0556` and `build/port-tests/webengine-filc-dawn-version/core`.

**Key changes in `0556`:**

- `v8/src/compiler/turboshaft/filc-cpp-emitter.{h,cc}` & `v8/src/snapshot/mksnapshot.cc`: `PrepareFilcBuiltinEmitDir` and `WriteFilcBuiltinShards(dir, 64)` emit 64 deterministic shard `.cc` files alongside `embedded.cc` and `snapshot.cc`.
- `v8/BUILD.gn`: wired `run_mksnapshot` (`ext = "cc"`, `--jitless`, `--filc-emit-builtins-dir`, 64 shard outputs), non-jumbo `source_set("v8_filc_builtins")` (`-O1 -Wno-shadow`), and `v8_snapshot` (`embedded.cc`, `filc-asm-builtins.cc`, `filc-builtin-runtime.cc`, `filc-builtin-table.cc`, `:v8_filc_builtins`) under `use_filc`.
- `v8/include/v8-internal.h`: routed `Internals::ReadRawField` through `v8::base::FilcPointerFromAddress` on `__FILC__` (fixing inline V8 API helpers such as `Context::GetEmbedderData` used across `d8` and Blink).
- `v8/src/codegen/external-reference-table.cc`: registered built-in accessors via `base::FilcRegisterFunction` in `AddAccessors`.
- `v8/src/objects/managed.{h,-inl.h}` & `v8/src/sandbox/external-pointer-table-inl.h`: registered/decoded `Managed<T>` / `ManagedResource` pointers through `FilcRegisterExternalPointer` / `FilcExternalPointerFromAddress`.
- `v8/src/builtins/filc/filc-asm-builtins.cc` & `filc-builtin-runtime.cc`: passed `undefined_value` in `r2` (`new.target`) in `FilcInvokeJSFunction`, fixed `FilcCallApiCallbackImpl` `values_ptr = r4 + 8`, and renamed `FilcRuntimeAddressOf` / `FilcRuntimeIsolateOf` for jumbo compatibility.

**Verification:**

- `ninja v8:run_mksnapshot_default` built `./mksnapshot` and generated `gen/v8/embedded.cc` (6.9 MB), `gen/v8/snapshot.cc` (800 KB), and 64 shard files (`rc=0`).
- `v8_snapshot_jumbo_1.o` and all 64 `v8_filc_builtins` shards compiled cleanly (staged Fil-C patch `0024` compiler) and linked `./d8-filc` from `d8.ninja`'s exact inputs.
- `./d8-filc --jitless --no-wasm-trap-handler` ran `fib(15) = 610`, `[10, 20, 30, 40].length = 4`, `[1,2,3,4].map(x => x * 10).reduce((a,b) => a + b, 0) = 100`, and `print(...)` with clean teardown (`rc=0`).
- `prepare-webengine --check` verified the full series through `0556`.

**Next steps:**

- Fix the parser/runtime capability bugs surfaced by broader JS features in `d8` (`ObjectLiteral::CalculateEmitStore`, `ArrayJoinConcatToSequentialString`, etc.) and resume the full `QtWebEngineCore` build & link.

## Resume from patch 0555

Patch `0555` achieves **first end-to-end JavaScript execution in V8 14.0.365 under Fil-C** (`--jitless`, zero executable JIT, zero assembly builtins). Work is in `build/port-tests/webengine-filc-resume-0555`.

**Key fixes in `0555`:**

- `src/base/filc-address-space.{h,cc}` & `src/objects/object-macros.h`: `FilcRegisterExternalPointer` / `FilcExternalPointerFromAddress` (strong `zexact_ptrtable`) wired into `EXTERNAL_POINTER_ACCESSORS_MAYBE_READ_ONLY_HOST` so `ExternalPointerTable` pointers (including `NativeContext::microtask_queue`) keep Fil-C capabilities.
- `src/compiler/turboshaft/filc-cpp-emitter.cc`: 32-bit `Tagged` comparison (`AsU32`) under `COMPRESS_POINTERS_BOOL` (matching `kX64Cmp32`, updating 1,058 emitted builtins) and `GetStackIndexFromSlot` for non-tail `CallOp` stack arguments (matching `instruction-selector.cc:1314`).
- `src/builtins/filc/filc-asm-builtins.cc`: `InterpreterEnterAtNextBytecode` continuation loop in `FilcInterpreterEntryImpl`, `IsFeedbackVector` check before populating `fp - 48`, `incoming_new_target_or_generator_register().is_valid()` guard, and `r15 = fn->dispatch_handle()` under `V8_ENABLE_LEAPTIERING`.
- `src/codegen/external-reference.cc`, `src/codegen/x64/assembler-x64.cc`, `src/snapshot/embedded/embedded-file-writer.h`, `src/interpreter/interpreter.cc`, `src/execution/execution.cc`: return `filc_dispatch_table()` from `interpreter_dispatch_table_address`, guard `xgetbv` inline asm under `__FILC__`, fix `alignas(64) extern const uint8_t` linkage in `embedded.cc`, make `filc_v8_try_builtin_entry` weak for stage-1 `mksnapshot`, and fix `const_cast<Address**>(argv)`.

**Verification:**

- All 1,706 / 1,706 emitted C++ builtins compiled cleanly (staged Fil-C patch `0024` compiler) into `libv8_filc_builtins.a` and linked via `--whole-archive` with pure-C++ `embedded-filc.o`, `snapshot-filc.o`, `filc-builtin-table.o`, `filc-builtin-runtime.o`, and `filc-asm-builtins.o`.
- `tests/webengine/v8-filc-js-smoke.cpp` passed all 7 JS evaluations (`1 + 2 * 3 => 7`, `((a, b) => a * a + b * b)(3, 4) => 25`, `[1, 2, 3, 4][2] => 3`, `[1, 2, 3, 4].reduce((a, b) => 42, 7) => 42`, `[1, 2, 3, 4].map(x => x * 10)[0] => 10`, `[1, 2, 3, 4].reduce((a, b) => a + b, 0) => 10`, `[1, 2, 3, 4].map(x => x * 10).reduce((a, b) => a + b, 0) => 100`) with clean `Isolate::Dispose()` / `V8::Dispose()` (`rc=0`, using Fil-C patch `0001` `libpizlo.so`).
- `prepare-webengine --check` verified the full series through `0555`.

**Next step (Step 6C):**

- Wire `v8/BUILD.gn` (`v8_snapshot` on `use_filc` to emit and compile `embedded.cc` + the 1,706 C++ builtins + `filc-builtin-table.cc` + `filc-builtin-runtime.cc` + `filc-asm-builtins.cc` with `--whole-archive`), resume the full `QtWebEngineCore` build, and fix any remaining capability issues surfaced by Blink/WebEngine (note: `ArrayJoinConcatToSequentialString` and `AccessorInfo::getter` snapshot deserialization were spotted during exploratory tests and will be easy follow-ups).

## Resume from patch 0554

Patch `0554` wires the Fil-C C++ builtin runtime into V8 (`filc-builtin-table.cc` with all 2,137 entries + `CPP` trampolines, all 91 / 91 `ASM` entries including Wasm, `Execution::Invoke` -> `filc_v8_js_entry` / `filc_v8_js_run_microtasks`, `Interpreter::filc_dispatch_table_`, and pure-C++ `.rodata` `.cc` emission in `EmbeddedFileWriter`). Work is in `build/port-tests/webengine-filc-resume-0554`.

**Verification:**

- `tests/webengine/v8-filc-builtin-table.cpp` passed at `-O0` and `-O2`, verifying `filc_builtin_table_size == Builtins::kBuiltinCount`, all 91 / 91 ASM entries non-null, `DoubleToI` and emitted `ReturnReceiver` dispatch, out-of-range `filc_v8_try_builtin_entry`, and `CPP` builtin trampoline `kEmptyFunction` -> `CEntry_Return1_ArgvOnStack_BuiltinExit` -> `Builtin_EmptyFunction`.
- `prepare-webengine --check` verified the full series through `0554` (`check-0554.out`).

**Next step (Step 6B):**

- Wire `v8/BUILD.gn` (`v8_snapshot` + stage-1 `mksnapshot` emitting `embedded.cc` + the 1,706 C++ builtins compiled with Fil-C patch `0024` + `filc-builtin-table.cc` + `filc-builtin-runtime.cc` + `filc-asm-builtins.cc`), link `d8` / `QtWebEngineCore`, and run JavaScript!

## Resume from patch 0553

Patch `0553` finishes Step 5 of [V8 builtins in Fil-C](v8-filc-builtins.md): all **78 / 78** `ASM` builtins are now implemented in C++ in `v8/src/builtins/filc/filc-asm-builtins.cc` (100% verified against `builtins-definitions.h`). Work is in `build/port-tests/webengine-filc-resume-0553`.

**Verification:**

- Coverage script confirmed 78 / 78 `ASM` builtins defined in `filc-asm-builtins.cc`.
- `tests/webengine/v8-filc-asm-builtins.cpp` compiled cleanly with `-Wall -Wextra` and passed at `-O0` and `-O2`.
- `prepare-webengine --check` verified the full series through `0553` (`check-0553.out`).

**Next step (Step 6):**

- Wire the compiled C++ builtins (`filc-builtin-runtime.cc`, `filc-asm-builtins.cc`, the 1,706 emitted C++ builtins, and the generated `filc_builtin_table`) into V8's `BUILD.gn`, hook `Execution::Call` / `GeneratedCode<...>::Call` into `filc_v8_js_entry` and `Interpreter::Initialize` into the Fil-C bytecode handler dispatch table, link `QtWebEngineCore` (replacing `embedded.o`), and run JavaScript.

## Resume from patch 0552

Patch `0552` adds the next 28 `ASM` builtins to `v8/src/builtins/filc/filc-asm-builtins.cc` (**46 / 78** complete): all 4 `CallApiCallback*` / `CallApiGetter` builtins (with typed `Isolate*` in `kIsolateIndex`) and all 24 `Call*` / `Construct*` / `Function.prototype` / `Reflect` builtins. Work is in `build/port-tests/webengine-filc-resume-0552`.

**Verification:**

- `tests/webengine/v8-filc-asm-builtins.cpp` passed at `-O0` and `-O2`, now also verifying `CallApiCallbackOptimized` (`info.GetIsolate()` capability preservation, `API_CALLBACK_EXIT` frame, and callback return value).
- `prepare-webengine --check` verified the full series through `0552` (`check-0552.out`).

**Next steps (remaining 32 `ASM` builtins -> 78 / 78):**

- Interpreter push-args / resume / enter family (11): `InterpreterPushArgsThenCall`, `InterpreterPushUndefinedAndArgsThenCall`, `InterpreterPushArgsThenCallWithFinalSpread`, `InterpreterPushArgsThenConstruct`, `InterpreterPushArgsThenFastConstructFunction`, `InterpreterPushArgsThenConstructArrayFunction`, `InterpreterPushArgsThenConstructWithFinalSpread`, `InterpreterForwardAllArgsThenConstruct`, `InterpreterEnterAtBytecode`, `InterpreterEnterAtNextBytecode`, `ResumeGeneratorTrampoline`.
- RegExp / ContinueTo* (6) and jitless-only Deopt / Baseline / Maglev / OSR / WasmCEntry stubs (15).

## Resume from patch 0551

Patch `0551` starts Step 5 of [V8 builtins in Fil-C](v8-filc-builtins.md) by implementing the first 18 of the 78 `ASM` builtins in C++ in `v8/src/builtins/filc/filc-asm-builtins.cc`. Work is in `build/port-tests/webengine-filc-resume-0551`.

**Implemented (18 / 78):**

- `CEntry_Return{1,2}_ArgvOnStack_{NoBuiltinExit,BuiltinExit}`, `CEntry_Return{1,2}_ArgvInRegister_NoBuiltinExit`, `DirectCEntry`
- `JSEntry`, `JSConstructEntry`, `JSRunMicrotasksEntry`, `JSEntryTrampoline`, `JSConstructEntryTrampoline`, `RunMicrotasksTrampoline`
- `InterpreterEntryTrampoline`, `InterpreterEntryTrampolineForProfiling`
- `DoubleToI`, `MemCopyUint8Uint8`, `MemMove`

**Verification:**

- `tests/webengine/v8-filc-asm-builtins.cpp` linked against `filc-asm-builtins.cc`, `filc-address-space.cc`, and emitted `ReturnReceiver.cc` passed at `-O0` and `-O2`, including end-to-end `ReturnReceiver` -> real `CEntry_Return1_ArgvOnStack_NoBuiltinExit` -> `FunctionToAddress`-registered runtime call with `ExitFrame` + shadow-frame GC relocation, `ObjectPair` 2-word `CEntry`, `DirectCEntry`, `DoubleToI`, `MemCopyUint8Uint8`, and overlapping `MemMove`.
- `prepare-webengine --check` verified the full series through `0551` (`check-0551.out`).

**Next steps (remaining 60 `ASM` builtins):**

- Call / Construct / Function.prototype / Reflect family (24): `CallFunction_*`, `Call_*`, `CallBoundFunction`, `CallVarargs`, `CallForwardVarargs`, `CallFunctionForwardVarargs`, `Construct*`, `JSConstructStubGeneric`, `JSBuiltinsConstructStub`, `FunctionPrototype{Apply,Call}`, `Reflect{Apply,Construct}`.
- API Callback / Getter family (4): `CallApiCallbackGeneric`, `CallApiCallbackOptimized{,NoProfiling}`, `CallApiGetter` (must store a typed `Isolate*` in `kIsolateIndex`).
- Interpreter push-args / resume / enter family (11): `InterpreterPushArgs*`, `InterpreterForwardAllArgsThenConstruct`, `InterpreterEnterAt{,Next}Bytecode`, `ResumeGeneratorTrampoline`.
- RegExp / ContinueTo* (6) and jitless-only Deopt / Baseline / Maglev / OSR / WasmCEntry stubs (15).

## Resume from patch 0550

Patch `0550` implements Step 3 of [V8 builtins in Fil-C](v8-filc-builtins.md): shadow frame records, live-across-call GC root spilling, `StackFrameIterator` shadow-frame walking, and capability-preserving exception unwinding. Work is in `build/port-tests/webengine-filc-resume-0550`.

**Results:**

- `mksnapshot` rebuilt cleanly and emitted all 1,706 builtins with GC spill/reload slots (`run rc=0`).
- `tests/webengine/v8-filc-shadow-frame.cpp` passed at `-O0` and `-O2` against the emitted `ReturnReceiver.cc`, covering fast path, moving-GC relocation of a spilled tagged receiver across `CEntry`, exception unwinding via `filc_v8_exception_sentinel`, and negative non-pointer slot lookup.
- Sampled exception-catching (`filc_v8_take_exception`) and loop-spilled (`gc_spill_slots > 8`) emitted builtins passed Fil-C `-fsyntax-only`.
- `prepare-webengine --check` verified the full series through `0550` (`check-0550.out`).

**Next steps:**

- Step 5: Rewrite the 78 `ASM` builtins in C++ (starting with `JSEntry`, `CEntry`, and the interpreter entry trampoline), remembering that `CallApiCallback` must store a typed `Isolate*` in the callback slot.
- Step 6: Wire stage-2 `mksnapshot` with the compiled C++ builtins, link `QtWebEngineCore`, and run JavaScript.

## Resume from patch 0549

Patch `0549` keeps Fil-C capabilities through V8's snapshot serializer, deserializer, `IdentityMap`, snapshot header helpers, and `EmbeddedFileWriter`. Work is in `build/port-tests/webengine-filc-resume-0549`.

**Runs, in order:**

1. Serializer and deserializer fixes (`read-only-serializer.cc`, `read-only-deserializer.cc`, `serializer.cc`): confirmed 0548's `CopyBlock` fix and entered `ReadOnlySerializer::Serialize`. `ReadOnlySegmentForSerialization` faulted when visiting its temporary `contents` copy through integer addresses.
2. Registered the `ReadOnlySegmentForSerialization` buffer for its lifetime: `ReadOnlySerializer::Serialize` completed and `mksnapshot` entered `ContextSerializer::Serialize`, where `Serializer::ObjectSerializer::SerializePrologue` (inlined `ResolvePendingObject`) faulted reading a `std::vector<int>*` deleted from `IdentityMap` (`values_` was `uintptr_t*`, dropping pointer capabilities).
3. Switched `IdentityMapBase::values_` to `void**` (`NewValueArray` / `DeleteValueArray`): all of `ReadOnlySerializer`, `SharedHeapSerializer`, `StartupSerializer`, and `ContextSerializer` completed. `SnapshotData::SnapshotData` faulted in `SerializedData::SetHeaderValue` because it cast `uint8_t* data_` through `Address`.
4. Fixed `SerializedData` (`snapshot-data.h`), `SnapshotImpl` (`snapshot.cc`), `ro::EncodedTagged` (`read-only-serializer-deserializer.h`), and `EmbeddedFileWriter` (`embedded-file-writer.cc`): `mksnapshot` wrote both `embedded-filc.S` (5,320,952 bytes) and `snapshot-filc.cc` (818,223 bytes) completely, then panicked during `v8::V8::Dispose()` teardown in stock `/opt/fil/lib/libpizlo.so`'s `filc_unmap` (missing Fil-C patch `0001` `MAP_NORESERVE` retry on large reservation teardown).
5. Re-ran with `LD_LIBRARY_PATH=~/src/hv-filc/build/port-tests/filc-signal-context-snapshot/runtime/lib` (which includes Fil-C patch `0001`): `mksnapshot` exited `0` cleanly, both standalone and with `--filc-emit-builtins-dir` (emitting all 1,706 `.cc` builtins plus identical `embedded-filc.S` and `snapshot-filc.cc`).

**Next steps (see [V8 builtins in Fil-C](v8-filc-builtins.md)):**

- Step 3: Define the shadow frame record, `StackFrameIterator` shadow-stack walker, and exception protocol.
- Step 5: Rewrite the 78 `ASM` builtins in C++ (starting with `JSEntry`, `CEntry`, and the interpreter entry trampoline), remembering that `CallApiCallback` must write a typed `Isolate*` into the callback slot.
- Step 6: Wire stage-2 `mksnapshot` with the compiled C++ builtins, link `QtWebEngineCore`, and run JavaScript.

## Resume from patch 0548

Patch `0548` keeps Fil-C capabilities on pointers that V8 handles as integers. Work is in `build/port-tests/webengine-filc-resume-0548`. `run-noemit.sh N` runs `mksnapshot` without builtin emission; set `NOBUILD=1` to skip the ninja step. `before/` holds the pre-0548 files.

**Runs, in order:**

1. Function table only: still trapped in `CallAccessorSetter`. Temporary traces showed the fault was the `Isolate*` read from the callback argument slot, before the setter was even loaded from the external pointer table.
2. Typed isolate slot: two accessor setters ran through the function table and returned. The next trap was a GC root slot built from `continuation_preserved_embedder_data_address()`.
3. Pointer-built root slots: marking completed. `StringForwardingTable::Reset` freed a block whose pointer had gone through `AsAtomicPointer`.
4. Typed atomic pointers: clearing completed. The sweeper passed `madvise` a page pointer cast from an integer.
5. Sweeper, cppgc sweeper and `FreeMemoryRegion` fixes: the full GC completed. `ReadOnlyPromotion::Promote` faulted in `Heap::CopyBlock`.
6. `CopyTagged` and `CopyWords` now use `AddressToPointer`. Run 11, the first with this fix, was still building when the patch was saved.

**Finding faults without a debugger.** ptrace is blocked on this kernel and `core_pattern` discards cores. Fil-C's panic report prints file and line for frames with line tables. Rebuild one jumbo unit with `-gline-tables-only` and relink by hand. Ninja deletes the link response file unless run once with `-d keeprsp`.

**Open items:**

- Confirm run 11 gets past `CopyBlock`, then continue through `CreateBlob`.
- Wasm stacks (`src/wasm/stacks.cc`) still build a root slot from an integer. Jitless V8 does not run them.
- The x64 `CallApiCallback` assembly builtin writes the isolate slot as an integer. Its C++ replacement must store a typed `Isolate*`.
- The function table lookup takes a lock on each callback call.
- The step 3 and step 5 items from patch `0547` remain.

## Resume from patch 0547

Patch `0547` makes `mksnapshot` emit V8's builtins as Fil-C C++, which is step 2 of [V8 builtins in Fil-C](v8-filc-builtins.md). Fil-C patch `0024` fixes the compiler's `musttail` lowering that the emitted builtins need.

**Checkpoint 0546 validated.** All 15 regressions passed with the generator tools rebuilt in both profiles, and `prepare-webengine --check` applied the series through `0546`. Logs are in `build/port-tests/webengine-filc-resume-0547` (`validate.out`, `check.out`). The series also applies through `0547` (`check-0547.out`).

**Emitter.** `v8/src/compiler/turboshaft/filc-cpp-emitter.cc` runs in `turboshaft::Pipeline::GenerateCode` after `PrepareForInstructionSelection`, for CSA, Torque and bytecode-handler builtins. It runs when `--filc-emit-builtins-dir=DIR` is set, optionally limited by `--filc-emit-builtins-filter=A,B`. The hook in `pipeline.cc`'s `GenerateCodeFromTurboshaftGraph` was tried first. Builtins never pass through it, and run 1 emitted nothing. The ABI is `v8/src/builtins/filc/filc-builtin-abi.h`, and V8-side services are in `v8/src/builtins/filc/filc-builtin-runtime.cc`, which is not in `BUILD.gn` until stage 2.

**Results (run 4):**

- 1,706 builtins emitted, 1,688 with no unsupported operation.
- The rest are 18 Wasm stack-switching builtins (`LoadStackPointer`, `SetStackPointer`), which jitless V8 does not run, and one builtin returning in a third XMM register.
- All 1,706 pass a Fil-C syntax check.
- With Fil-C patch `0024`, all 1,706 compile to objects at `-O2` (`objs-all-0024`, `compile-failed-all-0024.txt` is empty). Without it, the stock compiler fails 72 of them.
- `abi-harness.cc` calls the emitted `ReturnReceiver` with a shadow stack and passes at `-O0` and `-O2`. The receiver comes back with its capability, and the return slot, saved frame pointer, context and function sit where V8's frame layout puts them.
- `abi-helpers-test.cc` checks capability-preserving arithmetic, masking, pointer stores, `ToInt32` and signed-zero min/max.

**Emitter bugs Fil-C caught or the syntax check found, all fixed:**

- `CallOp` reports its results through `results_rep()`, not `outputs_rep()`. The results were assigned but never declared.
- `TupleOp` has no output representations. Indexing them read through a null vector, and Fil-C trapped inside `mksnapshot` (run 3 emitted only 23 builtins).
- Copies between representations (phi edges, projections, selects, bitcasts, compressed heap constants used as tagged) now convert explicitly.

**Fil-C patch 0024.** On the generic call path the pizlonator extracts the return size right after the call, even when the call is `musttail` and the extract is dead. With an instruction between the call and its `ret`, `BasicBlock::getTerminatingMustTailCall` misses the call. At `-O1` and above, SimplifyCFG then tail-merges that `ret` with the exception-resume return, and the verifier rejects the function. At `-O0` the function compiles, but the backend makes an ordinary call. Ten million hops of `tests/filc/musttail-after-call.cc` overflow the stack with the stock compiler and pass with the patch at `-O0`, `-O1` and `-O2`. The staged compiler in `build/port-tests/filc-musttail-0024/stage` is a relinked `clang-20` from `~/src/fil-c/build`, as for `0022`. It needs `-nostdlibinc -isystem /opt/fil/include` to compile, because the source build's default include directory is `/usr/include`, and the stock `/opt/fil/bin/fil++` to link. The installed `/opt/fil` is unchanged.

**mksnapshot progress.** The embedded-blob trap from run 21 is fixed. `mksnapshot` now reaches `Genesis::InitializeGlobal` and traps in `PropertyCallbackArguments::CallAccessorSetter`. `AccessorInfo` keeps its C++ setter as an integer address in the external pointer table, and the function pointer rebuilt from it has no capability.

**Open items:**

- Function pointers that V8 stores as integer addresses: accessor callbacks, `FUNCTION_ADDR` and external references to C++ functions. They need a registry like the heap address registry, so that `mksnapshot` gets past `Genesis`.
- Install Fil-C patch `0024` in the toolchain that builds `QtWebEngineCore`, or the bytecode handlers' tail calls fail to compile.
- Step 3: GC visibility of tagged values held in C++ locals across calls, the exception protocol, and the stack limit for the shadow stack. The emitted stack check still compares the shadow `sp` with the machine stack limit.
- Step 5: the 78 `ASM` builtins. `CEntry` comes first, since even `ReturnReceiver` calls it when its stack check fails.
- The interpreter dispatch table and the builtin entry table must hold C++ entry points (`filc_builtin_table`).

## Resume from patch 0546

Patch `0546` builds `mksnapshot` with Fil-C and runs it far enough that V8's own compiler and assembler, running as Fil-C code, generate every builtin. This finishes step 1 of the plan in [V8 builtins in Fil-C](v8-filc-builtins.md). The generated builtins are still x64 machine code, which a Fil-C process cannot run. Step 2, emitting them as C++, is next.

**Unvalidated checkpoint.** The patch was saved before a reboot. `validate.sh`-style regressions and `prepare-webengine --check` have not run against `0546`. Run them first. Copy `build/port-tests/webengine-filc-resume-0545/validate.sh` and add a check that the series applies through `0546`.

**How to run.** `build/port-tests/webengine-filc-resume-0546/run-mksnapshot.sh N` takes the `dawn-version/core` profile's `.codex-build.lock`. It builds `mksnapshot` with `ninja -k 0`, stops if the build fails, and then runs `mksnapshot --jitless` with the upstream arguments. Output goes to `mksnapshot-buildN.log` and `mksnapshot-runN.log`. `make-patch.sh` diffs every file under `before/` and adds the two new files. Run 22 was stopped during its rebuild, before the embedded-blob fixes below were exercised.

**Toolchain.** `cmake/QtToolchainHelpers.cmake` sets `v8_snapshot_toolchain` to the target toolchain when cross compiling with `QT_FILC_WEBENGINE`. The profile's `args.gn` was edited by hand to match.

**Integer addresses.** Fil-C drops a pointer's capability when it is cast to an integer, and most of the faults came from V8 doing exactly that. The new `src/base/filc-address-space.{h,cc}` adds a registry with two tiers:

- A lock-free table of the large reservations: the sandbox, and every `VirtualMemoryCage` (pointer cage, trusted cage, code range).
- A map of smaller buffers under a shared lock. This holds assembler buffers, the temporary embedded blob, and the page-allocated blob copies.

`base::AddressToPointer` rebuilds a checked pointer with `zmkptr` from the smallest range that contains the address. An address outside every range still comes back without a capability, so it traps. The conversions now cover:

- `base::Memory` and the unaligned helpers.
- `MemoryChunk::FromAddress` and `Tagged<T>::ToRawPtr`.
- The field macros in `object-macros.h`.
- The tagged, atomic, external and indirect pointer slots.
- `WritableJitAllocation`.
- The code-byte reads on the embedded-blob and serializer paths.
- The `memset` and `memcpy` sites in the heap and objects code that setup reaches.

On Fil-C, `SlotBase` stores a `char*` instead of an `Address`.

**Pointer round trips.** Code that cast a real pointer to an integer and back now does the arithmetic on `char*` instead: Turboshaft's `OperationBuffer::Get`, `Node` inputs, `FrameDescription`, `Arguments`, `Isolate::FromHeap`, handle allocation, the stub cache and `TracedNodeBlock`. `Assembler::GrowBuffer` on x64 now derives every new-buffer pointer from `new_start`. The backend's `Constant` keeps the handle location as a real pointer. `Operand` byte copies use new pointer overloads of `ReadUnalignedValue` and `WriteUnalignedValue`.

**Other runtime fixes:**

- The FPU control word uses `_mm_getcsr` and `_mm_setcsr`.
- `SetThreadName` passes the name to `prctl` as a pointer.
- `FreezeFlags` skips `mprotect` on Fil-C.
- `platform_` uses pointer atomics.
- Zone allocation goes through `Segment::PointerTo`.
- The `rep stos` inline assembly in `MemsetUint32` and `MemsetPointer` is disabled on Fil-C.
- `base::Mutex` and `base::ConditionVariable` use `std::mutex` and `std::condition_variable`. `absl::Mutex` packs its waiter pointer into an integer word.
- The off-heap embedded blob is mapped read-only instead of read-execute.

**Progress by run** (logs in `build/port-tests/webengine-filc-resume-0546`):

- Runs 1 to 8: process startup, flags, platform, zone and heap reservation.
- Runs 9 to 12: read-only heap creation, through every read-only root.
- Runs 13 to 17: builtin placeholders, ASM builtins, worker threads and the first Turboshaft graph.
- Runs 18 to 20: instruction selection, register allocation and code generation. Run 20 completed `SetupBuiltins`.
- Run 21: embedded blob hashing, then a trap patching call targets in the blob. The fix is in `0546` but has not run yet.

**Open items:**

- Resume with `run-mksnapshot.sh 22`. After the embedded blob, `mksnapshot` builds the startup snapshot by running JavaScript. That needs builtins as Fil-C C++, which is step 2 of the builtins plan.
- `PendingOperand` in `compiler/backend/instruction.h` packs a pointer into an operand word. It has not trapped yet.
- Other Chromium code still uses `absl::Mutex` and will trap in `QtWebEngineCore`. That probably needs an abseil patch.
- Every converted heap access scans the registry linearly. Profile this before stage 2.

## Resume from patch 0545

Patch `0545` runs Blink's bindings generator natively in the Core build and replaces three of the four native assembly objects.

`generate_bindings_all` in `third_party/blink/renderer/bindings/BUILD.gn` now runs `qt_filc_header_generators blink-generate-bindings` when `qt_filc_native_web_idl_database` is set. The ad hoc enumeration, typedef, observable array, union and dictionary actions are gone, and `blink/public/mojom` depends on `generate_bindings_all` alone. The `bind-gen` regression checks that ninja runs the native command for `v8_dom_rect_read_only.h`.

The first full Core build with native bindings exposed include gaps that jumbo ordering had hidden, fixed with explicit includes:

- `css_math_function_value.h` includes `css_value_clamping_utils.h`.
- `child_node_part.cc` includes `v8_union_node_string_trustedscript.h`.
- `web_dev_tools_agent_impl.cc` and `web_view_impl.cc` include `ui/gfx/geometry/point_conversions.h`.
- `style_rule_font_palette_values.cc` includes `color_scheme.mojom-blink.h`.

It also exposed two differences from upstream in the native mojom generator (`qt_filc_mojom_enum_parser.cc`):

- A struct is inlined when it has at most four fields and no reference fields other than strings, as `ShouldInlineStruct` decides.
- Structs get one constructor per version boundary, taking fields in ordinal order, as `_GetStructConstructors` does. A field whose typemap is `non_copyable_non_movable` leaves only the default constructor. Single-parameter constructors are `explicit`.

Native mojom headers still include fewer headers than upstream's `module.h.tmpl`, which adds the imports' variant headers and each typemap's `extra_public_headers`. Expect more transitive-include gaps from that until the generator does the same.

Fil-C replacements for the native assembly, used only on the Fil-C target toolchain. The native V8 snapshot toolchain keeps the original assembly:

- **V8 heap base.** `Stack::TrampolineCallbackHelper` passes `zstack_pointer()` as the stack marker, as the stack-root probe does, and `v8/BUILD.gn` drops `push_registers_asm.cc`. Complete root discovery still needs the `V8_FILC_STACK_ROOT_PROBE` path and its patched compiler.
- **Seccomp syscall.** A Fil-C pointer converted to `intptr_t` loses its capability, so `write` through the old `Syscall::Call` trapped. Fil-C's `syscall()` also panics on numbers outside its table. On Fil-C, `Syscall::Call` carries its arguments as `void*` words and routes the sandbox's own `write`, `prctl` and `exit_group` calls through libc. `Call(-1)` reports `ENOSYS`, so `EscapePC()` builds policies without the unsafe-trap escape. Every other number returns `-ENOSYS`. Forwarding a trapped syscall is unsupported because its arguments are raw register values. `InvalidCall()` returns `-ENOSYS` without a call.
- **Crashpad context capture.** `capture_context_linux_filc.cc` replaces `capture_context_linux.S`. Stock Fil-C's `getcontext()` leaves the registers zero. The replacement records the caller's resume address from `__builtin_return_address(0)`, which lies in the executable's text. It records the caller's stack pointer as the native frame base plus two words, which lies in `[stack]` below the caller's frame. Other registers stay zero.

The new `filc-native-entrypoints` regression builds the Crashpad and seccomp sources into fixtures at `-O0` and `-O2` and runs them. It checks where the captured registers point, a pointer argument surviving `write`, `-errno` results, the escape query, an unsupported call, `prctl` and `exit_group`. It also checks that the Core graph compiles the Fil-C capture source and that the V8 heap base jumbo no longer includes the trampoline.

`embedded.o` remains. It holds V8's 2,137 builtins as machine code, and the installed assembler stops at the first unannotated function, `Builtins_DeoptimizationEntry_Eager`. Fil-C patches `0014` to `0020` (the sarcasm decoder and frame work recorded in the [module status](qt-module-status.md)) apply cleanly as a series to the Fil-C checkout but are not in `/opt/fil`.

The `qt_api_features.h` failure in `extensions_api_provider_qt.o` is a profile artifact. The `dawn-version/core` profile reuses Qt's CMake-generated `BUILD.gn` files, whose absolute include paths point into `webengine-config-resumed`, while the profile generates the header under its own `gen/ABS_PATH`. A CMake-driven build does not hit it. Before the full build, sync the Qt headers with `ninja -C build/qt-addons/webengine-config-resumed src/core/api/WebEngineCore_sync_headers`, or 121 Qt sources fail to find `QtWebEngineCore` headers.

Results:

- The first full Core build with native bindings (`full-core-0545b.log`) compiled everything except the four assembly objects and `qt_api_features.h`. The rebuild with the replacements (`full-core-0545c.log`) compiled `syscall.o`, `capture_context_linux_filc.o` and `v8_heap_base_jumbo_1.o` and stopped with two failures: `embedded.o` and the profile artifact.
- `validate.sh` rebuilt the generator tools in Core and PDF and passed all 15 regressions, including `filc-native-entrypoints`. `prepare-webengine --check` applied the series through `0545` and left the scratch directory empty.

Logs are in `build/port-tests/webengine-filc-resume-0545`.


### V8 builtins: memory-safe route only

`embedded.o` takes the memory-safe route only: no `-yolo-assembler` and no unchecked builtins. The unchecked assembler does accept the snapshot (2,137 builtins in 0.13 seconds), so assembly coverage is not the obstacle.

A patched sarcasm now lives at `build/filc-sarcasm`: the Fil-C checkout's sarcasm with patches `0014` to `0020`, run with `FILC_SARCASM=$PWD/build/filc-sarcasm/bin/sarcasm`. The six sarcasm regressions pass with it. `/opt/fil` is unchanged and its sarcasm is older than the checkout.

Rewriting the finished snapshot cannot work on its own. The builtins are one contiguous `.octa` blob. V8 locates each one through `LayoutDescription` offsets and lengths in the data section, and each builtin's metadata (safepoint tables, handler tables, code comments) holds PC offsets into the original bytes. Sarcasm's checks and Fil-C frames change every builtin's size and frame layout, which would invalidate those offsets and V8's own stack walking. The safe route therefore has to work inside `mksnapshot`: V8's code generation emits Fil-C-checked code (calling convention, compressed-pointer loads through the cage capability, frames), and the metadata is computed on the final instructions. The preprocessed Fil-C stream is `build/port-tests/webengine-filc-resume-0545/embedded/embedded.s`.

Next steps:

1. Design the Fil-C code generation path in `mksnapshot` for V8 builtins: how the x64 macro assembler emits sarcasm-checked sequences, and how safepoint, handler and layout metadata are produced from the final code. Start with `Builtins_DeoptimizationEntry_Eager` and the open loop-depth proof.
2. Make native mojom headers include imports' variant headers and typemap `extra_public_headers`, as upstream does.
3. Retire the ad hoc Web IDL generator subcommands that `blink-generate-bindings` replaced.
4. Link `QtWebEngineCore` and run the browser smoke test.

## Resume from patch 0544

Patch `0544` ports Blink's bindings generator to Fil-C C++. The sources are `build/toolchain/qt_filc_bind_gen*.{h,cc}`: the `CodeNode` framework with its Mako subset, the shared utilities, and one file per generator kind. `interface.py` is split into `qt_filc_bind_gen_interface_part1.cc` to `part11.cc` behind `qt_filc_bind_gen_interface.h`. `qt_filc_bind_gen_iterator.cc` covers `async_iterator.py` and `sync_iterator.py`. `qt_filc_bind_gen_callback_interface_legacy.cc` builds callback interfaces that have constants. `qt_filc_header_generators` runs it as `blink-generate-bindings`, with a `blink-bind-gen-self-test` that ports `code_node_test.py` and `code_node_cxx_test.py`.

Python semantics the port keeps:

- `format_template` leaves a key bound to `None` as the literal `{key}`. The C++ callers omit that keyword instead.
- Mako `% if` lines are resolved when the node is built, and `<% x.request_symbol_definition() %>` becomes `SymbolDefinitionRequestNode`.
- `str.format` renders a missing tag as `None`, as the Python does.
- `apply_to_all_composing_elements` stops descending, not traversing, when its callback returns false (Python's `StopIteration`).

The patch also adds `class CSSParserTokenStream;` to `css_math_expression_node.h`. Eight interface bindings reach that header before anything declares the type, and fail without it even in their jumbo units.

Results on the Core Web IDL database:

- The standalone build (`build/port-tests/webengine-filc-resume-0544/build.sh`) generates every kind in about 20 seconds. The output covers all 4,556 files of the `generate_bindings_all` action. The 746 extra files are enumerations, which `generate_web_idl_enumerations` declares.
- All 2,650 generated `.cc` files pass `syntax-check.sh` with the Core bindings compile flags. The eight that first failed reached the Blink header defect above and pass with the forward declaration.
- `validate.sh` rebuilt `qt_filc_header_generators` and `qt_filc_mojo_files` in Core and PDF. The 14 regressions, including the extended `bind-gen`, passed. `prepare-webengine --check` applied the series through `0544` and left the scratch directory empty.

Next steps:

1. Switch `generate_bindings_all` in `third_party/blink/renderer/bindings/BUILD.gn` to the native `blink-generate-bindings` action, and retire the ad hoc binding generators it replaces.
2. Rerun the full Core build and work through what compiling Blink exposes.
3. Replace or annotate the four assembly objects: `capture_context_linux.o`, `v8_heap_base_jumbo_1.o`, `embedded.o` and `syscall.o`.

## Resume from patch 0543

Patch `0542` builds the Web IDL database natively. The new `qt_filc_web_idl_ir`, `qt_filc_web_idl_compiler`, `qt_filc_web_idl_database` and `qt_filc_name_style` sources replace `build_web_idl_database.py`, `validate_web_idl.py` and `check_generated_file_list.py`. `third_party/blink/renderer/bindings/BUILD.gn` starts each native action's `args` empty and appends, because GN refuses to replace a nonempty list. The new `web-idl-database` regression runs the database build, the validator and the generated file list check.

Patch `0543` brings the native mojom and extension schema generators closer to upstream:

- Variant mojom sources include `base/trace_event/typed_macros.h`, as `module.cc.tmpl` does.
- Structs and unions get `Hash` when upstream's `_IsHashableKind` holds. Typemapped kinds need the `hashable` flag. Geometry variants emit no `Hash`.
- The forward header declares nested enums by their flattened name.
- The shared data-view header includes `interface_serialization.h` and `data_pipe.h` when a field references a handle or an interface.
- With `generate_error_messages`, `FromValue` returns `base::expected<T, std::u16string>`.
- `content/public/common` mojom jumbo is off, since `drop_data.mojom.cc` pulls in the multiply-included `webplugininfo_param_traits.h`.
- The network timing typemap splits into shared and C++ parts.

All 13 regressions pass. The full Core build stops with five failures (`build/port-tests/webengine-filc-resume-0543/full-core-0543.log`). Four are the known assembly and seccomp objects: `capture_context_linux.o`, `v8_heap_base_jumbo_1.o`, `embedded.o` and `syscall.o`. The fifth is the Blink bindings generator (`bind_gen`), first seen at `v8_async_iterator_readable_stream.cc`. Porting `bind_gen` is the next step: the `CodeNode` framework first, then the per-kind generators, with `interface.py` the largest.

## Resume from patch 0541

Patch `0541` packs the shared `webui_resources` pak with the native GRIT packer. `ui/webui/resources/BUILD.gn` sets `filc_binary_data_pack` and a source-root `filc_pack_source_root` on `grit("resources")`. The new `grit-webui-resources` regression checks the following:

- The native pack command keeps `add_filepath_to_resource_map`.
- The pak is version 5, and its resources plus aliases equal the number of path map entries (more than 400).
- The gzip payloads of `cr_button.js` and `text_defaults.css` match their sources.
- The path map has the `cr_elements/cr_button/cr_button.js` entry and compiles.

With the pack native, the full Core build now reaches targets the `webui_resources` failure used to block. That exposes errors that were already there, outside the six known ones. See `build/port-tests/webengine-filc-resume-0541/full-core-0541.log`. These are in generated mojom code. Examples:

- The `viz` mojom jumbos instantiate perfetto tracing of `viz::FrameSinkId` and `viz::LocalSurfaceId` without the complete `pbzero` types.
- `blink/renderer/platform/loader` cannot build `network::mojom::blink::LoadTimingInfo`.

The native `qt_filc_mojo_files generate-variant-struct-mojom` output includes three headers. The upstream `module.cc.tmpl` includes many more, among them the typemaps' `traits_headers`.

## Resume from patch 0540

Patch `0539` moves 16 more WebUI libraries to the native TypeScript action. These are seven `cr_components`, five content pages, `usb_internals`, `chrome_urls`, `flags`, and `safe_browsing`. The emitter gained the following:

- Unannotated auto-accessors with a literal initializer, typed with tsc's widened type.
- Private accessors declared by name only.
- Imported values as `typeof`.
- `this.method()` for methods the class declares.
- Methods of imported objects, such as `loadTimeData.getString()`.

Patch `0540` moves `theme_color_picker` to the native action and packs `traces_internals` natively. Three fixes made that work:

- The native packer accepts parts and inputs under the generated root, for generated GRDs.
- The bufbuild part now passes a source-relative base directory, as `generate_grd` expects. Patch `0501` passed a build-relative one.
- The bufbuild module graph is back to the upstream single wire bundle, built by the native bundler and minifier. Patch `0501`'s 20-file graph did not fit the pack's reserved resource IDs.

The bundler now allows entry exports that only top-level code assigns, such as compiled enums. It still rejects bindings assigned inside functions. `webui-bundle-js` now round-trips a protobuf varint through the wire bundle. It also loads each bundle as a static module, ignoring errors after evaluation. The dynamic `import()` version timed out on the neterror bundle's timers.

The full Core build after `0540` reports six failures. See `build/port-tests/webengine-filc-resume-0540/full-core-0540.log`:

- The shared `webui_resources` pack, which still uses Python GRIT.
- The Web IDL database.
- The four native assembly objects: Crashpad context capture, seccomp `syscall.o`, the V8 heap base, and the V8 embedded snapshot.

The Web IDL database is the large remaining piece. The IDL lexer, parser, and collector are already native. `qt_filc_collect_web_idl` writes protocol 2 pickles of `web_idl.ast_group.AstGroup`. The database builder (`build_web_idl_database.py` with `web_idl/`, about 9,600 lines) and the bindings generator (`generate_bindings.py` with `bind_gen/`, about 18,300 lines) are still Python. They feed 4,556 generated V8 binding sources. The plan is a native database builder and bindings generator in Fil-C C++ that read the AST directly rather than the pickles. Verify them by compiling the generated bindings in Core.

## Resume from patch 0538

Patch `0535` bundles WebUI modules natively. `bundle_js.gni` gains a `filc_native` branch that runs `webui-bundle-js`. The emitter keeps live bindings through import cycles and reassigned `export let` bindings. Patch `0536` moves the neterror bundle and the three interstitial bundles to that branch.

Patch `0537` builds `components_resources` with the native GRIT packer. `-E name=value` grit flags now reach the packer as `--define`, and inlined pages expand `%ROOT_GEN_DIR%` to the generated root. It also fixes a `0535` bug: a bundle whose entry exports nothing no longer ends in `export {}`. These pages inline the bundles as classic scripts, where that clause was a syntax error. The new `grit-components-resources` regression loads the neterror and interstitial pages in headless Chromium. Without the template data the C++ side supplies, only `loadTimeData` may fail, never the parse.

Patch `0538` moves `cr_elements` and the `commerce` and `app_management` components to the native TypeScript action. The declaration emitter now infers:

- `super.m()` and `super.x` through an imported base class or the mixin's `T & Constructor<Interface>` return type, with tsc's `import("...")` qualifiers. The library supplies module sources through a new `TypeScriptModuleSource` callback.
- Inherited and merged-interface members as `Class["member"]`, `this.method()` as `ReturnType<Class["method"]>`, and `window` or `document` members as indexed access types.
- Private methods by name only, `a || b`, assignments, `new` of a known class, if/else returns, `concat`, `Object.freeze`, and string and number methods.
- Immediately invoked arrow constants, and the local `const Base = Mixin(Element)` constants that classes extend. These are typed as `ReturnType<typeof Mixin<typeof Element>>`. Before this patch, those bases were missing from every mixin-based declaration file.

The `webui-inferred-declarations` regression covers these cases with a fixture. A method error now names the member, because lowered sources can shift the reported line.

The full Core build after `0537`, with `cr_elements` native, reported 21 failures. See `build/port-tests/webengine-filc-resume-0537/full-core-0538.log`. Unblocking `cr_elements` exposed 16 WebUI `build_ts` targets that still use the stubbed Python action:

- `cr_components`: `managed_dialog`, `cr_shortcut_input`, `customize_color_scheme_mode`, `help_bubble`, `localized_link`, `managed_footnote`, and `most_visited`.
- Content: `attribution_reporting`, `media`, `process`, `quota`, and `traces_internals`.
- Others: `usb_internals`, `chrome_urls`, `flags`, and `safe_browsing`.

The other five are the four native assembly objects and the Web IDL database.

Next steps:

1. Add `filc_native = true` to those 16 targets and fix emitter gaps one target at a time with the `cr-native.sh` loop in `build/port-tests/webengine-filc-resume-0537`.
2. Port the Blink Web IDL database action.
3. Replace or annotate the four assembly objects for Fil-C.

## Resume from patch 0534

Patch `0533` runs the neterror lint natively and moves `dev_ui_components_resources` to the native GRIT packer. Patch `0534` lets the native packer resolve `${root_src_dir}/...` inputs under `--source-root`, keeping its containment check. The crash page pack now holds the original `sadtab.svg`. The new `grit-source-root-inputs` regression checks the SVG, the generated local state script and page, and the Linux evaluation of the preprocessed interstitial list. It passed in Core. The PDF GRIT tool was rebuilt from the same source.

Core failures after `0534`, from the list below: the neterror lint, crash pack, and dev UI pack are resolved. Eleven remain: the four native assembly objects, `cr_elements` and the two `cr_components` libraries, the Web IDL database, and the four bundles. A full Core rerun has not been done since `0532`.

Next steps, smallest first:

1. Add a native path to `bundle_js.gni` that maps `chrome://resources/` and the `external_paths` prefixes to explicit inputs for `webui-module-bundle`. That unblocks the three interstitial bundles and the neterror bundle.
2. Finish the 13 `cr_elements` emitter cases from `cr-elements-with-inference.log`. Most are methods without return annotations, such as `override createRipple()`, `static getInstance()`, and `static override get observedAttributes()`. Then migrate the production `cr_elements` target and the two `cr_components` libraries.
3. Port the Blink Web IDL database action.
4. Replace or annotate the four assembly objects for Fil-C.

## Resume from patch 0532

The Qt extensions pack from patch `0529` checked out. All eight gzip resources decompress to their exact inputs, and the resource map compiles with Fil-C to `pizlonated_kExtensionsUiQtResources`. A Core rerun before the new patches reported 33 failures, down from 34. See `build/port-tests/webengine-filc-resume-0526/full-core-0529.log`.

Patch `0530` moves 22 internal WebUI pages to the native TypeScript action: version, accessibility, device log, net internals, sandbox internals, autofill internals, crashes, GCM, net export, sign-in, UKM, the disabled debug page, user actions, GPU, histograms, IndexedDB, net, private aggregation, service worker, local state, neterror, and the content interstitials. `webui_ts_library` now forwards `filc_native`. The version page also built its GRIT pack and map object natively.

Patch `0531` resolves bare package specifiers such as `lit/index.js` in dependency declarations through the pinned `node_modules` tree, including the `types` and `typings` fields of `package.json`. Lit consumers now resolve `html` and `render`. Non-composite JavaScript modules are emitted unchanged after a syntax check, as `tsc` does with `allowJs`. Patch `0532` folds constant enum expressions the way `tsc` does. For example, the dino game's `FLASH_DURATION = 1000 / 4` emits `250`.

The new `webui-native-modules` regression covers package typings, JavaScript module pass-through, and enum folding. It passed in Core and PDF, and `webui-shared-resources` passed in both profiles with the rebuilt generators. `prepare-webengine --check` applied the full series through `0532` and left the shared scratch directory empty. `build/qt-filc` was rebuilt from `scripts/build.cpp` because the Dec 2 binary rejected `--check`.

The full Core build through `0532` reported 15 failures after 2,041 actions. See `build/port-tests/webengine-filc-resume-0530/full-core-0532.log`. The remaining failures:

- Native assembly: Crashpad context capture, seccomp `syscall.o`, the V8 heap base `PushAllRegistersAndIterateStack`, and the V8 embedded snapshot.
- Legacy actions: `cr_elements`, the `commerce` and `app_management` components, the Blink Web IDL database, and neterror lint. The neterror lint target uses `eslint_ts` directly, and that template already accepts `filc_native`.
- Bundling: the three security interstitial bundles and the neterror bundle. The native `webui-module-bundle` takes only explicit inputs and exact aliases. These targets need `bundle_js.gni` to map `chrome://interstitials/` and `chrome://resources/` prefixes.
- GRIT: the crash page pack rejects `${root_src_dir}` inputs such as `sadtab.svg`, and `dev_ui_components_resources` still uses Python GRIT.

## Resume from patch 0529

The existing Core graph was missing the pinned Lit inputs, the DevTools ESTree declaration, and its Fil-C Qt host `moc`. The package inputs were restored with checksums and `moc` was rebuilt from the existing QtBase source with Fil-C. The fresh Core attempt ran 2,038 actions and reported 34 failures before patch `0529`. The failures include Chromium WebUI TypeScript and bundling actions, the Blink Web IDL database, Crashpad context capture, seccomp, and V8 stack and embedded snapshot objects. The full log is `build/port-tests/webengine-filc-resume-0526/full-core-continue.log`.

Patch `0526` infers the string-array return type used by the `cr-tab-box` getter. Patch `0527` recovers the pinned Tree-sitter grammar's interpretation of fields such as `override accessor amount`. PDF passed the normal shared WebUI resources and lint actions and the C++ driver’s Chromium runtime fixture for getter, setter, initialization order, and instance isolation. See `pdf-regression-0527.log`.

Patch `0528` extends the C++ emitter to arrays of typed bindings, annotated instance members, assertions, and typed declarations for Polymer's `dedupingMixin`. A focused run of the generator over the 189 preprocessed `cr_elements` TypeScript inputs passed 176 and reported 13 remaining. Start with `cr-elements-with-inference.log`. This survey checks emission. The production `cr_elements` GN target still needs migration and verification.

Patch `0529` enables native GRIT for the Qt extensions WebUI. Core's normal target generated the pack, the eight resource IDs, and the resource map. See `qt-extension-grit-after.log`. Next, check the packed bytes and compile the generated resource map, then rerun the Core build. Finish by running the full patch series through `prepare-webengine --check` and repeating the Core and PDF regressions against the rebuilt generators.

The clean preparation through patch `0526` passed and emptied the shared scratch directory. A separate stale 3.5 GiB preparation tree was removed. There were no `clean-prepare/` trees left at this pause.

## WebEngine

The resumed private-field regression passed. Both Core and PDF ran the text editor, trace network, and Recorder regressions and passed the resource inventory checks through patch `0223`. They produced matching scalar WebUI range bindings, trace and security JavaScript and declarations, and the Recorder classic script and source map. WebEngine logs are under `build/port-tests/webengine-filc-next-devtools/after-checkpoint`.

Run one Ninja process per profile in `build/port-tests/webengine-filc-dawn-version` and hold the profile's `.codex-build.lock`. The full Core attempt through patch `0429` is recorded in `build/port-tests/webengine-filc-code-cache-0429/full-core.log`. Ninja reported 139 failed actions after running independent targets, down from 165 through `0401`. The remaining failures include 55 Mojo parser actions, 61 extension schema compiler actions, the Web IDL database, and four V8, Crashpad, and seccomp objects. The installed Qt PDF smoke test and libyuv JPEG round trip passed. The WebRTC video common object compiles through its normal Core target. Its log is in `build/port-tests/webengine-filc-webrtc/video-common`.

The next `QtWebEngineCore` attempt used `ninja -j 6 -k 0 QtWebEngineCore` through the layer-tree patch and reported 132 failed build steps. See `build/port-tests/webengine-filc-resume-0436/full-core.log`. To isolate the Viz dependency chain, request `gen/services/viz/public/mojom/compositing/compositor_frame.mojom-module` in the PDF profile. The first run reached the disabled parser for the audio buffer schema, and after native audio generation it reached the remaining media, audio session, and network schema targets.

A later Core attempt with the media, network, and Viz candidates reported 129 failed steps, including 51 Mojo module actions. It compiled the media controller to an object and still hit the Blink Web IDL database, V8 snapshot assembly, Crashpad context assembly, and seccomp assembly failures. See `build/port-tests/webengine-filc-resume-0436/full-core-current-candidate.log`.

The native range C++ and WebUI scalar binding generation passed in both profiles. The WebUI regression checks wire offsets, scalar kinds, defaults, and converter output.

Both profiles produced matching DevTools extension, inline-editor, JavaScript timeline, and Web Vitals schema outputs through patch `0229`. Patch `0230` produced matching Elements component, Sources, Layer Viewer, and live metrics outputs. The live metrics script and source map passed the C++ regression, and the generated script passed syntax checking. Patch `0233` generated matching Elements and Network declarations. Patch `0240` generated 42 matching JavaScript and declaration files for assistance and code completion through the normal Core and PDF targets. The generated scripts passed syntax checks, and both profiles passed the resource inventory check. The logs are in `after-checkpoint/ai-0240`.

The native parser produced all 35 Linux Mojo base modules and the corresponding message-ID headers through the normal Core and PDF targets. Both sets match byte for byte. The metadata probes passed the Binder and associated receiver checks. The message-ID headers retain Binder's fixed wire ID, and both profiles supply the configured salt to the generator. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/interfaces-0239` and `message-ids-0245`.

The CMake-built Fil-C generator produced matching sets of 245 shared C++ files for the Linux Mojo base schemas. The normal Core and PDF actions generated layouts for imported structs, typed handles, enums, unions, nested arrays and maps, associated receivers, and Binder parameters. Focused C++ checks compiled the results with Chromium's traits and exercised the ordinary and send-validation serializer templates. The logs are in `build/port-tests/webengine-filc-next-mojom-enums/interface-bindings-0248`.

Both profiles generated matching URL and SchemeHostPort module metadata and shared, ordinary, and Blink C++ bindings through patch `0250`. The URL fixture verifies the 2 MiB constant and the 16-byte wire layout. The C++ compile check includes the GURL and KURL typemaps. The logs are in `build/port-tests/webengine-filc-next-mojom-enums/url-cpp-variants-0250`.

Both profiles emitted 104 matching module and shared binding files for Mojo control messages, graphics handles, and Skia. The control fixtures check nullable struct and union kinds and NativeStruct's custom serializer. The graphics checks cover compound platform conditions and declared imports. The Skia fixture checks both historical bitmap names and the 40-byte wire layout. The logs are in `build/port-tests/webengine-filc-next-mojom-enums/skia-renames-0254`.

Both profiles generated 40 matching files for platform and content enums, constants, field defaults, and Origin. The URL binding compile check covers Origin's nullable imported nonce and the real Chromium serializers. The logs are in `build/port-tests/webengine-filc-next-mojom-enums/origin-variants-0257`.

Both profiles built the five UI and device GRIT targets and produced 1,680 matching locale packs and their inventories. The native regression checks the known French OCR catalog entry and both pseudolocales. The logs are in `build/port-tests/webengine-filc-grit-ui-device-0258`.

Ten GPU, media, networking, and Viz Mojo schemas produced 140 matching files in Core and PDF. Both profiles passed the C++ record variant compile check. Its fixtures cover native and Blink speech phrase arrays, SchemefulSite's imported Origin type, and nullable Viz surface IDs. The logs are in `build/port-tests/webengine-filc-next-mojom-enums/standalone-schemas-0259`.

The native UKM and DWA generators produced eight matching files in both profiles. The tests check metric and field-trial hashes, content sanitization, decoder entries, and incremental writes. The six shared Metrics and GPU Mojo schemas produced 54 matching files. Both profiles passed the wire layout and response parameter checks. Logs are in `build/port-tests/webengine-filc-metrics-builders-0260` and `build/port-tests/webengine-filc-next-mojom-enums/metrics-ipc-0261`.

The GPU memory statistics schema produced 14 matching files. The C++ fixture compiles the ordinary typemapped and Blink record-pointer map serializers. The native target uses the independent Mojo source set in the non-component Chromium configurations. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/record-maps-0262`.

The first native one-way interface verified 17 matching GPU pool client files and compiled a `Remote` and `Receiver` pair. The parameterized step verified 51 matching single-sample, DWA, and UKM interface files. Both profiles compiled the generated UKM and DWA builders and decoders against the new interface headers. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/one-way-interfaces-0263` and `build/port-tests/webengine-filc-next-mojom-enums/one-way-parameters-0264`.

The native vibration interface produced 17 matching binding files. Both profiles passed the asynchronous callback, string reply, and response validation compile checks. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/async-responses-0265`.

Five OpenGL and UI schemas produced 70 matching metadata and binding files in Core and PDF. The C++ regression compiled the actual OpenGL enum traits and the ordinary and Blink serializers. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/mixed-enum-variants-0266`.

Core and PDF produced 22 matching accessibility and WebNN Mojo files. The linked C++ test checked the Linux feature names and defaults. Generator replays checked the two platform-specific Core ML defaults. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/runtime-features-0267`.

The Core objects for V8 heap allocation, zapping, and zone allocation compiled after the pooled page and zone ownership fixes. The focused build is recorded in `build/port-tests/webengine-filc-v8-reservation/pooled-pages-0268/core-v8-objects.log`.

Core and PDF produced 19 matching GPU fence handle files through patch `0269`. The regression compiled the actual fence typemap and the ordinary and Blink move-only serializers and verified the required fence handle and nullable socket validators. The logs are in `build/port-tests/webengine-filc-next-mojom-enums/owned-handles-0268`.

Core and PDF generated five matching Blink image files and passed the 2x image and 1x fallback checks. Both profiles also linked the UI resource map regression and checked the compressed fingerprint assets in each scale pack. The configured Views toolkit adds four drag cursors to the PDF packs. The earlier network and Lottie pack regressions passed on both profiles. Logs are in `build/port-tests/webengine-filc-grit-scaled-images/ui-resource-maps-0271`.

Both profiles passed the Linux cursor resource header and UTF-16 script regression and produced matching outputs. Logs are in `build/port-tests/webengine-filc-grit-scaled-images/ui-cursor-rc-0272`.

Core and PDF generated nine matching Gamepad module, shared binding, and message-ID files through patch `0273`. The metadata and C++ checks verified both synchronous polling declarations, their shared-memory and empty replies, and the observer endpoint layout. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/sync-metadata-0273`.

With the ordinary and Blink proxies, Core and PDF generated 19 matching Gamepad files. The proxy regression compiled real Gamepad typemap implementations, checked the `NoInterrupt` request flag and move-only shared-memory reply, and passed alongside the asynchronous vibration binding regression. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/sync-variants-0274`.

Core and PDF generated 19 matching HID files. A linked Fil-C regression verified older wire layouts and their permission defaults, and the C++ regression compiled the real Gamepad monitor against the new HID headers in both profiles. Logs are in `build/port-tests/webengine-filc-next-mojom-enums/versioned-hid-0275` and `hid-variants-0276`.

The Blink form and permission targets produced 672 matching locale packs, their inventories, and both resource headers. Both profiles checked French text, form placeholders, and the permission catalog's English pseudolocale fallback. Logs are in `build/port-tests/webengine-filc-grit-blink-strings-0277`.

The main Blink resource pack, inventory, and header match in Core and PDF. The regression recovers the original stylesheets, six inline SVGs, and the uncompressed FLAC. The focused DevTools test also passed with the shared Brotli encoder. Logs are in `build/port-tests/webengine-filc-grit-blink-resources-0278`.

Both profiles produced nine matching media controls and combined Blink scale outputs and independently verified the two embedded PNG resolutions. The combined permission pack includes 810 translations, with matching packs, inventories, headers, and locale maps. The linked Chromium lookup passed in both profiles. Logs are in `build/port-tests/webengine-filc-grit-media-controls-0279` and `build/port-tests/webengine-filc-grit-permission-combined-0280`.

Core and PDF produced matching Blink public feature headers and Common feature definitions. The tests compiled the public declarations and origin-trial accessors and ran linked Fil-C checks of the Linux defaults, explicit overrides, and named aliases. Logs are in `build/port-tests/webengine-filc-blink-runtime-public-0281` and `build/port-tests/webengine-filc-blink-common-features-0282`.

Both profiles generated the same browser runtime state contexts and origin-trial tables. A linked browser context test checked initialization and writable overrides with Chromium's Base and URL libraries. Both profiles passed the origin-trial checks for shared names, implied features, context permissions, and platform restrictions. Logs are in `build/port-tests/webengine-filc-blink-runtime-state-0283` and `build/port-tests/webengine-filc-blink-origin-trials-0284`.

Core and PDF generated 19 matching origin-trial state Mojo files. Compilation covered both receiver variants, typed origin arrays, and move-only maps. The generated wire validators enforce enum keys and non-null containers. The async callback and HID regressions also passed after the generator began using inherited C++ typemaps. Logs are in `build/port-tests/webengine-filc-origin-trial-mojom-0285`.

Core and PDF generated 39 matching outputs for renderer feature overrides, the browser interface broker, and Blink's metrics enums. Both compiled the generated override context and the ordinary and Blink broker proxies. The regression checks which origin trials can send browser updates and verifies that the browser connection remains gated. Logs are in `build/port-tests/webengine-filc-blink-renderer-state-0286`.

Both profiles generated five matching runtime feature files, including the metadata consumed by Web IDL. The normal regressions compiled the runtime definitions and public wrappers and checked protected storage, platform defaults, and inherited origin-trial metadata. A linked Fil-C executable exercised implied flags, protected storage changes and rollback, origin-trial prerequisites, and backup restoration. Logs are in `build/port-tests/webengine-filc-blink-runtime-features-0287`.

Both profiles generated 37 matching files for the web origin-trial bridge and request policy bindings. The linked regression exercised Chromium's native referrer and priority conversions. Compiling the generated web bridge now reaches the missing restricted cookie manager header. Logs are in `build/port-tests/webengine-filc-blink-web-origin-trials-0288`.

Core and PDF generated matching Integrity Policy Mojo files and compiled both variants and Chromium's traits. The regression reads nested enum ownership and named defaults from the compiled module and verifies that an invalid default leaves the previous output intact. The cookie group now reaches Chromium's process-context annotations. Logs are in `build/port-tests/webengine-filc-network-cookies-0289`.

Core and PDF generated 64 matching shared Mojo files for the cookie schemas, First-Party Sets, and Content Settings. The tests compile the shared bindings, verify that `RequireContext` and `AllowedContext` retain their imported enum references, and reject missing, lower-privilege, and mismatched contexts. First-Party Sets maps preserve their `SchemefulSite` keys. The web origin-trial bridge now reaches the missing Blink variant forward declaration for Restricted Cookie Manager. Logs are in `build/port-tests/webengine-filc-mojom-context-restrictions-0290`.

Both profiles generated 36 matching First-Party Sets and Content Settings bindings. Ordinary and Blink wrappers compile against Chromium's original traits. The checks cover move ownership for `FirstPartySetsContextConfig` and by-value construction for `base::Time` fields. Logs are in `build/port-tests/webengine-filc-cookie-mojom-variants-0291`.

Both profiles passed the ordinary and Blink imported record checks and the First-Party Sets, Content Settings, and HID compatibility checks. Imported record fields and array elements retain the C++ pointer types of their defining namespaces. The cookie group now reaches the C++ wrapper for its `CookieOrLine` union. Logs are in `build/port-tests/webengine-filc-mojom-imported-records-0292`.

Core and PDF compiled ordinary and Blink Mojo unions with sparse wire tags and recursive records. A linked Fil-C test exercised ownership, cloning, and switching the active field. A separate Mojo message round-trip build reaches unresolved Chromium library symbols. Cookie wrapper generation now reaches the native `CookiePartitionKey` typemap. Logs are in `build/port-tests/webengine-filc-mojom-union-variants-0293`.

Core and PDF generated 60 matching ordinary and Blink cookie bindings. Both compiled the imported listener endpoint and the shared-memory response against Chromium's original traits. A focused fixture compiled construction tags for a mapped type in record fields, union cases, and interface requests and replies. The web origin-trial bridge now reaches Blink's document enum headers. Logs are in `build/port-tests/webengine-filc-mojom-construction-tags-0294`.

Core and PDF generated 108 matching files for six Blink document enum schemas. The linked test checks permission aliases and wire values, including the retired Document Policy slot. The web origin-trial bridge now reaches `page.mojom`. Logs are in `build/port-tests/webengine-filc-blink-document-enums-0295`.

Core and PDF generated 18 matching Blink token files. Both compile the records and unions against Chromium's token traits, which read through a named data view. Logs are in `build/port-tests/webengine-filc-blink-tokens-0296`.

Core and PDF generated 350 matching C++ wrappers for 35 Mojo Base schemas and 90 matching wrappers for nine Skia schemas. The tests compile generic associated receivers, shared-memory and time wrappers, and Chromium's original Skia bitmap and image traits. Logs are in `build/port-tests/webengine-filc-mojo-base-variants-0297` and `build/port-tests/webengine-filc-skia-variants-0298`.

Both profiles passed conditional Mojo import checks. An active missing import fails before replacing the previously generated module. The graphics group now parses its platform-gated import and reaches the nullable presentation feedback trace ID. Logs are in `build/port-tests/webengine-filc-gfx-variants-0299`.

Both profiles passed the nullable scalar tests for presence bits, packed field links, and wire sizes across struct versions. They generated 250 matching C++ wrappers for the graphics, native-handle, and HDR schemas and compiled the presentation feedback trace ID, transform matrix, and native pixmap plane bindings. Logs are in `build/port-tests/webengine-filc-mojom-nullable-values-0300` and `build/port-tests/webengine-filc-gfx-native-handles-0301`.

Core and PDF generated 36 matching view-transition files. Both compile the Viz resource ID and Blink state with Chromium's original traits. The serializer sources include the private trait definitions. Logs are in `build/port-tests/webengine-filc-view-transition-mojom-0302`.

Core and PDF generated six matching Blink Web IDL AST groups with the Fil-C collector. The separate pinned source inventory check parsed 2,171 files with 3,128 definitions. The normal GN regression includes generated testing inputs and checks serialized parent references and unchanged output timestamps. The downstream Web IDL database and bindings generators are still open. Logs are in `build/port-tests/webengine-filc-web-idl-parser-0303`.

The native definition graph read all six groups in each profile and resolved 2,633 full definitions, 192 partial declarations, and 173 mixin inclusions. The tests cover definition provenance, dictionary ordering, inherited interfaces, and Blink's direct WebGL mixin semantics. Logs are in `build/port-tests/webengine-filc-web-idl-definitions-0304`.

Core and PDF generated matching Blink event metadata and C++ name tables for 50 Core and 67 Modules event interfaces. The normal targets consume the native definition graph and preserve each event's primary component, C++ header directory, and runtime flag. Both generated name tables pass Fil++ syntax checks. Logs are in `build/port-tests/webengine-filc-blink-event-interfaces-0305`.

Both profiles generated matching Core and Modules event factories and passed the aliases, use-counter and feature-gating checks. Compiling the factories against Blink reached the missing V8 event dictionaries and Permissions Policy Mojo headers. Logs are in `build/port-tests/webengine-filc-blink-event-factory-0306`.

The native Web IDL type resolver processed 17,791 expressions in each profile. The regression checks typedefs and their cycles, nested nullable unions, record keys, buffer-source annotations, optional dictionary members, variadic arguments, and the distinction between exposed realms and legacy factory arguments. Logs are in `build/port-tests/webengine-filc-web-idl-types-0307`.

Core and PDF generated 95 matching files for five content security, permissions, and integrity Mojo schemas. Native nullable enums retain the original enum definition, wire validation, version checks, and array storage. Both profiles compile Chromium's original traits and expose imported enum aliases through the expected forward headers. Logs are in `build/port-tests/webengine-filc-mojom-permissions-policy-0308`.

Both profiles generated the same Blink policy helper from the runtime feature catalog, its overrides, and the permissions and document policies. The checks cover 105 permission-policy tokens, six document policies, shared runtime gates, isolated-context visibility, and origin trials. Logs are in `build/port-tests/webengine-filc-blink-policy-helper-0309`.

Core and PDF used the native Web IDL enumeration target to generate 708 matching files for 354 enum wrappers. Both profiles compiled every wrapper and ran the linked Fil-C probe for enum value strings, copied string identity, testing wrappers, and an empty ReferrerPolicy value. Logs are in `build/port-tests/webengine-filc-blink-idl-enumerations-0310`.

Core and PDF classified 526 input-only and 299 output-capable Web IDL dictionaries. The regression verifies usage through inheritance, nested types, callback arguments and return types, Promise results, and explicit object conversion. Logs are in `build/port-tests/webengine-filc-web-idl-dictionary-usage-0311`.

The C++ dictionary generator emitted matching EventInit and UIEventInit bindings from both profiles' native AST groups. EventInit compiles against the pinned Blink and V8 APIs. UIEventInit's header compiles, and its implementation reaches dependent frame and network headers while compiling against Chromium. The two dictionaries use the production generator in a focused regression. The main dictionary build still needs the remaining Web IDL schema features. Logs are in `build/port-tests/webengine-filc-blink-web-idl-event-dictionaries-0312`.

Core and PDF generated 76 matching Mojo files for the cross-origin opener and embedder policies, document isolation policy, and Fetch enums. Both compile the original policy traits and the owned report endpoints. After this step, the UIEventInit implementation reaches Blink's frame Mojo header. Logs are in `build/port-tests/webengine-filc-cross-origin-policy-mojom-0313`.

Core and PDF generated 270 matching files for 15 additional Blink frame, navigation, and renderer enum schemas. Both compile the ordinary, Blink, and shared sources. The linked regression checks delegated capability, frame scope and visibility, deferred fetch, activation state, and secure request flag validation. Logs are in `build/port-tests/webengine-filc-frame-mojom-enums-0314`.

Core and PDF generated 57 matching Mojo files for the policy value union, frame policy, and frame replication state. Both compile Chromium's original traits and instantiate serialization of the document policy map in the ordinary and Blink variants. Logs are in `build/port-tests/webengine-filc-frame-policy-mojom-0315`.

Core and PDF generated 150 matching files for eight frame layout, lifecycle, policy-container, and IP address space schemas. Both compile frame geometry, imported policy types, and the associated endpoints that carry policy updates. The linked enum regression checks the lifecycle wire values. Logs are in `build/port-tests/webengine-filc-frame-records-mojom-0316`.

Core and PDF generated 133 matching files for seven preference and user-agent schemas. Both compile the original Renderer Preferences and Web Preferences traits. The regression exercises fractional, exponent, and integer defaults for floating-point fields and rejects an incomplete exponent while preserving the previous module. Logs are in `build/port-tests/webengine-filc-blink-preferences-mojom-0317`.

Core and PDF generated 266 matching files for 11 display and three browser-controls schemas. Both compile the original display traits, including ScreenInfo and ScreenInfos, and instantiate the BrowserControlsParams serializer. Logs are in `build/port-tests/webengine-filc-display-controls-mojom-0318`.

Core and PDF generated 95 matching files for five frame visual, widget visual, emulation, and posture schemas. The generator now includes the full binding headers needed by nested mapped-record serializers. Both profiles compile the Chromium traits, instantiate the widget serializer, and check the device posture interface callback type. Logs are in `build/port-tests/webengine-filc-blink-visual-properties-mojom-0319`.

Core and PDF generated 171 matching files for nine frame and navigation support schemas. Both compile Chromium's original navigation download policy traits, the ordinary and Blink referrer URL types, nested scrolling defaults, and the reporting and keep-alive methods. Logs are in `build/port-tests/webengine-filc-frame-support-mojom-0320`.

Core and PDF generated 57 matching files for browser controls state, touch action, and scroll granularity. Their native enum aliases use Chromium's IPC traits. The linked regression checks the original integer encodings, successful round trips, and rejection of out-of-range encodings. Logs are in `build/port-tests/webengine-filc-native-enums-mojom-0321`.

Core and PDF generated 57 matching files for three network timing and native enum schemas. Both compile the original network traits and instantiate the timing serializer with Chromium's mapped Time, TimeTicks, and TimeDelta values. Logs are in `build/port-tests/webengine-filc-network-timing-mojom-0322`.

Core and PDF generated 39 matching module and C++ files for Mojo's native struct, interface control, and pipe control schemas. Both compile the common C++ proxies and handlers and Chromium's native struct serializer. Logs are in `build/port-tests/webengine-filc-mojo-control-cpp-0323`.

Core and PDF generated 19 matching files for the overscroll behavior schema. Both compile Chromium's IPC traits and instantiate the original native struct serializer. A separate imported-schema probe compiles individual overscroll records and arrays of them. Logs are in `build/port-tests/webengine-filc-native-structs-mojom-0324`.

Core and PDF generated 19 matching network parameter files. Both compile Chromium's original Mojo and IPC traits, preserve the ordinary and Blink mappings, and instantiate the proxy chain serializer. Logs are in `build/port-tests/webengine-filc-network-parameters-mojom-0325`.

Core and PDF generated 95 matching files for five loader status schemas. The regression compiles the original CORS and loader completion traits, instantiates the completion status serializer, and checks that the optional service worker rule ID starts with an engaged zero. Logs are in `build/port-tests/webengine-filc-loader-status-mojom-0326`.

Core and PDF generated 323 matching files for 14 request support and three shared dictionary schemas. Both compile Chromium's original traits and check request-header serialization, the move-only data-pipe callback, and the nested security state. Logs are in `build/port-tests/webengine-filc-network-request-support-mojom-0327`.

Core and PDF generated 304 matching files for 16 address and response-header schemas. Both compile Chromium's original address, endpoint, and cookie traits and check serialization of parsed response headers. Logs are in `build/port-tests/webengine-filc-network-response-headers-mojom-0328`.

Core and PDF generated 38 matching files for the proxy resolver and network anonymization key schemas. Both compile Chromium's original traits and expose the declared service sandbox. A focused parser check rejected an unknown sandbox value. Logs are in `build/port-tests/webengine-filc-proxy-resolver-mojom-0329`.

Core and PDF generated 57 matching files for URL loaders, response heads, and device-bound sessions. Both expose the original URL loader disconnect reason, preserve the ordinary and Blink response-header types, and compile the original session and IPC traits. Logs are in `build/port-tests/webengine-filc-network-loader-interface-mojom-0330`.

Core and PDF generated 95 matching files for five network request observer, ad auction, and shared storage schemas. Both compile Chromium's original traits and check the typed observer method arguments. The parser handles the repeated time import in the DevTools observer. Logs are in `build/port-tests/webengine-filc-network-request-observers-mojom-0331`.

Core and PDF generated 76 matching files for four proxy configuration and traffic annotation schemas. Both compile Chromium's original proxy configuration traits and check serialization of the traffic annotation ID. Logs are in `build/port-tests/webengine-filc-proxy-config-mojom-0332`.

Core and PDF generated 133 matching files for seven URL request, loader factory, network state, and WebTransport schemas. The factory exposes both original overloads for `ResourceRequest`. The generated implementation includes the imported request bindings for nested serialization. Both profiles compile the original request, isolation key, network interface, and WebTransport error traits. Logs are in `build/port-tests/webengine-filc-url-request-mojom-0333`.

Core and PDF generated 114 matching files for six Blink Blob schemas. Both compile the original serialized Blob traits and check the struct-scoped embedded-data size, data pipe producers, and loader factory receivers. Logs are in `build/port-tests/webengine-filc-blink-blob-mojom-0334`.

Core and PDF generated 76 matching files for four Blink fetch schemas. Both compile the original request-body traits and check the mapped body and serialized Blob fields. Logs are in `build/port-tests/webengine-filc-blink-fetch-mojom-0335`.

Core and PDF generated 114 matching files for six Blink window support schemas. Both compile the popup menu bindings and instantiate serialization with the original window bounds type. Logs are in `build/port-tests/webengine-filc-blink-window-support-mojom-0336`.

Core and PDF generated 95 matching files for five input method, virtual keyboard, and image schemas. Both compile Chromium's original traits and instantiate image serialization. Logs are in `build/port-tests/webengine-filc-ui-frame-support-mojom-0337`.

Core and PDF compiled the original GPU traits and generated 304 matching files for 16 common GPU, preferences, and shared image format schemas. The PDF configuration also compiles the GPU information bindings with Vulkan enabled. Logs are in `build/port-tests/webengine-filc-gpu-shared-images-mojom-0338`.

Core and PDF generated 38 matching files for two file system transfer token interfaces. The regression checks typed clones and callbacks carrying Chromium's opaque token type. Logs are in `build/port-tests/webengine-filc-file-system-transfer-mojom-0339`.

Core's normal GN build generated the Linux x86-64 Crashpad ELF note and compiled the original CrashpadInfo object. The linked regression checks the initialized `GetCrashpadInfo()` data and verifies that the note's relative address resolves to the hidden payload. Logs are in `build/port-tests/webengine-filc-crashpad-note-0340`.

Core and PDF generated 133 matching files for seven Blink messaging schemas and compiled Chromium's original traits, including typed arrays of file-system-transfer endpoints. The native Web IDL typedef headers compile with Chromium's `MojoHandle` declaration, and both profiles compile the native `ImageBitmapOptions` dictionary. Logs are in `build/port-tests/webengine-filc-blink-messaging-mojom-0341`, `build/port-tests/webengine-filc-blink-typedefs-0344`, and `build/port-tests/webengine-filc-image-bitmap-options-0346`.

Core and PDF compiled the native selection and frame metadata bindings using Chromium's Qt WebEngine build define. Both compiled the resource timing addition to the Blink fetch bindings and generated 76 matching attribution files with the original registration, error, and impression traits. The PDF profile also compiled Chromium's original Vulkan traits. Logs are in `build/port-tests/webengine-filc-render-frame-metadata-mojom-0342`, `build/port-tests/webengine-filc-attribution-host-mojom-0343`, and `build/port-tests/webengine-filc-mojom-accessor-names-0345`.

Both profiles generated the native service and extension locale packs and checked translated strings and all four compressed extension feature resources against their inputs. They generated four component locale packs through the common string and brand targets. The localized generator forwards GN defines and tracks nested message parts. Logs are in `build/port-tests/webengine-filc-service-extension-strings-0347`, `build/port-tests/webengine-filc-extension-feature-packs-0348`, and `build/port-tests/webengine-filc-components-strings-0349`.

Both profiles compiled the remote-frame C++ bindings and checked typed associated endpoints, recursive child frames, and the original OpenURL method. Both profiles generated and compiled 14 matching extension feature provider files. The provider regression checks inherited rules, alternatives, aliases, build flags, and rejection of a broken alias. The normal Core graph generated the Qt WebEngine API and permission providers. Logs are in `build/port-tests/webengine-filc-remote-frame-mojom-0350` and `build/port-tests/webengine-filc-extension-features-0351`.

Both profiles compiled the native storage area and DevTools bindings. The regression checks quota constants, synchronous storage reads, and the two marked DevTools IPC methods. Both profiles also passed the linked domain configuration fixture and SSL error assistant resource checks. The tests reject an out-of-scope domain and an invalid captive portal fingerprint. Logs are in `build/port-tests/webengine-filc-storage-and-devtools-0352`, `build/port-tests/webengine-filc-domain-reliability-0353`, and `build/port-tests/webengine-filc-ssl-error-assistant-0354`.

Both profiles compiled the native annotation, context menu, drag, and data-transfer bindings with Chromium's original traits. The linked Core and PDF Idle API and incognito manifest fixtures verify enum conversions, required arguments, event values, and manifest errors. Chromium base and PartitionAlloc use Fil-C's stack boundary on those targets. The logs are in `build/port-tests/webengine-filc-annotation-and-context-menu-0355`, `build/port-tests/webengine-filc-drag-and-transfer-mojom-0357`, and `build/port-tests/webengine-filc-stack-trace-0359`.

Both profiles compiled the fenced-frame configuration and owner interface with Chromium's original redaction traits. Both generated the native CSS keyword and qualified attribute tables and passed the CSS keyword runtime check. The logs are in `build/port-tests/webengine-filc-fenced-frame-0360`, `build/port-tests/webengine-filc-css-value-keywords-0358`, and `build/port-tests/webengine-filc-qualified-names-0362`.

Core and PDF generated 336 packs for each of the general Chromium, branding, and plus-address string catalogs. The localized generator checks the shared plus-address header path against GN's declared outputs. The linked Power regression exercises the native legacy IDL parser with enums and an optional callback. The logs are in `build/port-tests/webengine-filc-chrome-plus-strings-0363` and `build/port-tests/webengine-filc-power-idl-0365`.

Both profiles compiled the native Blink script and storage interfaces. Qt's user-script bindings and original traits compiled in Core. Both profiles also compiled the infrastructure Mojo schemas, including the XML parser's interface enum and Geoposition's named defaults. The content resource map retained four cursor paths and exact original PNG payloads. The logs are in `build/port-tests/webengine-filc-blink-script-and-storage-0361`, `build/port-tests/webengine-filc-infrastructure-mojom-0364`, and `build/port-tests/webengine-filc-content-resource-map-0369`.

Both profiles verified the scaled component and extension packs and their original image dimensions. The linked native search-engine tables preserve UTF-16 names, optional regulatory fields, and the regional alias map. Logs are in `build/port-tests/webengine-filc-scaled-component-packs-0368` and `build/port-tests/webengine-filc-search-engine-tables-0370`.

Both profiles generated the component extension map and checked the unpacked speech synthesis JavaScript against its pinned source. The linked DNS and System Memory fixtures verified optional addresses, wire field names, and fractional memory sizes. Address Input verified the linked English message lookup and the original French locale entry. The native Blink sanitizer generator produced the default, baseline, and test-inventory configurations and rejected an unknown name while retaining the previous output. Logs are in `build/port-tests/webengine-filc-component-extension-paths-0371`, `build/port-tests/webengine-filc-dns-and-memory-schemas-0372`, `build/port-tests/webengine-filc-libaddressinput-0373`, and `build/port-tests/webengine-filc-sanitizer-config-0374`.

Core and PDF generated the Blink HTML, MathML, and SVG element factories. The C++ checks compiled the qualified-name tables and verified the emitted includes, ARIA names, runtime gates, and shared constructors. Logs are in `build/port-tests/webengine-filc-element-factories-0376`.

Core and PDF compiled the Page Broadcast, Inspector Issue, and widget input bindings with the Chromium Linux Aura and Ozone settings. Both profiles generated the Blink downcast helpers and checked aliases and document-specific feature gates. Compiling the full helpers still reaches generated Web IDL and CSS dependencies. The linked extension checks also passed the i18n accept-language array. Logs are in `build/port-tests/webengine-filc-page-and-inspector-mojom-0375`, `build/port-tests/webengine-filc-element-type-helpers-0377`, and `build/port-tests/webengine-filc-i18n-arrays-0378`.

Core and PDF compiled the two native scalar Web IDL unions and the ordinary and Blink Service Manager and CORS bindings. The Mojo tests also compile the original identity and filter traits. Logs are in `build/port-tests/webengine-filc-scalar-unions-0380` and `build/port-tests/webengine-filc-service-manager-mojom-0381`.

Both profiles pass linked tests for the 757 CSS property IDs and 97 computed-style enums. The checks exercise alias resolution, exposure flags, multi-keyword enum flags, and debug output. Logs are in `build/port-tests/webengine-filc-computed-style-constants-0382`. The PDF profile uses the header generator from its own CMake build so it can regenerate while Core holds its build lock.

The linked Offscreen extension tests passed in Core and PDF. They check typed reason arrays, required document options, and rejection of an invalid enum value. Both profiles compiled native language detection, network hints, visited links, WebCache, and spellcheck bindings with the original spellcheck traits. The experimental V8 `Heap::SetUp` now supplies the pointer-compression, trusted, and code ranges to the stack walker. The guarded heap object compiled with the patched Fil-C compiler, and the existing cage regression passed 30 runs. The heap still needs production tagged root registration. Logs are in `build/port-tests/webengine-filc-offscreen-schema-0383`, `build/port-tests/webengine-filc-renderer-services-mojom-0384`, and `build/port-tests/v8-filc-production-root-ranges-0385`.

The linked System CPU and System Network fixtures pass in both profiles. They verify typed arrays and round-trip marshaling of nested processor usage and adapter fields. Logs are in `build/port-tests/webengine-filc-system-cpu-and-network-0386`.

Core and PDF generated the CSS property instance declarations and linked the logical, exposed, and surrogate property bitsets. Both profiles generated 465 computed-style initial-value declarations and checked primitive defaults, enum defaults, field aliases, and runtime selection. Logs are in `build/port-tests/webengine-filc-css-property-tables-0387` and `build/port-tests/webengine-filc-computed-style-initial-values-0388`.

Both profiles generated 633 longhand classes and 124 shorthand classes, including aliases. The declaration tests check visited-color flags, logical property methods, and the WebKit line clamp alternative. Each profile also generated 96 CSS value mappings and passed the linked conversion probe, including ordinary enums, aliases, an external enum, and a multi-keyword flag enum. Logs are in `build/port-tests/webengine-filc-css-property-declarations-0389` and `build/port-tests/webengine-filc-css-value-mappings-0390`.

Core and PDF generated the property implementations and checked the original style application for visited colors, animations, counters, logical properties, and mask defaults. The native policy-disposition bindings pass both linked wire-value checks. The Core syntax probe for the property implementations progressed to the animation Web IDL unions `v8_union_cssnumericvalue_double.h` and `v8_union_string_timelinerangeoffset.h`. Logs are in `build/port-tests/webengine-filc-css-property-implementations-0391` and `build/port-tests/webengine-filc-policy-disposition-0393`.

Core and PDF generated and compiled the CSS stylesheet and speech recognition observable arrays. The checks cover the typed set and delete callbacks, all eight V8 proxy traps, and the isolate and world template cache. Including the complete element types in the generated headers lets Fil-C instantiate garbage collector tracing at the call site. Logs are in `build/port-tests/webengine-filc-web-idl-observable-arrays-0392`.

Both profiles compile the timeline-range dictionary and four animation Web IDL unions, including their interface and dictionary type resolution. Both also compile the ordinary and Blink color chooser bindings and the computed-style initial-value header. Core compiles the ordinary and Blink Qt WebChannel and page interface bindings with the original byte-vector and document-fetch callback signatures. The PDF graph omits the Qt browser interfaces. The CSS property source syntax check next reaches the animation trigger options and gesture-event bindings. Logs are in `build/port-tests/webengine-filc-animation-web-idl-unions-0394`, `build/port-tests/webengine-filc-color-chooser-0395`, and `build/port-tests/webengine-filc-qt-browser-mojom-0396`.

Core and PDF pass the linked gesture-enum regression and compile the animation-trigger options dictionary with its traced union defaults. Both profiles compile the variation-header map, video-capture buffer constant, permission service, and page-state bindings. Page-state metadata retains the original `content.history.mojom` names for the stable union and scroll restoration enum. The CSS property source compile moved past these headers. Logs are in `build/port-tests/webengine-filc-gesture-enums-0397`, `build/port-tests/webengine-filc-animation-trigger-dictionary-0398`, `build/port-tests/webengine-filc-variations-and-buffer-id-0399`, and `build/port-tests/webengine-filc-page-state-mojom-0401`.

Both profiles pass the linked Blink input-event regression, including the negative undefined value and stylus button alias. Native ordinary and Blink C++ bindings for discardable memory, MIDI, and the two Viz schemas compile in both profiles with the original feature defaults. Logs are in `build/port-tests/webengine-filc-media-and-viz-mojom-0404`.

Core and PDF compile the DOM Part root union, both Node string unions, and the optional FrozenArray metadata in `PartInit`. Both profiles generate the native CSS shorthand tables and `FocusOptions` dictionary. The shorthand regressions check property order, feature gates, and reverse lookup. Logs are in `build/port-tests/webengine-filc-dom-part-init-0407` and `build/port-tests/webengine-filc-focus-options-0408`.

Both profiles link and run the combined extension schema test with five more schemas. It checks the audio mute event, CEC response array, storage attachment and detachment, and the extension options preferred-size event. The Mojo Private binding preserves the effect of the original `nocompile` annotation. Logs are in `build/port-tests/webengine-filc-extension-idl-0409`.

Both profiles compile the native Typed CSSOM type and keyword sources. The regression checks width's numeric and keyword cases and the CSS-wide keyword rule for custom properties. A separate executable link still needs the Blink and Chromium symbols referenced by the generated types. Logs are in `build/port-tests/webengine-filc-cssom-types-0410`.

Core and PDF compile the native storage directory, event-latency metadata, and encryptor bindings with the original traits. The checks cover the typed synchronous directory query, event timestamps, and the optional key map. The full Core build recorded the corresponding Mojo object builds. Logs are in `build/port-tests/webengine-filc-storage-event-mojom-0411`.

Core and PDF compile the native computed-style base, including the debug field comparisons and tracing. The isolated layout check preserves the size assertions for `ComputedStyleBase` and `ComputedStyle`. Both profiles compile the CSS shorthand tables and the original custom shorthand source. The longhand and shorthand implementations pass syntax checking with the stroke path types included. Logs are in `build/port-tests/webengine-filc-computed-style-base-0412` and `build/port-tests/webengine-filc-css-stroke-path-types-0414`.

Core and PDF pass the linked protocol-handler and file-handler manifest checks with the original error context and nested MIME records. Both profiles compile the original frame ad-evidence traits and the recursive back-forward cache reason and location variants. The full Core build compiles the frame diagnostics and controller targets. Logs are in `build/port-tests/webengine-filc-extension-manifests-0415`, `build/port-tests/webengine-filc-bfcache-reasons-0416`, `build/port-tests/webengine-filc-file-handler-manifest-0417`, and `build/port-tests/webengine-filc-bfcache-controller-0418`.

The normal Core action generates Content's browser DevTools bindings with the original async methods and title-case backend API. Its regression compiles the Audits, Browser, and BackgroundService implementations, replays the files declared by GN, and verifies that invalid output lists leave existing files in place. The 18 V8 inspector files matched their previous native generation byte for byte. Logs are in `build/port-tests/webengine-filc-browser-inspector-codegen-0419`.

The native Blink inspector action emits 61 C++ files from Blink's and V8's pinned protocol descriptions. Core and PDF compile the Accessibility, Network, Page, and protocol support sources and verify the original V8 RemoteObject, StackTrace, and SearchMatch imports. Replaying the V8-only action still gives 18 byte-identical output files. Logs are in `build/port-tests/webengine-filc-blink-inspector-codegen-0420`.

The native Blink instrumentation action emits 165 probe declarations and the sink's 24 agent slots. Core and PDF compile the sink header and verify scoped callbacks, overloads, argument defaults, and rejection of an unknown observer probe. The normal Core Auction Worklet inspector action also generates and compiles the two original instrumentation breakpoint commands. Logs are in `build/port-tests/webengine-filc-blink-probes-0421` and `build/port-tests/webengine-filc-auction-inspector-0422`.

Both profiles compile the same-document navigation enum, the pause handle, and the reporting service with its original URL and optional timestamp types. They also compile the Element-or-Text union and AssignedNodesOptions dictionary. The normal instrumentation implementation reaches the missing widget input handler header. Logs are in `build/port-tests/webengine-filc-navigation-reports-0423` and `build/port-tests/webengine-filc-slot-bindings-0424`.

Core compiles the native font, font data, quarantine, download stream, and memory coordination bindings to objects. PDF compiles the generated sources in a focused syntax check using its own shared Mojo headers, including the font service's PDF-only lookup. Logs are in `build/port-tests/webengine-filc-platform-services-0425`.

Core and PDF compile the widget input handler and its input, pointer lock, and stylus dependencies against the original Chromium serializers. The native parser preserves Chromium's existing extensible keyboard-code enum without assigning a new default. Both profiles generate the navigation metadata and visibility timing schemas and compile the code-cache and reporting bindings with Chromium's unsalted message IDs. Logs are in `build/port-tests/webengine-filc-widget-input-dependencies-0426`, `build/port-tests/webengine-filc-widget-input-handler-0427`, `build/port-tests/webengine-filc-navigation-prerequisites-0428`, and `build/port-tests/webengine-filc-code-cache-0429`.

Core and PDF pass the linked check for named extension manifest dictionaries. Cross-origin isolation and OAuth2 preserve nested validation paths. Shared Module preserves the `export` manifest key, the `export_` C++ member, and indexed diagnostics for the import array. Logs are in `build/port-tests/webengine-filc-named-manifests-0430`.

Core and PDF compile both native navigation parameter variants. The regression checks the ordinary and Blink URL types, the optional initiator base URL, the navigation timestamp, and the ref-counted request body. The instrumentation source compile now reaches the missing frame bindings. Frame also imports the page widget and platform widget schemas, which depend on Viz compositor bindings. Logs are in `build/port-tests/webengine-filc-navigation-params-0431` and `build/port-tests/webengine-filc-code-cache-0429`.

The linked Clipboard schema regression passes in Core and PDF. It exercises a binary image with zero and high bytes, a typed additional text item, the original callback and event, and rejection of an integer list as binary input. Logs are in `build/port-tests/webengine-filc-clipboard-schema-0432`.

Core and PDF generate matching metadata for ten compositor layer-tree schemas and matching ordinary and Blink bindings for the interleaved audio buffer. `mojom-audio-data` checks signed 16-bit samples, the integer counts, and the wire layout. The logs are in `build/port-tests/webengine-filc-resume-0436`.

The native Mojo parser now uses Chromium's published extensible-enum allowlist. The focused check accepts `AudioFocusType`, `MediaSessionInfo.SessionState`, and `MediaSession.SuspendType` without synthesizing defaults. Renaming any of the three declarations or containing types fails and leaves the previous module intact. See `build/port-tests/webengine-filc-resume-0436/enums-verified.log`.

Patch `0439` accepts native enums declared inside structs and interfaces and emits their scoped C++ aliases using `mojo::NativeEnum`. Focused replays covered both placements and rejected the attribute on a method. The compositor build candidates are applied in `build/qt-webengine-6.12` and saved as `build/port-tests/webengine-filc-resume-0436/compositor-gn-candidate.patch`. Both profiles now reach `media_service.mojom:13`, where the parser rejects feature-gated enum constants. Chromium uses those constants to select the media service's sandbox for the configured host. The next build must preserve that selection and its declared enum type. See `compositor-core-scoped-enums.log` and `compositor-pdf-scoped-enums.log` in the same directory.

Patch `0440` enables native generation for Web Speech, its audio-forwarder interface, and the audio focus and media session schemas. The ordinary, Blink, and shared speech recognizer and audio focus sources pass Fil-C syntax checks in Core and PDF.

Patch `0441` selects scalar constants according to their Mojom feature conditions. The regression generates the selected value in both configurations and rejects duplicate active declarations while preserving the previous module. Replaying the compositor target now reaches the qualified enum type on line 13 of `media_service.mojom` and reports `Expected a Mojom identifier`. The parser still needs typed enum constants and resolution of the selected constant in `ServiceSandbox`. See `conditional-constant-after.log` and `compositor-pdf-conditional.log` in `build/port-tests/webengine-filc-resume-0436`.

Patch `0442` resolves local and imported enum constants and retains the constant reference in `ServiceSandbox` metadata. `mojom-enum-constants` passes in Core and PDF for both feature configurations. It checks the type and value in ordinary and Blink C++, decodes the serialized metadata, and rejects an initializer from a different enum while preserving the previous module. The PDF compositor build now generates the MediaService module and reaches the `EstimateSize` annotation in `compositor_frame_sink.mojom`. Logs are in `build/port-tests/webengine-filc-enum-constants`.

Patch `0443` generates the predictive-allocation path for `EstimateSize`. The Core and PDF proxy fixtures check the original feature switch, message ID, serialized payload tracking, and the separate synchronous call path. Patch `0444` activates native generation for the remaining public Viz compositor, media, and network prerequisites. Both profiles generate the ordinary, Blink, and shared bindings for MediaService and CompositorFrameSink and compile the shared compositor jumbo object. The full Core run now passes the media Mojo parser and reaches three previously blocked schema actions for audio devices, Viz GL, and embedded frame sinks. It reports 131 failed steps. Logs are in `build/port-tests/webengine-filc-estimate-size`.

Patches `0445` and `0446` add method-level `RuntimeFeature` metadata, send and request validation checks, and native IPC Channel generation. The resumed Core and PDF builds generated IPC Channel metadata, ordinary and shared bindings, and message IDs. Both profiles passed the sync metadata and proxy tests, including imported feature resolution and request validation. Fresh-source preparation passed through `0446`. Logs are in `build/port-tests/webengine-filc-ipc-runtime-feature`.

Patch `0447` enables native bindings for the audio service, GPU channel, privileged Viz GL service, and Blink embedded frame sink. The audio schema's `RequireContext` references the browser enum member `kBrowser`. Both profiles generated and syntax-checked the supported C++ binding variants. Logs are in `build/port-tests/webengine-filc-resumed-mojo-groups`.

Replaying the 53 legacy Mojo parser failures from the full Core build isolated two unsupported schema constructs. Patch `0448` preserves UUID metadata on stable structs and unions. The nested-enum regression checks both UUIDs and preserves the last output after an invalid UUID. Patch `0449` enables generation for 47 more Mojo groups, including the Accessibility records. Both profiles generated the requested ordinary, shared, and Blink C++ variants. Fresh-source preparation passed through `0449`. Logs are in `build/port-tests/webengine-filc-struct-uuid` and `build/port-tests/webengine-filc-resumed-mojo-groups`.

Patch `0450` preserves extensible union defaults and versions. The regression checks sparse ordinals, invalid default arms, and the generated fallback for unknown tags. The ordinary, Blink, and shared OnDeviceModel bindings and the original model traits passed Fil-C syntax checks in Core and PDF. Logs are in `build/port-tests/webengine-filc-extensible-union`.

Patches `0451` and `0452` enable native C++ generation for digital goods, video capture buffers, Blink Bluetooth and USB, and the 22-schema device IPC group. Core and PDF generate their ordinary, Blink, and shared bindings. Both profiles check that generated C++ and Mojom metadata preserve infinity and NaN and reject an invalid default without replacing the previous module. Logs are in `build/port-tests/webengine-filc-mojom-special-floats`.

Patch `0453` adds seven native extension schemas. The linked Core and PDF smoke tests verify that serial receive and send preserve binary bytes and reject a list of integers in place of a blob. Core also generates the Chrome enterprise hardware and Qt PDF Viewer extension bindings. The PDF graph has no Qt WebEngine extension target. Logs are in `build/port-tests/webengine-filc-extension-schema-replay`.

The full Core run through `0453` reported 83 failed actions, including 12 Mojo parser actions. All 12 passed isolated replay. Patch `0456` enables the native generator for those groups. Both profiles generated the requested 34 ordinary, shared, and Blink outputs. Logs are in `build/port-tests/webengine-filc-new-mojo-dependencies`.

Patches `0454` and `0455` port Qt WebEngine's resource, desktop-capture, and Tabs extension bindings. The linked probe checks open callback dictionaries, the desktop-capture request and response, and the optional Tabs update fields. Patches `0457` through `0459` generate the Qt and Chrome runtime schema bundles and function registration. The linked schema checks retain qualified type references, callback metadata, and Chrome's `DirectoryEntry` type. The normal Core registration actions generate the original function entries. The isolated registry source compile reaches missing service worker bindings. Logs are in `build/port-tests/webengine-filc-qt-extension-api`, `build/port-tests/webengine-filc-qt-extension-bundle`, `build/port-tests/webengine-filc-qt-extension-registration`, and `build/port-tests/webengine-filc-chrome-extension-schemas`.

Patch `0460` enables the native extension IPC generator and isolates the response-data schema with its original Blob dependency. Patch `0461` converts Alarms Web IDL with the Fil-C AST parser. Core and PDF link and run the Alarms checks for typed promise replies, optional fields, and event payloads. The full Core run through `0461` reported 66 failed actions, including four legacy Mojo parser actions and 39 legacy extension compiler actions. The Blink database, V8 snapshot, Crashpad context capture, and seccomp compilation are still open. See `build/port-tests/webengine-filc-extension-webidl` and `build/port-tests/webengine-filc-chrome-extension-schemas/full-core-0461.log`.

Patch `0462` emits Mojo result replies with a synthetic success/failure union on the wire and `base::expected` in the ordinary and Blink C++ API. The isolated generated fixture compiles both asynchronous and synchronous variants. The Blink platform replay then reaches the Manifest schema's `JavaClassName` annotation, which patch `0463` preserves. Logs are in `build/port-tests/webengine-filc-mojom-results`.

Patch `0464` enables native Mojo generation for the Blink platform, accessibility service, video effects, and XR test schema groups. Patch `0465` enables seven extension APIs. Both profiles generated the Blink platform bindings and passed the linked extension smoke tests, including TCP socket arguments, rejection of an invalid protocol, and serialization of the optional socket result.

Patches `0466` and `0467` preserve urgent-scope flags on synchronous and asynchronous requests and the opt-in crash diagnostics on the ordinary dispatch path. The Core and PDF Gamepad regressions check the binding variants, method and interface metadata, and explicit false values. Patch `0468` resolves scalar defaults imported from the same namespace and retains the constant reference in the Mojom module. Both profiles generated ordinary, Blink, and shared bindings for the Blink Core group, including Frame and ServiceWorkerObject. Logs are in `build/port-tests/webengine-filc-mojom-urgent`.

Patch `0469` preserves legacy extension IDL deprecation messages, optional callback arguments, object instance checks, and synchronous return metadata. HID, Networking Private, System Display, and USB compile and link into the Core and PDF smoke tests. File System runtime metadata retains `retainEntry`'s return type and the optional array of `FileEntry` objects. The full Core attempt through `0469` recorded 57 failed actions, including six newly reached legacy Mojo parsers and 28 legacy extension compiler actions. Logs are in `build/port-tests/webengine-filc-extension-idl-annotations`.

Patch `0470` preserves qualified type references, integer and string properties, dictionary functions, and event callback metadata for the App Runtime, Declarative Net Request, and Printer Provider runtime schemas. Core and PDF passed the linked test and the runtime schema checks. Core compiles both the Qt and Chrome generated extension registries with the service worker bindings. Logs are in `build/port-tests/webengine-filc-extension-idl-declarations`.

Patch `0471` enables native Mojo generation for Video Capture Service, Blink Modules, RenderInputRouter, Content common interfaces, Isolated XR Service, and Page Load Metrics. Both profiles generated the requested ordinary, Blink, and shared outputs. Logs are in `build/port-tests/webengine-filc-mojom-urgent`.

Patch `0472` generates Dawn's 256 procedure wrappers and per-thread dispatch entries from the pinned WebGPU schema. Core and PDF ran the normal generation target and passed the linked test for global dispatch, thread-local overrides, fallback to the default table, and reset. The Dawn C and C++ headers and wire generation still need native build paths. Logs are in `build/port-tests/webengine-filc-dawn-procs`.

Patch `0473` ports App Runtime's untyped value fields. The linked checks cover cloning, optional fields, and round-tripping the original payload through the event while omitting the schema's `nocompile` methods. Patch `0474` qualifies local endpoints inside Mojo result unions and includes private serialization traits for nested imported types. The production Cache Storage ordinary and Blink sources passed Fil-C syntax checking against the normal configuration. Logs are in `build/port-tests/webengine-filc-extension-idl-value-types` and `build/port-tests/webengine-filc-mojom-transitive-traits`.

Patch `0475` moves the common extension runtime schema bundle to Fil-C. Both profiles generated the full 57-schema bundle and passed linked lookups of qualified references, dictionary choices, deprecation metadata, callbacks, synchronous results, and integer and string constants. Patches `0476` and `0477` compile Automation Internal, Virtual Keyboard, and Extension Types. The linked tests verify the named color array and cloning of the open Image Data dictionary. The full Core attempt immediately before correcting the empty bundle name on the GN command line reported 53 failed actions. It reached four additional legacy Mojo parser actions, which all pass isolated replay with `0478`. Logs are in `build/port-tests/webengine-filc-extension-idl-dictionary-attributes`, `build/port-tests/webengine-filc-extension-named-types`, and `build/port-tests/webengine-filc-mojom-union-keys`.

Patch `0478` resolves imported RuntimeFeature names in the same Mojom namespace and accepts the nonnullable union map keys used by Blink. Core and PDF passed the union and synchronous proxy regressions and generated the newly enabled Viz, Storage, and Content groups. Core also generated Qt WebEngine's internal Mojo bindings. The full Core attempt through `0478` reported 48 failed actions. Patch `0480` ports the newly reached Viz Main, Storage control, and Auction Worklet parser actions. Both profiles generated their ordinary and shared C++ outputs. Logs are in `build/port-tests/webengine-filc-mojom-union-keys`.

Patch `0479` resolves schema-qualified enums to the original C++ namespaces for Content Scripts, Scripts Internal, and User Scripts. Both profiles passed the linked checks for enum values, invalid input, and the Content Scripts manifest round trip. Logs are in `build/port-tests/webengine-filc-extension-enum-imports`.

Patch `0481` generates the guest WebView extension's C++ bindings with the original Extension Types dictionaries and nested Find response. Core and PDF passed the linked argument and response checks. The full Core build through `0481` reported 42 failed actions. Logs are in `build/port-tests/webengine-filc-webview-types`.

Patch `0482` generates Dawn's public C header, wire client C declarations, and procedure table. Core and PDF linked the generated procedure sources against those headers and verified extension enum values, chained and callback defaults, and typed C calls into the dispatch tables. The Dawn C++ wrappers and wire implementation still need native generators. Logs are in `build/port-tests/webengine-filc-dawn-headers`.

Patch `0483` generates the common extension function registry in Core and PDF. The generated registrations resolve to declarations in the implementation headers. Core's syntax check reaches the missing Declarative Net Request generated API header. Logs are in `build/port-tests/webengine-filc-common-extension-registration`.

Patch `0484` preserves the typed string map returned by Metrics Private. Both profiles passed the linked test for cloning, serialization, and rejection of an invalid map entry. Patch `0485` generates IndexedDB internals Mojo metadata and C++ bindings. Both profiles compiled the ordinary, Blink, and shared sources with their GN compiler flags. The IndexedDB WebUI bindings still need native generation. Logs are in `build/port-tests/webengine-filc-extension-dictionary-values` and `build/port-tests/webengine-filc-indexed-db-mojo`.

Patch `0486` enables Declarative Net Request's original error-reporting overloads and enum array parsing. Both profiles passed the linked rule, response, and nested error checks. The common extension registry now compiles through the Declarative Net Request header and reaches the Events binding. Patch `0487` ports File System and both Printer Provider schemas. The linked tests verify file-entry arrays, callback values, and schema-qualified printer records. Logs are in `build/port-tests/webengine-filc-dnr-bindings` and `build/port-tests/webengine-filc-extension-callback-values`.

Patch `0488` generates Chromium's official credits page with Fil-C. Both profiles passed the production and fixture checks for shipped licenses, nested license directories, HTML escaping, UTF-8 replacement, and the dependency file. The pinned checkout produces 260 entries. The full Core build through this patch reported 33 failed actions. Logs are in `build/port-tests/webengine-filc-about-credits`.

Patches `0489` and `0490` generate typed extension methods, open dictionaries with named properties, and inline choices for Events, Runtime, Test, Types, Icon Variants, App Window, and Storage. Core and PDF passed the linked rule and message checks, icon manifest parsing, storage key alternatives, and window frame cloning. Logs are in `build/port-tests/webengine-filc-extension-type-methods` and `build/port-tests/webengine-filc-extension-choices`.

Patch `0491` generates Web Request and the shared extension manifest types. Both profiles passed the linked checks for mixed string and binary form data, preservation of a parsed map after an invalid update, the named kiosk application array, and socket host choices. The full Core build reported 24 failed actions. The remaining failures include V8 stack and snapshot assembly, Crashpad, seccomp, Dawn's C++ and wire generators, Blink's Web IDL database, and Chromium resource generation. Logs are in `build/port-tests/webengine-filc-extension-named-choices`.

Patch `0492` generates the nested Requirements manifest and Chrome's manifest and URL override bindings. Both profiles passed the linked Requirements checks for the `3D` key, enum arrays, cloning, and invalid entries reported with the original key path. Both compiled the Chrome manifest and URL override objects. Logs are in `build/port-tests/webengine-filc-extension-follow-up`.

Patch `0493` lets the native generator omit JavaScript-only Automation dictionaries while keeping the dictionaries used by compiled events. Both profiles passed the linked Automation filter, rectangle, and runtime schema checks. The generated Automation runtime schema retains the recursive node and custom functions. Logs are in `build/port-tests/webengine-filc-extension-automation`.

Patch `0494` generates Dawn's public and wire-client C++ headers, stream formatting, and chain declarations. Core and PDF passed the normal generation targets and linked checks for C ABI compatibility, object reference counts, typed and captured callbacks, borrowed device handles, and thread-local procedure dispatch. The full Core build reported 19 failed actions. The separate Dawn wire implementation generator remains open. Logs are in `build/port-tests/webengine-filc-dawn-cpp-headers`.

Patch `0495` generates IndexedDB's WebUI Mojo interfaces and structured bindings. In both profiles, all six remote methods, server receiver handlers, and callback router handlers match the C++ message IDs. The native GN actions also preserve nested arrays, imported token unions, and nullable response fields. Patch `0496` adds WebUI Mojo base bindings with the existing Date, error object, and token string converters. Both profiles passed the normal generator and converter interface checks. The full Core build through `0496` reported 19 failed actions. Logs are in `build/port-tests/webengine-filc-structured-webui` and `build/port-tests/webengine-filc-webui-typemaps`.

Patch `0497` generates Dawn's wire client, server, and serialization sources from the pinned WebGPU and wire schemas. The normal Core and PDF targets compiled all of the generated sources and built their Dawn wire archives with Fil-C. Both profiles passed the linked checks for scalar commands, truncated commands, callback strings, chained descriptors, and byte arrays. The C ABI, C++ wrapper, and procedure dispatch checks also passed. The full Core build reported 18 failed actions after Dawn wire generation completed. Logs are in `build/port-tests/webengine-filc-dawn-wire`.

Patch `0498` builds Chromium's shared WebUI declarations, Polymer declarations, and the two Lit modules with the C++ TypeScript tools. Core and PDF passed the normal GN checks for project settings, declaration inputs, the resource manifest, type-only reexports, and the CrLitElement runtime code. The full Core build reported 16 failed actions and reached the Lit module bundler. Logs are in `build/port-tests/webengine-filc-typescript-libraries`.

Patch `0499` links the 11 Lit modules, generates their source map and dependency manifest, and compacts the browser resource while preserving token boundaries and license comments. Core and PDF passed the normal bundle, minification, WebUI registration, and TypeScript regression checks. The full Core build reported 15 failed actions. Logs are in `build/port-tests/webengine-filc-lit-bundle`.

Patch `0500` generates the trace recorder's Perfetto configuration bindings from protoc's binary descriptors with a Fil-C plugin. Patch `0501` registers all 20 pinned Bufbuild modules under the trace recorder's original WebUI import path. Both profiles produced byte-identical TypeScript bindings and passed the linked Fil-C Qt JavaScript engine check against bytes emitted by protoc. The check covers nested trace sources, skipped unknown fields, JSON conversion, and a 64-bit value at JavaScript's safe integer limit. The Qt test inserts a newline before generated enum initializers to accommodate QV4's parser. The full Core build reported 13 failed actions. Logs are in `build/port-tests/webengine-filc-perfetto-ts-proto`.

Patch `0502` generates the legacy Catapult tracing page and script and packs the generated HTML and JavaScript with Fil-C GRIT. Core and PDF produced identical resource packs and verified the generated bytes at Chromium's assigned IDs. The isolated page attached its profiling view and timeline in headless system Chromium. Logs are in `build/port-tests/webengine-filc-about-tracing`.

Patch `0503` generates the DevTools Autofill panel, styles, and lazy metadata through the native TypeScript actions. Core and PDF verified the original constructor defaults, their declaration types, and the lazy import. Patch `0504` generates DevTools suggestion input and lowers its Lit decorators. Both profiles verified property registration order, custom-element names, and inherited shadow-root options. The full Core build reported 10 failed actions. Its blocked dependency graph still contains 211 legacy Mojo generation commands behind the template archive. Logs are in `build/port-tests/webengine-filc-devtools-autofill`, `build/port-tests/webengine-filc-devtools-suggestion`, and `build/port-tests/webengine-filc-mojom-remaining`.

Patch `0505` builds the Recorder models and action entrypoints. Core and PDF verified all five original action IDs and the playback and recording enums. Patch `0506` builds the 22 Timeline component modules and their styles. Both profiles verified the Sidebar default tab and its enum member type and runtime value. The full Core build reported eight failed actions and reached the main Timeline panel. Logs are in `build/port-tests/webengine-filc-devtools-recorder` and `build/port-tests/webengine-filc-devtools-timeline`.

Patch `0507` ports the remaining C++ Mojo variant actions visible in the Core graph. Core and PDF generated ordinary, Blink, and shared sources for the call-stack collector, histogram fetcher, and protobuf wrapper. The four reachable object compiler commands passed in both profiles. The aggregate Ninja targets still reach the legacy JavaScript template and Inspector Overlay actions through their dependency graph. Logs are in `build/port-tests/webengine-filc-mojom-metrics-final`.

Patch `0508` builds the main Timeline panel and its lazy loader. Core and PDF verified the branded microsecond and millisecond constants, history sentinel, styles, and entrypoints. The full Core run reached the Console Insights panel. Logs are in `build/port-tests/webengine-filc-devtools-timeline-main`.

Patch `0509` builds and packages the DevTools Inspector Overlay. Both profiles produced matching resource packs and verified the overlay script under Chromium's assigned resource ID. System Chromium passed the isolated rendering fixture. Patch `0510` enables the remaining Linux WebUI Mojo binding actions. The normal Core and PDF graphs generated 24 and 23 binding groups respectively, including the Qt extension page in Core. Patch `0511` builds and checks the Console Insights panel and its lazy loader in both profiles. Logs are in `build/port-tests/webengine-filc-devtools-overlay`, `build/port-tests/webengine-filc-mojom-remaining`, and `build/port-tests/webengine-filc-devtools-explain`.

Patch `0512` builds the classic and Lite JavaScript Mojo control messages. Core passed the headless Chromium wire and validation fixture. PDF reached the optimized module's minification action. The full Core run completed 2,699 actions and reported eight failures. The newly exposed WebUI Mojo TypeScript library and DevTools resource inventory failures are recorded alongside the remaining Blink database, legacy Mojo template archive, Crashpad capture, seccomp syscall, and V8 stack and snapshot failures. Logs are in `build/port-tests/webengine-filc-mojom-legacy`.

Patch `0513` updates the DevTools inventory for Autofill, Console Insights, Recorder, Timeline, and suggestion input. Core and PDF passed the inventory action. Patch `0514` generates the keep-alive and MIME handler bindings. Patch `0517` supports the extension pack's generated-root alias and preprocessed stylesheet. Both profiles built the renderer pack. The PDF regression decoded the two packed bindings, checked the app and extension styles, and verified all three native method IDs and the classic request and response payloads in system Chromium. The PDF classic and Lite control tests also passed.

Patches `0515` and `0518` enable native WebUI Mojo TypeScript emission and minification, including wildcard imports of the original runtime declarations. Both profiles generated the shared WebUI resource manifest through the normal GN targets and passed the classic and Lite control fixtures. Patch `0516` generates Blink's Trusted Types event handler list from the four original AST groups. Both profiles produced the same 308 distinct names. Logs are in `build/port-tests/webengine-filc-mojom-legacy-extensions`, `build/port-tests/webengine-filc-mojo-module-pack`, and `build/port-tests/webengine-filc-trusted-event-handlers`.

Patch `0519` builds the Mojo JavaScript runtime pack with native GRIT and drops the legacy resource-coordinator prerequisite from the browser pack. Both profiles produced the native runtime pack. Patch `0520` builds the DevTools frontend pack. Core and PDF produced matching packs with 2,508 frontend path mappings. The PDF regression decoded the generated protocol at its reserved ID and verified the inspector page. Patch `0521` scopes the renderer's legacy Mojo prerequisites to ChromeOS, matching the generated files in its GRD. A survey of the resulting Linux Core graph found zero legacy Mojo template generation commands. Logs are in `build/port-tests/webengine-filc-mojom-remaining` and `build/port-tests/webengine-filc-devtools-frontend-pack`.

Patches `0522` and `0524` enable the shared and Qt extension WebUI TypeScript targets. The native action uses the dependency declarations, preserves the legacy LoadTimeData script and its JSDoc types, and emits the runtime modules for the extension page. A focused replay passed all 39 shared and extension inputs, including platform booleans, method overloads, and the declared Mojo proxy return types. Patch `0523` inlines Chrome's local page styles, scripts, and images and packs the Lottie assets with their original compression selection. PDF built the native renderer pack. The browser pack now reaches the generated Safe Browsing reset-password scripts, which depend on Chromium's shared `cr_elements` WebUI library. Logs are in `build/port-tests/webengine-filc-webui-shared-extensions` and `build/port-tests/webengine-filc-chrome-html-packs`.

Patch `0525` lowers TypeScript auto-accessors, adds explicit types to native HTML and CSS wrappers, and runs the implemented WebUI lint checks in Fil-C C++. Both profiles linked the native host tool. The focused lint replay passed all 34 shared TypeScript inputs. The normal Core log recorded the shared TypeScript, lint, and resource-manifest actions and the extension page's TypeScript and GRD actions before the pause. The PDF command also requested a nonexistent wrapper manifest. Rerun the PDF shared manifest directly and use the generated CSS and HTML wrapper targets from `ninja -t targets all` for the `cr_elements` survey. The new `webui-shared-resources` C++ regression was interrupted during compilation. The unfinished `cr_elements` inference candidate is under `build/port-tests/webengine-filc-cr-elements-types`. It still needs a compilation and survey, including a guard before reading an optional type annotation. Build and preparation logs are in `build/port-tests/webengine-filc-webui-shared-extensions/autoaccessors`.

The Crashpad context probe compiled against Fil-C's `getcontext()`. The call returned success and left the instruction pointer, stack pointer, and flags zero. Fil-C patch `0021` lets a diagnostic read the native DWARF canonical frame address with `__builtin_dwarf_cfa()`. A compiler relinked in isolation passed the C regression at `-O0` and `-O2`, including address-only capability checks. The complete register snapshot still needs a capture path. Logs are in `build/port-tests/webengine-filc-crashpad-context-probe` and `build/port-tests/filc-native-cfa-0021`. [Compiler patch](../patches/filc/0021-expose-native-cfa-as-a-diagnostic-address.patch) · [C regression](../tests/filc/native-cfa.c)

The signal-context probe ran the same `SIGUSR1` handler under Fil-C and native Clang. The Fil-C `SA_SIGINFO` callback received a null context. The native callback exposed the interrupted PC, stack pointer, and flags. Fil-C queues the signal information for delivery at a safe point, so this API cannot supply Crashpad's interrupted register state. The probe is in `build/port-tests/webengine-filc-crashpad-context-probe`.

Fil-C patch `0023` copies the Linux x86-64 general registers before deferral and gives the callback a Fil-C allocation containing those scalar values. An isolated runtime rebuild passed immediate and asynchronous signal capture 20 times each at `-O0` and `-O2`. It leaves the floating-point and kernel-context pointers unset. Crashpad's direct capture entrypoint and synchronous seccomp traps still require integration. The installed Fil-C runtime is unchanged. Logs are in `build/port-tests/filc-signal-context-snapshot`. [Runtime patch](../patches/filc/0023-capture-numeric-registers-for-linux-signal-handlers.patch) · [C regression](../tests/filc/native-signal-context.c)

The stock Fil-C compiler also trapped when reading the x86-64 flags needed by Crashpad. An isolated compiler with patch `0022` reads the architectural flags as a scalar and passes the RFLAGS and CFA C fixtures at `-O0` and `-O2`. The control that writes flags still traps at both optimization levels. Logs are in `build/port-tests/filc-native-rflags-0022`. [RFLAGS compiler patch](../patches/filc/0022-permit-reading-native-x86-flags.patch) · [C regression](../tests/filc/native-rflags.c)

The isolated QML allocator probe confirmed that stock Fil-C accepts read/write pages and rejects both `mmap(PROT_EXEC)` and `mprotect(PROT_EXEC)` with `EINVAL`. The same C probe passed both execute-permission calls under the native host compiler. The current QV4 JIT uses executable mappings, so it needs a code-generation path compatible with Fil-C's runtime. Logs are in `build/port-tests/qt-qml-native-jit-exec-pages`.

In a separate probe, Fil-C loaded a shared library built with `fil++` and invoked a typed entrypoint with pointer and scalar arguments. The result is in `build/port-tests/qt-qml-native-jit-exec-pages/filc-dynamic-code-unit.log`. QV4 integration and JIT verification are pending.

## QDoc

The QDoc fixture passed declaration lookup and in-class initializer parsing after the Clang patches for the declaration-access pair and parser result were linked. LLVM now registers its temporary-file handlers through Fil-C's supported signal API. The focused test confirms that temporary file creation succeeds and that SIGTERM removes the file.

The typed lazy initializer and serialized name keys let the fixture pass AST serialization and enter function documentation. The qualified type regression checks plain and extended qualifiers. Qt Tools uses LLVM's patched headers before the original LLVM source headers so that its inline code matches libclang. QDoc keeps the original node pointers that its markup links reference. The installed QDoc regression passed the Clang and LLVM checks, rendered the hidden friend in WebXML, and generated its HTML link. Logs are in `build/port-tests/qdoc-filc-clang/qual-type` and `build/port-tests/qdoc-filc-clang/node-links/clang-header-patch-order`.

## Build storage

The 26 completed WebEngine preparation trees were removed after preserving 339 logs. `prepare-webengine --check` uses `build/.qtwebengine-prepare` and clears the extracted source on exit. Redirect output to a log outside that directory. Fresh preparation through patch `0525` passed and cleared the shared scratch directory. No `build/port-tests/*/clean-prepare/` directories remained at the pause.
