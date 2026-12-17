#ifndef INDUCT_WINDOW_H
#define INDUCT_WINDOW_H 1

#include <reduct/reduct.h>

#include <induct/pixel.h>
#include <induct/rect.h>

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#error "Windows not supported"
#elif defined(__linux__)
#define INDUCT_PLATFORM_LINUX 1
#elif defined(__APPLE__)
#error "Apple not supported"
#else
#error "Unsupported platform"
#endif

/**
 * @file window.h
 * @brief Window Abstraction
 * @defgroup Window Platform
 *
 * @todo Implement Windows and macOS support.
 *
 * @{
 */

/**
 * @brief Hidden window structure.
 * @struct induct_window_t
 */
typedef struct induct_window induct_window_t;

/**
 * @brief Snapshot of the current input state.
 * @struct induct_window_input_t
 */
typedef struct induct_window_input
{
    double mouseX;
    double mouseY;
    bool mousePressed;
    bool mouseInside;
} induct_window_input_t;

/**
 * @brief Cursor shapes.
 * @enum induct_cursor_shape_t
 *
 * @see [CSS Basic User Interface Module Level 4](https://drafts.csswg.org/css-ui-4/#cursor),
 */
typedef enum induct_cursor_shape
{
    INDUCT_CURSOR_INHERIT,
    INDUCT_CURSOR_AUTO,
    INDUCT_CURSOR_DEFAULT,
    INDUCT_CURSOR_NONE,
    INDUCT_CURSOR_CONTEXT_MENU,
    INDUCT_CURSOR_HELP,
    INDUCT_CURSOR_POINTER,
    INDUCT_CURSOR_PROGRESS,
    INDUCT_CURSOR_WAIT,
    INDUCT_CURSOR_CELL,
    INDUCT_CURSOR_CROSSHAIR,
    INDUCT_CURSOR_TEXT,
    INDUCT_CURSOR_VERTICAL_TEXT,
    INDUCT_CURSOR_ALIAS,
    INDUCT_CURSOR_COPY,
    INDUCT_CURSOR_MOVE,
    INDUCT_CURSOR_NO_DROP,
    INDUCT_CURSOR_NOT_ALLOWED,
    INDUCT_CURSOR_GRAB,
    INDUCT_CURSOR_GRABBING,
    INDUCT_CURSOR_E_RESIZE,
    INDUCT_CURSOR_N_RESIZE,
    INDUCT_CURSOR_NE_RESIZE,
    INDUCT_CURSOR_NW_RESIZE,
    INDUCT_CURSOR_S_RESIZE,
    INDUCT_CURSOR_SE_RESIZE,
    INDUCT_CURSOR_SW_RESIZE,
    INDUCT_CURSOR_W_RESIZE,
    INDUCT_CURSOR_EW_RESIZE,
    INDUCT_CURSOR_NS_RESIZE,
    INDUCT_CURSOR_NESW_RESIZE,
    INDUCT_CURSOR_NWSE_RESIZE,
    INDUCT_CURSOR_COL_RESIZE,
    INDUCT_CURSOR_ROW_RESIZE,
    INDUCT_CURSOR_ALL_SCROLL,
    INDUCT_CURSOR_ZOOM_IN,
    INDUCT_CURSOR_ZOOM_OUT,
    INDUCT_CURSOR_COUNT
} induct_cursor_shape_t;

/**
 * @brief Cursor request, sent to the platform when the pointer moves.
 * @struct induct_cursor_t
 *
 */
typedef struct induct_cursor
{
    induct_cursor_shape_t shape; ///< The shape, or the fallback shape when an image is set.
    const char* image;           ///< Path to a cursor image, or `NULL` to use the shape.
    double hotspotX;             ///< The hotspot in image pixels, clamped by the backend.
    double hotspotY;             ///< The hotspot in image pixels, clamped by the backend.
} induct_cursor_t;

