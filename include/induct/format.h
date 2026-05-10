#ifndef INDUCT_FORMAT_H
#define INDUCT_FORMAT_H 1

#include "rect.h"

#include <assert.h>
#include <stdbool.h>

/**
 * @file format.h
 * @brief Visual Formatting
 * @defgroup format Formatting
 *
 * The formatting system is inspired by the visual formatting of CSS, heavily leaning on their Box Model
 * and "Flexible Box" display system.
 *
 * As such, the system described below ought to be familiar to anyone unfortunate enough to have worked on web based
 * frontends.
 *
 * @see [https://www.w3.org/TR/css-2026/#fairly-stable](W3 CSS Snapshot 2026)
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

/**
 * @brief Flex property type.
 * @typedef induct_flex_t
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-grow-property](W3 CSS Flexbox 1 Flex Grow Property)
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-shrink-property](W3 CSS Flexbox 1 Flex Shrink Property)
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-basis-property](W3 CSS Flexbox 1 Flex Basis Property)
 */
typedef int32_t induct_flex_t;

#define INDUCT_FLEX_GROW_INITIAL 0   ///< Initial value for the flex grow property.
#define INDUCT_FLEX_SHRINK_INITIAL 1 ///< Initial value for the flex shrink property.
#define INDUCT_FLEX_BASIS_INITIAL 0  ///< Initial value for the flex basis property.

/**
 * @brief Widget formatting state.
 * @struct induct_format_t
 */
typedef struct induct_format
{
    int32_t top;
    int32_t left;
    int32_t width;
    int32_t height;
    induct_spacing_t margin;
    induct_spacing_t border;
    induct_spacing_t padding;
    induct_display_t display;
    induct_flex_direction_t flexDirection;
    induct_flex_wrap_t flexWrap;
    induct_justify_content_t justifyContent;
    induct_align_items_t alignItems;
    induct_align_content_t alignContent;
    induct_align_self_t alignSelf;
    induct_flex_t flex;
    induct_flex_t flexGrow;
    induct_flex_t flexShrink;
    induct_flex_t flexBasis;
} induct_format_t;

/**
 * @brief Helper macro to initialize a `induct_format_t` structure with initial values.
 */
#define INDUCT_FORMAT_INITIAL() \
    (induct_format_t) \
    { \
        .content = {0, 0, 0, 0}, .margin = INDUCT_SPACING_INITIAL(), .border = INDUCT_SPACING_INITIAL(), \
        .padding = INDUCT_SPACING_INITIAL(), .display = INDUCT_DISPLAY_INITIAL, .flexDirection = INDUCT_FLEX_DIRECTION_INITIAL, \
        .flexWrap = INDUCT_FLEX_WRAP_INITIAL, .justifyContent = INDUCT_JUSTIFY_CONTENT_INITIAL, \
        .alignItems = INDUCT_ALIGN_ITEMS_INITIAL, .alignContent = INDUCT_ALIGN_CONTENT_INITIAL, \
        .alignSelf = INDUCT_ALIGN_SELF_INITIAL, .flexGrow = INDUCT_FLEX_GROW_INITIAL, .flexShrink = INDUCT_FLEX_SHRINK_INITIAL, \
        .flexBasis = INDUCT_FLEX_BASIS_INITIAL \
    }

/**
 * @brief Get the content box of a widget format.
 *
 * @param format The formatting state.
 * @return The rectangle representing the content box.
 */
static inline induct_rect_t induct_format_get_content_box(const induct_format_t* format)
{
    return INDUCT_RECT(format->left, format->top, format->width, format->height);
}

/**
 * @brief Get the padding box of a widget format.
 *
 * @param format The formatting state.
 * @return The rectangle representing the padding box.
 */
static inline induct_rect_t induct_format_get_padding_box(const induct_format_t* format)
{
    induct_rect_t content = induct_format_get_content_box(format);
    content.left -= format->padding.left;
    content.top -= format->padding.top;
    content.right += format->padding.right;
    content.bottom += format->padding.bottom;
    return content;
}

/**
 * @brief Get the border box of a widget format.
 *
 * @param format The formatting state.
 * @return The rectangle representing the border box.
 */
static inline induct_rect_t induct_format_get_border_box(const induct_format_t* format)
{
    induct_rect_t padding = induct_format_get_padding_box(format);
    padding.left -= format->border.left;
    padding.top -= format->border.top;
    padding.right += format->border.right;
    padding.bottom += format->border.bottom;
    return padding;
}

/**
 * @brief Get the margin box of a widget format.
 *
 * @param format The formatting state.
 * @return The rectangle representing the margin box.
 */
static inline induct_rect_t induct_format_get_margin_box(const induct_format_t* format)
{
    induct_rect_t border = induct_format_get_border_box(format);
    border.left -= format->margin.left;
    border.top -= format->margin.top;
    border.right += format->margin.right;
    border.bottom += format->margin.bottom;
    return border;
}

/** @} */

#endif