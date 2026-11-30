#include <QApplication>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QPdfDocument>
#include <QPdfView>
#include <QPdfWriter>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlError>
#include <QTemporaryDir>
#include <QUrl>
#include <QVariant>

#include <cstdio>
#include <memory>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    QTemporaryDir directory;
    if (!directory.isValid())
        return 1;

    const auto path = directory.filePath(QStringLiteral("painted-page.pdf"));
    {
        QPdfWriter writer(path);
        QPainter painter(&writer);
        if (!painter.isActive())
            return 2;
        QImage image(32, 32, QImage::Format_RGB32);
        image.fill(QColor(224, 32, 16));
        painter.drawImage(painter.viewport(), image);
    }

    QFile file(path);
    if (!file.open(QIODevice::ReadOnly) || !file.readAll().contains("/DCTDecode"))
        return 3;
    file.close();

    QPdfDocument reader;
    if (reader.load(path) != QPdfDocument::Error::None || reader.pageCount() != 1)
        return 4;
    const QImage rendered = reader.render(0, QSize(120, 170));
    if (rendered.isNull())
        return 5;
    const auto center = rendered.pixelColor(rendered.rect().center());
    if (!(center.red() > 200 && center.green() < 70 && center.blue() < 70))
        return 6;

    QPdfView view;
    view.setDocument(&reader);
    view.show();
    app.processEvents();
    if (view.document() != &reader)
        return 7;

    QQmlEngine engine;
    QQmlComponent component(&engine, "QtQuick.Pdf", "PdfDocument");
    const std::unique_ptr<QObject> quickDocument(component.create());
    if (!quickDocument) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 8;
    }
    return quickDocument->setProperty("source", QUrl::fromLocalFile(path))
            && quickDocument->property("pageCount").toInt() == 1 ? 0 : 9;
}
