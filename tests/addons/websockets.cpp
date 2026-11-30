#include <QCoreApplication>
#include <QHostAddress>
#include <QTimer>
#include <QUrl>
#include <QWebSocket>
#include <QWebSocketServer>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QWebSocketServer server(QStringLiteral("Fil-C regression"), QWebSocketServer::NonSecureMode);
    if (!server.listen(QHostAddress::LocalHost, 0))
        return 1;

    QWebSocket client;
    const QString message = QStringLiteral("Qt WebSockets under Fil-C");
    QObject::connect(&server, &QWebSocketServer::newConnection, &server, [&] {
        auto *peer = server.nextPendingConnection();
        peer->setParent(&server);
        QObject::connect(peer, &QWebSocket::textMessageReceived, peer,
                         [peer](const QString &text) { peer->sendTextMessage(text); });
    });
    QObject::connect(&client, &QWebSocket::connected, &client,
                     [&] { client.sendTextMessage(message); });
    QObject::connect(&client, &QWebSocket::textMessageReceived, &app,
                     [&](const QString &received) { app.exit(received == message ? 0 : 2); });
    QTimer::singleShot(5000, &app, [&] { app.exit(3); });
    client.open(QUrl(QStringLiteral("ws://127.0.0.1:%1").arg(server.serverPort())));
    return app.exec();
}
