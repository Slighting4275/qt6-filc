#include <QCoreApplication>
#include <QQmlApplicationEngine>
#include <QVariant>

#include <cstdio>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QQmlApplicationEngine engine;
    engine.loadFromModule("FilcAot", "AotRecord");
    if (engine.rootObjects().size() != 1)
        return 1;

    QObject *record = engine.rootObjects().first();
    const int before = record->property("outputValue").toInt();
    record->setProperty("inputValue", 7);
    const int after = record->property("outputValue").toInt();
    std::printf("Compiled QML binding before=%d after=%d\n", before, after);
    return before == 42 && after == 14 ? 0 : 2;
}
