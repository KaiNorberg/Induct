#include <induct/defs.h>
#include <induct/window.h>
#include <reduct/defs.h>

#if INDUCT_PLATFORM_LINUX
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/XShm.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/select.h>
#include <sys/shm.h>

#define INDUCT_X_EVENT_MASK \
    (ExposureMask | KeyPressMask | KeyReleaseMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | \
        EnterWindowMask | LeaveWindowMask | StructureNotifyMask)

typedef struct
{
    unsigned long flags;
    unsigned long functions;
    unsigned long decorations;
    long input_mode;
    unsigned long status;
} induct_motif_wm_hints_t;

struct induct_window
{
    reduct_t* reduct;
    Display* display;
    Window handle;
    GC gc;
    Colormap colormap;
    Visual* visual;
    int depth;
    XImage* shmImage;
    XShmSegmentInfo shmInfo;
    int32_t shmWidth;
    int32_t shmHeight;
    int32_t width;
    int32_t height;
    double mouseX;
    double mouseY;
    bool mousePressed;
    bool mouseInside;
    bool shouldClose;
    Atom wmDeleteWindow;
    induct_window_event_t events[INDUCT_WINDOW_MAX_EVENTS];
    size_t eventCount;
};

static void induct_window_push_event(induct_window_t* window, const induct_window_event_t* event)
{
    assert(window != NULL);
    assert(event != NULL);

    if (window->eventCount < INDUCT_WINDOW_MAX_EVENTS)
    {
        window->events[window->eventCount++] = *event;
        return;
    }

    memmove(&window->events[0], &window->events[1], sizeof(induct_window_event_t) * (INDUCT_WINDOW_MAX_EVENTS - 1));
    window->events[INDUCT_WINDOW_MAX_EVENTS - 1] = *event;
}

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

static void induct_window_shm_ensure(induct_window_t* window, int32_t width, int32_t height)
{
    if (window->shmImage != NULL && window->shmWidth == width && window->shmHeight == height)
    {
        return;
    }

    induct_window_shm_destroy(window);

    window->shmImage = XShmCreateImage(window->display, window->visual, (unsigned int)window->depth, ZPixmap, NULL,
        &window->shmInfo, (unsigned int)width, (unsigned int)height);
    if (window->shmImage == NULL)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(window), "XShmCreateImage failed");
    }

    size_t shmBytes = (size_t)window->shmImage->bytes_per_line * (size_t)window->shmImage->height;

    window->shmInfo.shmid = shmget(IPC_PRIVATE, shmBytes, IPC_CREAT | 0600);
    if (window->shmInfo.shmid == -1)
    {
        window->shmImage->data = NULL;
        XDestroyImage(window->shmImage);
        window->shmImage = NULL;
        REDUCT_ERROR_THROW(induct_window_get_reduct(window), "shmget failed");
    }

    window->shmInfo.shmaddr = shmat(window->shmInfo.shmid, NULL, 0);
    if (window->shmInfo.shmaddr == (void*)-1)
    {
        shmctl(window->shmInfo.shmid, IPC_RMID, NULL);
        window->shmImage->data = NULL;
        XDestroyImage(window->shmImage);
        window->shmImage = NULL;
        REDUCT_ERROR_THROW(induct_window_get_reduct(window), "shmat failed");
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
        REDUCT_ERROR_THROW(induct_window_get_reduct(window), "XShmAttach failed");
    }

    XSync(window->display, False);

    window->shmWidth = width;
    window->shmHeight = height;
}

