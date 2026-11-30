#include <QColor>
#include <QCoreApplication>
#include <QImage>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    // A 2x1 TGA 2.0 image with red and blue BGR pixels and a footer.
    const unsigned char tga[] = {
        0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2, 0, 1, 0, 24, 0x20,
        0, 0, 255, 255, 0, 0,
        0, 0, 0, 0, 0, 0, 0, 0,
        'T', 'R', 'U', 'E', 'V', 'I', 'S', 'I', 'O', 'N', '-', 'X', 'F', 'I', 'L', 'E', '.', 0,
    };
    QImage image;
    if (!image.loadFromData(reinterpret_cast<const uchar *>(tga), sizeof(tga), "tga"))
        return 1;
    return image.size() == QSize(2, 1) && image.pixelColor(0, 0) == QColor(Qt::red)
            && image.pixelColor(1, 0) == QColor(Qt::blue) ? 0 : 2;
}
