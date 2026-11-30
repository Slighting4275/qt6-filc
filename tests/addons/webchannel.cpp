#include <QCoreApplication>
#include <QJsonArray>
#include <QJsonObject>
#include <QWebChannel>
#include <QWebChannelAbstractTransport>

class LocalTransport : public QWebChannelAbstractTransport
{
public:
    void sendMessage(const QJsonObject &message) override { reply = message; }
    QJsonObject reply;
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QObject peer;
    peer.setObjectName(QStringLiteral("Fil-C"));
    LocalTransport transport;
    QWebChannel channel;
    channel.registerObject(QStringLiteral("peer"), &peer);
    channel.connectTo(&transport);
    // A WebChannel client starts by sending an init message with a request ID.
    emit transport.messageReceived({{QStringLiteral("type"), 3}, {QStringLiteral("id"), 1}}, &transport);
    const auto object = transport.reply.value(QStringLiteral("data")).toObject().value(QStringLiteral("peer"));
    return transport.reply.value(QStringLiteral("id")).toInt() == 1
            && !object.toObject().value(QStringLiteral("properties")).toArray().isEmpty() ? 0 : 1;
}
