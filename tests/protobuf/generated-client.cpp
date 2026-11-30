#include "echo.qpb.h"
#include "echo_client.grpc.qpb.h"

#include <QCoreApplication>
#include <QGrpcHttp2Channel>
#include <QProtobufSerializer>
#include <QUrl>

#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QProtobufSerializer serializer;
    portprobe::Request request;
    request.setText(QStringLiteral("Qt and Fil-C"));
    const QByteArray bytes = request.serialize(&serializer);
    portprobe::Request decoded;
    if (bytes.isEmpty() || !decoded.deserialize(&serializer, bytes) || decoded.text() != request.text())
        return 1;

    portprobe::Echo::Client client;
    const auto channel = std::make_shared<QGrpcHttp2Channel>(QUrl(QStringLiteral("http://127.0.0.1:1")));
    if (!client.attachChannel(channel) || client.channel() != channel)
        return 2;

    std::puts("Generated Qt Protobuf message round-tripped and generated gRPC client attached");
}
