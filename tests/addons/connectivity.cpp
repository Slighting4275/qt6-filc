#include <QBluetoothAddress>
#include <QCoreApplication>
#include <QNdefNfcTextRecord>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QBluetoothAddress address(QStringLiteral("02:12:34:56:78:9A"));
    if (address.isNull() || address.toUInt64() != 0x02123456789aULL)
        return 1;
    QNdefNfcTextRecord record;
    record.setLocale(QStringLiteral("en"));
    record.setText(QStringLiteral("Fil-C"));
    return record.locale() == QStringLiteral("en") && record.text() == QStringLiteral("Fil-C") ? 0 : 2;
}
