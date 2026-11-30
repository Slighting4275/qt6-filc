#include <QCanBus>
#include <QCanBusFrame>
#include <QCoreApplication>
#include <QModbusDataUnit>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QCanBusFrame frame(0x123, QByteArray::fromHex("12345678"));
    if (!frame.isValid() || frame.frameId() != 0x123 || frame.payload().size() != 4)
        return 1;
    if (!QCanBus::instance()->plugins().contains(QStringLiteral("virtualcan")))
        return 2;
    const QModbusDataUnit unit(QModbusDataUnit::HoldingRegisters, 42, QList<quint16>{3, 7, 11});
    return unit.isValid() && unit.startAddress() == 42 && unit.valueCount() == 3
            && unit.value(2) == 11 ? 0 : 3;
}
