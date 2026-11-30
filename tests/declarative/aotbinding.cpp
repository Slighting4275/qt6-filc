#include <QCoreApplication>
#include <QMetaObject>
#include <QQmlApplicationEngine>
#include <QUrl>
#include <QVariant>

#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QQmlApplicationEngine engine;
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/FilcAot/funcWithParams.qml")));
    if (engine.rootObjects().size() != 1)
        return 1;

    QObject *object = engine.rootObjects().first();
    int result = 0;
    if (!QMetaObject::invokeMethod(object, "foo", qReturnArg(result), 7))
        return 2;
    const int binding = object->property("bar").toInt();
    std::printf("Compiled QML binding=%d, function result=%d\n", binding, result);
    return binding == 30 && result == 17 ? 0 : 3;
}
