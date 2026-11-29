#include <QCoreApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlError>
#include <QObject>
#include <QVariant>
#include <qqml.h>

#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    qmlRegisterType<QObject>("FilcTest", 1, 0, "Record");
    QQmlEngine engine;
    QQmlComponent component(&engine);
    component.setData(R"(
        import FilcTest 1.0
        import QtQml.Models
        Record {
            property int inputValue: 21
            readonly property int outputValue: inputValue * 2
            property ObjectModel testModel: ObjectModel { Record {} }
            readonly property bool hasModelItem: testModel.count === 1 && testModel.get(0) != null
        }
    )", QUrl());

    const std::unique_ptr<QObject> object(component.create());
    if (!object) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 1;
    }

    const int before = object->property("outputValue").toInt();
    const bool hasModelItem = object->property("hasModelItem").toBool();
    object->setProperty("inputValue", 7);
    const int after = object->property("outputValue").toInt();
    std::printf("QML binding before=%d after=%d\n", before, after);
    return before == 42 && after == 14 && hasModelItem ? 0 : 2;
}
