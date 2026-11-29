#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <cstdio>

int main(int argc, char **argv)
{
    if (argc != 2)
        return 1;

    QFile file(QString::fromLocal8Bit(argv[1]));
    if (!file.open(QIODevice::ReadOnly)) {
        std::fputs("qmlcachegen did not produce AOT statistics\n", stderr);
        return 1;
    }

    const auto stats = QJsonDocument::fromJson(file.readAll()).object();
    const auto modules = stats.value(QStringLiteral("modules")).toArray();
    const auto files = modules.at(0).toObject().value(QStringLiteral("moduleFiles")).toArray();
    const auto entries = files.at(0).toObject().value(QStringLiteral("entries")).toArray();
    bool binding = false;
    bool function = false;
    for (const auto &value : entries) {
        const auto entry = value.toObject();
        // Qt 6.12 records CodegenResult::Success as zero.
        if (entry.value(QStringLiteral("codegenResult")).toInt(-1) != 0)
            continue;
        const auto name = entry.value(QStringLiteral("functionName")).toString();
        binding |= name == QStringLiteral("outputValue");
        function |= name == QStringLiteral("doubleValue");
    }
    if (!binding || !function)
        std::fputs("qmlcachegen did not emit C++ for the binding and typed function\n", stderr);
    return binding && function ? 0 : 2;
}
