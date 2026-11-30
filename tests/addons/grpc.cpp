#include <QCoreApplication>
#include <QDataStream>
#include <QGrpcClientBase>
#include <QGrpcHttp2Channel>
#include <QGrpcStatus>
#include <QIODevice>

#include <memory>

class Client : public QGrpcClientBase
{
public:
    Client() : QGrpcClientBase(QLatin1StringView("filc.test.Service")) {}
};

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QUrl endpoint(QStringLiteral("http://127.0.0.1:50051"));
    const auto channel = std::make_shared<QGrpcHttp2Channel>(endpoint);
    Client client;
    if (channel->hostUri() != endpoint || !client.attachChannel(channel) || client.channel() != channel)
        return 1;

    const QGrpcStatus status(QtGrpc::StatusCode::Unavailable, u"smoke test");
    QByteArray bytes;
    QDataStream output(&bytes, QIODevice::WriteOnly);
    output << status;

    QGrpcStatus decoded;
    QDataStream input(bytes);
    input >> decoded;
    return input.status() == QDataStream::Ok && decoded.code() == status.code()
            && decoded.message() == status.message() ? 0 : 2;
}