induct_window_t* induct_window_new(reduct_t* reduct, const char* title, int32_t width, int32_t height)
{
    assert(title != NULL);

    if (width <= 0 || height <= 0)
    {
        REDUCT_ERROR_THROW(reduct, "window dimensions must be positive");
    }

    induct_window_t* window = (induct_window_t*)calloc(1, sizeof(induct_window_t));
    if (window == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    window->reduct = reduct;
    window->width = width;
    window->height = height;
    window->display = XOpenDisplay(NULL);
    if (window->display == NULL)
    {
        free(window);
        REDUCT_ERROR_THROW(reduct, "failed to open X display");
    }

    if (!XShmQueryExtension(window->display))
    {
        XCloseDisplay(window->display);
        free(window);
        REDUCT_ERROR_THROW(reduct, "XShm extension not available");
    }

    XVisualInfo visualinfo;
    if (!XMatchVisualInfo(window->display, DefaultScreen(window->display), 32, TrueColor, &visualinfo))
    {
        XCloseDisplay(window->display);
        free(window);
        REDUCT_ERROR_THROW(reduct, "failed to find 32-bit TrueColor visual");
    }

    window->visual = visualinfo.visual;
    window->depth = visualinfo.depth;

    window->colormap =
        XCreateColormap(window->display, DefaultRootWindow(window->display), visualinfo.visual, AllocNone);

    XSetWindowAttributes attr;
    attr.colormap = window->colormap;
    attr.event_mask = INDUCT_X_EVENT_MASK;
    attr.background_pixmap = None;
    attr.border_pixel = 0;

    window->handle = XCreateWindow(window->display, DefaultRootWindow(window->display), 0, 0, (uint32_t)width,
        (uint32_t)height, 0, visualinfo.depth, InputOutput, visualinfo.visual,
        CWColormap | CWEventMask | CWBackPixmap | CWBorderPixel, &attr);

    XStoreName(window->display, window->handle, title);
    XSelectInput(window->display, window->handle, INDUCT_X_EVENT_MASK);

    XSetWindowBackgroundPixmap(window->display, window->handle, None);

    Atom hintsAtom = XInternAtom(window->display, "_MOTIF_WM_HINTS", False);
    if (hintsAtom != None)
    {
        induct_motif_wm_hints_t hints = {0};
        hints.flags = 2; /* MWM_HINTS_DECORATIONS */
        hints.decorations = 0;
        XChangeProperty(window->display, window->handle, hintsAtom, hintsAtom, 32, PropModeReplace,
            (unsigned char*)&hints, 5);
    }

    window->wmDeleteWindow = XInternAtom(window->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(window->display, window->handle, &window->wmDeleteWindow, 1);

    XMapWindow(window->display, window->handle);

    XkbSetDetectableAutoRepeat(window->display, True, NULL);

    XSync(window->display, False);

    window->gc = XCreateGC(window->display, window->handle, 0, NULL);
    if (window->gc == NULL)
    {
        XDestroyWindow(window->display, window->handle);
        XCloseDisplay(window->display);
        free(window);
        REDUCT_ERROR_THROW(reduct, "failed to create GC");
    }

    return window;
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

        if (window->colormap != (Colormap)NULL)
        {
            XFreeColormap(window->display, window->colormap);
        }

        XDestroyWindow(window->display, window->handle);
        XCloseDisplay(window->display);
    }

    free(window);
}

bool induct_window_should_close(induct_window_t* window)
{
    assert(window != NULL);
    return window->shouldClose;
}

void induct_window_close(induct_window_t* window)
{
    assert(window != NULL);
    window->shouldClose = true;
}

void induct_window_get_size(induct_window_t* window, int32_t* width, int32_t* height)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(window->handle != (Window)NULL);

    if (width != NULL)
    {
        *width = window->width;
    }

    if (height != NULL)
    {
        *height = window->height;
    }
}

reduct_t* induct_window_get_reduct(induct_window_t* window)
{
    assert(window != NULL);
    return window->reduct;
}

void induct_window_get_input(induct_window_t* window, induct_window_input_t* input)
{
    assert(window != NULL);
    assert(input != NULL);

    input->mouseX = window->mouseX;
    input->mouseY = window->mouseY;
    input->mousePressed = window->mousePressed;
    input->mouseInside = window->mouseInside;
}

const induct_window_event_t* induct_window_get_events(induct_window_t* window, size_t* count)
{
    assert(window != NULL);

    if (count != NULL)
    {
        *count = window->eventCount;
    }

    return window->eventCount > 0 ? window->events : NULL;
}

