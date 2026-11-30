#include <QCoreApplication>
#include <QTextCodec>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const QTextCodec *codec = QTextCodec::codecForName("Windows-1252");
    const QByteArray encoded(1, '\x80');
    const QString decoded(QChar(0x20ac));
    return codec && codec->toUnicode(encoded) == decoded && codec->fromUnicode(decoded) == encoded ? 0 : 1;
}
