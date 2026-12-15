#include <QApplication>
#include <QTimer>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineView>
#include <cstdio>

static const char kHtml[] = R"HTML(<!doctype html>
<html><body>
<canvas id="c" width="64" height="64"></canvas>
<script>
window.__gpu = (function() {
  var c = document.getElementById('c');
  var gl = c.getContext('webgl2') || c.getContext('webgl');
  if (!gl) return 'NO_WEBGL';
  gl.clearColor(0.25, 0.5, 0.75, 1.0);
  gl.clear(gl.COLOR_BUFFER_BIT);
  var px = new Uint8Array(1024);
  gl.readPixels(32, 32, 1, 1, gl.RGBA, gl.UNSIGNED_BYTE, px);
  var ok = Math.abs(px[0] - 64) <= 1 && Math.abs(px[1] - 128) <= 1 &&
           Math.abs(px[2] - 191) <= 1 && px[3] === 255;
  var dbg = gl.getExtension('WEBGL_debug_renderer_info');
  var vendor = dbg ? gl.getParameter(dbg.UNMASKED_VENDOR_WEBGL) : gl.getParameter(gl.VENDOR);
  var renderer = dbg ? gl.getParameter(dbg.UNMASKED_RENDERER_WEBGL) : gl.getParameter(gl.RENDERER);
  var ver = gl.getParameter(gl.VERSION);
  return (ok ? 'OK|' : 'BAD_PIXEL|') + ver + '|' + vendor + '|' + renderer + '|rgba=' + px[0] + ',' + px[1] + ',' + px[2] + ',' + px[3];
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
    std::fprintf(stderr, "[webgl-smoke] TIMEOUT\n");
    app.exit(2);
  });
  QObject::connect(page, &QWebEnginePage::loadFinished, &app, [&](bool ok) {
    if (!ok) {
      std::fprintf(stderr, "[webgl-smoke] loadFinished=false\n");
      app.exit(3);
      return;
    }
    page->runJavaScript("window.__gpu", [&](const QVariant& v) {
      std::string s = v.toString().toStdString();
      std::fprintf(stderr, "[webgl-smoke] result: %s\n", s.c_str());
      app.exit(s.rfind("OK|", 0) == 0 ? 0 : 4);
    });
  });
  page->setHtml(QString::fromUtf8(kHtml));
  return app.exec();
}
