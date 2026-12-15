// Qt WebEngine page smoke test for the Fil-C build.
//
// Loads pages from a custom scheme served by this process, so the test needs
// no network. Three stages:
//   1. page1.html: DOM, events, timers, microtasks, async functions, fetch
//      (JSON, text and a failing request) and builtins that once failed under
//      Fil-C (spread calls, apply, Reflect, sort, typed arrays, TypeErrors).
//   2. A JavaScript-initiated navigation to page2.html: a fresh global,
//      DOMContentLoaded, history and sessionStorage carried across.
//   3. history.back() to page1.html.
// Each page records results in window.__smoke and sets done when its
// asynchronous checks finish. The test polls that object and compares every
// key with the expected value. Exit code 0 means every check passed.

#include <QApplication>
#include <QBuffer>
#include <QTimer>
#include <QVariantMap>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineUrlRequestJob>
#include <QWebEngineUrlScheme>
#include <QWebEngineUrlSchemeHandler>

#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <string>
#include <string_view>

namespace {

const char kScheme[] = "filc-smoke";

const char kPage1[] = R"HTML(<!doctype html>
<html><head><title>Page 1</title></head><body>
<div id="root"><button id="btn">Go</button><ul id="list"></ul></div>
<script>
(function () {
  var r = window.__smoke = {};
  window.__page1Marker = 'p1';
  var pending = 0;
  function start() { pending++; }
  function done() { if (--pending === 0) r.done = true; }
  function check(name, fn) {
    try { r[name] = String(fn()); } catch (e) { r[name] = 'ERR ' + e; }
  }

  var visits = Number(sessionStorage.getItem('visits') || 0) + 1;
  sessionStorage.setItem('visits', String(visits));
  r.visits = String(visits);
  r.page = 'page1';

  check('spread', function () { return Math.max(...[4, 11, 6]); });
  check('apply', function () {
    return (function () { return Math.max.apply(null, arguments); })(3, 9, 4);
  });
  check('reflect', function () { return Reflect.apply(Math.min, null, [5, 2, 8]); });
  check('construct', function () {
    class P { constructor(a, b) { this.s = a + b; } }
    return Reflect.construct(P, [4, 5]).s;
  });
  check('sort', function () { return ['pear', 'apple', 'fig'].sort().join(','); });
  check('sortNum', function () {
    return [10, 1, 5].sort(function (a, b) { return a - b; }).join(',');
  });
  check('typed', function () { return Array.from(new Int32Array([3, 1, 2]).sort()).join(','); });
  check('classCall', function () {
    class K {}
    try { K(); return 'no throw'; } catch (e) { return e.constructor.name; }
  });
  check('notFunction', function () {
    try { undefined(); return 'no throw'; } catch (e) { return e.constructor.name; }
  });

  check('dom', function () {
    var ul = document.getElementById('list');
    for (var i = 0; i < 3; i++) {
      var li = document.createElement('li');
      li.textContent = 'item' + i;
      li.className = 'it';
      ul.appendChild(li);
    }
    return document.querySelectorAll('#list .it').length + ':' + ul.lastChild.textContent;
  });
  check('innerHTML', function () {
    var d = document.createElement('div');
    d.innerHTML = '<p class="a">x</p><p class="a">y</p>';
    return d.querySelectorAll('p.a').length + ':' + d.textContent;
  });

  check('click', function () {
    var log = [];
    var b = document.getElementById('btn');
    document.getElementById('root').addEventListener('click', function (e) {
      log.push('root:' + e.target.id);
    });
    var h = function () { log.push('btn'); };
    b.addEventListener('click', h);
    b.click();
    b.removeEventListener('click', h);
    b.click();
    return log.join(',');
  });
  check('customEvent', function () {
    var got;
    document.addEventListener('smoke', function (e) { got = e.detail.n; });
    document.dispatchEvent(new CustomEvent('smoke', { detail: { n: 7 } }));
    return got;
  });

  start();
  (function () {
    var order = [];
    setTimeout(function () { order.push('timeout'); r.order = order.join(','); done(); }, 0);
    Promise.resolve().then(function () { order.push('micro'); });
    queueMicrotask(function () { order.push('queueMicrotask'); });
    order.push('sync');
  })();

  start();
  (function () {
    var n = 0;
    var id = setInterval(function () {
      if (++n === 3) { clearInterval(id); r.interval = String(n); done(); }
    }, 10);
  })();

  start();
  (function () {
    var t0 = Date.now();
    var cancelled = setTimeout(function () { r.clearTimeout = 'fired'; }, 5);
    clearTimeout(cancelled);
    setTimeout(function () {
      r.delay = (Date.now() - t0) >= 25 ? 'ok' : 'early';
      if (!r.clearTimeout) r.clearTimeout = 'ok';
      done();
    }, 30);
  })();

  start();
  (async function () {
    await null;
    var v = await new Promise(function (res) { setTimeout(function () { res(5); }, 1); });
    r.await = String(v * 2);
    done();
  })().catch(function (e) { r.await = 'ERR ' + e; done(); });

  start();
  fetch('data.json').then(function (res) {
    r.fetchStatus = res.status + ' ' + res.headers.get('content-type');
    return res.json();
  }).then(function (j) {
    r.fetchJson = j.name + ':' + j.values.reduce(function (a, b) { return a + b; }, 0);
    done();
  }, function (e) { r.fetchJson = 'ERR ' + e; done(); });

  start();
  fetch('data.txt').then(function (res) { return res.text(); }).then(function (t) {
    r.fetchText = t;
    done();
  }, function (e) { r.fetchText = 'ERR ' + e; done(); });

  start();
  fetch('missing.json').then(function (res) {
    r.fetchMissing = 'status ' + res.status;
    done();
  }, function (e) { r.fetchMissing = e.name; done(); });
})();
</script></body></html>
)HTML";

