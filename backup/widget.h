#ifndef INDUCT_WIDGET_H
#define INDUCT_WIDGET_H 1

#include "pixel.h"
#include "renderer.h"

#include <reduct/handle.h>
#include <stdint.h>

/**
 * @file widget.h
 * @brief Widgets
 * @defgroup widget Widgets
 *
 * Widgets are a set of properties and behaviors that define how it is rendered or how a user can interact with it,
 * usually defined within Reduct.
 *
 * ## Box Model
 *
 * All widgets are represented as rectangular boxes. The box model consists of several layers, each layer containing the
 * next:
 *
 * - **Margin**: A transparent outer layer, providing space between the widget and its neighbors, only the margin can be
 * a negative size.
 * - **Border**: A drawn region around the padding and content.
 * - **Padding**: Space between the border and the content, is still considered part of the widget's background.
 * - **Content**: The actual content of the widget (e.g., text, image, or child widgets).
 *
 * @see [https://www.w3.org/TR/css-box-3/](W3 CSS Box 3)
 *
 * ## The View
 *
 * The widget tree, or "model" is a hierarchical structure of widgets returned by the applications "view" function.
 *
 * The view is expected to be pure, meaning it should not have any side effects, instead it should, ideally, return the
 * same model for the same provided state.
 *
 * For example:
 *
 * ```lisp
 * (def view (lambda (state) (list
 *     ("id"   "my-widget")
 *     ("type" "box")
 *     ("background" (if (some-condition? state) 0xFFFF0000 0xFF0000FF))
 * )))
 * ```
 *
 * Event handlers within the model also take in the current state and return the new state.
 *
 * ---
 *
 * ## UI State
 *
 * The state itself is user-defined, but will always contain a "ui" key, which contains the following global state.
 *
 * Included below is a list of all global UI state keys.
 *
 * ### hover-id
 *
 * The ID of the widget currently under the mouse cursor.
 *
 * ### focus-id
 *
 * The ID of the widget that currently has keyboard focus.
 *
 * ### active-id
 *
 * The ID of the widget currently being interacted with (e.g., a button being held down).
 *
 * ### mouse-x
 *
 * The current X coordinate of the mouse relative to the window.
 *
 * ### mouse-y
 *
 * The current Y coordinate of the mouse relative to the window.
 *
 * ### mouse-pressed
 *
 * A boolean indicating if the primary mouse button is currently pressed.
 *
 * ---
 *
 * ## Properties
 *
 * Included below is a list of all widget properties.
 *
 * ### id
 *
 * A unique identifier for the widget.
 *
 * - **Value:** atom
 * - **Initial:** None
 * - **Required:** Yes
 *
 * ### children
 *
 * A list of child widgets that are contained within this widget.
 *
 * - **Value:** list
 * - **Initial:** nil
 * - **Required:** No
 *
 * ### min-width/height
 *
 * The minimum width and height of the widget.
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### max-width/height
 *
 * The maximum width and height of the widget.
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** UINT64_MAX
 * - **Required:** No
 *
 * ### width
 *
 * The range of allowed widths of the widget.
 *
 * - **Value:** number number
 * - **Units:** Logical pixels
 * - **Initial:** 0 UINT64_MAX
 * - **Required:** No
 *
 * ### height
 *
 * The range of allowed heights of the widget.
 *
 * - **Value:** number number
 * - **Units:** Logical pixels
 * - **Initial:** 0 UINT64_MAX
 * - **Required:** No
 *
 * ### align-content
 *
 * Alignment properties for flexbox layout.
 *
 * - **Value:** "flex-start" | "flex-end" | "center" | "baseline" | "space-between" | "space-around" | "stretch"
 * - **Initial:** "stretch"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#align-content-property](W3 CSS Flexbox 1 Align Content Property)
 *
 * ### align-self
 *
 * Alignment properties for flexbox layout.
 *
 * - **Value:** "flex-start" | "flex-end" | "center" | "baseline" | "stretch"
 * - **Initial:** "stretch"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#align-self-property](W3 CSS Flexbox 1 Align Self Property)
 *
 * ### flex-basis
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-basis-property](W3 CSS Flexbox 1 Flex Basis Property)
 *
 * ### flex-direction
 *
 * - **Value:** "row" | "row-reverse" | "column" | "column-reverse"
 * - **Initial:** "row"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-direction-property](W3 CSS Flexbox 1 Flex Direction Property)
 *
 * ### flex-grow
 *
 * - **Value:** number
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-grow-property](W3 CSS Flexbox 1 Flex Grow Property)
 *
 * ### flex-shrink
 *
 * - **Value:** number
 * - **Initial:** 1
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-shrink-property](W3 CSS Flexbox 1 Flex Shrink Property)
 *
 * ### flex-wrap
 *
 * - **Value:** "nowrap" | "wrap" | "wrap-reverse"
 * - **Initial:** "nowrap"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-wrap-property](W3 CSS Flexbox 1 Flex Wrap Property)
 *
 * ### flex
 * 
 * - **Value:** number number number
 * - **Units:** Logical pixels (flex-grow flex-shrink flex-basis)
 * - **Initial:** 0 1 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-property](W3 CSS Flexbox 1 Flex Property)
 * 
 * ### gap
 *
 * - **Value:** number number
 * - **Units:** Logical pixels (horizontal vertical)
 * - **Initial:** 0 0
 * - **Required:** No
 *
 * ### row-gap
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### column-gap
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### justify-content
 *
 * - **Value:** "flex-start" | "flex-end" | "center" | "space-between" | "space-around"
 * - **Initial:** "flex-start"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#justify-content-property](W3 CSS Flexbox 1 Justify Content Property)
 *
 * ### margin
 *
 * - **Value:** number number number number
 * - **Units:** Logical pixels (left top right bottom)
 * - **Initial:** 0 0 0 0
 * - **Required:** No
 *
 * ### margin-left/top/right/bottom
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-box-3/#margin-physical](W3 CSS Box 3 Margin Physical)
 *
 * ### padding
 *
 * - **Value:** number number number number
 * - **Units:** Logical pixels (left top right bottom)
 * - **Initial:** 0 0 0 0
 * - **Required:** No
 *
 * ### padding-left/top/right/bottom
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-box-3/#padding-physical](W3 CSS Box 3 Padding Physical)
 *
 * ### border-color
 *
 * - **Value:** number
 * - **Units:** ARGB
 * - **Initial:** 0x00000000
 * - **Required:** No
 *
 * ### border-color-left/top/right/bottom
 *
 * - Value: number
 * - Units: ARGB
 * - Initial: 0x00000000
 * - Required: No
 *
 * @see [https://www.w3.org/TR/css-backgrounds-3/#propdef-border-color](W3 CSS Backgrounds 3 Border Color)
 *
 * ### border-radius
 *
 * - **Value:** number number number number
 * - **Units:** Logical pixels (topLeft topRight bottomRight bottomLeft)
 * - **Initial:** 0 0 0 0
 * - **Required:** No
 *
 * ### border-radius-top-left/top-right/bottom-right/bottom-left
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-backgrounds-3/#propdef-border-radius](W3 CSS Backgrounds 3 Border Radius)
 *
 * ### border-width
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### border-width-left/top/right/bottom
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-backgrounds-3/#propdef-border-width](W3 CSS Backgrounds 3 Border Width)
 *
 * ## background
 *
 * - **Value:** number
 * - **Units:** ARGB
 * - **Initial:** 0x00000000
 * - **Required:** No
 *
 * @{
 */

