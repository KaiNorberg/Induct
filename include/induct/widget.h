#pragma once

#include <induct/format.h>
#include <induct/renderer.h>
#include <reduct/reduct.h>

/**
 * @file widget.h
 * @brief Widgets
 * @defgroup widget Widgets
 *
 * A widget is a set of properties that define how a rectangular region of the screen should be drawn, and how a user
 * may interact with said rectangular region.
 *
 * @see view
 * @see format
 * @see renderer
 *
 * @{
 */

/**
 * @brief Easing functions for transitions.
 * @enum induct_easing_t
 */
typedef enum
{
    INDUCT_WIDGET_EASING_LINEAR,
    INDUCT_WIDGET_EASING_IN,
    INDUCT_WIDGET_EASING_OUT,
    INDUCT_WIDGET_EASING_IN_OUT,
} induct_widget_easing_t;

/**
 * @brief Widget conditions.
 * @enum induct_widget_condition_t
 *
 * Bitmask describing the interactive conditions a widget currently fulfills. Conditions propagate
 * from a widget to its ancestors, mirroring CSS, such that hovering the label of a button also marks
 * the button as hovered. Computed by `induct_view_input()`.
 */
typedef enum
{
    INDUCT_WIDGET_CONDITION_NONE = 0,
    INDUCT_WIDGET_CONDITION_HOVERED = 1 << 0, ///< The pointer is over the widget or one of its descendants.
    INDUCT_WIDGET_CONDITION_ACTIVE = 1 << 1,  ///< The primary button was pressed on the widget, until release.
    INDUCT_WIDGET_CONDITION_FOCUSED = 1 << 2, ///< The widget or one of its descendants holds keyboard focus.
} induct_widget_condition_t;

/**
 * @brief Widget property overrides.
 * @typedef induct_widget_overrides_t
 */
typedef uint64_t induct_widget_overrides_t;

#define INDUCT_WIDGET_OVERRIDE_MIN_WIDTH (1ULL << 0)
#define INDUCT_WIDGET_OVERRIDE_MIN_HEIGHT (1ULL << 1)
#define INDUCT_WIDGET_OVERRIDE_MAX_WIDTH (1ULL << 2)
#define INDUCT_WIDGET_OVERRIDE_MAX_HEIGHT (1ULL << 3)
#define INDUCT_WIDGET_OVERRIDE_ALIGN_CONTENT (1ULL << 4)
#define INDUCT_WIDGET_OVERRIDE_ALIGN_SELF (1ULL << 5)
#define INDUCT_WIDGET_OVERRIDE_FLEX_BASIS (1ULL << 6)
#define INDUCT_WIDGET_OVERRIDE_FLEX_DIRECTION (1ULL << 7)
#define INDUCT_WIDGET_OVERRIDE_FLEX_GROW (1ULL << 8)
#define INDUCT_WIDGET_OVERRIDE_FLEX_SHRINK (1ULL << 9)
#define INDUCT_WIDGET_OVERRIDE_FLEX_WRAP (1ULL << 10)
#define INDUCT_WIDGET_OVERRIDE_GAP_ROW (1ULL << 11)
#define INDUCT_WIDGET_OVERRIDE_GAP_COLUMN (1ULL << 12)
#define INDUCT_WIDGET_OVERRIDE_JUSTIFY_CONTENT (1ULL << 13)
#define INDUCT_WIDGET_OVERRIDE_MARGIN_LEFT (1ULL << 14)
#define INDUCT_WIDGET_OVERRIDE_MARGIN_TOP (1ULL << 15)
#define INDUCT_WIDGET_OVERRIDE_MARGIN_RIGHT (1ULL << 16)
#define INDUCT_WIDGET_OVERRIDE_MARGIN_BOTTOM (1ULL << 17)
#define INDUCT_WIDGET_OVERRIDE_PADDING_LEFT (1ULL << 18)
#define INDUCT_WIDGET_OVERRIDE_PADDING_TOP (1ULL << 19)
#define INDUCT_WIDGET_OVERRIDE_PADDING_RIGHT (1ULL << 20)
#define INDUCT_WIDGET_OVERRIDE_PADDING_BOTTOM (1ULL << 21)
#define INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_LEFT (1ULL << 22)
#define INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_TOP (1ULL << 23)
#define INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_RIGHT (1ULL << 24)
#define INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_BOTTOM (1ULL << 25)
#define INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_LEFT (1ULL << 26)
#define INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_RIGHT (1ULL << 27)
#define INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_RIGHT (1ULL << 28)
#define INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_LEFT (1ULL << 29)
#define INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_LEFT (1ULL << 30)
#define INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_TOP (1ULL << 31)
#define INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_RIGHT (1ULL << 32)
#define INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_BOTTOM (1ULL << 33)
#define INDUCT_WIDGET_OVERRIDE_BACKGROUND (1ULL << 34)

