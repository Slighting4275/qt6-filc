# Qt to Fil-C checkpoint

The port was paused on 2026-12-02 with the WebEngine patch series through `0214`. The Linux inventory has smoke coverage for 41 of 43 runtime repositories. Qt WebEngine and Qt WebView still need end-to-end browser verification. QDoc C++ rendering and the native QML JIT are also open. [Qt module status](qt-module-status.md)

## WebEngine

The fresh-source patch replay passed through `0214`. The Core and PDF focused builds generated the eight DevTools packages and passed both resource inventory checks. The original emitter failed the private-field regression. The updated emitter passed the direct package replay, and the production regression was interrupted when the port was paused. Its first command on resumption is `build/qt-filc-test-next-0214 devtools-classes build/port-tests/webengine-filc-dawn-version/core`. The run logs and resource inventory stamps are under `build/port-tests/webengine-filc-next-devtools/after-legacy`.

Continue the Core build in `build/port-tests/webengine-filc-dawn-version/core` with one Ninja process. Use the existing `.codex-build.lock` while starting the build. The last full Core attempt is `build/port-tests/webengine-filc-next-devtools/full-core-0212.log`. The installed Qt PDF smoke test and libyuv JPEG round trip passed.

The native range C++ generation is verified in both profiles. Draft WebUI scalar struct generation is in `build/port-tests/webengine-filc-next-mojom-enums/webui-structs`. It still needs a field-name validation review, GN wiring, and a focused replay.

## QDoc

The `build-qdoc-clang` rebuild was stopped at action 2157 of 2162. It can resume in `build/port-tests/qdoc-filc-clang/objects`. The focused declaration-name and allocator tests passed. After libclang links, rebuild Qt Tools with the same Clang source overlay, rerun the reduced libclang parse, and run `build/qt-filc-handoff-next test-qdoc` with the staged Qt Tools installation. The rebuild log is `build/port-tests/qdoc-filc-clang/declaration-name/clang-rebuild-with-declaration-names.log`.

The local diagnostics experiment in `build/port-tests/qdoc-filc-clang/diagnostics` passed the reduced C-string, integer, and identifier-pointer test. Its patch remains a draft pending the actual QDoc fixture and the Clang-wide rebuild with the changed diagnostic argument representation.

## Build storage

The 26 completed WebEngine preparation trees were removed after preserving 339 logs. `prepare-webengine --check` uses `build/.qtwebengine-prepare` and clears it on exit. Redirect output to a log outside that directory. The shared scratch directory was empty and no `build/port-tests/*/clean-prepare/` directories remained at this checkpoint.