/**
 * @brief Represents spacing for CSS-like margins and paddings.
 * @struct induct_spacing_t
 *
 * @note For any member within a spacing structure, the "positive" direction is defined as "outwards" from the content
 * box.
 */
typedef struct induct_spacing
{
    int32_t left;
    int32_t top;
    int32_t right;
    int32_t bottom;
} induct_spacing_t;

/**
 * @brief Helper macro to create a `induct_spacing_t` structure.
 *
 * @param _l Left spacing.
 * @param _t Top spacing.
 * @param _r Right spacing.
 * @param _b Bottom spacing.
 */
#define INDUCT_SPACING(_l, _t, _r, _b) \
    (induct_spacing_t) \
    { \
        .left = (_l), .top = (_t), .right = (_r), .bottom = (_b) \
    }

/**
 * @brief Helper macro to create a `induct_spacing_t` structure with the same value for all sides.
 *
 * @param _v The value for all sides.
 */
#define INDUCT_SPACING_ALL(_v) INDUCT_SPACING(_v, _v, _v, _v)

/**
 * @brief Helper macro to create a `induct_spacing_t` structure with symmetric horizontal and vertical spacing.
 *
 * @param _h Horizontal spacing (left and right).
 * @param _v Vertical spacing (top and bottom).
 */
#define INDUCT_SPACING_HV(_h, _v) INDUCT_SPACING(_h, _v, _h, _v)

/**
 * @brief Helper macro to create a `induct_spacing_t` structure with all sides set to zero.
 */
#define INDUCT_SPACING_INITIAL() INDUCT_SPACING(0, 0, 0, 0)

/**
 * @brief Display modes for widgets.
 * @enum induct_display_t
 *
 * @see [https://www.w3.org/TR/css-display-4](W3 CSS Display 4)
 */