#define INDUCT_WIDGET_OVERRIDE_MARGIN \
    (INDUCT_WIDGET_OVERRIDE_MARGIN_LEFT | INDUCT_WIDGET_OVERRIDE_MARGIN_TOP | INDUCT_WIDGET_OVERRIDE_MARGIN_RIGHT | \
        INDUCT_WIDGET_OVERRIDE_MARGIN_BOTTOM)
#define INDUCT_WIDGET_OVERRIDE_PADDING \
    (INDUCT_WIDGET_OVERRIDE_PADDING_LEFT | INDUCT_WIDGET_OVERRIDE_PADDING_TOP | INDUCT_WIDGET_OVERRIDE_PADDING_RIGHT | \
        INDUCT_WIDGET_OVERRIDE_PADDING_BOTTOM)
#define INDUCT_WIDGET_OVERRIDE_BORDER_COLOR \
    (INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_LEFT | INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_TOP | \
        INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_RIGHT | INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_BOTTOM)
#define INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS \
    (INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_LEFT | INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_RIGHT | \
        INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_RIGHT | INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_LEFT)
#define INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH \
    (INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_LEFT | INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_TOP | \
        INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_RIGHT | INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_BOTTOM)
#define INDUCT_WIDGET_OVERRIDE_ALL ((induct_widget_overrides_t) - 1)

/**
 * @brief Widget properties.
 * @struct induct_widget_props_t
 */
typedef struct
{
    union {
        struct
        {
            double minWidth;
            double maxWidth;
        };
        double width[2];
    };
    union {
        struct
        {
            double minHeight;
            double maxHeight;
        };
        double height[2];
    };
    induct_display_t display;
    induct_overflow_t overflow;
    induct_align_content_t alignContent;
    induct_align_items_t alignItems;
    induct_align_self_t alignSelf;
    induct_flex_direction_t flexDirection;
    induct_flex_wrap_t flexWrap;
    induct_justify_content_t justifyContent;
    union {
        struct
        {
            induct_flex_t flexBasis;
            induct_flex_t flexGrow;
            induct_flex_t flexShrink;
        };
        induct_flex_t flex[3];
    };
    union {
        double gap[2];
        struct
        {
            double rowGap;
            double columnGap;
        };
    };
    union {
        struct
        {
            double marginLeft;
            double marginTop;
            double marginRight;
            double marginBottom;
        };
        double margin[4];
    };
    union {
        struct
        {
            double paddingLeft;
            double paddingTop;
            double paddingRight;
            double paddingBottom;
        };
        double padding[4];
    };
    union {
        struct
        {
            induct_pixel_t borderColorLeft;
            induct_pixel_t borderColorTop;
            induct_pixel_t borderColorRight;
            induct_pixel_t borderColorBottom;
        };
        induct_pixel_t borderColor[4];
    };
    union {
        struct
        {
            double borderRadiusTopLeft;
            double borderRadiusTopRight;
            double borderRadiusBottomRight;
            double borderRadiusBottomLeft;
        };
        double borderRadius[4];
    };
    union {
        struct
        {
            double borderWidthLeft;
            double borderWidthTop;
            double borderWidthRight;
            double borderWidthBottom;
        };
        double borderWidth[4];
    };
    induct_pixel_t background;
    induct_pixel_t color;
    induct_pixel_t imageTint;
    induct_image_fit_t imageFit;
    induct_cursor_t cursor;
    union {
        struct
        {
            double cursorHotspotX;
            double cursorHotspotY;
        };
        double cursorHotspot[2];
    };
    double fontSize;
    double fontWeight;
    bool focusable;
    double transition;
    induct_widget_easing_t transitionEasing;
} induct_widget_props_t;

/**
 * @brief Widget event handlers.
 * @struct induct_widget_handlers_t
 *
 */
