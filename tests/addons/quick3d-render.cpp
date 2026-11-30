#include <QGuiApplication>
#include <QImage>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QQmlComponent>
#include <QQmlError>
#include <QQuickView>
#include <QTimer>

#include <atomic>
#include <cstdio>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    if (argc != 2)
        return 1;

    const QByteArray expectedRenderer(argv[1]);
    std::atomic<bool> rendererMatches{false};
    QQuickView view;
    QQmlComponent component(view.engine());
    const QUrl location(QStringLiteral("qrc:/filc-quick3d-render.qml"));
    component.setData(R"(
        import QtQuick
        import QtQuick3D

        View3D {
            width: 140
            height: 140
            environment: SceneEnvironment {
                backgroundMode: SceneEnvironment.Color
                clearColor: "#183a55"
            }
            camera: PerspectiveCamera { z: 240 }
            Model {
                source: "#Cube"
                materials: PrincipledMaterial {
                    lighting: PrincipledMaterial.NoLighting
                    baseColor: "#f8a030"
                }
            }
        }
    )", location);
    QObject *scene = component.create();
    if (!scene) {
        for (const auto &error : component.errors())
            std::fprintf(stderr, "%s\n", qPrintable(error.toString()));
        return 2;
    }

    view.setContent(location, &component, scene);
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.resize(140, 140);
    QObject::connect(&view, &QQuickWindow::beforeRendering, &view, [&] {
        auto *context = QOpenGLContext::currentContext();
        if (!context)
            return;
        const auto *renderer = reinterpret_cast<const char *>(context->functions()->glGetString(GL_RENDERER));
        if (renderer) {
            std::printf("Qt Quick 3D OpenGL renderer: %s\n", renderer);
            rendererMatches.store(QByteArray(renderer).contains(expectedRenderer));
        }
    }, static_cast<Qt::ConnectionType>(Qt::DirectConnection | Qt::SingleShotConnection));

    view.show();
    QTimer::singleShot(2000, &app, [&] {
        const QImage image = view.grabWindow();
        if (image.width() < 16 || image.height() < 16) {
            app.exit(3);
            return;
        }

        const QColor center = image.pixelColor(image.rect().center());
        const QColor corner = image.pixelColor(3, 3);
        std::printf("Qt Quick 3D center=%s corner=%s\n",
                    qPrintable(center.name()), qPrintable(corner.name()));
        const bool orangeCube = center.red() >= 200 && center.green() >= 95 && center.blue() <= 110;
        const bool blueBackground = corner.blue() > 65 && corner.red() < 45 && corner.green() < corner.blue();
        app.exit(rendererMatches.load() && orangeCube && blueBackground ? 0 : 4);
    });
    return app.exec();
}
