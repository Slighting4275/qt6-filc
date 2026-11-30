#include "open62541.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QHostAddress>
#include <QOpcUaClient>
#include <QOpcUaEndpointDescription>
#include <QOpcUaNode>
#include <QOpcUaProvider>
#include <QTcpServer>
#include <QTimer>

#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QTcpServer portPicker;
    if (!portPicker.listen(QHostAddress::LocalHost))
        return 1;
    const auto port = portPicker.serverPort();
    portPicker.close();
    const QString address = QStringLiteral("opc.tcp://127.0.0.1:%1").arg(port);

    const std::unique_ptr<UA_Server, decltype(&UA_Server_delete)> server(UA_Server_new(), UA_Server_delete);
    if (!server)
        return 2;
    auto *config = UA_Server_getConfig(server.get());
    if (config->serverUrlsSize != 1)
        return 3;
    UA_String_clear(&config->serverUrls[0]);
    const auto endpointUrl = address.toLatin1();
    config->serverUrls[0] = UA_STRING_ALLOC(endpointUrl.constData());
    if (UA_Server_run_startup(server.get()) != UA_STATUSCODE_GOOD)
        return 4;

    QTimer pollServer;
    QObject::connect(&pollServer, &QTimer::timeout, &app, [&] {
        UA_Server_run_iterate(server.get(), false);
    });
    pollServer.start(5);

    QOpcUaProvider provider;
    const std::unique_ptr<QOpcUaClient> client(provider.createClient(QStringLiteral("open62541")));
    if (!client)
        return 5;

    std::unique_ptr<QOpcUaNode> node;
    const auto value = QOpcUa::NodeAttribute::Value;
    QObject::connect(client.get(), &QOpcUaClient::stateChanged, &app, [&](QOpcUaClient::ClientState state) {
        if (state != QOpcUaClient::Connected)
            return;
        node.reset(client->node(QStringLiteral("ns=0;i=2258")));
        if (!node) {
            app.exit(7);
            return;
        }
        QObject::connect(node.get(), &QOpcUaNode::attributeRead, &app, [&](QOpcUa::NodeAttributes attributes) {
            app.exit(attributes.testFlag(value) && node->attribute(value).toDateTime().isValid() ? 0 : 8);
        });
        if (!node->readAttributes(value))
            app.exit(9);
    });
    QObject::connect(client.get(), &QOpcUaClient::endpointsRequestFinished, &app,
                     [&](const QList<QOpcUaEndpointDescription> &endpoints, QOpcUa::UaStatusCode status, const QUrl &) {
        if (status != QOpcUa::UaStatusCode::Good || endpoints.isEmpty()) {
            app.exit(6);
            return;
        }
        client->connectToEndpoint(endpoints.first());
    });
    QTimer::singleShot(10000, &app, [&] { app.exit(10); });
    QTimer::singleShot(0, &app, [&] {
        if (!client->requestEndpoints(QUrl(address)))
            app.exit(11);
    });
    const int result = app.exec();
    client->disconnectFromEndpoint();
    pollServer.stop();
    UA_Server_run_shutdown(server.get());
    return result;
}
