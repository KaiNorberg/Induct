#include <induct/defs.h>
#include <induct/renderer.h>
#include <induct/utf8.h>
#include <induct/window.h>
#include <reduct/defs.h>

#if INDUCT_PLATFORM_LINUX
#include <X11/XKBlib.h>
#include <X11/Xatom.h>
#include <X11/Xlib.h>
#include <X11/Xlocale.h>
#include <X11/Xutil.h>
#include <X11/cursorfont.h>
#include <X11/extensions/XShm.h>

#ifdef INDUCT_HAVE_XRENDER
#include <X11/extensions/Xrender.h>
#endif
#include <assert.h>
#include <limits.h>
#include <unistd.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/select.h>
#include <sys/shm.h>

#define INDUCT_CURSOR_MAX_SIZE 128
#define INDUCT_WINDOW_RESIZE_BORDER 7

#define INDUCT_X_EVENT_MASK \
    (ExposureMask | KeyPressMask | KeyReleaseMask | PointerMotionMask | ButtonPressMask | ButtonReleaseMask | \
        EnterWindowMask | LeaveWindowMask | StructureNotifyMask | FocusChangeMask | PropertyChangeMask)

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
    XIM inputMethod;
    XIC inputContext;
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
    induct_window_flags_t flags;
    double mouseX;
    double mouseY;
    bool mousePressed;
    bool mouseInside;
    bool shouldClose;
    bool focused;
    bool maximized;
    bool resizeCursorActive;
    Atom wmDeleteWindow;
    Atom netWmState;
    Atom netWmStateMaximizedVert;
    Atom netWmStateMaximizedHorz;
    Atom netWmMoveResize;
    induct_window_event_t events[INDUCT_WINDOW_MAX_EVENTS];
    size_t eventCount;

    Cursor shapeCursors[INDUCT_CURSOR_COUNT];
    bool shapeCursorCreated[INDUCT_CURSOR_COUNT];
    induct_cursor_t currentCursor;
    bool hasCursor;
    bool xrender;
};

static void induct_window_update_maximized(induct_window_t* window)
{
    if (window->netWmState == None)
    {
        window->maximized = false;
        return;
    }

    Atom actualType = None;
    int actualFormat = 0;
    unsigned long itemCount = 0;
    unsigned long bytesAfter = 0;
    unsigned char* property = NULL;
    bool maximized = false;

    if (XGetWindowProperty(window->display, window->handle, window->netWmState, 0, 1024, False, XA_ATOM,
            &actualType, &actualFormat, &itemCount, &bytesAfter, &property) == Success &&
        property != NULL)
    {
        if (actualFormat == 32)
        {
            const Atom* atoms = (const Atom*)property;
            bool hasVertical = false;
            bool hasHorizontal = false;

            for (unsigned long i = 0; i < itemCount; i++)
            {
                if (atoms[i] == window->netWmStateMaximizedVert)
                {
                    hasVertical = true;
                }
                else if (atoms[i] == window->netWmStateMaximizedHorz)
                {
                    hasHorizontal = true;
                }
            }

            maximized = hasVertical && hasHorizontal;
        }

        XFree(property);
    }

    window->maximized = maximized;
}

static induct_window_resize_direction_t induct_window_resize_direction_at(induct_window_t* window, int32_t x,
    int32_t y)
{
    if (x < 0 || y < 0 || x >= window->width || y >= window->height)
    {
        return INDUCT_WINDOW_RESIZE_NONE;
    }

    const bool left = x < INDUCT_WINDOW_RESIZE_BORDER;
    const bool right = x >= window->width - INDUCT_WINDOW_RESIZE_BORDER;
    const bool top = y < INDUCT_WINDOW_RESIZE_BORDER;
    const bool bottom = y >= window->height - INDUCT_WINDOW_RESIZE_BORDER;

    if (top && left)
    {
        return INDUCT_WINDOW_RESIZE_TOP_LEFT;
    }
    if (top && right)
    {
        return INDUCT_WINDOW_RESIZE_TOP_RIGHT;
    }
    if (bottom && left)
    {
        return INDUCT_WINDOW_RESIZE_BOTTOM_LEFT;
    }
    if (bottom && right)
    {
        return INDUCT_WINDOW_RESIZE_BOTTOM_RIGHT;
    }
    if (top)
    {
        return INDUCT_WINDOW_RESIZE_TOP;
    }
    if (bottom)
    {
        return INDUCT_WINDOW_RESIZE_BOTTOM;
    }
    if (left)
    {
        return INDUCT_WINDOW_RESIZE_LEFT;
    }
    if (right)
    {
        return INDUCT_WINDOW_RESIZE_RIGHT;
    }

    return INDUCT_WINDOW_RESIZE_NONE;
}

