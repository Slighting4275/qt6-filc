#include <QGuiApplication>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QSurfaceFormat>
#include <QWindow>

#include <cstdio>

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    QSurfaceFormat format;
    format.setRenderableType(QSurfaceFormat::OpenGL);
    format.setVersion(2, 1);

    QWindow window;
    window.setSurfaceType(QSurface::OpenGLSurface);
    window.setFormat(format);
    window.resize(64, 64);
    window.show();
    app.processEvents();

    QOpenGLContext context;
    context.setFormat(format);
    if (!context.create() || context.isOpenGLES() || !context.makeCurrent(&window)) {
        std::fputs("Could not make a desktop OpenGL context current\n", stderr);
        return 1;
    }

    QOpenGLFunctions *gl = context.functions();
    gl->initializeOpenGLFunctions();
    gl->glClearColor(1.f, 0.f, 0.f, 1.f);
    gl->glClear(GL_COLOR_BUFFER_BIT);
    GLubyte pixel[4] = {};
    gl->glReadPixels(0, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);
    const auto error = gl->glGetError();
    const auto *renderer = reinterpret_cast<const char *>(gl->glGetString(GL_RENDERER));
    std::printf("Qt platform=%s renderer=%s rgba=%u,%u,%u,%u\n",
                qPrintable(app.platformName()), renderer ? renderer : "unknown",
                pixel[0], pixel[1], pixel[2], pixel[3]);
    context.doneCurrent();
    return error == GL_NO_ERROR && pixel[0] == 255 && pixel[1] == 0
            && pixel[2] == 0 && pixel[3] == 255 ? 0 : 2;
}
