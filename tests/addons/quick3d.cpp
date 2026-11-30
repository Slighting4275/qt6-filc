#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlError>
#include <QQuickItem>
#include <QQuickView>
#include <QTemporaryFile>
#include <QUrl>
#include <QVariant>
#include <QVector3D>

#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQmlEngine engine;
    QQmlComponent component(&engine, "QtQuick3D", "Model");
    const std::unique_ptr<QObject> model(component.create());
    if (!model) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 1;
    }

    const QUrl mesh(QStringLiteral("#Cube"));
    const QVector3D position(12.0f, -3.0f, 4.0f);
    if (!model->setProperty("source", mesh) || !model->setProperty("position", position))
        return 2;
    if (model->property("source").toUrl() != mesh
        || model->property("scenePosition").value<QVector3D>() != position) {
        return 3;
    }

    const QByteArray scene = "import QtQuick\nimport QtQuick3D\nView3D { camera: PerspectiveCamera {} }";
    QTemporaryFile source;
    if (!source.open() || source.write(scene) != scene.size() || !source.flush())
        return 4;
    source.close();

    QQuickView view;
    view.setSource(QUrl::fromLocalFile(source.fileName()));
    if (view.status() != QQuickView::Ready || !view.rootObject()) {
        for (const auto &error : view.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 5;
    }
    return view.rootObject()->property("camera").value<QObject *>() ? 0 : 6;
}