static void induct_window_push_key(induct_window_t* window, XKeyEvent* key, bool pressed)
{
    KeySym keysym = XLookupKeysym(key, 0);
    if (keysym == NoSymbol)
    {
        return;
    }

    induct_key_t keyId = INDUCT_KEY_NONE;

    // Printable ASCII keys map directly to their code point.
    if (keysym >= XK_space && keysym <= XK_asciitilde)
    {
        // Normalize to lowercase to keep the identifier stable.
        keyId = (induct_key_t)(keysym | 0x20);
    }
    else
    {
        switch (keysym)
        {
        case XK_BackSpace:
            keyId = INDUCT_KEY_BACKSPACE;
            break;
        case XK_Tab:
            keyId = INDUCT_KEY_TAB;
            break;
        case XK_Return:
            keyId = INDUCT_KEY_ENTER;
            break;
        case XK_Escape:
            keyId = INDUCT_KEY_ESCAPE;
            break;
        case XK_Home:
            keyId = INDUCT_KEY_HOME;
            break;
        case XK_Left:
            keyId = INDUCT_KEY_LEFT;
            break;
        case XK_Up:
            keyId = INDUCT_KEY_UP;
            break;
        case XK_Right:
            keyId = INDUCT_KEY_RIGHT;
            break;
        case XK_Down:
            keyId = INDUCT_KEY_DOWN;
            break;
        case XK_Prior:
            keyId = INDUCT_KEY_PAGE_UP;
            break;
        case XK_Next:
            keyId = INDUCT_KEY_PAGE_DOWN;
            break;
        case XK_End:
            keyId = INDUCT_KEY_END;
            break;
        case XK_Delete:
            keyId = INDUCT_KEY_DELETE;
            break;
        default:
        {
            if (keysym >= XK_F1 && keysym <= XK_F12)
            {
                keyId = (induct_key_t)(INDUCT_KEY_F1 + (keysym - XK_F1));
            }
            break;
        }
        }
    }

    if (keyId == INDUCT_KEY_NONE)
    {
        return;
    }

    induct_window_event_t event = {0};
    event.type = INDUCT_WINDOW_EVENT_KEY;
    event.key.pressed = pressed;
    event.key.key = keyId;
    if (key->state & ShiftMask)
    {
        event.key.modifiers |= INDUCT_WINDOW_MODIFIER_SHIFT;
    }
    if (key->state & ControlMask)
    {
        event.key.modifiers |= INDUCT_WINDOW_MODIFIER_CTRL;
    }
    if (key->state & Mod1Mask)
    {
        event.key.modifiers |= INDUCT_WINDOW_MODIFIER_ALT;
    }
    if (key->state & Mod4Mask)
    {
        event.key.modifiers |= INDUCT_WINDOW_MODIFIER_SUPER;
    }

    if (pressed)
    {
        char buffer[8];
        int length = XLookupString(key, buffer, sizeof(buffer), NULL, NULL);
        if (length > 0 && (unsigned int)length <= sizeof(event.key.text))
        {
            memcpy(event.key.text, buffer, (size_t)length);
            event.key.textLength = (uint32_t)length;
        }
    }

    induct_window_push_event(window, &event);
}

static void induct_window_push_button(induct_window_t* window, const XButtonEvent* button, bool pressed)
{
    induct_window_event_t event = {0};
    event.type = INDUCT_WINDOW_EVENT_BUTTON;
    event.button.x = (double)button->x;
    event.button.y = (double)button->y;
    event.button.button = (uint32_t)button->button;
    event.button.pressed = pressed;

    induct_window_push_event(window, &event);
}

void induct_window_blit(induct_window_t* window, induct_pixel_t* pixels, induct_rect_t src, induct_rect_t dest)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(pixels != NULL);

    if (!INDUCT_RECT_VALID(src) || !INDUCT_RECT_VALID(dest))
    {
        return;
    }

    int32_t srcWidth = (int32_t)INDUCT_RECT_WIDTH(src);
    int32_t srcHeight = (int32_t)INDUCT_RECT_HEIGHT(src);

    induct_window_shm_ensure(window, srcWidth, srcHeight);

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
        REDUCT_ERROR_THROW(window->reduct, "XShmPutImage failed");
    }

    XFlush(window->display);
}