const char kPage2[] = R"HTML(<!doctype html>
<html><head><title>Page 2</title>
<script>
(function () {
  var r = window.__smoke = {};
  r.page = 'page2';
  r.page1Marker = String(window.__page1Marker);
  r.history = String(history.length);
  r.visits = String(sessionStorage.getItem('visits'));
  document.addEventListener('DOMContentLoaded', function () {
    r.domContentLoaded = document.getElementById('p2').textContent;
    r.done = true;
  });
})();
</script></head>
<body><p id="p2">second page</p></body></html>
)HTML";

const char kDataJson[] = R"({"name":"smoke","values":[1,2,3]})";
const char kDataText[] = "hello fil-c";

class SchemeHandler : public QWebEngineUrlSchemeHandler {
 public:
  void requestStarted(QWebEngineUrlRequestJob* job) override {
    const QString path = job->requestUrl().path();
    std::fprintf(stderr, "[page-smoke] request %s\n", path.toUtf8().constData());
    QByteArray body;
    QByteArray mime;
    if (path == "/page1.html") {
      body = kPage1;
      mime = "text/html";
    } else if (path == "/page2.html") {
      body = kPage2;
      mime = "text/html";
    } else if (path == "/data.json") {
      body = kDataJson;
      mime = "application/json";
    } else if (path == "/data.txt") {
      body = kDataText;
      mime = "text/plain";
    } else {
      job->fail(QWebEngineUrlRequestJob::UrlNotFound);
      return;
    }
    auto* buffer = new QBuffer(job);
    buffer->setData(body);
    buffer->open(QIODevice::ReadOnly);
    job->reply(mime, buffer);
  }
};

class Page : public QWebEnginePage {
 public:
  using QWebEnginePage::QWebEnginePage;

