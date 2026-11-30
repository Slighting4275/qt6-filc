#include <QApplication>
#include <QChart>
#include <QChartView>
#include <QImage>
#include <QLegend>
#include <QLineSeries>
#include <QPainter>
#include <QPen>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QChartView view;
    auto *series = new QLineSeries;
    series->append(0, 0);
    series->append(1, 2);
    view.chart()->addSeries(series);
    view.chart()->createDefaultAxes();
    view.chart()->legend()->hide();
    series->setPen(QPen(Qt::red, 3));
    view.resize(320, 240);
    view.show();
    app.processEvents();

    QImage image(view.size(), QImage::Format_RGB32);
    image.fill(Qt::white);
    {
        QPainter painter(&image);
        view.render(&painter);
    }
    for (int y = 0; y < image.height(); ++y) {
        for (int x = 0; x < image.width(); ++x) {
            const auto pixel = image.pixel(x, y);
            if (qRed(pixel) > 220 && qGreen(pixel) < 40 && qBlue(pixel) < 40)
                return 0;
        }
    }
    return 1;
}