static inline int induct_window_wait(induct_window_t* window, uint64_t timeout)
{
    int fd = ConnectionNumber(window->display);
    struct timeval tv;
    fd_set inFds;
    FD_ZERO(&inFds);
    FD_SET(fd, &inFds);

    double seconds = (double)timeout / (double)INDUCT_NSEC_PER_SEC;
    tv.tv_sec = (time_t)seconds;
    tv.tv_usec = (suseconds_t)((seconds - (double)tv.tv_sec) * 1000000.0);

    return select(fd + 1, &inFds, NULL, NULL, &tv);
}

void induct_window_poll_events(induct_window_t* window, uint64_t timeout)
{
    assert(window != NULL);
    assert(window->display != NULL);

    if (XPending(window->display) == 0 && timeout > 0)
    {
        induct_window_wait(window, timeout);
    }

    window->eventCount = 0;

    XEvent event;
    while (XPending(window->display))
    {
        XNextEvent(window->display, &event);
        switch (event.type)
        {
        case ClientMessage:
            if ((Atom)event.xclient.data.l[0] == window->wmDeleteWindow)
            {
                window->shouldClose = true;
            }
            break;
        case KeyPress:
            induct_window_push_key(window, &event.xkey, true);
            break;
        case KeyRelease:
            induct_window_push_key(window, &event.xkey, false);
            break;
        case MotionNotify:
        {
            induct_window_event_t motion = {0};
            motion.type = INDUCT_WINDOW_EVENT_MOTION;
            motion.motion.x = (double)event.xmotion.x;
            motion.motion.y = (double)event.xmotion.y;
            induct_window_push_event(window, &motion);

            window->mouseX = (double)event.xmotion.x;
            window->mouseY = (double)event.xmotion.y;
            window->mouseInside = true;
            break;
        }
        case ButtonPress:
            if (event.xbutton.button == Button4 || event.xbutton.button == Button5)
            {
                induct_window_event_t wheel = {0};
                wheel.type = INDUCT_WINDOW_EVENT_WHEEL;
                wheel.wheel.x = (double)event.xbutton.x;
                wheel.wheel.y = (double)event.xbutton.y;
                wheel.wheel.z = event.xbutton.button == Button5 ? 1.0 : -1.0;
                induct_window_push_event(window, &wheel);
                break;
            }

            induct_window_push_button(window, &event.xbutton, true);
            if (event.xbutton.button == Button1)
            {
                window->mousePressed = true;
                window->mouseX = (double)event.xbutton.x;
                window->mouseY = (double)event.xbutton.y;
            }
            break;
        case ButtonRelease:
            if (event.xbutton.button == Button4 || event.xbutton.button == Button5)
            {
                break;
            }

            induct_window_push_button(window, &event.xbutton, false);
            if (event.xbutton.button == Button1)
            {
                window->mousePressed = false;
            }
            break;
        case EnterNotify:
        {
            induct_window_event_t enter = {0};
            enter.type = INDUCT_WINDOW_EVENT_ENTER;
            induct_window_push_event(window, &enter);

            window->mouseInside = true;
            break;
        }
        case LeaveNotify:
        {
            induct_window_event_t leave = {0};
            leave.type = INDUCT_WINDOW_EVENT_LEAVE;
            induct_window_push_event(window, &leave);

            window->mouseInside = false;
            break;
        }
        case ConfigureNotify:
            window->width = event.xconfigure.width;
            window->height = event.xconfigure.height;
            break;
        case Expose:
            break;
        case DestroyNotify:
            window->shouldClose = true;
            break;
        }
    }
}

uint64_t induct_window_now(induct_window_t* window)
{
    REDUCT_UNUSED(window);

    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * INDUCT_NSEC_PER_SEC + (uint64_t)ts.tv_nsec;
}

#endif // #if INDUCT_PLATFORM_LINUX
