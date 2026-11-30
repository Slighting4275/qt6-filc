#include <QCoreApplication>
#include <QScatterDataItem>
#include <QScatterDataProxy>
#include <QVector3D>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QScatterDataProxy proxy;
    const QVector3D first(1.0f, 2.0f, 3.0f);
    const QVector3D second(-2.0f, 4.0f, 6.0f);
    if (proxy.addItem(QScatterDataItem(first)) != 0
        || proxy.addItem(QScatterDataItem(second)) != 1
        || proxy.itemCount() != 2) {
        return 1;
    }
    proxy.removeItems(0, 1);
    return proxy.itemCount() == 1 && proxy.itemAt(0)->position() == second ? 0 : 2;
}
