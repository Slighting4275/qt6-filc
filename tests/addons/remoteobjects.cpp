#include <QCoreApplication>
#include <QRemoteObjectDynamicReplica>
#include <QRemoteObjectHost>
#include <QRemoteObjectNode>
#include <QTemporaryDir>
#include <QTimer>

#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid())
        return 1;
    const QUrl address(QStringLiteral("local:") + directory.filePath(QStringLiteral("remoteobjects")));
    QObject source;
    QRemoteObjectHost host(address);
    if (!host.enableRemoting(&source, QStringLiteral("Sample")))
        return 2;
    QRemoteObjectNode client;
    if (!client.connectToNode(address))
        return 3;
    const std::unique_ptr<QRemoteObjectDynamicReplica> replica(client.acquireDynamic(QStringLiteral("Sample")));
    if (!replica)
        return 4;
    QObject::connect(replica.get(), &QRemoteObjectReplica::initialized, &app, [&] { app.exit(0); });
    QTimer::singleShot(5000, &app, [&] { app.exit(5); });
    return app.exec();
}
