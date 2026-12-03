# Changelog

Changes to the Qt 6.12.1 port for Fil-C on x86-64 Linux. Dates identify development checkpoints from the repository history. The [module status](docs/qt-module-status.md) records the scope and evidence of each runtime check.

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

The following index covers all 194 commits from the initial import through `bd5f245`, ordered by author date and repository history within each date.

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

</details>
