#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QHostAddress>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWidget>
#include <QSysInfo>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTemporaryDir>
#include <QThread>

#include <memory>

namespace {

bool waitFor(const auto &condition)
{
    QElapsedTimer timer;
    timer.start();
    while (!condition() && timer.elapsed() < 5000) {
        QCoreApplication::processEvents();
        QThread::msleep(1);
    }
    return condition();
}

std::unique_ptr<QObject> createType(QQmlEngine &engine, QAnyStringView module, QAnyStringView type)
{
    QQmlComponent component(&engine);
    component.loadFromModule(module, type);
    auto result = std::unique_ptr<QObject>(component.create());
    if (!result)
        qCritical() << module << type << component.errors();
    return result;
}

bool checkQuickModules(QQmlEngine &engine, const QUrl &svg)
{
    auto layout = createType(engine, "QtQuick.Layouts", "RowLayout");
    auto shape = createType(engine, "QtQuick.Shapes", "Shape");
    auto vector = createType(engine, "QtQuick.VectorImage", "VectorImage");
    auto *layoutItem = qobject_cast<QQuickItem *>(layout.get());
    auto *shapeItem = qobject_cast<QQuickItem *>(shape.get());
    auto *vectorItem = qobject_cast<QQuickItem *>(vector.get());
    if (!layoutItem || !shapeItem || !vectorItem)
        return false;

    layoutItem->setWidth(160);
    layoutItem->setHeight(40);
    layoutItem->setProperty("spacing", 5);
    shapeItem->setParentItem(layoutItem);
    shapeItem->setImplicitWidth(30);
    shapeItem->setImplicitHeight(30);
    vectorItem->setParentItem(layoutItem);
    if (!vectorItem->setProperty("source", svg) || !waitFor([&] {
            return vectorItem->implicitWidth() > 0 && vectorItem->implicitHeight() > 0;
        })) {
        return false;
    }

    QQuickWidget widget(&engine, nullptr);
    widget.loadFromModule("QtQuick.Controls", "Button");
    widget.resize(160, 48);
    widget.show();
    if (!waitFor([&] { return widget.status() == QQuickWidget::Ready; })) {
        qCritical() << widget.errors();
        return false;
    }
    auto *button = widget.rootObject();
    return button && button->setProperty("text", "Fil-C") &&
           button->property("text").toString() == QStringLiteral("Fil-C") &&
           !widget.grabFramebuffer().isNull();
}

bool checkFolderAndCore(QQmlEngine &engine)
{
    QTemporaryDir directory;
    if (!directory.isValid())
        return false;
    QFile match(directory.filePath("included.txt"));
    QFile excluded(directory.filePath("excluded.bin"));
    if (!match.open(QIODevice::WriteOnly) || !excluded.open(QIODevice::WriteOnly))
        return false;
    match.close();
    excluded.close();

    auto model = createType(engine, "Qt.labs.folderlistmodel", "FolderListModel");
    if (!model || !model->setProperty("nameFilters", QStringList{"*.txt"}) ||
        !model->setProperty("folder", QUrl::fromLocalFile(directory.path())) ||
        !waitFor([&] { return model->property("count").toInt() == 1; })) {
        return false;
    }

    auto *system = engine.singletonInstance<QObject *>("QtCore", "SystemInformation");
    return system && system->property("wordSize").toInt() == QSysInfo::WordSize &&
           system->property("currentCpuArchitecture").toString() == QSysInfo::currentCpuArchitecture();
}

bool checkNetwork(QQmlEngine &engine, const QUrl &fixture)
{
    QTcpServer server;
    if (!server.listen(QHostAddress::LocalHost))
        return false;
    QByteArray request;
    QObject::connect(&server, &QTcpServer::newConnection, &server, [&] {
        auto *client = server.nextPendingConnection();
        QObject::connect(client, &QTcpSocket::readyRead, client, [&, client] {
            request += client->readAll();
            if (request.contains("\r\n\r\n")) {
                client->write("HTTP/1.1 200 OK\r\nContent-Length: 11\r\nConnection: close\r\n\r\nQML Rocks!\n");
                client->disconnectFromHost();
            }
        });
    });

    QQmlComponent component(&engine, fixture);
    const auto endpoint = QStringLiteral("http://127.0.0.1:%1/probe").arg(server.serverPort());
    std::unique_ptr<QObject> object(component.createWithInitialProperties({{"url", endpoint}}));
    if (!object) {
        qCritical() << component.errors();
        return false;
    }
    return waitFor([&] { return object->property("dataOK").toBool(); }) &&
           request.startsWith("GET /probe HTTP/1.1\r\n");
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    if (app.arguments().size() != 2)
        return 2;
    const QDir source(app.arguments().at(1));
    QQmlEngine engine;
    if (!checkQuickModules(engine, QUrl::fromLocalFile(source.absoluteFilePath(
                "tests/auto/quick/qquickimage/data/heart.svg")))) {
        qCritical() << "Quick Widgets, Controls, Layouts, Shapes, or Vector Image check failed";
        return 1;
    }
    if (!checkFolderAndCore(engine)) {
        qCritical() << "FolderListModel or QtCore check failed";
        return 1;
    }
    if (!checkNetwork(engine, QUrl::fromLocalFile(source.absoluteFilePath(
                "tests/auto/qml/qqmlxmlhttprequest/data/open.qml")))) {
        qCritical() << "Qt QML XMLHttpRequest loopback check failed";
        return 1;
    }
    return 0;
}
