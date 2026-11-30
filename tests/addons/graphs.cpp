#include <QGuiApplication>
#include <QLineSeries>
#include <QPointF>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QLineSeries series;
    const QPointF initial(1.0, 3.0);
    const QPointF updated(1.0, 5.0);
    const QPointF second(2.0, 7.0);
    series.append(initial);
    series.append(second);
    if (series.count() != 2 || series.at(0) != initial || series.at(1) != second)
        return 1;
    series.replace(initial, updated);
    return series.count() == 2 && series.at(0) == updated && series.at(1) == second ? 0 : 2;
}
