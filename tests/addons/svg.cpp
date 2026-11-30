#include <QApplication>
#include <QColor>
#include <QImage>
#include <QPainter>
#include <QSvgRenderer>
#include <QSvgWidget>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    const QByteArray svg = R"(<svg xmlns="http://www.w3.org/2000/svg" width="8" height="8">
        <rect width="8" height="8" fill="red"/>
    </svg>)";
    QSvgRenderer renderer(svg);
    if (!renderer.isValid())
        return 1;

    QImage rendered(8, 8, QImage::Format_ARGB32_Premultiplied);
    rendered.fill(Qt::transparent);
    {
        QPainter painter(&rendered);
        renderer.render(&painter);
    }
    if (rendered.pixelColor(4, 4) != QColor(Qt::red))
        return 2;

    QSvgWidget widget;
    widget.load(svg);
    QImage decoded;
    return widget.renderer()->isValid() && decoded.loadFromData(svg, "svg")
            && decoded.pixelColor(4, 4) == QColor(Qt::red) ? 0 : 3;
}