typedef struct induct_widget_handlers
{
    reduct_handle_t onClick;
    reduct_handle_t onActivate;
    reduct_handle_t onSubmit;
    reduct_handle_t onPress;
    reduct_handle_t onRelease;
    reduct_handle_t onDrag;
    reduct_handle_t onEnter;
    reduct_handle_t onLeave;
    reduct_handle_t onFocus;
    reduct_handle_t onBlur;
    reduct_handle_t onKeyDown;
    reduct_handle_t onKeyUp;
    reduct_handle_t onTextInput;
} induct_widget_handlers_t;

/**
 * @brief Widget painter structure.
 * @struct induct_widget_painter_t
 *
 * @see see [paint.h](@ref paint).
 */
typedef struct induct_widget_painter
{
    reduct_handle_t function; ///< The native called to paint the widget, or `none` for no painter.
    reduct_handle_t args;     ///< The argument the painter is called with, or `none`.
} induct_widget_painter_t;

/**
 * @brief Widget tree context structure.
 * @struct induct_widget_ctx_t
 */
typedef struct induct_widget_ctx
{
    reduct_t* reduct;
    bool schemaRegistered;       ///< Whether the view schema has been registered with the Reduct instance.
    reduct_schema_id_t schemaId; ///< The view schema registered with the Reduct instance.
    double layoutWidth;          ///< The viewport width the tree was last laid out with by the formatter.
    double layoutHeight;         ///< The viewport height the tree was last laid out with by the formatter.
    // Last known input state, mirrored from `induct_window_input_t` by `induct_view_input()`.
    double mouseX;
    double mouseY;
    bool mousePressed;
    bool mouseInside;
    // Interaction state, see `induct_view_input()` and `induct_view_dispatch()`.
    struct induct_widget* hovered;
    struct induct_widget* prevHovered;
    struct induct_widget* active;
    uint32_t activeButton;
    struct induct_widget* focused;
    // Multi-click detection state.
    uint32_t clickCount;
    uint64_t lastClickTime;
    double lastClickX;
    double lastClickY;
    struct induct_widget* lastClickTarget;
    reduct_handle_t lastModel; ///< The result of the last view call, keeps the entire tree alive.
} induct_widget_ctx_t;

/**
 * @brief Dirty flags describing which cached derivations of a widget are invalid.
 *
 * Each subsystem owns a subset of the flags: the view marks content changes with `INDUCT_DIRTY_PROPS`
 * and `INDUCT_DIRTY_STRUCTURE`, the formatter owns the measurement and layout flags, and the renderer
 * owns the render flag. All flags propagate from a widget to its ancestors through
 * `induct_widget_mark_dirty()`.
 */
typedef enum induct_dirty
{
    INDUCT_DIRTY_NONE = 0,                ///< The widget is up to date.
    INDUCT_DIRTY_PROPS = 1 << 0,          ///< The widget's props or ID changed since the last frame.
    INDUCT_DIRTY_STRUCTURE = 1 << 1,      ///< The widget's children were added or removed.
    INDUCT_DIRTY_MEASURE_WIDTH = 1 << 2,  ///< The widget's cached intrinsic width is invalid.
    INDUCT_DIRTY_MEASURE_HEIGHT = 1 << 3, ///< The widget's cached intrinsic height is invalid.
    INDUCT_DIRTY_LAYOUT = 1 << 4,         ///< The widget's layout needs to be recomputed.
    INDUCT_DIRTY_RENDER = 1 << 5,         ///< The widget needs to be repainted.
    INDUCT_DIRTY_ALL = INDUCT_DIRTY_PROPS | INDUCT_DIRTY_STRUCTURE | INDUCT_DIRTY_MEASURE_WIDTH |
        INDUCT_DIRTY_MEASURE_HEIGHT | INDUCT_DIRTY_LAYOUT | INDUCT_DIRTY_RENDER ///< All dirty flags.
} induct_dirty_t;

/**
 * @brief Widget structure.
 * @struct induct_widget_t
 */
