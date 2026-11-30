#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlError>
#include <QVariant>

#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QQmlEngine engine;
    QQmlComponent component(&engine, "QtQuick.Timeline", "Timeline");
    const std::unique_ptr<QObject> timeline(component.create());
    if (!timeline) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 1;
    }
    return timeline->setProperty("currentFrame", 9.0)
            && timeline->property("currentFrame").toDouble() == 9.0 ? 0 : 2;
}
