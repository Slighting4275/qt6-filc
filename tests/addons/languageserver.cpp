#include <QCoreApplication>
#include <QtLanguageServer/private/qlanguageserverprotocol_p.h>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    bool received = false;
    QLanguageServerProtocol server([](const QByteArray &) {});
    server.registerInitializedNotificationHandler(
            [&](const QByteArray &, const QLspSpecification::InitializedParams &) {
                received = true;
            });
    QByteArray wire;
    QLanguageServerProtocol client([&](const QByteArray &bytes) { wire.append(bytes); });
    client.notifyInitialized({});
    if (!wire.startsWith("Content-Length:"))
        return 1;
    server.receiveData(wire.first(12));
    if (received)
        return 2;
    server.receiveData(wire.sliced(12));
    return received ? 0 : 3;
}