typedef struct induct_widget
{
    reduct_string_t* id;
    reduct_string_t* content;
    reduct_string_t* font;  ///< Path to the font content is drawn with, or `NULL` for the default font.
    reduct_string_t* image; ///< Path to the image drawn in the content box, or `NULL`.
    reduct_string_t* cursorImage;
    induct_widget_handlers_t handlers;
    induct_widget_painter_t painter;
    bool paintFailed;     ///< Whether the painter raised an error, cleared when the painter changes.
    induct_rect_t layout; ///< The box of the widget computed by `induct_format_layout()`.
    induct_dirty_t dirty;
    double intrinsicWidth;  ///< Cached intrinsic width, valid while `INDUCT_DIRTY_MEASURE_WIDTH` is clear.
    double intrinsicHeight; ///< Cached intrinsic height, valid while `INDUCT_DIRTY_MEASURE_HEIGHT` is clear.
    induct_widget_condition_t condition;
    double scrollX;       ///< Horizontal scroll offset in pixels, owned by the view layer.
    double scrollY;       ///< Vertical scroll offset in pixels, owned by the view layer.
    double contentWidth;  ///< The extent of the content, computed by the formatter.
    double contentHeight; ///< The extent of the content, computed by the formatter.
    induct_widget_props_t animTarget;
    induct_widget_props_t animFrom;
    uint64_t animStart;
    uint64_t animMask;
    bool animTargetSet;
    struct induct_widget* parent;
    struct induct_widget* sibling;
    struct induct_widget* children;
    struct induct_widget* childrenTail;
    induct_widget_ctx_t* ctx;
} induct_widget_t;

/**
 * @brief Allocate and initialize a new widget.
 *
 * @warning The widget will not be collected by the garbage collector and must be manually freed.

 * @param reduct Pointer to the Reduct structure.
 * @param parent Pointer to the parent widget, or `NULL` for a root widget with a new context.
 * @return Pointer to the created widget.
 */
induct_widget_t* induct_widget_new(reduct_t* reduct, induct_widget_t* parent);

/**
 * @brief Free a widget, all its children and resources.
 *
 * @param widget Pointer to the `induct_widget_t` to free.
 */
void induct_widget_free(induct_widget_t* widget);

/**
 * @brief Allocate a new child widget.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param widget Pointer to the `induct_widget_t`.
 * @return Pointer to the newly created child widget.
 */
induct_widget_t* induct_widget_new_child(reduct_t* reduct, induct_widget_t* parent);

/**
 * @brief Mark a widget, and all of its ancestors, as dirty.
 *
 * Should always be used when marking a widget as dirty as certain dirty flags might need to be propagated.
 *
 * @param widget Pointer to the `induct_widget_t` to mark.
 * @param flags The dirty flags to set on the widget.
 */
void induct_widget_mark_dirty(induct_widget_t* widget, induct_dirty_t flags);

/**
 * @brief Get the dirty flags of a widget.
 *
 * @param widget Pointer to the `induct_widget_t`, can be `NULL`.
 * @return The dirty flags of the widget, or `INDUCT_DIRTY_NONE` if the widget is `NULL`.
 */
induct_dirty_t induct_widget_dirty(const induct_widget_t* widget);

/**
 * @brief Set the ID of a widget.
 *
 * The widget retains the new ID string and releases the previous one.
 *
 * @param widget Pointer to the `induct_widget_t`.
 * @param id The new ID string, can be `NULL`.
 */
void induct_widget_set_id(induct_widget_t* widget, reduct_string_t* id);

/**
 * @brief Set the text content of a widget.
 *
 * The widget retains the new content string and releases the previous one.
 *
 * @param widget Pointer to the widget to set the content of.
 * @param content Pointer to the interned string holding the content, can be `NULL`.
 */
void induct_widget_set_content(induct_widget_t* widget, reduct_string_t* content);

/**
 * @brief Initialize all event handlers of a handler structure to `none`.
 *
 * @param handlers Pointer to the handler structure to initialize.
 */
void induct_widget_handlers_clear(induct_widget_handlers_t* handlers);

/**
 * @brief Set the event handlers of a widget.
 *
 * @note Every handler must be either `none` or callable. A zero-initialized handler structure is not
 * the same as a structure without handlers.
 *
 * @param widget Pointer to the widget to set the handlers of.
 * @param handlers Pointer to the handlers to apply.
 */
void induct_widget_set_handlers(induct_widget_t* widget, const induct_widget_handlers_t* handlers);

/**
 * @brief Initialize a painter to paint nothing.
 *
 * @param painter Pointer to the painter structure to initialize.
 */
void induct_widget_painter_clear(induct_widget_painter_t* painter);

/**
 * @brief Set the painter of a widget.
 *
 * The widget retains the new handles and releases the previous ones.
 *
 * @see `induct_widget_painter_t`.
 *
 * @param widget Pointer to the widget to set the painter of.
 * @param painter Pointer to the painter to apply.
 */