/**
 * @brief Keyboard modifier flags.
 * @enum induct_window_modifiers_t
 *
 * Bitmask of the modifiers held during a key event.
 */
typedef enum induct_window_modifiers
{
    INDUCT_WINDOW_MODIFIER_NONE = 0,
    INDUCT_WINDOW_MODIFIER_SHIFT = 1 << 0,
    INDUCT_WINDOW_MODIFIER_CTRL = 1 << 1,
    INDUCT_WINDOW_MODIFIER_ALT = 1 << 2,
    INDUCT_WINDOW_MODIFIER_SUPER = 1 << 3,
} induct_window_modifiers_t;

/**
 * @brief Maximum number of events buffered by a single call to `induct_window_poll_events()`.
 *
 * Events will be dropped when the queue is full.
 */
#define INDUCT_WINDOW_MAX_EVENTS 64

/**
 * @brief Window event types.
 * @enum induct_window_event_type_t
 */
typedef enum induct_window_event_type
{
    INDUCT_WINDOW_EVENT_NONE = 0,
    INDUCT_WINDOW_EVENT_MOTION, ///< The pointer moved.
    INDUCT_WINDOW_EVENT_BUTTON, ///< A button was pressed or released.
    INDUCT_WINDOW_EVENT_KEY,    ///< A key was pressed or released.
    INDUCT_WINDOW_EVENT_WHEEL,  ///< The wheel was scrolled.
    INDUCT_WINDOW_EVENT_ENTER,  ///< The pointer entered the window.
    INDUCT_WINDOW_EVENT_LEAVE,  ///< The pointer left the window.
} induct_window_event_type_t;

/**
 * @brief Keyboard keys.
 * @enum induct_key_t
 *
 * Platform independent key identifiers. Printable ASCII keys (letters, digits and punctuation) are
 * identified by their ASCII code point, while non-printable keys are assigned values from 128 and up.
 */
typedef enum induct_key
{
    INDUCT_KEY_NONE = 0,
    INDUCT_KEY_BACKSPACE = 128, ///< The backspace key.
    INDUCT_KEY_TAB,             ///< The tab key.
    INDUCT_KEY_ENTER,           ///< The enter/return key.
    INDUCT_KEY_ESCAPE,          ///< The escape key.
    INDUCT_KEY_HOME,            ///< The home key.
    INDUCT_KEY_LEFT,            ///< The left arrow key.
    INDUCT_KEY_UP,              ///< The up arrow key.
    INDUCT_KEY_RIGHT,           ///< The right arrow key.
    INDUCT_KEY_DOWN,            ///< The down arrow key.
    INDUCT_KEY_PAGE_UP,         ///< The page up key.
    INDUCT_KEY_PAGE_DOWN,       ///< The page down key.
    INDUCT_KEY_END,             ///< The end key.
    INDUCT_KEY_DELETE,          ///< The delete key.
    INDUCT_KEY_F1,              ///< The F1 key.
    INDUCT_KEY_F2,              ///< The F2 key.
    INDUCT_KEY_F3,              ///< The F3 key.
    INDUCT_KEY_F4,              ///< The F4 key.
    INDUCT_KEY_F5,              ///< The F5 key.
    INDUCT_KEY_F6,              ///< The F6 key.
    INDUCT_KEY_F7,              ///< The F7 key.
    INDUCT_KEY_F8,              ///< The F8 key.
    INDUCT_KEY_F9,              ///< The F9 key.
    INDUCT_KEY_F10,             ///< The F10 key.
    INDUCT_KEY_F11,             ///< The F11 key.
    INDUCT_KEY_F12,             ///< The F12 key.
} induct_key_t;

/**
 * @brief Discrete input event produced by the platform.
 * @struct induct_window_event_t
 */
