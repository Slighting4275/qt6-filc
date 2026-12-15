// Qt WebEngine HTTPS smoke test for the Fil-C build.
//
// Loads public HTTPS sites, so it needs network access. It exercises the TLS
// stack, certificate verification, HTTP/2, compressed responses, fetch and
// WebCrypto. Each site is loaded in turn in an off-the-record profile:
//   - Sites that must load: the page's checks run as an async script that
//     stores its result string in window.__https. The test polls for it and
//     compares it with the expected value.
//   - Sites with a bad certificate: the load must fail and certificateError
//     must report the expected error type.
// Exit code 0 means every site passed; 3 means a check failed; 5 means a
// renderer died.

#include <QApplication>
#include <QTimer>
#include <QWebEngineCertificateError>
#include <QWebEnginePage>
#include <QWebEngineProfile>

#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace {

struct Site {
  const char* name;
  const char* url;
  // Body of an async function that returns the result string. Empty for a
  // site whose certificate must be rejected.
  const char* script;
  // Expected result, or the expected certificate error type name.
  const char* want;
  bool expect_certificate_error;
};

// Checks that need the page's own origin run after loadFinished.
const std::vector<Site> kSites = {
    // badssl.com exists for TLS client testing.
    {"badssl-sha256", "https://sha256.badssl.com/",
     R"JS(
       const digest = await crypto.subtle.digest(
           'SHA-256', new TextEncoder().encode('abc'));
       const hex = Array.from(new Uint8Array(digest))
           .map(b => b.toString(16).padStart(2, '0')).join('');
       return [location.protocol, document.title, hex.slice(0, 16)].join('|');
     )JS",
     "https:|sha256.badssl.com|ba7816bf8f01cfea", false},
    {"kernel", "https://www.kernel.org/",
     R"JS(
       const res = await fetch('/releases.json');
       const json = await res.json();
       const stable = json.latest_stable && /^\d+\.\d+/.test(json.latest_stable.version);
       return [res.status, stable ? 'stable' : 'none',
               document.title.includes('Linux Kernel'),
               document.querySelectorAll('a').length > 10].join('|');
     )JS",
     "200|stable|true|true", false},
    {"wikipedia", "https://en.wikipedia.org/wiki/Linux",
     R"JS(
       const res = await fetch('/api/rest_v1/page/summary/Linux');
       const json = await res.json();
       return [document.title.includes('Linux'),
               document.querySelectorAll('#mw-content-text p').length > 5,
               res.status, json.title].join('|');
     )JS",
     "true|true|200|Linux", false},
    {"badssl-expired", "https://expired.badssl.com/", "", "CertificateDateInvalid",
     true},
    {"badssl-wrong-host", "https://wrong.host.badssl.com/", "",
     "CertificateCommonNameInvalid", true},
    {"badssl-self-signed", "https://self-signed.badssl.com/", "",
     "CertificateAuthorityInvalid", true},
};

const char* CertificateErrorName(QWebEngineCertificateError::Type type) {
  switch (type) {
    case QWebEngineCertificateError::CertificateCommonNameInvalid:
      return "CertificateCommonNameInvalid";
    case QWebEngineCertificateError::CertificateDateInvalid:
      return "CertificateDateInvalid";
    case QWebEngineCertificateError::CertificateAuthorityInvalid:
      return "CertificateAuthorityInvalid";
    default:
      return "other";
  }
}

class Page : public QWebEnginePage {
 public:
  using QWebEnginePage::QWebEnginePage;