void induct_widget_set_painter(induct_widget_t* widget, const induct_widget_painter_t* painter);

/**
 * @brief Set the font of a widget, overriding the default font of the renderer.
 *
 * The widget retains the new string and releases the previous one.
 *
 * @param widget Pointer to the widget to set the font of.
 * @param font Path to the font file, or `NULL` to use the default font.
 */
void induct_widget_set_font(induct_widget_t* widget, reduct_string_t* font);

/**
 * @brief Set the image of a widget.
 *
 * The widget retains the new string and releases the previous one.
 *
 * @param widget Pointer to the widget to set the image of.
 * @param image Path to the image file, or `NULL` to draw no image.
 */
void induct_widget_set_image(induct_widget_t* widget, reduct_string_t* image);

/**
 * @brief Set the cursor image of a widget.
 *
 * @param widget The widget.
 * @param image Path to the cursor image, or `NULL` to clear.
 */
void induct_widget_set_cursor_image(induct_widget_t* widget, reduct_string_t* image);

/**
 * @brief Initialize properties to the values a widget has before any property is set.
 *
 * @param props Pointer to the properties to initialize.
 */
void induct_widget_props_init(induct_widget_props_t* props);

/**
 * @brief Set the properties of a widget.
 *
 * If the widget already has properties and `transition` is positive, all changed fields transition from their current
 * effective values to the new properties over the given duration. Fields that are already in transition are restarted
 * from their current interpolated values. Otherwise the properties are applied immediately.
 *
 * @param widget Pointer to the `induct_widget_t`.
 * @param props The new properties.
 * @param now The current monotonic time in nanoseconds.
 */
void induct_widget_set_props(induct_widget_t* widget, induct_widget_props_t* props, uint64_t now);

/**
 * @brief Get the current effective properties of a widget.
 *
 * Returns the destination properties when the widget is idle, and the interpolated properties of any
 * ongoing transition otherwise. Transitions are started by `induct_widget_set_props()` whenever the
 * destination properties change and the destination `transition` duration is positive.
 *
 * @param widget Pointer to the `induct_widget_t`.
 * @param out Pointer to a `induct_widget_props_t` structure to store the result.
 * @param now The current monotonic time in nanoseconds.
 */
void induct_widget_get_props(induct_widget_t* widget, induct_widget_props_t* out, uint64_t now);

/**
 * @brief Get the content box of a widget from its properties and layout rectangle.
 *
 * @param props The effective widget properties.
 * @param layout The widget's layout rectangle.
 * @return The content rectangle inside the border and padding, clipped to an empty rect when there is no space.
 */
induct_rect_t induct_widget_content_rect(const induct_widget_props_t* props, induct_rect_t layout);

/**
 * @brief Apply an easing curve to a linear progress value.
 *
 * @see [https://www.w3.org/TR/css-easing-1](W3 CSS Easing 1)
 *
 * @param easing The easing curve.
 * @param progress The linear progress, clamped to the range 0.0 to 1.0.
 * @return The eased progress, in the range 0.0 to 1.0.
 */
double induct_easing_apply(induct_widget_easing_t easing, double progress);

/**
 * @brief Advance the transitions of a widget and all of its descendants.
 *
 * @param widget The root widget of the tree to advance, or `NULL`.
 * @param now The current monotonic time in nanoseconds.
 */
void induct_widget_advance(induct_widget_t* widget, uint64_t now);

/**
 * @brief Get the earliest point in time at which a transition within the tree completes.
 *
 * @param widget The root widget of the tree, or `NULL`.
 * @return The monotonic timestamp in nanoseconds of the earliest pending transition, or zero if no
 * transition is active.
 */
uint64_t induct_widget_deadline(induct_widget_t* widget);

/**
 * @brief Find the deepest widget under a point.
 *
 * @note Requires the tree to have been laid out with `induct_format_layout()` for the rects to be valid.
 *
 * @param widget The root widget of the tree to hit test against, or `NULL`.
 * @param x The x coordinate of the point, in window coordinates.
 * @param y The y coordinate of the point, in window coordinates.
 * @return The deepest widget under the point, or `NULL` if the point misses the tree.
 */
induct_widget_t* induct_widget_hit_test(induct_widget_t* widget, double x, double y);

/** @} */