#pragma once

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
 * The window abstraction provides a generic API regardless of what platform is being targeted, Linux/X11, PatchworkOS, etc.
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
 * @enum induct_cursor_t
 *
 * @see [CSS Basic User Interface Module Level 4](https://drafts.csswg.org/css-ui-4/#cursor),
 */
typedef enum induct_cursor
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
 * @brief Directions for window resizing.
 * @enum induct_window_resize_direction_t
 */
typedef enum induct_window_resize_direction
{
    INDUCT_WINDOW_RESIZE_NONE = -1,
    INDUCT_WINDOW_RESIZE_TOP_LEFT = 0,
    INDUCT_WINDOW_RESIZE_TOP = 1,
    INDUCT_WINDOW_RESIZE_TOP_RIGHT = 2,
    INDUCT_WINDOW_RESIZE_RIGHT = 3,
    INDUCT_WINDOW_RESIZE_BOTTOM_RIGHT = 4,
    INDUCT_WINDOW_RESIZE_BOTTOM = 5,
    INDUCT_WINDOW_RESIZE_BOTTOM_LEFT = 6,
    INDUCT_WINDOW_RESIZE_LEFT = 7,
} induct_window_resize_direction_t;

/**
 * @brief Window event types.
 * @enum induct_window_event_type_t
 */
typedef enum induct_window_event_type
{
    INDUCT_WINDOW_EVENT_NONE = 0,
    INDUCT_WINDOW_EVENT_MOTION, ///< The pointer moved.
    INDUCT_WINDOW_EVENT_BUTTON, ///< A button was pressed or released.
    INDUCT_WINDOW_EVENT_KEY,    ///< A key was pressed or released. Identifies a key, not text.
    INDUCT_WINDOW_EVENT_WHEEL,  ///< The wheel was scrolled.
    INDUCT_WINDOW_EVENT_ENTER,  ///< The pointer entered the window.
    INDUCT_WINDOW_EVENT_LEAVE,  ///< The pointer left the window.
    INDUCT_WINDOW_EVENT_TEXT,   ///< Committed UTF-8 text input arrived.
} induct_window_event_type_t;

/**
 * @brief Capacity of an `INDUCT_WINDOW_EVENT_TEXT` text buffer in bytes.
 */
#define INDUCT_WINDOW_TEXT_MAX 32

/**
 * @brief Keyboard keys.
 * @enum induct_key_t
 *
 * Platform independent key identifiers using the USB HID values.
 *
 * The values match the USB HID usage IDs used by PatchworkOS. 
 */
typedef enum induct_key
{
    INDUCT_KEY_NONE = 0x00, ///< No key.
    INDUCT_KEY_A = 0x04, ///< Key A
    INDUCT_KEY_B = 0x05, ///< Key B
    INDUCT_KEY_C = 0x06, ///< Key C
    INDUCT_KEY_D = 0x07, ///< Key D
    INDUCT_KEY_E = 0x08, ///< Key E
    INDUCT_KEY_F = 0x09, ///< Key F
    INDUCT_KEY_G = 0x0A, ///< Key G
    INDUCT_KEY_H = 0x0B, ///< Key H
    INDUCT_KEY_I = 0x0C, ///< Key I
    INDUCT_KEY_J = 0x0D, ///< Key J
    INDUCT_KEY_K = 0x0E, ///< Key K
    INDUCT_KEY_L = 0x0F, ///< Key L
    INDUCT_KEY_M = 0x10, ///< Key M
    INDUCT_KEY_N = 0x11, ///< Key N
    INDUCT_KEY_O = 0x12, ///< Key O
    INDUCT_KEY_P = 0x13, ///< Key P
    INDUCT_KEY_Q = 0x14, ///< Key Q
    INDUCT_KEY_R = 0x15, ///< Key R
    INDUCT_KEY_S = 0x16, ///< Key S
    INDUCT_KEY_T = 0x17, ///< Key T
    INDUCT_KEY_U = 0x18, ///< Key U
    INDUCT_KEY_V = 0x19, ///< Key V
    INDUCT_KEY_W = 0x1A, ///< Key W
    INDUCT_KEY_X = 0x1B, ///< Key X
    INDUCT_KEY_Y = 0x1C, ///< Key Y
    INDUCT_KEY_Z = 0x1D, ///< Key Z
    INDUCT_KEY_1 = 0x1E, ///< Key 1
    INDUCT_KEY_2 = 0x1F, ///< Key 2
    INDUCT_KEY_3 = 0x20, ///< Key 3
    INDUCT_KEY_4 = 0x21, ///< Key 4
    INDUCT_KEY_5 = 0x22, ///< Key 5
    INDUCT_KEY_6 = 0x23, ///< Key 6
    INDUCT_KEY_7 = 0x24, ///< Key 7
    INDUCT_KEY_8 = 0x25, ///< Key 8
    INDUCT_KEY_9 = 0x26, ///< Key 9
    INDUCT_KEY_0 = 0x27, ///< Key 0
    INDUCT_KEY_ENTER = 0x28, ///< Enter key
    INDUCT_KEY_ESCAPE = 0x29, ///< Escape key
    INDUCT_KEY_BACKSPACE = 0x2A, ///< Backspace key
    INDUCT_KEY_TAB = 0x2B, ///< Tab key
    INDUCT_KEY_SPACE = 0x2C, ///< Space key
    INDUCT_KEY_MINUS = 0x2D, ///< Minus key
    INDUCT_KEY_EQUAL = 0x2E, ///< Equal key
    INDUCT_KEY_LEFT_BRACE = 0x2F, ///< Left brace key
    INDUCT_KEY_RIGHT_BRACE = 0x30, ///< Right brace key
    INDUCT_KEY_BACKSLASH = 0x31, ///< Backslash key
    INDUCT_KEY_HASHTILDE = 0x32, ///< Hashtilde key
    INDUCT_KEY_SEMICOLON = 0x33, ///< Semicolon key
    INDUCT_KEY_APOSTROPHE = 0x34, ///< Apostrophe key
    INDUCT_KEY_GRAVE = 0x35, ///< Grave accent key
    INDUCT_KEY_COMMA = 0x36, ///< Comma key
    INDUCT_KEY_PERIOD = 0x37, ///< Period key
    INDUCT_KEY_SLASH = 0x38, ///< Slash key
    INDUCT_KEY_CAPS_LOCK = 0x39, ///< Caps Lock key
    INDUCT_KEY_F1 = 0x3A, ///< F1 key
    INDUCT_KEY_F2 = 0x3B, ///< F2 key
    INDUCT_KEY_F3 = 0x3C, ///< F3 key
    INDUCT_KEY_F4 = 0x3D, ///< F4 key
    INDUCT_KEY_F5 = 0x3E, ///< F5 key
    INDUCT_KEY_F6 = 0x3F, ///< F6 key
    INDUCT_KEY_F7 = 0x40, ///< F7 key
    INDUCT_KEY_F8 = 0x41, ///< F8 key
    INDUCT_KEY_F9 = 0x42, ///< F9 key
    INDUCT_KEY_F10 = 0x43, ///< F10 key
    INDUCT_KEY_F11 = 0x44, ///< F11 key
    INDUCT_KEY_F12 = 0x45, ///< F12 key
    INDUCT_KEY_SYSRQ = 0x46, ///< SysRq key
    INDUCT_KEY_PRINT_SCREEN = 0x46, ///< Print Screen key
    INDUCT_KEY_SCROLL_LOCK = 0x47, ///< Scroll Lock key
    INDUCT_KEY_PAUSE = 0x48, ///< Pause key
    INDUCT_KEY_INSERT = 0x49, ///< Insert key
    INDUCT_KEY_HOME = 0x4A, ///< Home key
    INDUCT_KEY_PAGE_UP = 0x4B, ///< Page Up key
    INDUCT_KEY_DELETE = 0x4C, ///< Delete key
    INDUCT_KEY_END = 0x4D, ///< End key
    INDUCT_KEY_PAGE_DOWN = 0x4E, ///< Page Down key
    INDUCT_KEY_RIGHT = 0x4F, ///< Right arrow key
    INDUCT_KEY_LEFT = 0x50, ///< Left arrow key
    INDUCT_KEY_DOWN = 0x51, ///< Down arrow key
    INDUCT_KEY_UP = 0x52, ///< Up arrow key
    INDUCT_KEY_NUM_LOCK = 0x53, ///< Num Lock key
    INDUCT_KEY_KP_SLASH = 0x54, ///< Keypad Slash
    INDUCT_KEY_KP_ASTERISK = 0x55, ///< Keypad Asterisk
    INDUCT_KEY_KP_MINUS = 0x56, ///< Keypad Minus
    INDUCT_KEY_KP_PLUS = 0x57, ///< Keypad Plus
    INDUCT_KEY_KP_ENTER = 0x58, ///< Keypad Enter
    INDUCT_KEY_KP_1 = 0x59, ///< Keypad 1
    INDUCT_KEY_KP_2 = 0x5A, ///< Keypad 2
    INDUCT_KEY_KP_3 = 0x5B, ///< Keypad 3
    INDUCT_KEY_KP_4 = 0x5C, ///< Keypad 4
    INDUCT_KEY_KP_5 = 0x5D, ///< Keypad 5
    INDUCT_KEY_KP_6 = 0x5E, ///< Keypad 6
    INDUCT_KEY_KP_7 = 0x5F, ///< Keypad 7
    INDUCT_KEY_KP_8 = 0x60, ///< Keypad 8
    INDUCT_KEY_KP_9 = 0x61, ///< Keypad 9
    INDUCT_KEY_KP_0 = 0x62, ///< Keypad 0
    INDUCT_KEY_KP_PERIOD = 0x63, ///< Keypad Period
    INDUCT_KEY_102ND = 0x64, ///< 102nd key
    INDUCT_KEY_COMPOSE = 0x65, ///< Compose key
    INDUCT_KEY_MENU = 0x65, ///< Menu / Application key
    INDUCT_KEY_POWER = 0x66, ///< Power key
    INDUCT_KEY_KP_EQUAL = 0x67, ///< Keypad Equal
    INDUCT_KEY_F13 = 0x68, ///< F13 key
    INDUCT_KEY_F14 = 0x69, ///< F14 key
    INDUCT_KEY_F15 = 0x6A, ///< F15 key
    INDUCT_KEY_F16 = 0x6B, ///< F16 key
    INDUCT_KEY_F17 = 0x6C, ///< F17 key
    INDUCT_KEY_F18 = 0x6D, ///< F18 key
    INDUCT_KEY_F19 = 0x6E, ///< F19 key
    INDUCT_KEY_F20 = 0x6F, ///< F20 key
    INDUCT_KEY_F21 = 0x70, ///< F21 key
    INDUCT_KEY_F22 = 0x71, ///< F22 key
    INDUCT_KEY_F23 = 0x72, ///< F23 key
    INDUCT_KEY_F24 = 0x73, ///< F24 key
    INDUCT_KEY_OPEN = 0x74, ///< Open key
    INDUCT_KEY_HELP = 0x75, ///< Help key
    INDUCT_KEY_PROPS = 0x76, ///< Props key
    INDUCT_KEY_FRONT = 0x77, ///< Front key
    INDUCT_KEY_STOP = 0x78, ///< Stop key
    INDUCT_KEY_AGAIN = 0x79, ///< Again key
    INDUCT_KEY_UNDO = 0x7A, ///< Undo key
    INDUCT_KEY_CUT = 0x7B, ///< Cut key
    INDUCT_KEY_COPY = 0x7C, ///< Copy key
    INDUCT_KEY_PASTE = 0x7D, ///< Paste key
    INDUCT_KEY_FIND = 0x7E, ///< Find key
    INDUCT_KEY_MUTE = 0x7F, ///< Mute key
    INDUCT_KEY_VOLUME_UP = 0x80, ///< Volume Up key
    INDUCT_KEY_VOLUME_DOWN = 0x81, ///< Volume Down key
    INDUCT_KEY_LOCKING_CAPS_LOCK = 0x82, ///< Locking Caps Lock key
    INDUCT_KEY_LOCKING_NUM_LOCK = 0x83, ///< Locking Num Lock key
    INDUCT_KEY_LOCKING_SCROLL_LOCK = 0x84, ///< Locking Scroll Lock key
    INDUCT_KEY_KP_COMMA = 0x85, ///< Keypad Comma
    INDUCT_KEY_KP_EQUAL_SIGN = 0x86, ///< Keypad Equal Sign
    INDUCT_KEY_RO = 0x87, ///< RO key
    INDUCT_KEY_KATAKANAHIRAGANA = 0x88, ///< Katakana/Hiragana key
    INDUCT_KEY_YEN = 0x89, ///< Yen key
    INDUCT_KEY_HENKAN = 0x8A, ///< Henkan key
    INDUCT_KEY_MUHENKAN = 0x8B, ///< Muhenkan key
    INDUCT_KEY_KP_JPCOMMA = 0x8C, ///< Keypad Japanese Comma
    INDUCT_KEY_INTERNATIONAL7 = 0x8D, ///< International 7 key
    INDUCT_KEY_INTERNATIONAL8 = 0x8E, ///< International 8 key
    INDUCT_KEY_INTERNATIONAL9 = 0x8F, ///< International 9 key
    INDUCT_KEY_HANGEUL = 0x90, ///< Hangeul key
    INDUCT_KEY_HANJA = 0x91, ///< Hanja key
    INDUCT_KEY_KATAKANA = 0x92, ///< Katakana key
    INDUCT_KEY_HIRAGANA = 0x93, ///< Hiragana key
    INDUCT_KEY_ZENKAKUHANKAKU = 0x94, ///< Zenkaku/Hankaku key
    INDUCT_KEY_LANG6 = 0x95, ///< Language 6 key
    INDUCT_KEY_LANG7 = 0x96, ///< Language 7 key
    INDUCT_KEY_LANG8 = 0x97, ///< Language 8 key
    INDUCT_KEY_LANG9 = 0x98, ///< Language 9 key
    INDUCT_KEY_ALTERNATE_ERASE = 0x99, ///< Alternate Erase key
    INDUCT_KEY_SYSREQ = 0x9A, ///< SysReq key
    INDUCT_KEY_CANCEL = 0x9B, ///< Cancel key
    INDUCT_KEY_CLEAR = 0x9C, ///< Clear key
    INDUCT_KEY_PRIOR = 0x9D, ///< Prior key
    INDUCT_KEY_RETURN = 0x9E, ///< Return key
    INDUCT_KEY_SEPARATOR = 0x9F, ///< Separator key
    INDUCT_KEY_OUT = 0xA0, ///< Out key
    INDUCT_KEY_OPER = 0xA1, ///< Oper key
    INDUCT_KEY_CLEAR_AGAIN = 0xA2, ///< Clear Again key
    INDUCT_KEY_CRSEL_PROPS = 0xA3, ///< CrSel/Props key
    INDUCT_KEY_EXSEL = 0xA4, ///< ExSel key
    INDUCT_KEY_KP_00 = 0xB0, ///< Keypad 00
    INDUCT_KEY_KP_000 = 0xB1, ///< Keypad 000
    INDUCT_KEY_THOUSANDS_SEPARATOR = 0xB2, ///< Thousands Separator key
    INDUCT_KEY_DECIMAL_SEPARATOR = 0xB3, ///< Decimal Separator key
    INDUCT_KEY_CURRENCY_UNIT = 0xB4, ///< Currency Unit key
    INDUCT_KEY_CURRENCY_SUBUNIT = 0xB5, ///< Currency Subunit key
    INDUCT_KEY_KP_LEFT_PAREN = 0xB6, ///< Keypad Left Parenthesis
    INDUCT_KEY_KP_RIGHT_PAREN = 0xB7, ///< Keypad Right Parenthesis
    INDUCT_KEY_KP_LEFT_BRACE = 0xB8, ///< Keypad Left Brace
    INDUCT_KEY_KP_RIGHT_BRACE = 0xB9, ///< Keypad Right Brace
    INDUCT_KEY_KP_TAB = 0xBA, ///< Keypad Tab
    INDUCT_KEY_KP_BACKSPACE = 0xBB, ///< Keypad Backspace
    INDUCT_KEY_KP_A = 0xBC, ///< Keypad A
    INDUCT_KEY_KP_B = 0xBD, ///< Keypad B
    INDUCT_KEY_KP_C = 0xBE, ///< Keypad C
    INDUCT_KEY_KP_D = 0xBF, ///< Keypad D
    INDUCT_KEY_KP_E = 0xC0, ///< Keypad E
    INDUCT_KEY_KP_F = 0xC1, ///< Keypad F
    INDUCT_KEY_KP_XOR = 0xC2, ///< Keypad XOR
    INDUCT_KEY_KP_CARET = 0xC3, ///< Keypad Caret
    INDUCT_KEY_KP_PERCENT = 0xC4, ///< Keypad Percent
    INDUCT_KEY_KP_LESS = 0xC5, ///< Keypad Less
    INDUCT_KEY_KP_GREATER = 0xC6, ///< Keypad Greater
    INDUCT_KEY_KP_AMPERSAND = 0xC7, ///< Keypad Ampersand
    INDUCT_KEY_KP_DOUBLE_AMPERSAND = 0xC8, ///< Keypad Double Ampersand
    INDUCT_KEY_KP_PIPE = 0xC9, ///< Keypad Pipe
    INDUCT_KEY_KP_DOUBLE_PIPE = 0xCA, ///< Keypad Double Pipe
    INDUCT_KEY_KP_COLON = 0xCB, ///< Keypad Colon
    INDUCT_KEY_KP_HASH = 0xCC, ///< Keypad Hash
    INDUCT_KEY_KP_SPACE = 0xCD, ///< Keypad Space
    INDUCT_KEY_KP_AT = 0xCE, ///< Keypad At
    INDUCT_KEY_KP_EXCLAMATION = 0xCF, ///< Keypad Exclamation
    INDUCT_KEY_KP_MEMORY_STORE = 0xD0, ///< Keypad Memory Store
    INDUCT_KEY_KP_MEMORY_RECALL = 0xD1, ///< Keypad Memory Recall
    INDUCT_KEY_KP_MEMORY_CLEAR = 0xD2, ///< Keypad Memory Clear
    INDUCT_KEY_KP_MEMORY_ADD = 0xD3, ///< Keypad Memory Add
    INDUCT_KEY_KP_MEMORY_SUBTRACT = 0xD4, ///< Keypad Memory Subtract
    INDUCT_KEY_KP_MEMORY_MULTIPLY = 0xD5, ///< Keypad Memory Multiply
    INDUCT_KEY_KP_MEMORY_DIVIDE = 0xD6, ///< Keypad Memory Divide
    INDUCT_KEY_KP_PLUS_MINUS = 0xD7, ///< Keypad Plus/Minus
    INDUCT_KEY_KP_CLEAR = 0xD8, ///< Keypad Clear
    INDUCT_KEY_KP_CLEAR_ENTRY = 0xD9, ///< Keypad Clear Entry
    INDUCT_KEY_KP_BINARY = 0xDA, ///< Keypad Binary
    INDUCT_KEY_KP_OCTAL = 0xDB, ///< Keypad Octal
    INDUCT_KEY_KP_DECIMAL = 0xDC, ///< Keypad Decimal
    INDUCT_KEY_KP_HEXADECIMAL = 0xDD, ///< Keypad Hexadecimal
    INDUCT_KEY_LEFT_CTRL = 0xE0, ///< Left Control key
    INDUCT_KEY_LEFT_SHIFT = 0xE1, ///< Left Shift key
    INDUCT_KEY_LEFT_ALT = 0xE2, ///< Left Alt key
    INDUCT_KEY_LEFT_SUPER = 0xE3, ///< Left Super key
    INDUCT_KEY_RIGHT_CTRL = 0xE4, ///< Right Control key
    INDUCT_KEY_RIGHT_SHIFT = 0xE5, ///< Right Shift key
    INDUCT_KEY_RIGHT_ALT = 0xE6, ///< Right Alt key
    INDUCT_KEY_RIGHT_SUPER = 0xE7, ///< Right Super key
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
        } key;
        struct
        {
            char text[INDUCT_WINDOW_TEXT_MAX]; ///< Committed text as a UTF-8 byte range.
            size_t textLength;                 ///< Length of `text` in bytes.
        } text;
        struct
        {
            double x;
            double y;
            double z; ///< Vertical scroll delta, positive scrolls towards the end of the content.
        } wheel;
    };
} induct_window_event_t;

