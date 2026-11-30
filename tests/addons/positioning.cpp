#include <QCoreApplication>
#include <QGeoCoordinate>
#include <QGeoPositionInfoSource>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QGeoCoordinate start(0, 0);
    const QGeoCoordinate end(0, 1);
    const double distance = start.distanceTo(end);
    if (distance < 111000 || distance > 112000)
        return 1;
    return QGeoPositionInfoSource::availableSources().contains(QStringLiteral("nmea")) ? 0 : 2;
}
