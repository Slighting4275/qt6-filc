#include <QFile>
#include <QGuiApplication>
#include <QTemporaryDir>
#include <QWaylandCompositor>

int main(int argc, char **argv)
{
    QTemporaryDir runtime;
    if (!runtime.isValid())
        return 1;
    qputenv("XDG_RUNTIME_DIR", QFile::encodeName(runtime.path()));
    QGuiApplication app(argc, argv);
    QWaylandCompositor compositor;
    compositor.setSocketName("filc-wayland-test");
    compositor.create();
    return compositor.isCreated() && QFile::exists(runtime.filePath(QStringLiteral("filc-wayland-test"))) ? 0 : 2;
}