static induct_cursor_t induct_window_get_resize_cursor(induct_window_resize_direction_t direction)
{
    switch (direction)
    {
    case INDUCT_WINDOW_RESIZE_TOP_LEFT:
    case INDUCT_WINDOW_RESIZE_BOTTOM_RIGHT:
        return INDUCT_CURSOR_NWSE_RESIZE;
    case INDUCT_WINDOW_RESIZE_TOP_RIGHT:
    case INDUCT_WINDOW_RESIZE_BOTTOM_LEFT:
        return INDUCT_CURSOR_NESW_RESIZE;
    case INDUCT_WINDOW_RESIZE_TOP:
        return INDUCT_CURSOR_N_RESIZE;
    case INDUCT_WINDOW_RESIZE_BOTTOM:
        return INDUCT_CURSOR_S_RESIZE;
    case INDUCT_WINDOW_RESIZE_LEFT:
        return INDUCT_CURSOR_W_RESIZE;
    case INDUCT_WINDOW_RESIZE_RIGHT:
        return INDUCT_CURSOR_E_RESIZE;
    default:
        return INDUCT_CURSOR_DEFAULT;
    }
}

static void induct_window_send_root_message(induct_window_t* window, Atom messageType, long data0, long data1,
    long data2, long data3, long data4)
{
    XEvent event = {0};
    event.xclient.type = ClientMessage;
    event.xclient.send_event = True;
    event.xclient.display = window->display;
    event.xclient.window = window->handle;
    event.xclient.message_type = messageType;
    event.xclient.format = 32;
    event.xclient.data.l[0] = data0;
    event.xclient.data.l[1] = data1;
    event.xclient.data.l[2] = data2;
    event.xclient.data.l[3] = data3;
    event.xclient.data.l[4] = data4;

    XSendEvent(window->display, DefaultRootWindow(window->display), False,
        SubstructureRedirectMask | SubstructureNotifyMask, &event);
    XFlush(window->display);
}

static void induct_window_send_moveresize(induct_window_t* window, int rootX, int rootY, long direction)
{
    induct_window_send_root_message(window, window->netWmMoveResize, rootX, rootY, direction, 1,
        1);
}

static void induct_window_begin_moveresize(induct_window_t* window, long direction)
{
    Window rootReturn = None;
    Window childReturn = None;
    int rootX = 0;
    int rootY = 0;
    int windowX = 0;
    int windowY = 0;
    unsigned int mask = 0;
    XQueryPointer(window->display, window->handle, &rootReturn, &childReturn, &rootX, &rootY, &windowX, &windowY,
        &mask);

    induct_window_send_moveresize(window, rootX, rootY, direction);
}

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

static unsigned int induct_window_cursor_to_xc(induct_cursor_t cursor)
{
    switch (cursor)
    {
    case INDUCT_CURSOR_AUTO:
    case INDUCT_CURSOR_DEFAULT:
    case INDUCT_CURSOR_CONTEXT_MENU:
    case INDUCT_CURSOR_ALIAS:
    case INDUCT_CURSOR_COPY:
        return XC_left_ptr;
    case INDUCT_CURSOR_HELP:
        return XC_question_arrow;
    case INDUCT_CURSOR_POINTER:
        return XC_hand2;
    case INDUCT_CURSOR_PROGRESS:
    case INDUCT_CURSOR_WAIT:
        return XC_watch;
    case INDUCT_CURSOR_CELL:
        return XC_plus;
    case INDUCT_CURSOR_CROSSHAIR:
        return XC_crosshair;
    case INDUCT_CURSOR_TEXT:
    case INDUCT_CURSOR_VERTICAL_TEXT:
        return XC_xterm;
    case INDUCT_CURSOR_MOVE:
    case INDUCT_CURSOR_ALL_SCROLL:
        return XC_fleur;
    case INDUCT_CURSOR_NO_DROP:
    case INDUCT_CURSOR_NOT_ALLOWED:
        return XC_X_cursor;
    case INDUCT_CURSOR_GRAB:
    case INDUCT_CURSOR_GRABBING:
        return XC_hand1;
    case INDUCT_CURSOR_E_RESIZE:
    case INDUCT_CURSOR_W_RESIZE:
    case INDUCT_CURSOR_EW_RESIZE:
    case INDUCT_CURSOR_COL_RESIZE:
        return XC_sb_h_double_arrow;
    case INDUCT_CURSOR_N_RESIZE:
    case INDUCT_CURSOR_S_RESIZE:
    case INDUCT_CURSOR_NS_RESIZE:
    case INDUCT_CURSOR_ROW_RESIZE:
        return XC_sb_v_double_arrow;
    case INDUCT_CURSOR_NE_RESIZE:
    case INDUCT_CURSOR_SW_RESIZE:
    case INDUCT_CURSOR_NESW_RESIZE:
        return XC_top_right_corner;
    case INDUCT_CURSOR_NW_RESIZE:
    case INDUCT_CURSOR_SE_RESIZE:
    case INDUCT_CURSOR_NWSE_RESIZE:
        return XC_top_left_corner;
    case INDUCT_CURSOR_ZOOM_IN:
        return XC_plus;
    case INDUCT_CURSOR_ZOOM_OUT:
    default:
        return XC_left_ptr;
    }
}

