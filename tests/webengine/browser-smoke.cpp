#include <QApplication>
#include <QByteArray>
#include <QDebug>
#include <QTemporaryDir>
#include <QTimer>
#include <QUrl>

#if defined(QT_FILC_TEST_WEBVIEW)
#include <QtWebView/qtwebviewfunctions.h>
#include <QtWebView/qwebview.h>
#else
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtWebEngineCore/QWebEnginePage>
#include <QtWebEngineCore/QWebEngineProfile>
#include <QtWebEngineQuick/qtwebenginequickglobal.h>
#include <QtWebEngineWidgets/QWebEngineView>

#include <memory>
#endif

namespace {

const QString title = QStringLiteral("Qt browser smoke test");
const QString body = QStringLiteral("Qt rendered this document");
const QString document = QStringLiteral("<title>") + title + QStringLiteral("</title><p>") +
        body + QStringLiteral("</p>");

QUrl documentUrl()
{
    return QUrl::fromEncoded("data:text/html;charset=utf-8," + QUrl::toPercentEncoding(document));
}

int waitForTitle(QApplication &application, QObject &view)
{
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, &application, [&] {
        if (!view.property("loading").toBool() && view.property("title").toString() == title)
            application.quit();
    });
    poll.start(25);
    return application.exec();
}

#if defined(QT_FILC_TEST_WEBVIEW)
int testWebView(QApplication &application)
{
    QWebView view;
    view.resize(240, 160);
    view.show();
    view.setUrl(documentUrl());
    return waitForTitle(application, view);
}
#else
int testWidgets(QApplication &application)
{
    QWebEngineProfile profile;
    QWebEngineView view;
    auto *page = new QWebEnginePage(&profile, &view);
    view.setPage(page);
    view.resize(240, 160);
    view.show();
    QObject::connect(page, &QWebEnginePage::loadFinished, &application, [&](bool ok) {
        if (!ok) {
            qCritical() << "The browser failed to load the smoke document";
            application.exit(1);
            return;
        }
        page->toPlainText([&](const QString &text) {
            application.exit(text.trimmed() == body && page->title() == title ? 0 : 1);
        });
    });
    page->setHtml(document);
    return application.exec();
}

int testQuick(QApplication &application)
{
    QQmlEngine engine;
    QQmlComponent component(&engine);
    QQuickWindow window;
    component.loadFromModule("QtWebEngine", "WebEngineView");
    std::unique_ptr<QObject> view(component.create());
    auto *item = qobject_cast<QQuickItem *>(view.get());
    if (!item) {
        qCritical().noquote() << component.errorString();
        return 1;
    }
    window.resize(240, 160);
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    if (!item->setProperty("url", documentUrl()))
        return 1;
    return waitForTitle(application, *item);
}
#endif

}

int main(int argc, char **argv)
{
    const QByteArray mode = argc == 2 ? QByteArray(argv[1]) : QByteArray();
#if defined(QT_FILC_TEST_WEBVIEW)
    if (mode != "webview")
        return 2;
    QtWebView::initialize();
#else
    if (mode != "widgets" && mode != "quick")
        return 2;
    if (mode == "quick")
        QtWebEngineQuick::initialize();
#endif
    QTemporaryDir data;
    if (!data.isValid())
        return 2;
    qputenv("XDG_CACHE_HOME", data.filePath("cache").toUtf8());
    qputenv("XDG_DATA_HOME", data.filePath("data").toUtf8());
    QApplication application(argc, argv);
    application.setQuitOnLastWindowClosed(false);
    QTimer::singleShot(20000, &application, [&] {
        qCritical() << "Timed out waiting for the browser to render a document";
        application.exit(1);
    });
#if defined(QT_FILC_TEST_WEBVIEW)
    const int status = testWebView(application);
#else
    const int status = mode == "quick" ? testQuick(application) : testWidgets(application);
#endif
    if (status == 0)
        qInfo() << "Browser rendering passed" << mode;
    return status;
}
