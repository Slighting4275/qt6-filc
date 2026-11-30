#include <QCoreApplication>
#include <QOpcUaClient>
#include <QOpcUaProvider>

#include <memory>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto backend = QStringLiteral("open62541");
    if (!QOpcUaProvider::availableBackends().contains(backend))
        return 1;

    QOpcUaProvider provider;
    const std::unique_ptr<QOpcUaClient> client(provider.createClient(backend));
    return client && client->state() == QOpcUaClient::Disconnected ? 0 : 2;
}
