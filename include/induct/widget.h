#ifndef INDUCT_WIDGET_H
#define INDUCT_WIDGET_H 1

#include <induct/format.h>
#include <induct/renderer.h>
#include <reduct/reduct.h>

/**
 * @file widget.h
 * @brief Widgets
 * @defgroup widget Widgets
 *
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
 */
typedef enum
{
    INDUCT_WIDGET_CONDITION_NONE,
    INDUCT_WIDGET_CONDITION_HOVERED = 1 << 0,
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
    double minWidth;
    double minHeight;
    double maxWidth;
    double maxHeight;
    induct_align_content_t alignContent;
    induct_align_self_t alignSelf;
    induct_flex_t flexBasis;
    induct_flex_direction_t flexDirection;
    induct_flex_t flexGrow;
    induct_flex_t flexShrink;
    induct_flex_wrap_t flexWrap;
    double gapRow;
    double gapColumn;
    induct_justify_content_t justifyContent;
    induct_spacing_t margin;
    induct_spacing_t padding;
    union {
        induct_pixel_t borderColor[4];
        struct
        {
            induct_pixel_t borderColorLeft;
            induct_pixel_t borderColorTop;
            induct_pixel_t borderColorRight;
            induct_pixel_t borderColorBottom;
        };
    };
    union {
        double borderRadius[4];
        struct
        {
            double borderRadiusTopLeft;
            double borderRadiusTopRight;
            double borderRadiusBottomRight;
            double borderRadiusBottomLeft;
        };
    };
    union {
        double borderWidth[4];
        struct
        {
            double borderWidthLeft;
            double borderWidthTop;
            double borderWidthRight;
            double borderWidthBottom;
        };
    };
    induct_pixel_t background;
} induct_widget_props_t;

/**
 * @brief Widget rule structure.
 * @struct induct_widget_rule_t
 */
typedef struct
{
    induct_widget_condition_t condition;
    induct_widget_overrides_t overrides; ///< Bitmask specifying which properties are overridden by this rule.
    induct_widget_props_t props;
    clock_t startTime;             ///< Time when the rule was last applied, used for animations.
    clock_t endTime;               ///< Time when the rule was last removed, used for animations.
    clock_t duration;              ///< Transition duration.
    induct_widget_easing_t easing; ///< Easing function to use for the transition.
} induct_widget_rule_t;

/**
 * @brief Widget structure.
 * @struct induct_widget_t
 */
typedef struct
{
    induct_widget_condition_t condition;
    induct_widget_props_t normal;
    induct_widget_rule_t* rules;
    size_t ruleCount;
    size_t ruleCapacity;
} induct_widget_t;

/**
 * @brief Get the current effective properties of a widget.
 *
 * @param widget Pointer to the `induct_widget_t`.
 * @param out Pointer to a `induct_widget_props_t` structure to store the result.
 * @param now The current time in clock ticks.
 */
void induct_widget_get_props(induct_widget_t* widget, induct_widget_props_t* out, clock_t now);

/** @} */

#endif