static Cursor induct_window_create_hidden_cursor(induct_window_t* window)
{
    static const char bits[] = {0};

    Pixmap pixmap = XCreateBitmapFromData(window->display, window->handle, bits, 1, 1);
    if (pixmap == None)
    {
        return None;
    }

    XColor black;
    memset(&black, 0, sizeof(black));

    Cursor cursor = XCreatePixmapCursor(window->display, pixmap, pixmap, &black, &black, 0, 0);
    XFreePixmap(window->display, pixmap);

    return cursor;
}

static void induct_window_apply_cursor(induct_window_t* window, induct_cursor_t cursor)
{
    if (!window->shapeCursorCreated[cursor])
    {
        window->shapeCursorCreated[cursor] = true;
        window->shapeCursors[cursor] = cursor == INDUCT_CURSOR_NONE
            ? induct_window_create_hidden_cursor(window)
            : XCreateFontCursor(window->display, induct_window_cursor_to_xc(cursor));
    }

    if (window->shapeCursors[cursor] == None)
    {
        if (cursor == INDUCT_CURSOR_DEFAULT)
        {
            return;
        }

        induct_window_apply_cursor(window, INDUCT_CURSOR_DEFAULT);
        return;
    }

    XDefineCursor(window->display, window->handle, window->shapeCursors[cursor]);
}

