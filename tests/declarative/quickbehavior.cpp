#include <QColor>
#include <QGuiApplication>
#include <QImage>
#include <QPainter>
#include <QPropertyAnimation>
#include <QQuickPaintedItem>
#include <QQuickWindow>
#include <QTimer>

#include <cstdio>

#include "record.h"

class Scene final : public QQuickPaintedItem
{
public:
    using QQuickPaintedItem::QQuickPaintedItem;

    void setValue(int value)
    {
        m_label = QStringLiteral("Qt on Fil-C %1").arg(value);
        update();
    }

    void paint(QPainter *painter) override
    {
        painter->fillRect(boundingRect(), QColor(QStringLiteral("#306b65")));
        painter->setPen(Qt::white);
        painter->drawText(boundingRect(), Qt::AlignCenter, m_label);
    }

private:
    QString m_label;
};

class Tile final : public QQuickPaintedItem
{
public:
    using QQuickPaintedItem::QQuickPaintedItem;

    void paint(QPainter *painter) override
    {
        painter->fillRect(boundingRect(), Qt::white);
    }
};

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    if (argc > 2)
        return 1;

    QQuickWindow view;
    view.resize(200, 100);
    Scene scene(view.contentItem());
    scene.setSize(view.size());
    Tile animated(&scene);
    animated.setSize(QSizeF(10, 10));
    animated.setY(30);

    Record record;
    const int initialValue = record.outputValue.value();
    if (initialValue != 42)
        return 2;
    scene.setValue(initialValue);
    animated.setX(initialValue);

    QPropertyAnimation animation(&animated, "x");
    animation.setDuration(100);
    const auto update = record.outputValue.onValueChanged([&] {
        const int value = record.outputValue.value();
        scene.setValue(value);
        animation.stop();
        animation.setEndValue(qreal(value));
        animation.start();
    });

    view.show();
    record.inputValue = 7;
    QTimer::singleShot(1500, &view, [&] {
        const QImage image = view.grabWindow();
        const auto backgroundPixel = (QPointF(4, 4) * image.devicePixelRatio()).toPoint();
        const auto tilePixel = (QPointF(18, 34) * image.devicePixelRatio()).toPoint();
        const bool correctPixels = image.rect().contains(backgroundPixel) && image.rect().contains(tilePixel)
                && image.pixelColor(backgroundPixel) == QColor(QStringLiteral("#306b65"))
                && image.pixelColor(tilePixel) == QColor(Qt::white);
        const bool saved = argc == 1 || image.save(QString::fromLocal8Bit(argv[1]));
        const int value = record.outputValue.value();
        std::printf("platform=%s binding=%d rendered=%d animatedX=%g\n",
                    qPrintable(app.platformName()), value, correctPixels, double(animated.x()));
        app.exit(value == 14 && animated.x() == 14 && correctPixels && saved ? 0 : 3);
    });
    return app.exec();
}
