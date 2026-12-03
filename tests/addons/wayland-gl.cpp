#include <QCoreApplication>
#include <QDebug>
#include <QGuiApplication>
#include <QOpenGLFunctions>
#include <QOpenGLWindow>
#include <QPointer>
#include <QProcess>
#include <QProcessEnvironment>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QTemporaryDir>
#include <QTimer>
#include <QWaylandBufferRef>
#include <QWaylandQuickCompositor>
#include <QWaylandQuickOutput>
#include <QWaylandQuickShellSurfaceItem>
#include <QWaylandView>
#include <QWaylandXdgShell>

class ClientWindow final : public QOpenGLWindow
{
public:
    explicit ClientWindow(const QByteArray &renderer) : expectedRenderer(renderer) {}

private:
    void initializeGL() override
    {
        const QByteArray renderer(reinterpret_cast<const char *>(context()->functions()->glGetString(GL_RENDERER)));
        qInfo() << "Wayland client GL renderer" << renderer;
        if (!renderer.contains(expectedRenderer))
            QCoreApplication::exit(3);
    }

    void paintGL() override
    {
        auto *gl = context()->functions();
        gl->glClearColor(0.25f, 0.60f, 0.80f, 1.0f);
        gl->glClear(GL_COLOR_BUFFER_BIT);
    }

    const QByteArray expectedRenderer;
};

int main(int argc, char **argv)
{
    const bool hardware = argc > 1 && QByteArray(argv[argc - 1]) == "--iris";
    if (argc > 1 && QByteArray(argv[1]) == "--client") {
        QGuiApplication app(argc, argv);
        if (app.platformName() != QStringLiteral("wayland"))
            return 2;
        ClientWindow window(hardware ? "Mesa Intel" : "softpipe");
        window.resize(160, 120);
        window.show();
        QTimer::singleShot(15'000, &app, [&] { app.exit(3); });
        return app.exec();
    }

    QTemporaryDir runtime;
    if (!runtime.isValid())
        return 2;
    qputenv("XDG_RUNTIME_DIR", runtime.path().toUtf8());
    QQuickWindow::setGraphicsApi(QSGRendererInterface::OpenGL);

    QGuiApplication app(argc, argv);
    QQuickWindow window;
    if (hardware) {
        window.setFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus |
                        Qt::X11BypassWindowManagerHint);
        window.setPosition(-4096, -4096);
    }
    window.resize(160, 120);
    window.setColor(Qt::black);
    window.show();

    QWaylandQuickCompositor compositor;
    compositor.setSocketName("qt-filc-egl");
    QWaylandQuickOutput output(&compositor, &window);
    const QWaylandOutputMode mode(window.size(), 60'000);
    output.addMode(mode, true);
    output.setCurrentMode(mode);
    QWaylandXdgShell shell(&compositor);
    QPointer<QWaylandQuickShellSurfaceItem> item;
    QObject::connect(&shell, &QWaylandXdgShell::toplevelCreated, &app,
                     [&](QWaylandXdgToplevel *top, QWaylandXdgSurface *surface) {
        item = new QWaylandQuickShellSurfaceItem(window.contentItem());
        item->setOutput(&output);
        item->setShellSurface(surface);
        top->sendConfigure(window.size(), QList<QWaylandXdgToplevel::State>{});
    });
    compositor.create();
    if (!compositor.isCreated())
        return 4;

    QProcess child;
    QProcessEnvironment environment = QProcessEnvironment::systemEnvironment();
    environment.insert("QT_QPA_PLATFORM", "wayland");
    environment.insert("WAYLAND_DISPLAY", compositor.socketName());
    environment.insert("QT_WAYLAND_CLIENT_BUFFER_INTEGRATION", "wayland-egl");
    environment.insert("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");
    environment.remove("QT_WAYLAND_HARDWARE_INTEGRATION");
    child.setProcessEnvironment(environment);
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    QStringList clientArguments{"--client"};
    if (hardware)
        clientArguments.append("--iris");
    QObject::connect(&child, &QProcess::finished, &app, [&](int status) {
        qWarning() << "Wayland OpenGL client exited before pixel verification" << status;
        app.exit(5);
    });
    child.start(app.applicationFilePath(), clientArguments);
    if (!child.waitForStarted())
        return 5;

    const auto expectedBuffer = hardware ? QWaylandBufferRef::BufferType_Egl
                                         : QWaylandBufferRef::BufferType_SharedMemory;
    auto lastBuffer = QWaylandBufferRef::BufferType_Null;
    QColor lastPixel;
    QTimer check;
    QObject::connect(&check, &QTimer::timeout, &app, [&] {
        if (!item || !item->view()->currentBuffer().hasContent())
            return;
        lastBuffer = item->view()->currentBuffer().bufferType();
        const auto snapshot = window.grabWindow();
        if (snapshot.isNull())
            return;
        lastPixel = snapshot.pixelColor(snapshot.width() / 2, snapshot.height() / 2);
        if (lastBuffer == expectedBuffer && qAbs(lastPixel.red() - 64) <= 2 &&
            qAbs(lastPixel.green() - 153) <= 2 && qAbs(lastPixel.blue() - 204) <= 2) {
            qInfo() << "Wayland compositor" << qgetenv("QT_WAYLAND_HARDWARE_INTEGRATION")
                    << "received buffer type" << lastBuffer
                    << "and read back the client's pixel" << lastPixel;
            app.exit(0);
        }
    });
    check.start(25);
    QTimer::singleShot(10'000, &app, [&] {
        qWarning() << "Wayland frame check timed out, last buffer type" << lastBuffer << "pixel" << lastPixel;
        app.exit(6);
    });
    const int result = app.exec();
    child.disconnect(&app);
    child.terminate();
    if (!child.waitForFinished(1000)) {
        child.kill();
        child.waitForFinished();
    }
    delete item.data();
    return result;
}
