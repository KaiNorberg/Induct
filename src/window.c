#include <induct/window.h>

#if INDUCT_PLATFORM_LINUX
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/shm.h>

typedef struct
{
    unsigned long flags;
    unsigned long functions;
    unsigned long decorations;
    long input_mode;
    unsigned long status;
} MotifWmHints;

struct induct_window
{
    Display* display;
    Window handle;
    GC gc;
    Visual* visual;
    int depth;
    XImage* shmImage;
    XShmSegmentInfo shmInfo;
    int32_t shmWidth;
    int32_t shmHeight;
};

static void induct_window_shm_destroy(induct_window_t* window)
{
    if (window->shmImage == NULL)
    {
        return;
    }

    XShmDetach(window->display, &window->shmInfo);
    XSync(window->display, False);

    window->shmImage->data = NULL;
    XDestroyImage(window->shmImage);

    shmdt(window->shmInfo.shmaddr);
    shmctl(window->shmInfo.shmid, IPC_RMID, NULL);

    window->shmImage = NULL;
    window->shmWidth = 0;
    window->shmHeight = 0;
    memset(&window->shmInfo, 0, sizeof(window->shmInfo));
}

static bool induct_window_shm_ensure(induct_window_t* window, int32_t width, int32_t height, induct_error_t* error)
{
    if (window->shmImage != NULL && window->shmWidth == width && window->shmHeight == height)
    {
        return true;
    }

    induct_window_shm_destroy(window);

    window->shmImage = XShmCreateImage(window->display, window->visual, (unsigned int)window->depth, ZPixmap, NULL,
        &window->shmInfo, (unsigned int)width, (unsigned int)height);
    if (window->shmImage == NULL)
    {
        INDUCT_ERROR(error, EIO, "XShmCreateImage failed");
        return false;
    }

    size_t shmBytes = (size_t)window->shmImage->bytes_per_line * (size_t)window->shmImage->height;

    window->shmInfo.shmid = shmget(IPC_PRIVATE, shmBytes, IPC_CREAT | 0600);
    if (window->shmInfo.shmid == -1)
    {
        int saved = errno;
        window->shmImage->data = NULL;
        XDestroyImage(window->shmImage);
        window->shmImage = NULL;
        INDUCT_ERROR(error, saved, "shmget failed");
        return false;
    }

    window->shmInfo.shmaddr = shmat(window->shmInfo.shmid, NULL, 0);
    if (window->shmInfo.shmaddr == (void*)-1)
    {
        int saved = errno;
        shmctl(window->shmInfo.shmid, IPC_RMID, NULL);
        window->shmImage->data = NULL;
        XDestroyImage(window->shmImage);
        window->shmImage = NULL;
        INDUCT_ERROR(error, saved, "shmat failed");
        return false;
    }

    window->shmInfo.readOnly = False;
    window->shmImage->data = window->shmInfo.shmaddr;

    if (!XShmAttach(window->display, &window->shmInfo))
    {
        shmdt(window->shmInfo.shmaddr);
        shmctl(window->shmInfo.shmid, IPC_RMID, NULL);
        window->shmImage->data = NULL;
        XDestroyImage(window->shmImage);
        window->shmImage = NULL;
        INDUCT_ERROR(error, EIO, "XShmAttach failed");
        return false;
    }

    XSync(window->display, False);

    window->shmWidth = width;
    window->shmHeight = height;
    return true;
}

induct_success_t induct_window_new(const char* title, int32_t width, int32_t height, induct_window_t** out,
    induct_error_t* error)
{
    assert(title != NULL);
    assert(out != NULL);

    induct_window_t* window = (induct_window_t*)calloc(1, sizeof(induct_window_t));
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

    if (!XShmQueryExtension(window->display))
    {
        free(window);
        INDUCT_ERROR(error, EIO, "XShm extension not available");
        return false;
    }

    XVisualInfo visualinfo;
    XMatchVisualInfo(window->display, DefaultScreen(window->display), 32, TrueColor, &visualinfo);

    window->visual = visualinfo.visual;
    window->depth = visualinfo.depth;

    XSetWindowAttributes attr;
    attr.colormap = XCreateColormap(window->display, DefaultRootWindow(window->display), visualinfo.visual, AllocNone);
    attr.event_mask = ExposureMask | KeyPressMask | StructureNotifyMask;
    attr.background_pixmap = None;
    attr.border_pixel = 0;

    window->handle = XCreateWindow(window->display, DefaultRootWindow(window->display), 0, 0, (uint32_t)width,
        (uint32_t)height, 0, visualinfo.depth, InputOutput, visualinfo.visual,
        CWColormap | CWEventMask | CWBackPixmap | CWBorderPixel, &attr);

    XStoreName(window->display, window->handle, title);
    XSelectInput(window->display, window->handle, ExposureMask | KeyPressMask | StructureNotifyMask);

    XSetWindowBackgroundPixmap(window->display, window->handle, None);

    // Magic
    Atom hintsAtom = XInternAtom(window->display, "_MOTIF_WM_HINTS", False);
    if (hintsAtom != None)
    {
        MotifWmHints hints = {0};
        hints.flags = 2; /* MWM_HINTS_DECORATIONS */
        hints.decorations = 0;
        XChangeProperty(window->display, window->handle, hintsAtom, hintsAtom, 32, PropModeReplace,
            (unsigned char*)&hints, 5);
    }

    XMapWindow(window->display, window->handle);
    XSync(window->display, False);

    window->gc = XCreateGC(window->display, window->handle, 0, NULL);
    if (window->gc == NULL)
    {
        XDestroyWindow(window->display, window->handle);
        XCloseDisplay(window->display);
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
        induct_window_shm_destroy(window);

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

induct_success_t induct_window_blit(induct_window_t* window, induct_pixel_t* pixels, induct_rect_t src,
    induct_rect_t dest, induct_error_t* error)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(pixels != NULL);

    int32_t srcWidth = (int32_t)INDUCT_RECT_WIDTH(src);
    int32_t srcHeight = (int32_t)INDUCT_RECT_HEIGHT(src);

    if (srcWidth <= 0 || srcHeight <= 0)
    {
        return true;
    }

    if (!induct_window_shm_ensure(window, srcWidth, srcHeight, error))
    {
        return false;
    }

    const size_t srcRowBytes = (size_t)srcWidth * sizeof(induct_pixel_t);
    for (int32_t row = 0; row < srcHeight; ++row)
    {
        const induct_pixel_t* srcRow = pixels + (size_t)row * (size_t)srcWidth;
        char* destRow = window->shmImage->data + (ptrdiff_t)row * window->shmImage->bytes_per_line;
        memcpy(destRow, srcRow, srcRowBytes);
    }

    if (!XShmPutImage(window->display, window->handle, window->gc, window->shmImage, 0, 0, (int)dest.left,
            (int)dest.top, (unsigned int)INDUCT_RECT_WIDTH(dest), (unsigned int)INDUCT_RECT_HEIGHT(dest), False))
    {
        INDUCT_ERROR(error, EIO, "XShmPutImage failed");
        return false;
    }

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