 protected:
  void javaScriptConsoleMessage(JavaScriptConsoleMessageLevel level,
                                const QString& message, int line,
                                const QString& source) override {
    // Real sites log a lot; keep only errors.
    if (level != ErrorMessageLevel) return;
    std::fprintf(stderr, "[https-smoke] console error %s:%d: %s\n",
                 source.toUtf8().constData(), line,
                 message.toUtf8().constData());
  }
};

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QWebEngineProfile profile;  // Off the record: nothing is written to disk.

  size_t index = 0;
  int failures = 0;
  int polls = 0;
  std::string certificate_error;
  std::function<void()> start_site;
  std::function<void()> poll;
  QTimer site_timer;
  site_timer.setSingleShot(true);
  // Declared last so it is destroyed first: ~QWebEnginePage runs pending
  // runJavaScript callbacks, which use the state above.
  Page page(&profile);

  auto finish_site = [&](bool ok, const std::string& detail) {
    site_timer.stop();
    const Site& site = kSites[index];
    if (!ok) ++failures;
    std::fprintf(stderr, "[https-smoke] %-20s %s %s\n", site.name,
                 ok ? "ok  " : "FAIL", detail.c_str());
    ++index;
    // Leave the page before the next load so its scripts stop.
    QTimer::singleShot(0, &app, [&]() { start_site(); });
  };

  start_site = [&]() {
    if (index == kSites.size()) {
      std::fprintf(stderr, "[https-smoke] %s (%d of %zu sites failed)\n",
                   failures == 0 ? "PASS" : "FAIL", failures, kSites.size());
      app.exit(failures == 0 ? 0 : 3);
      return;
    }
    certificate_error.clear();
    polls = 0;
    site_timer.start(120000);
    page.load(QUrl(QString::fromUtf8(kSites[index].url)));
  };

  QObject::connect(&site_timer, &QTimer::timeout, [&]() {
    finish_site(false, "timed out after 120 s");
  });

  QObject::connect(&page, &QWebEnginePage::certificateError,
                   [&](const QWebEngineCertificateError& error) {
                     certificate_error = CertificateErrorName(error.type());
                     std::fprintf(stderr, "[https-smoke] certificate error %s: %s\n",
                                  certificate_error.c_str(),
                                  error.description().toUtf8().constData());
                     // Not accepted, so the load fails.
                   });

  QObject::connect(&page, &QWebEnginePage::renderProcessTerminated,
                   [&](QWebEnginePage::RenderProcessTerminationStatus status,
                       int code) {
                     std::fprintf(stderr,
                                  "[https-smoke] renderer terminated status=%d "
                                  "code=%d at %s\n",
                                  static_cast<int>(status), code,
                                  index < kSites.size() ? kSites[index].name : "end");
                     app.exit(5);
                   });

  QObject::connect(&page, &QWebEnginePage::loadFinished, [&](bool ok) {
    if (index >= kSites.size() || !site_timer.isActive()) return;
    const Site& site = kSites[index];
    if (site.expect_certificate_error) {
      const bool passed = !ok && certificate_error == site.want;
      finish_site(passed, "load " + std::string(ok ? "succeeded" : "failed") +
                              ", certificate error " +
                              (certificate_error.empty() ? "<none>" : certificate_error) +
                              (passed ? "" : " (want " + std::string(site.want) + ")"));
      return;
    }
    if (!ok) {
      finish_site(false, "load failed" +
                             (certificate_error.empty()
                                  ? std::string()
                                  : ", certificate error " + certificate_error));
      return;
    }
    const QString script =
        QStringLiteral("window.__https = undefined; (async () => {") +
        QString::fromUtf8(site.script) +
        QStringLiteral("})().then(v => { window.__https = String(v); },"
                       " e => { window.__https = 'ERR ' + e; });");
    page.runJavaScript(script);
    poll();
  });

  poll = [&]() {
    const size_t polled = index;
    page.runJavaScript(QStringLiteral("window.__https"), [&, polled](const QVariant& v) {
      if (polled != index || !site_timer.isActive()) return;
      if (!v.isValid() || v.isNull()) {
        if (++polls > 600) {
          finish_site(false, "page checks never finished");
          return;
        }
        QTimer::singleShot(100, &app, [&]() { poll(); });
        return;
      }
      const Site& site = kSites[index];
      const std::string got = v.toString().toStdString();
      const bool passed = got == site.want;
      finish_site(passed, got + (passed ? "" : " (want " + std::string(site.want) + ")"));
    });
  };

  start_site();
  return app.exec();
}
