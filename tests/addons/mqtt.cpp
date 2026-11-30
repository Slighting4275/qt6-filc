#include <QCoreApplication>
#include <QMqttClient>
#include <QTcpServer>
#include <QTcpSocket>
#include <QTimer>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTcpServer server;
    if (!server.listen(QHostAddress::LocalHost, 0))
        return 1;

    // A minimal MQTT 3.1.1 fixture for CONNECT and one QoS 0 PUBLISH.
    const QByteArray payload("fil-c");
    QByteArray pending;
    bool connected = false;
    QObject::connect(&server, &QTcpServer::newConnection, &app, [&] {
        auto *peer = server.nextPendingConnection();
        QObject::connect(peer, &QTcpSocket::readyRead, &app, [&, peer] {
            pending.append(peer->readAll());
            if (pending.size() < 2)
                return;
            const auto size = quint8(pending[1]);
            if (size >= 128) {
                app.exit(2);
                return;
            }
            if (pending.size() < 2 + size)
                return;
            const auto header = quint8(pending[0]);
            const QByteArray body = pending.mid(2, size);
            pending.remove(0, 2 + size);
            if (!connected && header == 0x10 && body.startsWith(QByteArray("\0\4MQTT\4", 7))) {
                connected = true;
                peer->write(QByteArray("\x20\x02\x00\x00", 4));
                return;
            }
            const QByteArray expected = QByteArray("\0\6sample", 8) + payload;
            app.exit(connected && header == 0x30 && body == expected ? 0 : 3);
        });
    });

    QMqttClient client;
    client.setProtocolVersion(QMqttClient::MQTT_3_1_1);
    client.setHostname(QStringLiteral("127.0.0.1"));
    client.setPort(server.serverPort());
    client.setClientId(QStringLiteral("qt-filc-test"));
    QObject::connect(&client, &QMqttClient::connected, &app, [&] {
        if (client.publish(QMqttTopicName(QStringLiteral("sample")), payload) < 0)
            app.exit(4);
    });
    QTimer::singleShot(5000, &app, [&] { app.exit(5); });
    client.connectToHost();
    return app.exec();
}