 protected:
  void javaScriptConsoleMessage(JavaScriptConsoleMessageLevel level,
                                const QString& message, int line,
                                const QString& source) override {
    std::fprintf(stderr, "[page-smoke] console(%d) %s:%d: %s\n",
                 static_cast<int>(level), source.toUtf8().constData(), line,
                 message.toUtf8().constData());
  }
};

using Expected = std::map<std::string, std::string>;

const Expected kStage1 = {
    {"page", "page1"},
    {"visits", "1"},
    {"spread", "11"},
    {"apply", "9"},
    {"reflect", "2"},
    {"construct", "9"},
    {"sort", "apple,fig,pear"},
    {"sortNum", "1,5,10"},
    {"typed", "1,2,3"},
    {"classCall", "TypeError"},
    {"notFunction", "TypeError"},
    {"dom", "3:item2"},
    {"innerHTML", "2:xy"},
    {"click", "btn,root:btn,root:btn"},
    {"customEvent", "7"},
    {"order", "sync,micro,queueMicrotask,timeout"},
    {"interval", "3"},
    {"delay", "ok"},
    {"clearTimeout", "ok"},
    {"await", "10"},
    {"fetchStatus", "200 application/json"},
    {"fetchJson", "smoke:6"},
    {"fetchText", "hello fil-c"},
    // Qt WebEngine answers a custom-scheme UrlNotFound failure with an
    // HTTP 404 response (custom_url_loader_factory.cpp), not a network error.
    {"fetchMissing", "status 404"},
    {"done", "true"},
};

const Expected kStage2 = {
    {"page", "page2"},
    {"page1Marker", "undefined"},
    {"history", "2"},
    {"visits", "1"},
    {"domContentLoaded", "second page"},
    {"done", "true"},
};

const Expected kStage3 = {
    {"page", "page1"},
    {"done", "true"},
};

// Compares the page's results with the expected values. Prints every key.
bool Compare(const char* stage, const QVariantMap& got, const Expected& want) {
  bool ok = true;
  for (const auto& [key, value] : want) {
    const QVariant v = got.value(QString::fromStdString(key));
    const std::string actual =
        v.isValid() ? v.toString().toStdString() : std::string("<missing>");
    const bool match = actual == value;
    ok = ok && match;
    std::fprintf(stderr, "[page-smoke] %s %-16s %s%s%s\n", stage, key.c_str(),
                 match ? "ok   " : "FAIL ", actual.c_str(),
                 match ? "" : (" (want " + value + ")").c_str());
  }
  return ok;
}

struct SandboxStatus {
  int no_new_privs = -1;
  int seccomp = -1;
  int seccomp_filters = -1;
  int pid_namespace_levels = 0;
};

SandboxStatus ReadSandboxStatus(const std::string& process) {
  std::ifstream status("/proc/" + process + "/status");
  SandboxStatus result;
  std::string line;
  while (std::getline(status, line)) {
    std::istringstream fields(line);
    std::string key;
    fields >> key;
    if (key == "NoNewPrivs:") {
      fields >> result.no_new_privs;
    } else if (key == "Seccomp:") {
      fields >> result.seccomp;
    } else if (key == "Seccomp_filters:") {
      fields >> result.seccomp_filters;
    } else if (key == "NSpid:") {
      int pid;
      while (fields >> pid) ++result.pid_namespace_levels;
    }
  }
  return result;
}

