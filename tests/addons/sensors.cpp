#include <QCoreApplication>
#include <QRotationSensor>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QRotationSensor sensor;
    sensor.setDataRate(25);
    return sensor.type() == QRotationSensor::sensorType && sensor.dataRate() == 25 ? 0 : 1;
}
