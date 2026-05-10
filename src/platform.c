#include "induct/platform.h"

#if INDUCT_PLATFORM_LINUX
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <string.h>
#include <stdlib.h>
#include <assert.h>
#include <errno.h>

typedef struct {
    unsigned long flags;
    unsigned long functions;
    unsigned long decorations;
    long input_mode;
    unsigned long status;
} MotifWmHints;

typedef struct induct_window
{
    Display* display;
    Window handle;
    GC gc;
} induct_window_t;

induct_success_t induct_window_new(const char* title, int32_t width, int32_t height, induct_window_t** out, induct_error_t* error)
{
    assert(title != NULL);
    assert(out != NULL);

    induct_window_t* window = (induct_window_t*)malloc(sizeof(induct_window_t));
    if (window == NULL)
    {
        INDUCT_ERROR(error, ENOMEM, "out of memory");
        return false;
    }

    window->display = XOpenDisplay(NULL);
    if (window->display == NULL)
    {
        free(window);
        INDUCT_ERROR(error, EIO, "failed to open X display");
        return false;
    }

    int screen = DefaultScreen(window->display);
    window->handle = XCreateSimpleWindow(
        window->display,
        RootWindow(window->display, screen),
        0, 0,
        (uint32_t)width, (uint32_t)height,
        0,
        BlackPixel(window->display, screen),
        WhitePixel(window->display, screen)
    );

    XStoreName(window->display, window->handle, title);
    XSelectInput(window->display, window->handle, ExposureMask | KeyPressMask | StructureNotifyMask);

    // Magic
    Atom hintsAtom = XInternAtom(window->display, "_MOTIF_WM_HINTS", False);
    if (hintsAtom != None) {
        MotifWmHints hints = {0};
        hints.flags = 2;
        hints.decorations = 0;
        XChangeProperty(window->display, window->handle, hintsAtom, hintsAtom, 32, PropModeReplace, (unsigned char *)&hints, 5);
    }

    XMapWindow(window->display, window->handle);

    window->gc = XCreateGC(window->display, window->handle, 0, NULL);
    if (window->gc == NULL)
    {
        free(window);
        INDUCT_ERROR(error, EIO, "failed to create GC");
        return false;
    }

    *out = window;
    return true;
}

void induct_window_free(induct_window_t* window)
{
    assert(window != NULL);

    if (window->display != NULL)
    {
        if (window->gc != NULL)
        {
            XFreeGC(window->display, window->gc);
        }

        XDestroyWindow(window->display, window->handle);
        XCloseDisplay(window->display);
    }

    free(window);
}

induct_success_t induct_window_get_size(induct_window_t* window, int32_t* width, int32_t* height, induct_error_t* error)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(window->handle != (Window)NULL);

    XWindowAttributes attributes;
    if (!XGetWindowAttributes(window->display, window->handle, &attributes))
    {
        INDUCT_ERROR(error, EIO, "failed to get X window attributes");
        return false;
    }

    if (width != NULL)
    {
        *width = attributes.width;
    }

    if (height != NULL)
    {
        *height = attributes.height;
    }

    return true;
}

induct_success_t induct_window_blit(induct_window_t* window, induct_pixel_t* pixels, induct_rect_t src, induct_rect_t dest, induct_error_t* error)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(pixels != NULL);

    int32_t width = INDUCT_RECT_WIDTH(src);
    int32_t height = INDUCT_RECT_HEIGHT(src);

    if (width <= 0 || height <= 0)
    {
        return true;
    }

    XImage* image = XCreateImage(
        window->display,
        DefaultVisual(window->display, DefaultScreen(window->display)),
        (uint32_t)DefaultDepth(window->display, DefaultScreen(window->display)),
        ZPixmap,
        0,
        (char*)pixels,
        (uint32_t)src.right,
        (uint32_t)src.bottom,
        32, 
        0
    ); 
    if (image == NULL)
    {
        INDUCT_ERROR(error, EIO, "failed to create XImage for blit");
        return false;
    }

    image->byte_order = LSBFirst;

    XPutImage(window->display, window->handle, window->gc, image,
              src.left, src.top, dest.left, dest.top, (uint32_t)width, (uint32_t)height);

    image->data = NULL;
    XDestroyImage(image);

    XFlush(window->display);
    return true;
}

induct_success_t induct_window_run(induct_window_t* window, induct_error_t* error)
{
    (void)error;

    assert(window != NULL);
    assert(window->display != NULL);

    XEvent event;
    while (true)
    {
        XNextEvent(window->display, &event);

        // Do stuff later
        if (event.type == KeyPress)
        {
            break;
        }
        if (event.type == DestroyNotify)
        {
            break;
        }
    }

    return true;
}

#endif // #if INDUCT_PLATFORM_LINUX