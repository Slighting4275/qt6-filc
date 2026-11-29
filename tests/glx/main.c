#include <GL/gl.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
#include <stdio.h>

int main(void)
{
    Display *display = XOpenDisplay(NULL);
    if (!display)
        return 1;

    const int screen = DefaultScreen(display);
    int attributes[] = {GLX_RGBA, GLX_RED_SIZE, 8, GLX_GREEN_SIZE, 8, GLX_BLUE_SIZE, 8, None};
    XVisualInfo *visual = glXChooseVisual(display, screen, attributes);
    if (!visual)
        return 2;

    const Window root = RootWindow(display, screen);
    Colormap colormap = XCreateColormap(display, root, visual->visual, AllocNone);
    XSetWindowAttributes window_attributes = {.colormap = colormap, .border_pixel = 0};
    Window window = XCreateWindow(display, root, 0, 0, 32, 32, 0, visual->depth, InputOutput,
                                  visual->visual, CWColormap | CWBorderPixel, &window_attributes);
    XMapWindow(display, window);
    XSync(display, False);

    GLXContext context = glXCreateContext(display, visual, NULL, True);
    if (!context || !glXMakeCurrent(display, window, context))
        return 3;

    glDrawBuffer(GL_FRONT);
    glReadBuffer(GL_FRONT);
    glViewport(0, 0, 32, 32);
    glClearColor(1, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    glFinish();
    GLubyte pixel[4] = {0};
    glReadPixels(16, 16, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, pixel);

    printf("GLX renderer=%s rgba=%u,%u,%u,%u\n", glGetString(GL_RENDERER),
           pixel[0], pixel[1], pixel[2], pixel[3]);
    const int passed = glGetError() == GL_NO_ERROR && pixel[0] == 255 && pixel[1] == 0
            && pixel[2] == 0 && pixel[3] == 255;

    glXMakeCurrent(display, None, NULL);
    glXDestroyContext(display, context);
    XDestroyWindow(display, window);
    XFreeColormap(display, colormap);
    XFree(visual);
    XCloseDisplay(display);
    return passed ? 0 : 4;
}
