#include <QCoreApplication>
#include <QQmlApplicationEngine>
#include <QVariant>

#include <cstdio>

#include "record.h"

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    Record nativeRecord;
    const int nativeBefore = nativeRecord.outputValue.value();
    nativeRecord.inputValue = 7;
    if (nativeBefore != 42 || nativeRecord.outputValue.value() != 14)
        return 1;

    QQmlApplicationEngine engine;
    engine.loadFromModule("FilcAot", "AotRecord");
    if (engine.rootObjects().size() != 1)
        return 2;

    QObject *record = engine.rootObjects().first();
    const int before = record->property("outputValue").toInt();
    record->setProperty("inputValue", 7);
    const int after = record->property("outputValue").toInt();
    std::printf("Compiled QML binding before=%d after=%d\n", before, after);
    return before == nativeBefore && after == nativeRecord.outputValue.value() ? 0 : 3;
}
