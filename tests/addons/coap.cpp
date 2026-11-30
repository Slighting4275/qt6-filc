#include <QCoapClient>
#include <QCoapReply>
#include <QCoapRequest>
#include <QCoreApplication>
#include <QNetworkDatagram>
#include <QTimer>
#include <QUdpSocket>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QUdpSocket server;
    if (!server.bind(QHostAddress(QHostAddress::LocalHost), 0))
        return 1;

    const QByteArray content("fil-c");
    QObject::connect(&server, &QUdpSocket::readyRead, &app, [&] {
        const auto datagram = server.receiveDatagram();
        const auto request = datagram.data();
        if (request.size() < 4 || (quint8(request[0]) & 0xf0) != 0x40 || request[1] != 1) {
            app.exit(2);
            return;
        }
        const auto tokenLength = quint8(request[0]) & 0x0f;
        if (tokenLength > 8 || request.size() < 4 + tokenLength) {
            app.exit(2);
            return;
        }
        // Echo the message ID and token in a piggybacked 2.05 Content response.
        QByteArray response = request.first(4 + tokenLength);
        response[0] = char(0x60 | tokenLength);
        response[1] = char(69);
        response.append(char(0xff));
        response.append(content);
        server.writeDatagram(datagram.makeReply(response));
    });

    QCoapClient client;
    const QUrl address(QStringLiteral("coap://127.0.0.1:%1/sample").arg(server.localPort()));
    auto *reply = client.get(QCoapRequest(address, QCoapMessage::Type::Confirmable));
    if (!reply)
        return 3;
    QObject::connect(reply, &QCoapReply::finished, &app,
                     [&] { app.exit(reply->isSuccessful() && reply->readAll() == content ? 0 : 4); });
    QTimer::singleShot(5000, &app, [&] { app.exit(5); });
    return app.exec();
}
