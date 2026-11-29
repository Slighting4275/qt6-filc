#include <QColor>
#include <QGuiApplication>
#include <QImage>
#include <QQmlError>
#include <QQuickItem>
#include <QQuickView>
#include <QTimer>
#include <QUrl>

#include <cstdio>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    if (argc < 2 || argc > 3)
        return 1;

    QQuickView view(QUrl::fromLocalFile(QString::fromLocal8Bit(argv[1])));
    auto *root = view.rootObject();
    if (!root) {
        for (const auto &error : view.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 2;
    }

    const auto *animated = root->findChild<QQuickItem *>(QStringLiteral("animated"));
    if (!animated || animated->x() != 42 || root->property("outputValue").toInt() != 42
            || !root->property("hasModelItem").toBool())
        return 3;

    view.show();
    root->setProperty("inputValue", 7);
    QTimer::singleShot(1500, &view, [&] {
        const QImage image = view.grabWindow();
        const bool correctPixel = image.width() > 4 && image.height() > 4
                && image.pixelColor(4, 4) == QColor(QStringLiteral("#306b65"));
        const bool saved = argc == 2 || image.save(QString::fromLocal8Bit(argv[2]));
        const int value = root->property("outputValue").toInt();
        std::printf("platform=%s binding=%d rendered=%d animatedX=%g\n",
                    qPrintable(app.platformName()), value, correctPixel, double(animated->x()));
        app.exit(value == 14 && animated->x() == 14 && correctPixel && saved ? 0 : 4);
    });
    return app.exec();
}