static void induct_window_refresh_edge_cursor(induct_window_t* window)
{
    if (!window->mousePressed && window->mouseInside && window->flags & INDUCT_WINDOW_FLAG_RESIZABLE)
    {
        const induct_window_resize_direction_t direction = induct_window_resize_direction_at(
            window, (int32_t)window->mouseX, (int32_t)window->mouseY);
        if (direction != INDUCT_WINDOW_RESIZE_NONE)
        {
            window->resizeCursorActive = true;
            induct_window_apply_cursor(window, induct_window_get_resize_cursor(direction));
            return;
        }
    }

    if (window->resizeCursorActive)
    {
        window->resizeCursorActive = false;
        if (window->hasCursor)
        {
            induct_window_apply_cursor(window, window->currentCursor);
        }
        else
        {
            XUndefineCursor(window->display, window->handle);
        }
    }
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

static char* induct_window_instance_name(const char* appClass)
{
    const size_t length = strlen(appClass);
    char* instance = malloc(length + 1);
    if (instance == NULL)
    {
        return NULL;
    }

    for (size_t i = 0; i < length; i++)
    {
        const unsigned char c = (unsigned char)appClass[i];
        instance[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : (char)c;
    }
    instance[length] = '\0';
    return instance;
}

static void induct_window_set_metadata(induct_window_t* window, const char* title)
{
    Display* display = window->display;
    Window handle = window->handle;

    XStoreName(display, handle, title);
    XSetIconName(display, handle, title);

    const Atom utf8String = XInternAtom(display, "UTF8_STRING", False);
    const Atom netWmName = XInternAtom(display, "_NET_WM_NAME", False);
    const Atom netWmIconName = XInternAtom(display, "_NET_WM_ICON_NAME", False);
    if (utf8String != None && netWmName != None)
    {
        XChangeProperty(display, handle, netWmName, utf8String, 8, PropModeReplace,
            (const unsigned char*)title, (int)strlen(title));
    }
    if (utf8String != None && netWmIconName != None)
    {
        XChangeProperty(display, handle, netWmIconName, utf8String, 8, PropModeReplace,
            (const unsigned char*)title, (int)strlen(title));
    }

    const char* appClass = title[0] != '\0' ? title : "Induct";

    char* instance = induct_window_instance_name(appClass);
    if (instance != NULL)
    {
        XClassHint classHint = {0};
        classHint.res_name = instance;
        classHint.res_class = (char*)appClass;
        XSetClassHint(display, handle, &classHint);
        free(instance);
    }

    const unsigned long pid = (unsigned long)getpid();
    const Atom pidAtom = XInternAtom(display, "_NET_WM_PID", False);
    if (pidAtom != None)
    {
        XChangeProperty(display, handle, pidAtom, XA_CARDINAL, 32, PropModeReplace,
            (const unsigned char*)&pid, 1);
    }

    char hostname[256];
    if (gethostname(hostname, sizeof(hostname)) == 0)
    {
        hostname[sizeof(hostname) - 1] = '\0';
        const Atom clientMachineAtom = XInternAtom(display, "WM_CLIENT_MACHINE", False);
        if (clientMachineAtom != None)
        {
            XChangeProperty(display, handle, clientMachineAtom, XA_STRING, 8, PropModeReplace,
                (const unsigned char*)hostname, (int)strlen(hostname));
        }
    }

    const Atom windowTypeAtom = XInternAtom(display, "_NET_WM_WINDOW_TYPE", False);
    const Atom normalAtom = XInternAtom(display, "_NET_WM_WINDOW_TYPE_NORMAL", False);
    if (windowTypeAtom != None && normalAtom != None)
    {
        const Atom type = normalAtom;
        XChangeProperty(display, handle, windowTypeAtom, XA_ATOM, 32, PropModeReplace,
            (const unsigned char*)&type, 1);
    }
}

induct_window_t* induct_window_new(reduct_t* reduct, const char* title, int32_t width, int32_t height,
    int32_t minWidth, int32_t minHeight, induct_window_flags_t flags)
{
    assert(title != NULL);

    if (width <= 0 || height <= 0)
    {
        REDUCT_ERROR_THROW(reduct, "window dimensions must be positive");
    }

    if (minWidth < 0 || minHeight < 0)
    {
        REDUCT_ERROR_THROW(reduct, "minimum window dimensions must not be negative");
    }
    if (minWidth >= 1 && width < minWidth)
    {
        width = minWidth;
    }
    if (minHeight >= 1 && height < minHeight)
    {
        height = minHeight;
    }

    induct_window_t* window = (induct_window_t*)calloc(1, sizeof(induct_window_t));
    if (window == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    window->reduct = reduct;
    window->width = width;
    window->height = height;
    window->flags = flags;
    setlocale(LC_CTYPE, "");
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

    induct_window_set_metadata(window, title);
    XSelectInput(window->display, window->handle, INDUCT_X_EVENT_MASK);

    XSizeHints sizeHints;
    memset(&sizeHints, 0, sizeof(sizeHints));
    sizeHints.flags = PMinSize;
    sizeHints.min_width = minWidth >= 1 ? minWidth : 1;
    sizeHints.min_height = minHeight >= 1 ? minHeight : 1;
    XSetWMNormalHints(window->display, window->handle, &sizeHints);

    XSetWindowBackgroundPixmap(window->display, window->handle, None);

    Atom hintsAtom = XInternAtom(window->display, "_MOTIF_WM_HINTS", False);
    if (hintsAtom != None)
    {
        induct_motif_wm_hints_t hints = {0};
        hints.flags = 2; // MWM_HINTS_DECORATIONS
        hints.decorations = 0;
        XChangeProperty(window->display, window->handle, hintsAtom, hintsAtom, 32, PropModeReplace,
            (unsigned char*)&hints, 5);
    }

    window->wmDeleteWindow = XInternAtom(window->display, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(window->display, window->handle, &window->wmDeleteWindow, 1);
    window->netWmState = XInternAtom(window->display, "_NET_WM_STATE", False);
    window->netWmStateMaximizedVert = XInternAtom(window->display, "_NET_WM_STATE_MAXIMIZED_VERT", False);
    window->netWmStateMaximizedHorz = XInternAtom(window->display, "_NET_WM_STATE_MAXIMIZED_HORZ", False);
    window->netWmMoveResize = XInternAtom(window->display, "_NET_WM_MOVERESIZE", False);

    if (XSupportsLocale())
    {
        XSetLocaleModifiers("");
        window->inputMethod = XOpenIM(window->display, NULL, NULL, NULL);
        if (window->inputMethod != NULL)
        {
            window->inputContext = XCreateIC(window->inputMethod, XNInputStyle, XIMPreeditNothing | XIMStatusNothing,
                XNClientWindow, window->handle, XNFocusWindow, window->handle, NULL);

            if (window->inputContext != NULL)
            {
                unsigned long filterEvents = 0;
                if (XGetICValues(window->inputContext, XNFilterEvents, &filterEvents, NULL) == NULL)
                {
                    XSelectInput(window->display, window->handle, INDUCT_X_EVENT_MASK | (long)filterEvents);
                }
            }
        }
    }

    XMapWindow(window->display, window->handle);

    XkbSetDetectableAutoRepeat(window->display, True, NULL);

#ifdef INDUCT_HAVE_XRENDER
    int renderEvent, renderError;
    window->xrender = XRenderQueryExtension(window->display, &renderEvent, &renderError) ? true : false;
#endif

    XSync(window->display, False);
    induct_window_update_maximized(window);

    if (window->inputContext != NULL)
    {
        XSetICFocus(window->inputContext);
    }

    window->gc = XCreateGC(window->display, window->handle, 0, NULL);
    if (window->gc == NULL)
    {
        if (window->inputContext != NULL)
        {
            XDestroyIC(window->inputContext);
        }
        if (window->inputMethod != NULL)
        {
            XCloseIM(window->inputMethod);
        }
        XDestroyWindow(window->display, window->handle);
        XCloseDisplay(window->display);
        free(window);
        REDUCT_ERROR_THROW(reduct, "failed to create GC");
    }

    return window;
}

void induct_window_set_icon(induct_window_t* window, const induct_window_icon_t* icons, size_t count)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(window->handle != (Window)NULL);

    Atom iconAtom = XInternAtom(window->display, "_NET_WM_ICON", False);
    if (iconAtom == None)
    {
        return;
    }

    if (icons == NULL || count == 0)
    {
        XDeleteProperty(window->display, window->handle, iconAtom);
        XFlush(window->display);
        return;
    }

    size_t total = 0;
    for (size_t i = 0; i < count; i++)
    {
        const induct_window_icon_t* icon = &icons[i];
        if (icon->width == 0 || icon->height == 0 || icon->pixels == NULL)
        {
            fprintf(stderr, "induct: window: ignoring an empty window icon\n");
            return;
        }

        if ((size_t)icon->width > SIZE_MAX / (size_t)icon->height)
        {
            fprintf(stderr, "induct: window: window icon dimensions are too large\n");
            return;
        }

        const size_t pixels = (size_t)icon->width * (size_t)icon->height;
        if (total > SIZE_MAX - 2 || pixels > SIZE_MAX - total - 2)
        {
            fprintf(stderr, "induct: window: window icon dimensions are too large\n");
            return;
        }
        total += pixels + 2;
    }

    if (total > (size_t)INT_MAX)
    {
        fprintf(stderr, "induct: window: too many window icon pixels\n");
        return;
    }

    unsigned long* data = malloc(total * sizeof(unsigned long));
    if (data == NULL)
    {
        fprintf(stderr, "induct: window: out of memory while setting the window icon\n");
        return;
    }

    size_t index = 0;
    for (size_t i = 0; i < count; i++)
    {
        const induct_window_icon_t* icon = &icons[i];
        data[index++] = icon->width;
        data[index++] = icon->height;
        for (size_t pixel = 0; pixel < (size_t)icon->width * (size_t)icon->height; pixel++)
        {
            data[index++] = (unsigned long)icon->pixels[pixel].argb;
        }
    }

    XChangeProperty(window->display, window->handle, iconAtom, XA_CARDINAL, 32, PropModeReplace,
        (unsigned char*)data, (int)total);
    free(data);
    XFlush(window->display);
}

void induct_window_free(induct_window_t* window)
{
    assert(window != NULL);

    if (window->display != NULL)
    {
        induct_window_shm_destroy(window);

        for (size_t i = 0; i < INDUCT_CURSOR_COUNT; i++)
        {
            if (window->shapeCursorCreated[i] && window->shapeCursors[i] != None)
            {
                XFreeCursor(window->display, window->shapeCursors[i]);
            }
        }

        if (window->gc != NULL)
        {
            XFreeGC(window->display, window->gc);
        }

        if (window->colormap != (Colormap)NULL)
        {
            XFreeColormap(window->display, window->colormap);
        }

        if (window->inputContext != NULL)
        {
            XDestroyIC(window->inputContext);
        }
        if (window->inputMethod != NULL)
        {
            XCloseIM(window->inputMethod);
        }

        XDestroyWindow(window->display, window->handle);
        XCloseDisplay(window->display);
    }

    free(window);
}

void induct_window_set_cursor(induct_window_t* window, induct_cursor_t cursor)
{
    assert(window != NULL);

    induct_window_refresh_edge_cursor(window);
    if (window->resizeCursorActive)
    {
        return;
    }

    cursor = cursor == INDUCT_CURSOR_INHERIT ? INDUCT_CURSOR_DEFAULT : cursor;

    if (window->hasCursor && window->currentCursor == cursor)
    {
        return;
    }
    window->hasCursor = true;

    induct_window_apply_cursor(window, cursor);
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

void induct_window_minimize(induct_window_t* window)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(window->handle != (Window)NULL);

    XIconifyWindow(window->display, window->handle, DefaultScreen(window->display));
    XFlush(window->display);
}

void induct_window_toggle_maximize(induct_window_t* window)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(window->handle != (Window)NULL);

    induct_window_update_maximized(window);

    induct_window_send_root_message(window, window->netWmState, window->maximized ? 0 : 1,
        (long)window->netWmStateMaximizedVert, (long)window->netWmStateMaximizedHorz,
        1, 0);
}

void induct_window_begin_move(induct_window_t* window)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(window->handle != (Window)NULL);

    if (!(window->flags & INDUCT_WINDOW_FLAG_MOVABLE))
    {
        return;
    }

    induct_window_begin_moveresize(window, 8); // _NET_WM_MOVERESIZE_MOVE
}

void induct_window_begin_resize(induct_window_t* window, induct_window_resize_direction_t direction)
{
    assert(window != NULL);
    assert(window->display != NULL);
    assert(window->handle != (Window)NULL);
    if (direction == INDUCT_WINDOW_RESIZE_NONE)
    {
        return;
    }

    if (!(window->flags & INDUCT_WINDOW_FLAG_RESIZABLE))
    {
        return;
    }

    induct_window_begin_moveresize(window, (long)direction);
}

bool induct_window_is_focused(induct_window_t* window)
{
    assert(window != NULL);
    return window->focused;
}

bool induct_window_is_maximized(induct_window_t* window)
{
    assert(window != NULL);
    return window->maximized;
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

static induct_window_modifiers_t induct_window_modifiers_from_state(unsigned int state)
{
    induct_window_modifiers_t modifiers = INDUCT_WINDOW_MODIFIER_NONE;
    if ((state & ShiftMask) != 0)
    {
        modifiers |= INDUCT_WINDOW_MODIFIER_SHIFT;
    }
    if ((state & ControlMask) != 0)
    {
        modifiers |= INDUCT_WINDOW_MODIFIER_CTRL;
    }
    if ((state & Mod1Mask) != 0)
    {
        modifiers |= INDUCT_WINDOW_MODIFIER_ALT;
    }
    if ((state & Mod4Mask) != 0)
    {
        modifiers |= INDUCT_WINDOW_MODIFIER_SUPER;
    }
    return modifiers;
}

static induct_key_t induct_window_keysym_to_key(KeySym keysym)
{
    if (keysym >= XK_a && keysym <= XK_z)
    {
        return (induct_key_t)(INDUCT_KEY_A + (keysym - XK_a));
    }
    if (keysym >= XK_A && keysym <= XK_Z)
    {
        return (induct_key_t)(INDUCT_KEY_A + (keysym - XK_A));
    }
    if (keysym >= XK_F1 && keysym <= XK_F12)
    {
        return (induct_key_t)(INDUCT_KEY_F1 + (keysym - XK_F1));
    }
    if (keysym >= XK_F13 && keysym <= XK_F24)
    {
        return (induct_key_t)(INDUCT_KEY_F13 + (keysym - XK_F13));
    }

    switch (keysym)
    {
    case XK_1:
    case XK_exclam:
        return INDUCT_KEY_1;
    case XK_2:
    case XK_at:
        return INDUCT_KEY_2;
    case XK_3:
    case XK_numbersign:
        return INDUCT_KEY_3;
    case XK_4:
    case XK_dollar:
        return INDUCT_KEY_4;
    case XK_5:
    case XK_percent:
        return INDUCT_KEY_5;
    case XK_6:
    case XK_asciicircum:
        return INDUCT_KEY_6;
    case XK_7:
    case XK_ampersand:
        return INDUCT_KEY_7;
    case XK_8:
    case XK_asterisk:
        return INDUCT_KEY_8;
    case XK_9:
    case XK_parenleft:
        return INDUCT_KEY_9;
    case XK_0:
    case XK_parenright:
        return INDUCT_KEY_0;
    case XK_minus:
    case XK_underscore:
        return INDUCT_KEY_MINUS;
    case XK_equal:
    case XK_plus:
        return INDUCT_KEY_EQUAL;
    case XK_bracketleft:
    case XK_braceleft:
        return INDUCT_KEY_LEFT_BRACE;
    case XK_bracketright:
    case XK_braceright:
        return INDUCT_KEY_RIGHT_BRACE;
    case XK_backslash:
    case XK_bar:
        return INDUCT_KEY_BACKSLASH;
    case XK_semicolon:
    case XK_colon:
        return INDUCT_KEY_SEMICOLON;
    case XK_apostrophe:
    case XK_quotedbl:
        return INDUCT_KEY_APOSTROPHE;
    case XK_grave:
    case XK_asciitilde:
        return INDUCT_KEY_GRAVE;
    case XK_comma:
    case XK_less:
        return INDUCT_KEY_COMMA;
    case XK_period:
    case XK_greater:
        return INDUCT_KEY_PERIOD;
    case XK_slash:
    case XK_question:
        return INDUCT_KEY_SLASH;
    case XK_space:
    case XK_KP_Space:
        return INDUCT_KEY_SPACE;
    case XK_Return:
    case XK_KP_Enter:
        return INDUCT_KEY_ENTER;
    case XK_Escape:
        return INDUCT_KEY_ESCAPE;
    case XK_BackSpace:
        return INDUCT_KEY_BACKSPACE;
    case XK_Tab:
    case XK_ISO_Left_Tab:
    case XK_KP_Tab:
        return INDUCT_KEY_TAB;
    case XK_Caps_Lock:
        return INDUCT_KEY_CAPS_LOCK;
    case XK_Print:
        return INDUCT_KEY_PRINT_SCREEN;
    case XK_Scroll_Lock:
        return INDUCT_KEY_SCROLL_LOCK;
    case XK_Pause:
        return INDUCT_KEY_PAUSE;
    case XK_Insert:
        return INDUCT_KEY_INSERT;
    case XK_Home:
        return INDUCT_KEY_HOME;
    case XK_Prior:
        return INDUCT_KEY_PAGE_UP;
    case XK_Delete:
        return INDUCT_KEY_DELETE;
    case XK_End:
        return INDUCT_KEY_END;
    case XK_Next:
        return INDUCT_KEY_PAGE_DOWN;
    case XK_Right:
        return INDUCT_KEY_RIGHT;
    case XK_Left:
        return INDUCT_KEY_LEFT;
    case XK_Down:
        return INDUCT_KEY_DOWN;
    case XK_Up:
        return INDUCT_KEY_UP;
    case XK_Num_Lock:
        return INDUCT_KEY_NUM_LOCK;
    case XK_KP_Divide:
        return INDUCT_KEY_KP_SLASH;
    case XK_KP_Multiply:
        return INDUCT_KEY_KP_ASTERISK;
    case XK_KP_Subtract:
        return INDUCT_KEY_KP_MINUS;
    case XK_KP_Add:
        return INDUCT_KEY_KP_PLUS;
    case XK_KP_0:
        return INDUCT_KEY_KP_0;
    case XK_KP_1:
        return INDUCT_KEY_KP_1;
    case XK_KP_2:
        return INDUCT_KEY_KP_2;
    case XK_KP_3:
        return INDUCT_KEY_KP_3;
    case XK_KP_4:
        return INDUCT_KEY_KP_4;
    case XK_KP_5:
        return INDUCT_KEY_KP_5;
    case XK_KP_6:
        return INDUCT_KEY_KP_6;
    case XK_KP_7:
        return INDUCT_KEY_KP_7;
    case XK_KP_8:
        return INDUCT_KEY_KP_8;
    case XK_KP_9:
        return INDUCT_KEY_KP_9;
    case XK_KP_Decimal:
    case XK_KP_Separator:
        return INDUCT_KEY_KP_PERIOD;
    case XK_KP_Equal:
        return INDUCT_KEY_KP_EQUAL;
    case XK_Menu:
        return INDUCT_KEY_MENU;
    case XK_Help:
        return INDUCT_KEY_HELP;
    case XK_Control_L:
        return INDUCT_KEY_LEFT_CTRL;
    case XK_Shift_L:
        return INDUCT_KEY_LEFT_SHIFT;
    case XK_Alt_L:
    case XK_Meta_L:
        return INDUCT_KEY_LEFT_ALT;
    case XK_Super_L:
    case XK_Hyper_L:
        return INDUCT_KEY_LEFT_SUPER;
    case XK_Control_R:
        return INDUCT_KEY_RIGHT_CTRL;
    case XK_Shift_R:
        return INDUCT_KEY_RIGHT_SHIFT;
    case XK_Alt_R:
    case XK_Meta_R:
    case XK_ISO_Level3_Shift:
    case XK_Mode_switch:
        return INDUCT_KEY_RIGHT_ALT;
    case XK_Super_R:
    case XK_Hyper_R:
        return INDUCT_KEY_RIGHT_SUPER;
    default:
        return INDUCT_KEY_NONE;
    }
}

static void induct_window_push_text(induct_window_t* window, const char* text, size_t textLength)
{
    if (!induct_utf8_validate(text, textLength))
    {
        return;
    }

    induct_window_event_t event = {0};
    event.type = INDUCT_WINDOW_EVENT_TEXT;
    size_t used = 0;
    size_t offset = 0;

    while (offset < textLength)
    {
        uint32_t codepoint = 0;
        size_t length = 0;
        if (!induct_utf8_decode(text + offset, textLength - offset, &codepoint, &length))
        {
            return;
        }
        offset += length;

        if (codepoint < 0x20u || (codepoint >= 0x7Fu && codepoint <= 0x9Fu))
        {
            continue;
        }

        char encoded[4];
        const size_t encodedLength = induct_utf8_encode(codepoint, encoded);
        if (encodedLength == 0)
        {
            continue;
        }

        if (used + encodedLength > sizeof(event.text.text))
        {
            event.text.textLength = used;
            induct_window_push_event(window, &event);
            used = 0;
        }

        memcpy(event.text.text + used, encoded, encodedLength);
        used += encodedLength;
    }

    if (used > 0)
    {
        event.text.textLength = used;
        induct_window_push_event(window, &event);
    }
}

static void induct_window_retrieve_text(induct_window_t* window, XKeyEvent* key, induct_window_modifiers_t modifiers)
{
    if ((modifiers & (INDUCT_WINDOW_MODIFIER_CTRL | INDUCT_WINDOW_MODIFIER_ALT | INDUCT_WINDOW_MODIFIER_SUPER)) != 0)
    {
        return;
    }

    char buffer[256] = {0};
    int length = 0;

    bool hasText = false;
    if (window->inputContext != NULL)
    {
        Status status = XLookupNone;
        KeySym keysym = NoSymbol;
        length = Xutf8LookupString(window->inputContext, key, buffer, (int)sizeof(buffer) - 1, &keysym, &status);
        hasText = status == XLookupChars || status == XLookupBoth;
    }

    if (!hasText)
    {
        KeySym keysym = NoSymbol;
        length = XLookupString(key, buffer, (int)sizeof(buffer) - 1, &keysym, NULL);
    }

    if (length <= 0 || (size_t)length >= sizeof(buffer))
    {
        return;
    }

    if (!induct_utf8_validate(buffer, (size_t)length))
    {
        return;
    }

    induct_window_push_text(window, buffer, (size_t)length);
}

static void induct_window_push_key(induct_window_t* window, XKeyEvent* key, bool pressed)
{
    const induct_window_modifiers_t modifiers = induct_window_modifiers_from_state((unsigned int)key->state);

    KeySym keysym = NoSymbol;
    unsigned int consumedModifiers = 0;
    if (!XkbLookupKeySym(window->display, key->keycode, (unsigned int)key->state, &consumedModifiers, &keysym))
    {
        keysym = XLookupKeysym(key, 0);
    }

    const induct_key_t keyId = keysym != NoSymbol ? induct_window_keysym_to_key(keysym) : INDUCT_KEY_NONE;
    if (keyId != INDUCT_KEY_NONE)
    {
        induct_window_event_t event = {0};
        event.type = INDUCT_WINDOW_EVENT_KEY;
        event.key.pressed = pressed;
        event.key.key = keyId;
        event.key.modifiers = modifiers;
        induct_window_push_event(window, &event);
    }

    if (pressed)
    {
        induct_window_retrieve_text(window, key, modifiers);
    }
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
        if (window->inputContext != NULL && XFilterEvent(&event, window->handle))
        {
            // ibus for some reason does weird stuff like reporting key events as filtered even tho it isent.
            if (event.type != KeyPress && event.type != KeyRelease)
            {
                continue;
            }
        }
        switch (event.type)
        {
        case ClientMessage:
            if ((Atom)event.xclient.data.l[0] == window->wmDeleteWindow)
            {
                window->shouldClose = true;
            }
            break;
        case FocusIn:
            window->focused = true;
            if (window->inputContext != NULL)
            {
                XSetICFocus(window->inputContext);
            }
            break;
        case FocusOut:
            window->focused = false;
            if (window->inputContext != NULL)
            {
                XUnsetICFocus(window->inputContext);
            }
            break;
        case PropertyNotify:
            if (event.xproperty.atom == window->netWmState)
            {
                induct_window_update_maximized(window);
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
            induct_window_refresh_edge_cursor(window);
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

            if (event.xbutton.button == Button1)
            {
                const induct_window_resize_direction_t direction =
                    induct_window_resize_direction_at(window, event.xbutton.x, event.xbutton.y);
                if (direction != INDUCT_WINDOW_RESIZE_NONE)
                {
                    induct_window_begin_resize(window, direction);
                    break;
                }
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

            window->mouseX = (double)event.xcrossing.x;
            window->mouseY = (double)event.xcrossing.y;
            window->mouseInside = true;
            induct_window_refresh_edge_cursor(window);
            break;
        }
        case LeaveNotify:
        {
            induct_window_event_t leave = {0};
            leave.type = INDUCT_WINDOW_EVENT_LEAVE;
            induct_window_push_event(window, &leave);

            window->mouseInside = false;
            induct_window_refresh_edge_cursor(window);
            break;
        }
        case ConfigureNotify:
            window->width = event.xconfigure.width;
            window->height = event.xconfigure.height;
            induct_window_refresh_edge_cursor(window);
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
