#include <QCoreApplication>
#include <QJSEngine>
#include <QJSManagedValue>
#include <QJSValue>

#include <cstdio>
#include <utility>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QJSEngine engine;

    const QJSValue result = engine.evaluate(QStringLiteral("const obj = {value: 21}; obj.value * 2"));
    if (result.isError()) {
        std::fprintf(stderr, "%s\n", qPrintable(result.toString()));
        return 1;
    }
    if (result.toInt() != 42)
        return 2;

    QJSValue object = engine.evaluate(QStringLiteral(R"(
        const sparse = [];
        sparse[100000] = {value: 21};
        sparse[3000] = {value: 14};
        ({ name: 'Fil-C', values: sparse });
    )"));
    if (!object.isObject())
        return 3;

    QJSValue objectCopy = object;
    object = QJSValue();
    engine.collectGarbage();
    if (objectCopy.property(QStringLiteral("name")).toString() != QStringLiteral("Fil-C"))
        return 4;

    const QJSValue values = objectCopy.property(QStringLiteral("values"));
    if (values.property(100000).property(QStringLiteral("value")).toInt() != 21
            || values.property(3000).property(QStringLiteral("value")).toInt() != 14)
        return 5;

    QJSValue text(QStringLiteral("independent string"));
    const QJSValue textCopy = text;
    if (QJSValue(std::move(text)).toString() != textCopy.toString())
        return 6;
    if (!QJSValue(QJSManagedValue()).isUndefined() || !QJSValue(true).toBool())
        return 7;

    const QJSValue overflow = engine.evaluate(QStringLiteral("function recurse() { recurse() } recurse()"));
    if (overflow.errorType() != QJSValue::RangeError)
        return 8;

    return 0;
}