/**
 * @brief Flags to specify window behaviour.
 * @enum induct_window_flags_t
 */
typedef enum induct_window_flags
{
    INDUCT_WINDOW_FLAG_NONE,
    INDUCT_WINDOW_FLAG_RESIZABLE = 1 << 0, ///< The window can be resized by dragging at its edges, this is handled by the window itself.
    INDUCT_WINDOW_FLAG_MOVABLE = 1 << 1, ///< The window can be moved via the `induct_window_begin_move()` function. 
} induct_window_flags_t;

/**
 * @brief A single icon image supplied to the window.
 * @struct induct_window_icon_t
 *
 * Pixels use the renderer's ARGB format.
 */
typedef struct induct_window_icon
{
    uint32_t width;
    uint32_t height;
    const induct_pixel_t* pixels;
} induct_window_icon_t;

/**
 * @brief Allocate and initialize a new window.
 *
 * @warning The window will not be collected by the garbage collector and must be manually freed.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param title The title of the window.
 * @param width The initial width of the window. Clamped to at least `minWidth`.
 * @param height The initial height of the window. Clamped to at least `minHeight`.
 * @param minWidth The minimum width the window can be resized to. Values below 1 impose no minimum.
 * @param minHeight The minimum height the window can be resized to. Values below 1 impose no minimum.
 * @param flags Window flags.
 * @return Pointer to the created window.
 */
