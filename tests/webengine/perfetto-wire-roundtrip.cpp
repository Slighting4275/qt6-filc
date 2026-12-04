#include <QByteArray>
#include <QCoreApplication>
#include <QJSEngine>
#include <QJSValue>
#include <QObject>
#include <QString>

#include <cstdio>
#include <stdexcept>

static QJSValue checked(QJSValue value)
{
    if (value.isError()) {
        const auto message = QStringLiteral("%1\n%2").arg(
                value.toString(), value.property(QStringLiteral("stack")).toString());
        throw std::runtime_error(message.toStdString());
    }
    return value;
}

static QByteArray bytes(const QJSValue &value)
{
    const auto length = value.property(QStringLiteral("length")).toUInt();
    QByteArray buffer(length, Qt::Uninitialized);
    for (uint index = 0; index < length; ++index)
        buffer[index] = static_cast<char>(value.property(index).toUInt());
    return buffer;
}

class TextEncoding final : public QObject
{
    Q_OBJECT

public:
    explicit TextEncoding(QJSEngine &engine) : engine_(engine) {}

    Q_INVOKABLE QJSValue encodeUtf8(const QString &text)
    {
        return array(text.toUtf8());
    }

    Q_INVOKABLE QString decodeUtf8(const QJSValue &value)
    {
        return QString::fromUtf8(bytes(value));
    }

    Q_INVOKABLE bool checkUtf8(const QString &text)
    {
        return QString::fromUtf8(text.toUtf8()) == text;
    }

    QJSValue array(const QByteArray &value)
    {
        const auto ctor = engine_.globalObject().property(QStringLiteral("Uint8Array"));
        return checked(ctor.callAsConstructor({engine_.toScriptValue(value)}));
    }

private:
    QJSEngine &engine_;
};

int main(int argc, char **argv)
{
    if (argc != 4)
        return 2;
    QCoreApplication app(argc, argv);
    QJSEngine engine;
    engine.globalObject().setProperty(QStringLiteral("globalThis"), engine.globalObject());
    TextEncoding textEncoding(engine);
    QJSEngine::setObjectOwnership(&textEncoding, QJSEngine::CppOwnership);
    try {
        const auto binary = checked(engine.importModule(QString::fromLocal8Bit(argv[1])));
        const auto text = checked(engine.importModule(QString::fromLocal8Bit(argv[2])));
        checked(text.property(QStringLiteral("configureTextEncoding")).call({engine.newQObject(&textEncoding)}));
        auto wire = engine.newObject();
        for (const auto *name : {"BinaryReader", "BinaryWriter"}) {
            const auto key = QString::fromLatin1(name);
            wire.setProperty(key, binary.property(key));
        }
        if (!engine.registerModule(QStringLiteral("/@bufbuild/protobuf/wire/index.js"), wire))
            return 3;
        const auto module = checked(engine.importModule(QString::fromLocal8Bit(argv[3])));
        const auto traceConfig = module.property(QStringLiteral("TraceConfig"));
        const auto decode = traceConfig.property(QStringLiteral("decode"));
        const auto encode = traceConfig.property(QStringLiteral("encode"));

        // Pinned protoc's TraceConfig encoding for the configuration checked below.
        const auto expected = QByteArray::fromHex(
                "0a05088008200112270a250a0c6c696e75782e667472616365a206140a1273636865642f"
                "73636865645f73776974636818942350ffffffffffffff0f68e807");
        auto packet = expected;
        packet.append(char(0xf8)).append(char(0x07)).append(char(0x01));
        const auto config = checked(decode.call({textEncoding.array(packet)}));
        const auto buffers = config.property(QStringLiteral("buffers"));
        const auto sources = config.property(QStringLiteral("dataSources"));
        const auto source = sources.property(0).property(QStringLiteral("config"));
        const auto events = source.property(QStringLiteral("ftraceConfig")).property(QStringLiteral("ftraceEvents"));
        if (config.property(QStringLiteral("durationMs")).toInt() != 4500 ||
            config.property(QStringLiteral("maxFileSizeBytes")).toNumber() != 9007199254740991.0 ||
            buffers.property(0).property(QStringLiteral("sizeKb")).toInt() != 1024 ||
            source.property(QStringLiteral("name")).toString() != QStringLiteral("linux.ftrace") ||
            events.property(0).toString() != QStringLiteral("sched/sched_switch"))
            return 5;
        const auto writer = checked(encode.call({config}));
        const auto finished = checked(writer.property(QStringLiteral("finish")).callWithInstance(writer));
        if (bytes(finished) != expected)
            return 6;

        const auto json = checked(traceConfig.property(QStringLiteral("toJSON")).call({config}));
        const auto restored = checked(traceConfig.property(QStringLiteral("fromJSON")).call({json}));
        if (restored.property(QStringLiteral("flushPeriodMs")).toInt() != 1000)
            return 7;
        std::puts("Perfetto decode, protobuf wire round trip, nested trace sources, and JSON passed");
    } catch (const std::exception &error) {
        std::fputs(error.what(), stderr);
        std::fputc('\n', stderr);
        return 1;
    }
}

#include "perfetto-wire-roundtrip.moc"
