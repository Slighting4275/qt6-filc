#include "renderer-sandbox-check.h"

#include <QApplication>
#include <QTimer>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineView>
#include <cstdio>

static const char kHtml[] = R"HTML(<!doctype html>
<html><body>
<script>
window.__wasm = (function() {
  try {
    // 1. (module (func (export "add") (param i32 i32) (result i32) (i32.add (local.get 0) (local.get 1))))
    var addBytes = new Uint8Array([
      0x00,0x61,0x73,0x6d, 0x01,0x00,0x00,0x00,
      0x01,0x07,0x01,0x60,0x02,0x7f,0x7f,0x01,0x7f,
      0x03,0x02,0x01,0x00,
      0x07,0x07,0x01,0x03,0x61,0x64,0x64,0x00,0x00,
      0x0a,0x09,0x01,0x07,0x00,0x20,0x00,0x20,0x01,0x6a,0x0b
    ]);
    var addMod = new WebAssembly.Module(addBytes);
    var addInst = new WebAssembly.Instance(addMod);
    var sum = addInst.exports.add(20, 22);
    if (sum !== 42) return 'BAD_ADD|' + sum;

    // 2. Linear memory store + JS Uint32Array readback + Wasm->JS import callback:
    // (module
    //   (import "env" "mul" (func $mul (param i32 i32) (result i32)))
    //   (memory (export "mem") 1)
    //   (func (export "run") (param i32 i32) (result i32)
    //     (i32.store (i32.const 16) (call $mul (local.get 0) (local.get 1)))
    //     (i32.load (i32.const 16))))
    var memBytes = new Uint8Array([
      0x00,0x61,0x73,0x6d, 0x01,0x00,0x00,0x00,
      0x01,0x07,0x01,0x60,0x02,0x7f,0x7f,0x01,0x7f,
      0x02,0x0b,0x01,0x03,0x65,0x6e,0x76,0x03,0x6d,0x75,0x6c,0x00,0x00,
      0x03,0x02,0x01,0x00,
      0x05,0x03,0x01,0x00,0x01,
      0x07,0x0d,0x02,0x03,0x6d,0x65,0x6d,0x02,0x00,0x03,0x72,0x75,0x6e,0x00,0x01,
      0x0a,0x14,0x01,0x12,0x00,
        0x41,0x10, 0x20,0x00, 0x20,0x01, 0x10,0x00, 0x36,0x02,0x00,
        0x41,0x10, 0x28,0x02,0x00, 0x0b
    ]);
    var memInst = new WebAssembly.Instance(new WebAssembly.Module(memBytes), {
      env: { mul: function(a, b) { return a * b + 1; } }
    });
    var prod = memInst.exports.run(6, 7);
    var view = new Uint32Array(memInst.exports.mem.buffer);
    if (prod !== 43 || view[4] !== 43) return 'BAD_MEM|' + prod + '|' + view[4];

    return 'OK|add=' + sum + '|wasm2js_mem=' + prod + '|view=' + view[4];
  } catch (e) {
    return 'ERR|' + String(e);
  }
})();
</script></body></html>)HTML";

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QWebEngineProfile profile;
  QWebEngineView view;
  auto* page = new QWebEnginePage(&profile, &view);
  view.setPage(page);
  view.resize(240, 160);
  view.show();
  QTimer::singleShot(25000, &app, [&] {
    std::fprintf(stderr, "[wasm-smoke] TIMEOUT\n");
    app.exit(2);
  });
  QObject::connect(page, &QWebEnginePage::loadFinished, &app, [&](bool ok) {
    if (!ok) {
      std::fprintf(stderr, "[wasm-smoke] loadFinished=false\n");
      app.exit(3);
      return;
    }
    page->runJavaScript("window.__wasm", [&](const QVariant& v) {
      std::string s = v.toString().toStdString();
      std::fprintf(stderr, "[wasm-smoke] result: %s\n", s.c_str());
      if (s.rfind("OK|", 0) != 0) {
        app.exit(4);
        return;
      }
      const bool sandboxed =
          webengine_smoke::CheckRendererSandbox("wasm-smoke", page->renderProcessPid());
      app.exit(sandboxed ? 0 : 5);
    });
  });
  page->setHtml(QString::fromUtf8(kHtml));
  return app.exec();
}
