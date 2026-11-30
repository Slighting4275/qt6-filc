#include <Qt3DCore/QEntity>
#include <Qt3DExtras/QCuboidMesh>
#include <Qt3DExtras/QForwardRenderer>
#include <Qt3DExtras/QPhongMaterial>
#include <Qt3DExtras/Qt3DWindow>
#include <Qt3DRender/QCamera>
#include <Qt3DRender/QRenderCapabilities>
#include <Qt3DRender/QRenderCapture>
#include <Qt3DRender/QRenderSettings>
#include <QtCore/QTimer>
#include <QtGui/QGuiApplication>
#include <QtGui/QImage>

#include <cstdio>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    Qt3DExtras::Qt3DWindow view;
    const QString renderer = view.renderSettings()->renderCapabilities()->renderer();
    std::printf("Qt 3D OpenGL renderer: %s\n", qPrintable(renderer));
    if (argc > 1 && !renderer.contains(QString::fromLocal8Bit(argv[1])))
        return 5;

    auto *scene = new Qt3DCore::QEntity;
    auto *cube = new Qt3DCore::QEntity(scene);
    auto *mesh = new Qt3DExtras::QCuboidMesh(cube);
    auto *material = new Qt3DExtras::QPhongMaterial(cube);
    material->setAmbient(QColor(240, 24, 16));
    material->setDiffuse(QColor(240, 24, 16));
    cube->addComponent(mesh);
    cube->addComponent(material);

    auto *camera = view.camera();
    camera->lens()->setPerspectiveProjection(45, 1, 0.1f, 100);
    camera->setPosition({0, 0, 5});
    camera->setViewCenter({0, 0, 0});
    view.defaultFrameGraph()->setClearColor(QColor(18, 35, 160));

    auto *capture = new Qt3DRender::QRenderCapture;
    view.activeFrameGraph()->setParent(capture);
    view.setActiveFrameGraph(capture);
    view.setRootEntity(scene);
    view.resize(160, 160);
    view.show();

    QTimer::singleShot(500, &app, [&] {
        auto *reply = capture->requestCapture();
        QObject::connect(reply, &Qt3DRender::QRenderCaptureReply::completed, &app, [&, reply] {
            const QImage image = reply->image();
            if (image.width() < 16 || image.height() < 16) {
                app.exit(2);
                return;
            }

            const QColor center = image.pixelColor(image.width() / 2, image.height() / 2);
            const QColor corner = image.pixelColor(2, 2);
            std::printf("Qt 3D capture center=%08x corner=%08x\n", center.rgba(), corner.rgba());
            const bool redCube = center.red() > 90 && center.green() < 60 && center.blue() < 60;
            const bool blueBackground = corner.blue() > 120 && corner.red() < 70;
            app.exit(redCube && blueBackground ? 0 : 3);
        });
    });
    QTimer::singleShot(10000, &app, [&] {
        std::fputs("Qt 3D render capture timed out\n", stderr);
        app.exit(4);
    });
    return app.exec();
}
