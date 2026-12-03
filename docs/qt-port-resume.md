# Qt to Fil-C checkpoint

The port resumed on 2026-12-02 from the WebEngine checkpoint at patch `0214`. The Linux inventory has smoke coverage for 41 of 43 runtime repositories. Qt WebEngine and Qt WebView still need end-to-end browser verification. Installed QDoc passed its C++ documentation fixture against rebuilt libclang. The native QML JIT is open. [Qt module status](qt-module-status.md)

Work paused on 2026-12-03 with patches saved through `0389`. The latest full Core build was through `0386`. Patch `0387` passed both profiles' linked CSS bitset checks. Patch `0388` generated the initial-value declarations in both profiles, and compilation reached the missing `css_value_id_mappings_generated.h` header. Patch `0389` contains the C++ longhand and shorthand declaration generator, which still needs a build and regression run. The legacy generator still supplies their implementations.

## WebEngine

The resumed private-field regression passed. Both Core and PDF ran the text editor, trace network, and Recorder regressions and passed the resource inventory checks through patch `0223`. They produced matching scalar WebUI range bindings, trace and security JavaScript and declarations, and the Recorder classic script and source map. WebEngine logs are under `build/port-tests/webengine-filc-next-devtools/after-checkpoint`.

Run one Ninja process per profile in `build/port-tests/webengine-filc-dawn-version` and hold the profile's `.codex-build.lock`. The full Core attempt through patch `0386` is recorded in `build/port-tests/webengine-filc-system-cpu-and-network-0386/full-core.log`. Ninja reported 173 failed actions after running independent targets, down from 181 through patch `0381`. The remaining failures include 70 Mojo parser actions, 68 extension schema compiler actions, the Web IDL database, and four V8, Crashpad, and seccomp objects. The installed Qt PDF smoke test and libyuv JPEG round trip passed. The WebRTC video common object compiles through its normal Core target. Its log is in `build/port-tests/webengine-filc-webrtc/video-common`.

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

Core and PDF generated the CSS property instance declarations and linked the logical, exposed, and surrogate property bitsets. Both profiles generated 465 computed-style initial-value declarations and checked primitive defaults, enum defaults, field aliases, and runtime selection. The initial-value header still needs the generated CSS value ID mappings to compile. Logs are in `build/port-tests/webengine-filc-css-property-tables-0387` and `build/port-tests/webengine-filc-computed-style-initial-values-0388`.

The Crashpad context probe compiled against Fil-C's `getcontext()`. The call returned success and left the instruction pointer, stack pointer, and flags zero. Logs are in `build/port-tests/webengine-filc-crashpad-context-probe`.

## QDoc

The QDoc fixture passed declaration lookup and in-class initializer parsing after the Clang patches for the declaration-access pair and parser result were linked. LLVM now registers its temporary-file handlers through Fil-C's supported signal API. The focused test confirms that temporary file creation succeeds and that SIGTERM removes the file.

The typed lazy initializer and serialized name keys let the fixture pass AST serialization and enter function documentation. The qualified type regression checks plain and extended qualifiers. Qt Tools uses LLVM's patched headers before the original LLVM source headers so that its inline code matches libclang. QDoc keeps the original node pointers that its markup links reference. The installed QDoc regression passed the Clang and LLVM checks, rendered the hidden friend in WebXML, and generated its HTML link. Logs are in `build/port-tests/qdoc-filc-clang/qual-type` and `build/port-tests/qdoc-filc-clang/node-links/clang-header-patch-order`.

## Build storage

The 26 completed WebEngine preparation trees were removed after preserving 339 logs. `prepare-webengine --check` uses `build/.qtwebengine-prepare` and clears the extracted source on exit. Redirect output to a log outside that directory. Fresh preparation succeeded through patch `0387`, cleared the shared scratch directory, and left no `build/port-tests/*/clean-prepare/` directories.