typedef enum induct_display
{
    INDUCT_DISPLAY_NONE,
    INDUCT_DISPLAY_FLEX,
    INDUCT_DISPLAY_GRID,
    INDUCT_DISPLAY_INITIAL = INDUCT_DISPLAY_NONE,
} induct_display_t;

/**
 * @brief Flex direction for flexbox layout.
 * @enum induct_flex_direction_t
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-direction-property](W3 CSS Flexbox 1 Flex Direction Property)
 */
typedef enum induct_flex_direction
{
    INDUCT_FLEX_DIRECTION_ROW,
    INDUCT_FLEX_DIRECTION_ROW_REVERSE,
    INDUCT_FLEX_DIRECTION_COLUMN,
    INDUCT_FLEX_DIRECTION_COLUMN_REVERSE,
    INDUCT_FLEX_DIRECTION_INITIAL = INDUCT_FLEX_DIRECTION_ROW,
} induct_flex_direction_t;

/**
 * @brief Flex wrap for flexbox layout.
 * @enum induct_flex_wrap_t
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-wrap-property](W3 CSS Flexbox 1 Flex Wrap Property)
 */
typedef enum induct_flex_wrap
{
    INDUCT_FLEX_WRAP_NOWRAP,
    INDUCT_FLEX_WRAP_WRAP,
    INDUCT_FLEX_WRAP_WRAP_REVERSE,
    INDUCT_FLEX_WRAP_INITIAL = INDUCT_FLEX_WRAP_NOWRAP,
} induct_flex_wrap_t;

/**
 * @brief Justify content enum.
 * @enum induct_justify_content_t
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#justify-content-property](W3 CSS Flexbox 1 Justify Content Property)
 */
typedef enum induct_justify_content
{
    INDUCT_JUSTIFY_CONTENT_FLEX_START,
    INDUCT_JUSTIFY_CONTENT_FLEX_END,
    INDUCT_JUSTIFY_CONTENT_CENTER,
    INDUCT_JUSTIFY_CONTENT_SPACE_BETWEEN,
    INDUCT_JUSTIFY_CONTENT_SPACE_AROUND,
    INDUCT_JUSTIFY_CONTENT_INITIAL = INDUCT_JUSTIFY_CONTENT_FLEX_START,
} induct_justify_content_t;

/**
 * @brief Align items enum.
 * @enum induct_align_items_t
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#align-items-property](W3 CSS Flexbox 1 Align Items Property)
 */
typedef enum induct_align_items
{
    INDUCT_ALIGN_ITEMS_FLEX_START,
    INDUCT_ALIGN_ITEMS_FLEX_END,
    INDUCT_ALIGN_ITEMS_CENTER,
    INDUCT_ALIGN_ITEMS_BASELINE,
    INDUCT_ALIGN_ITEMS_STRETCH,
    INDUCT_ALIGN_ITEMS_INITIAL = INDUCT_ALIGN_ITEMS_STRETCH,
} induct_align_items_t;

/**
 * @brief Align self enum.
 * @enum induct_align_self_t
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#align-self-property](W3 CSS Flexbox 1 Align Self Property)
 */
typedef enum induct_align_self
{
    INDUCT_ALIGN_SELF_AUTO,
    INDUCT_ALIGN_SELF_FLEX_START,
    INDUCT_ALIGN_SELF_FLEX_END,
    INDUCT_ALIGN_SELF_CENTER,
    INDUCT_ALIGN_SELF_BASELINE,
    INDUCT_ALIGN_SELF_STRETCH,
    INDUCT_ALIGN_SELF_INITIAL = INDUCT_ALIGN_SELF_AUTO,
} induct_align_self_t;

/**
 * @brief Align content enum.
 * @enum induct_align_content_t
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#align-content-property](W3 CSS Flexbox 1 Align Content Property)
 */
typedef enum induct_align_content
{
    INDUCT_ALIGN_CONTENT_FLEX_START,
    INDUCT_ALIGN_CONTENT_FLEX_END,
    INDUCT_ALIGN_CONTENT_CENTER,
    INDUCT_ALIGN_CONTENT_SPACE_BETWEEN,
    INDUCT_ALIGN_CONTENT_SPACE_AROUND,
    INDUCT_ALIGN_CONTENT_STRETCH,
    INDUCT_ALIGN_CONTENT_INITIAL = INDUCT_ALIGN_CONTENT_STRETCH,
} induct_align_content_t;

#define INDUCT_WIDGET_STRING_MAX 32 ///< Maximum length of a string representing a widget property.

/**
 * @brief Unparsed widget structure.
 * @struct induct_widget_raw_t
 */