induct_window_t* induct_window_new(reduct_t* reduct, const char* title, int32_t width, int32_t height,
    int32_t minWidth, int32_t minHeight, induct_window_flags_t flags);

/**
 * @brief Set the native window icons.
 *
 * Provides the window manager with one or more icon images, commonly at multiple sizes. An empty list removes the
 * icon from the window.
 *
 * @param window The window instance.
 * @param icons Array of icon images, or `NULL` to clear them.
 * @param count Number of entries in `icons`.
 */
void induct_window_set_icon(induct_window_t* window, const induct_window_icon_t* icons, size_t count);

/**
 * @brief Deallocate and deinitialize a window.
 *
 * @param window The window to free.
 */
void induct_window_free(induct_window_t* window);

/**
 * @brief Set the cursor of the window.
 *
 * @param window The window instance.
 * @param cursor The cursor to set.
 */
void induct_window_set_cursor(induct_window_t* window, induct_cursor_t cursor);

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
 * @brief Minimize the window.
 *
 * @param window The window instance.
 */
void induct_window_minimize(induct_window_t* window);

/**
 * @brief Toggle the maximized state of the window.
 *
 * @param window The window instance.
 */
void induct_window_toggle_maximize(induct_window_t* window);

/**
 * @brief Begin an interactive move of the window.
 *
 * The window will be moved by the backend until the cursor is released.
 * 
 * @param window The window instance.
 */
void induct_window_begin_move(induct_window_t* window);

/**
 * @brief Begin an interactive resize of the window.
 *
 * The window will be resized by the backend until the cursor is released.
 * 
 * The backend will normally handle resizing on its own.
 * 
 * @param window The window instance.
 * @param direction The edge or corner being dragged.
 */
void induct_window_begin_resize(induct_window_t* window, induct_window_resize_direction_t direction);

/**
 * @brief Check whether the window has input focus.
 *
 * @param window The window instance.
 * @return `true` if the window is focused.
 */
bool induct_window_is_focused(induct_window_t* window);

/**
 * @brief Check whether the window is maximized.
 *
 * @param window The window instance.
 * @return `true` if the window is maximized.
 */
bool induct_window_is_maximized(induct_window_t* window);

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
 * @brief Get the current input state of the window.
 *
 * @param window The window instance.
 * @param input Pointer to an `induct_window_input_t` structure to fill.
 */
void induct_window_get_input(induct_window_t* window, induct_window_input_t* input);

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