typedef struct induct_window_event
{
    induct_window_event_type_t type;
    union {
        struct
        {
            double x;
            double y;
        } motion;
        struct
        {
            double x;
            double y;
            bool pressed;
            uint32_t button;
        } button;
        struct
        {
            bool pressed;
            induct_key_t key; ///< Platform independent key identifier.
            induct_window_modifiers_t modifiers;
            char text[8];        ///< The printable UTF-8 text the key press produced.
            uint32_t textLength; ///< The length of the text in bytes.
        } key;
        struct
        {
            double x;
            double y;
            double z; ///< Vertical scroll delta, positive scrolls towards the end of the content.
        } wheel;
    };
} induct_window_event_t;

/**
 * @brief Allocate and initialize a new window.
 *
 * @warning The window will not be collected by the garbage collector and must be manually freed.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param title The title of the window.
 * @param width The initial width of the window.
 * @param height The initial height of the window.
 * @return Pointer to the created window.
 */
induct_window_t* induct_window_new(reduct_t* reduct, const char* title, int32_t width, int32_t height);

/**
 * @brief Deallocate and deinitialize a window.
 *
 * @param window The window to free.
 */
void induct_window_free(induct_window_t* window);

/**
 * @brief Set the cursor of the window.
 *
 * The request is a shape, an image with a hotspot, or both, in which case the image is used and the shape is the
 * fallback when the image cannot be loaded. Backends ignore a request identical to the one already applied, so calling
 * this every frame is cheap. `INDUCT_CURSOR_INHERIT` is treated as `INDUCT_CURSOR_DEFAULT`.
 *
 * @param window The window instance.
 * @param cursor The cursor request.
 */
void induct_window_set_cursor(induct_window_t* window, const induct_cursor_t* cursor);

/**
 * @brief Check if the window should close.
 *
 * @param window The window instance.
 * @return `true` if the window should close, `false` otherwise.
 */
bool induct_window_should_close(induct_window_t* window);

/**
 * @brief Set the window to close.
 *
 * @param window The window instance.
 */
void induct_window_close(induct_window_t* window);

/**
 * @brief Get the currently cached size of the window.
 *
 * @param window The window instance.
 * @param width Pointer to store the width.
 * @param height Pointer to store the height.
 */
void induct_window_get_size(induct_window_t* window, int32_t* width, int32_t* height);

/**
 * @brief Get the reduct structure associated with the window.
 *
 * @param window The window instance.
 * @return Pointer to the associated reduct instance.
 */
reduct_t* induct_window_get_reduct(induct_window_t* window);

/**
 * @brief Blit pixel data directly to the window's surface.
 *
 * @param window The window instance.
 * @param pixels The raw pixel data to blit.
 * @param src The source rectangle within the pixel data.
 * @param dest The destination rectangle on the window.
 */
void induct_window_blit(induct_window_t* window, induct_pixel_t* pixels, induct_rect_t src, induct_rect_t dest);

/**
 * @brief Poll for window events.
 *
 * @param window The window instance.
 * @param timeout The maximum time to wait for events in nanoseconds.
 */
void induct_window_poll_events(induct_window_t* window, uint64_t timeout);

/**
 * @brief Get the current input state of the window.
 *
 * @param window The window instance.
 * @param input Pointer to an `induct_window_input_t` structure to fill.
 */
void induct_window_get_input(induct_window_t* window, induct_window_input_t* input);

/**
 * @brief Get the events collected by the last call to `induct_window_poll_events()`.
 *
 * The returned array is only valid until the next call to `induct_window_poll_events()`.
 *
 * @param window The window instance.
 * @param count Output pointer to store the number of events at, can be `NULL`.
 * @return Array of events collected by the last poll, or `NULL` if no events were collected.
 */
const induct_window_event_t* induct_window_get_events(induct_window_t* window, size_t* count);

#define INDUCT_NSEC_PER_SEC 1000000000ULL ///< Number of nanoseconds per second.

/**
 * @brief Get the current monotonic wall time.
 *
 * @param window The window instance, not used but some platforms might want it.
 * @return The current monotonic time in nanoseconds.
 */
uint64_t induct_window_now(induct_window_t* window);

/** @} */

#endif