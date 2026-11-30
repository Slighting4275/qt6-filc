#include <QCoreApplication>
#include <QFile>
#include <QSerialPort>

#include <cstdlib>
#include <fcntl.h>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const int fd = posix_openpt(O_RDWR | O_NOCTTY);
    if (fd < 0)
        return 1;
    QFile master;
    if (!master.open(fd, QIODevice::ReadWrite | QIODevice::Unbuffered, QFileDevice::AutoCloseHandle))
        return 2;
    char name[128];
    if (grantpt(fd) != 0 || unlockpt(fd) != 0 || ptsname_r(fd, name, sizeof(name)) != 0)
        return 3;

    QSerialPort slave(QString::fromLocal8Bit(name));
    if (!slave.open(QIODevice::ReadWrite))
        return 4;
    const QByteArray payload("serial bytes");
    if (master.write(payload) != payload.size())
        return 5;
    QByteArray received;
    while (received.size() < payload.size()) {
        if (!slave.bytesAvailable() && !slave.waitForReadyRead(1000))
            return 6;
        received += slave.readAll();
    }
    return received == payload ? 0 : 7;
}
