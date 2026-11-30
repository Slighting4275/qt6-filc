#include <QCanvasPath>
#include <QCoreApplication>
#include <QTransform>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCanvasPath source;
    source.addPath(u"M 0 0 L 8 12 L 20 15");
    if (source.commandsSize() != 3 || source.currentPosition() != QPointF(20, 15))
        return 1;

    QCanvasPath transformed;
    transformed.addPath(source, QTransform::fromTranslate(10, 5));
    return transformed.commandsSize() == 3 && transformed.currentPosition() == QPointF(30, 20) ? 0 : 2;
}
