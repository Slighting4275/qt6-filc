#include <QCoreApplication>
#include <QHostAddress>
#include <QHttpServer>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QTcpServer>
#include <QTimer>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QHttpServer http;
    QTcpServer listener;
    const QByteArray body("Qt HTTP Server under Fil-C");
    http.route("/", [&] { return body; });
    if (!listener.listen(QHostAddress::LocalHost) || !http.bind(&listener))
        return 1;

    QNetworkAccessManager client;
    const QUrl url(QStringLiteral("http://127.0.0.1:%1/").arg(listener.serverPort()));
    auto *reply = client.get(QNetworkRequest(url));
    QObject::connect(reply, &QNetworkReply::finished, &app, [&] {
        app.exit(reply->error() == QNetworkReply::NoError && reply->readAll() == body ? 0 : 2);
    });
    QTimer::singleShot(5000, &app, [&] { app.exit(3); });
    return app.exec();
}
