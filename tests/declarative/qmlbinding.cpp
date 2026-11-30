#include <QCoreApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlError>
#include <QMetaObject>
#include <QObject>
#include <QVariant>
#include <qqml.h>

#include <cstdio>
#include <memory>

#include "record.h"

class RecordObject : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int inputValue READ inputValue WRITE setInputValue BINDABLE bindableInputValue)
    Q_PROPERTY(int outputValue READ outputValue BINDABLE bindableOutputValue)

public:
    int inputValue() const { return m_record.inputValue.value(); }
    void setInputValue(int value) { m_record.inputValue = value; }
    QBindable<int> bindableInputValue() { return &m_record.inputValue; }
    int outputValue() const { return m_record.outputValue.value(); }
    QBindable<int> bindableOutputValue() { return &m_record.outputValue; }

private:
    Record m_record;
};

static std::unique_ptr<QObject> createObject(QQmlEngine &engine, const char *module, const char *type)
{
    QQmlComponent component(&engine, module, type);
    std::unique_ptr<QObject> object(component.create());
    if (!object) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
    }
    return object;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    qmlRegisterType<RecordObject>("FilcTest", 1, 0, "Record");
    QQmlEngine engine;
    const auto record = createObject(engine, "FilcTest", "Record");
    const auto item = createObject(engine, "FilcTest", "Record");
    const auto model = createObject(engine, "QtQml.Models", "ObjectModel");
    if (!record || !item || !model)
        return 1;

    QObject *firstItem = nullptr;
    const bool hasModelItem = QMetaObject::invokeMethod(model.get(), "append", item.get())
            && model->property("count").toInt() == 1
            && QMetaObject::invokeMethod(model.get(), "get", qReturnArg(firstItem), 0)
            && firstItem == item.get();

    const int before = record->property("outputValue").toInt();
    if (!record->setProperty("inputValue", 7))
        return 2;
    const int after = record->property("outputValue").toInt();
    std::printf("C++ binding before=%d after=%d, model item=%d\n", before, after, hasModelItem);
    return before == 42 && after == 14 && hasModelItem ? 0 : 2;
}

#include "qmlbinding.moc"