typedef struct induct_widget_raw
{
    reduct_handle_t id;
    reduct_handle_t children;
    union {
        struct
        {
            int64_t minWidth;
            int64_t maxWidth;
        };
        int64_t width[2];
    };
    union {
        struct
        {
            int64_t minHeight;
            int64_t maxHeight;
        };
        int64_t height[2];
    };
    char alignContent[INDUCT_WIDGET_STRING_MAX];
    char alignSelf[INDUCT_WIDGET_STRING_MAX];
    union
    {
        struct
        {
            int64_t flexBasis;
            int64_t flexGrow;
            int64_t flexShrink;
        };
        int64_t flex[3];
    };
    char flexDirection[INDUCT_WIDGET_STRING_MAX];
    char flexWrap[INDUCT_WIDGET_STRING_MAX];
    union {
        int64_t gap[2];
        struct
        {
            int64_t rowGap;
            int64_t columnGap;
        };
    };
    char justifyContent[INDUCT_WIDGET_STRING_MAX];
    union {
        struct
        {
            int64_t marginLeft;
            int64_t marginTop;
            int64_t marginRight;
            int64_t marginBottom;
        };
        int64_t margin[4];
    };
    union {
        struct
        {
            int64_t paddingLeft;
            int64_t paddingTop;
            int64_t paddingRight;
            int64_t paddingBottom;
        };
        int64_t padding[4];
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
            int64_t borderRadiusTopLeft;
            int64_t borderRadiusTopRight;
            int64_t borderRadiusBottomRight;
            int64_t borderRadiusBottomLeft;
        };
        int64_t borderRadius[4];
    };
    union {
        struct
        {
            int64_t borderWidthLeft;
            int64_t borderWidthTop;
            int64_t borderWidthRight;
            int64_t borderWidthBottom;
        };
        int64_t borderWidth[4];
    };
    induct_pixel_t background;
} induct_widget_raw_t;

/**
 * @brief Default values for unparsed widget properties.
 *
 * @param _reduct The Reduct structure.
 */
#define INDUCT_WIDGET_RAW_DEFAULTS(_reduct) \
    (induct_widget_raw_t) \
    { \
        .id = REDUCT_HANDLE_NIL(_reduct), .children = REDUCT_HANDLE_NIL(_reduct), .minWidth = 0, .maxWidth = INT64_MAX, .minHeight = 0, \
        .maxHeight = INT64_MAX, .alignContent = "stretch", .alignSelf = "auto", .flexBasis = 0, \
        .flexDirection = "row", .flexGrow = 0, .flexShrink = 1, .flexWrap = "nowrap", .gapRow = 0, .gapColumn = 0, \
        .justifyContent = "flex-start", .marginLeft = 0, .marginTop = 0, .marginRight = 0, .marginBottom = 0, \
        .paddingLeft = 0, .paddingTop = 0, .paddingRight = 0, .paddingBottom = 0, .borderColorLeft = 0, \
        .borderColorTop = 0, .borderColorRight = 0, .borderColorBottom = 0, .borderRadiusTopLeft = 0, \
        .borderRadiusTopRight = 0, .borderRadiusBottomRight = 0, .borderRadiusBottomLeft = 0, .borderWidthLeft = 0, \
        .borderWidthTop = 0, .borderWidthRight = 0, .borderWidthBottom = 0, .background = 0 \
    }

/**
 * @brief Widget flags.
 * @enum induct_widget_flags_t
 */
typedef enum induct_widget_flags
{
    INDUCT_WIDGET_FLAG_NONE = 0,
    INDUCT_WIDGET_FLAG_INVALID = 1 << 0,
} induct_widget_flags_t;

/**
 * @brief Widget structure.
 * @struct induct_widget_t
 */
typedef struct induct_widget
{
    induct_widget_flags_t flags;
    induct_rect_t invalidRect;
    reduct_atom_t* id;
    int64_t minWidth;
    int64_t minHeight;
    int64_t maxWidth;
    int64_t maxHeight;
    induct_align_content_t alignContent;
    induct_align_self_t alignSelf;
    int64_t flexBasis;
    induct_flex_direction_t flexDirection;
    int64_t flexGrow;
    int64_t flexShrink;
    induct_flex_wrap_t flexWrap;
    int64_t gapRow;
    int64_t gapColumn;
    induct_justify_content_t justifyContent;
    induct_spacing_t margin;
    induct_spacing_t padding;
    induct_box_t box;
    struct induct_widget* parent;
    struct induct_widget** children;
    uint32_t childCount;
    uint32_t childCapacity;
} induct_widget_t;

/**
 * @brief Register a schema for the `induct_widget_raw_t` structure with Reduct.
 *
 * @param reduct The Reduct structure.
 * @return The schema ID.
 */
reduct_schema_id_t induct_widget_register_schema(reduct_t* reduct);

/** @} */

#endif
