#include <QFile>
#include <QGuiApplication>
#include <QMetaProperty>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlError>
#include <QTemporaryDir>
#include <QUrl>
#include <QVariant>

#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid())
        return 1;
    QFile file(directory.filePath(QStringLiteral("animation.json")));
    const QByteArray animation = R"({"v":"5.5.0","fr":24,"ip":0,"op":12,"w":64,"h":64,"layers":[]})";
    if (!file.open(QIODevice::WriteOnly) || file.write(animation) != animation.size())
        return 2;
    file.close();

    QQmlEngine engine;
    QQmlComponent component(&engine, "Qt.labs.lottieqt", "LottieAnimation");
    const std::unique_ptr<QObject> item(component.create());
    if (!item) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 3;
    }
    if (!item->setProperty("autoPlay", false)
        || !item->setProperty("source", QUrl::fromLocalFile(file.fileName()))) {
        return 4;
    }
    const auto *metaObject = item->metaObject();
    const QMetaProperty status = metaObject->property(metaObject->indexOfProperty("status"));
    bool foundReady = false;
    const int ready = status.enumerator().keyToValue("Ready", &foundReady);
    return foundReady && status.read(item.get()).toInt() == ready
            && item->property("frameRate").toInt() == 24
            && item->property("endFrame").toInt() == 12 ? 0 : 5;
}
