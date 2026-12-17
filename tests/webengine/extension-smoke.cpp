#include "renderer-sandbox-check.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QHostAddress>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QTimer>
#include <QWebEngineExtensionManager>
#include <QWebEnginePage>
#include <QWebEngineProfile>
#include <QWebEngineProfileBuilder>

#include <cstdio>
#include <memory>

namespace {

bool writeFixture(const QString& path, const QByteArray& data) {
  QFile file(path);
  return file.open(QIODevice::WriteOnly) && file.write(data) == data.size() && file.flush();
}

}  // namespace

int main(int argc, char** argv) {
  QApplication app(argc, argv);
  QTemporaryDir fixture;
  const QDir extensionDir(fixture.filePath("extension"));
  if (!fixture.isValid() || !QDir().mkpath(extensionDir.path()) ||
      !writeFixture(extensionDir.filePath("manifest.json"), R"({
    "manifest_version": 3,
    "name": "Fil-C content script smoke",
    "version": "1.0",
    "permissions": ["storage"],
    "content_scripts": [{
      "matches": ["http://127.0.0.1/*"],
      "js": ["content.js"],
      "run_at": "document_end"
    }]
  })") || !writeFixture(extensionDir.filePath("content.js"),
                       "document.body.dataset.extensionSmoke = 'injected';")) {
    std::fputs("[extension-smoke] fixture creation failed\n", stderr);
    return 1;
  }

  QTcpServer server;
  QObject::connect(&server, &QTcpServer::newConnection, &app, [&] {
    while (auto* socket = server.nextPendingConnection()) {
      QObject::connect(socket, &QTcpSocket::disconnected, socket, &QObject::deleteLater);
      QObject::connect(socket, &QTcpSocket::readyRead, socket, [socket] {
        if (!socket->peek(socket->bytesAvailable()).contains("\r\n\r\n"))
          return;
        socket->write("HTTP/1.1 200 OK\r\nContent-Type: text/html\r\nConnection: close\r\n\r\n"
                      "<!doctype html><title>Fil-C extension smoke</title><body>Fixture</body>");
        socket->disconnectFromHost();
      });
    }
  });
  if (!server.listen(QHostAddress::LocalHost)) {
    std::fprintf(stderr, "[extension-smoke] HTTP server failed: %s\n",
                 qPrintable(server.errorString()));
    return 1;
  }
  const QUrl url(QStringLiteral("http://127.0.0.1:%1/").arg(server.serverPort()));

  QWebEngineProfileBuilder builder;
  builder.setPersistentStoragePath(fixture.filePath("profile"));
  builder.setCachePath(fixture.filePath("cache"));
  const std::unique_ptr<QWebEngineProfile> profile(
      builder.createProfile(QStringLiteral("filc-extension-smoke")));
  auto* manager = profile ? profile->extensionManager() : nullptr;
  if (!manager) {
    std::fputs("[extension-smoke] extension manager unavailable\n", stderr);
    return 2;
  }
  QWebEngineExtensionInfo extension;
  int navigation = 0;
  QWebEnginePage page(profile.get());
  QObject::connect(manager, &QWebEngineExtensionManager::loadFinished, &app,
                   [&](const QWebEngineExtensionInfo& loaded) {
    if (!loaded.isLoaded() || loaded.isEnabled()) {
      std::fprintf(stderr, "[extension-smoke] expected a loaded, disabled extension: %s\n",
                   qPrintable(loaded.error()));
      app.exit(2);
      return;
    }
    extension = loaded;
    page.load(url);
  });
  QObject::connect(&page, &QWebEnginePage::renderProcessTerminated, &app,
                   [&](QWebEnginePage::RenderProcessTerminationStatus, int code) {
    std::fprintf(stderr, "[extension-smoke] renderer terminated with code %d\n", code);
    app.exit(3);
  });
  QObject::connect(&page, &QWebEnginePage::loadFinished, &app, [&](bool ok) {
    if (!ok) {
      std::fputs("[extension-smoke] page load failed\n", stderr);
      app.exit(3);
      return;
    }
    page.runJavaScript("document.body.dataset.extensionSmoke ?? ''", [&](const QVariant& value) {
      const auto marker = value.toString();
      const auto expected = navigation == 1 ? QStringLiteral("injected") : QString();
      if (!value.isValid() || marker != expected) {
        std::fprintf(stderr, "[extension-smoke] unexpected marker on navigation %d: '%s'\n",
                     navigation + 1, qPrintable(marker));
        app.exit(4);
        return;
      }
      if (++navigation == 3) {
        const bool sandboxed =
            webengine_smoke::CheckRendererSandbox("extension-smoke", page.renderProcessPid());
        if (sandboxed)
          std::fputs("[extension-smoke] content script passed the disabled, enabled and disabled checks\n",
                     stderr);
        app.exit(sandboxed ? 0 : 5);
        return;
      }
      const bool enable = navigation == 1;
      manager->setExtensionEnabled(extension, enable);
      if (extension.isEnabled() != enable) {
        std::fputs("[extension-smoke] extension state change failed\n", stderr);
        app.exit(2);
        return;
      }
      page.triggerAction(QWebEnginePage::Reload);
    });
  });
  QTimer::singleShot(30000, &app, [&] {
    std::fputs("[extension-smoke] timed out\n", stderr);
    app.exit(6);
  });
  QTimer::singleShot(0, &app, [&] { manager->loadExtension(extensionDir.path()); });
  return app.exec();
}
