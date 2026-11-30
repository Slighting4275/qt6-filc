#include <QGeoCoordinate>
#include <QGeoServiceProvider>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlError>
#include <QVariant>

#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    const QString providerName = QStringLiteral("itemsoverlay");
    if (!QGeoServiceProvider::availableServiceProviders().contains(providerName))
        return 1;
    QGeoServiceProvider provider(providerName);
    if (!provider.mappingFeatures().testFlag(QGeoServiceProvider::OfflineMappingFeature))
        return 2;

    QQmlEngine engine;
    QQmlComponent component(&engine, "QtLocation", "Map");
    const std::unique_ptr<QObject> map(component.create());
    if (!map) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 3;
    }
    const QGeoCoordinate center(47.61, -122.33);
    return map->setProperty("center", QVariant::fromValue(center))
            && map->property("center").value<QGeoCoordinate>() == center ? 0 : 4;
}