bool CheckRendererSandbox(qint64 renderer_pid) {
  if (renderer_pid <= 0) {
    std::fprintf(stderr, "[page-smoke] renderer sandbox FAIL missing renderer PID\n");
    return false;
  }
  const SandboxStatus browser = ReadSandboxStatus("self");
  const SandboxStatus renderer = ReadSandboxStatus(std::to_string(renderer_pid));
  constexpr int kSeccompFilterMode = 2;
  const bool isolated = browser.seccomp_filters >= 0 &&
                        browser.pid_namespace_levels > 0 &&
                        renderer.pid_namespace_levels > browser.pid_namespace_levels &&
                        renderer.no_new_privs == 1 &&
                        renderer.seccomp == kSeccompFilterMode &&
                        renderer.seccomp_filters > browser.seccomp_filters;
  std::fprintf(stderr,
               "[page-smoke] renderer sandbox %s PID=%lld NSpid=%d/%d "
               "NoNewPrivs=%d Seccomp=%d filters=%d/%d\n",
               isolated ? "PASS" : "FAIL", static_cast<long long>(renderer_pid),
               renderer.pid_namespace_levels, browser.pid_namespace_levels,
               renderer.no_new_privs, renderer.seccomp, renderer.seccomp_filters,
               browser.seccomp_filters);
  return isolated;
}

}  // namespace

int main(int argc, char** argv) {
  const bool require_sandbox =
      argc > 1 && std::string_view(argv[1]) == "--require-sandbox";
  QWebEngineUrlScheme scheme(kScheme);
  scheme.setSyntax(QWebEngineUrlScheme::Syntax::Host);
  scheme.setFlags(QWebEngineUrlScheme::SecureScheme |
                  QWebEngineUrlScheme::CorsEnabled |
                  QWebEngineUrlScheme::FetchApiAllowed);
  QWebEngineUrlScheme::registerScheme(scheme);

  QApplication app(argc, argv);
  QWebEngineProfile profile;
  SchemeHandler handler;
  profile.installUrlSchemeHandler(kScheme, &handler);
  Page page(&profile);

  int stage = 1;
  int failures = 0;
  std::function<void()> poll;
  std::function<void()> next_stage;

  QObject::connect(&page, &QWebEnginePage::renderProcessTerminated,
                   [&](QWebEnginePage::RenderProcessTerminationStatus status,
                       int code) {
                     std::fprintf(stderr,
                                  "[page-smoke] renderer terminated status=%d "
                                  "code=%d\n",
                                  static_cast<int>(status), code);
                     app.exit(5);
                   });

  QObject::connect(&page, &QWebEnginePage::loadFinished, [&](bool ok) {
    std::fprintf(stderr, "[page-smoke] stage %d loadFinished ok=%d url=%s\n",
                 stage, ok ? 1 : 0,
                 page.url().toString().toUtf8().constData());
    if (!ok) {
      app.exit(2);
      return;
    }
    if (require_sandbox && !CheckRendererSandbox(page.renderProcessPid())) {
      app.exit(6);
      return;
    }
    poll();
  });

  poll = [&]() {
    page.runJavaScript(
        QStringLiteral("window.__smoke ? Object.assign({}, window.__smoke) : null"),
        [&](const QVariant& result) {
          const QVariantMap map = result.toMap();
          if (map.value("done").toString() != "true") {
            QTimer::singleShot(100, &app, [&]() { poll(); });
            return;
          }
          const char* name = stage == 1 ? "stage1" : stage == 2 ? "stage2" : "stage3";
          const Expected& want = stage == 1 ? kStage1 : stage == 2 ? kStage2 : kStage3;
          if (!Compare(name, map, want)) ++failures;
          next_stage();
        });
  };

  next_stage = [&]() {
    ++stage;
    if (stage == 2) {
      page.runJavaScript(QStringLiteral("location.href = 'page2.html'"));
    } else if (stage == 3) {
      page.runJavaScript(QStringLiteral("history.back()"));
    } else {
      std::fprintf(stderr, "[page-smoke] %s\n",
                   failures == 0 ? "PASS" : "FAIL");
      app.exit(failures == 0 ? 0 : 3);
    }
  };

  QTimer::singleShot(60000, &app, [&]() {
    std::fprintf(stderr, "[page-smoke] TIMEOUT in stage %d\n", stage);
    app.exit(4);
  });

  page.load(QUrl(QStringLiteral("filc-smoke://app/page1.html")));
  return app.exec();
}
