#include <induct/utils.h>
#include <induct/widget.h>
#include <stddef.h>
#include <string.h>

static double induct_widget_apply_easing(double t, induct_widget_easing_t easing)
{
    switch (easing)
    {
    case INDUCT_WIDGET_EASING_IN:
    {
        return t * t;
    }
    case INDUCT_WIDGET_EASING_OUT:
    {
        return 1.0 - (1.0 - t) * (1.0 - t);
    }
    case INDUCT_WIDGET_EASING_IN_OUT:
    {
        return (t < 0.5) ? (2.0 * t * t) : (1.0 - (-2.0 * t + 2.0) * (-2.0 * t + 2.0) / 2.0);
    }
    case INDUCT_WIDGET_EASING_LINEAR:
    default:
    {
        return t;
    }
    }
}

static void induct_widget_props_lerp(induct_widget_props_t* out, const induct_widget_props_t* target,
    induct_widget_overrides_t mask, double t)
{
    if (mask & INDUCT_WIDGET_OVERRIDE_MIN_WIDTH)
    {
        out->minWidth = INDUCT_LERP(out->minWidth, target->minWidth, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MIN_HEIGHT)
    {
        out->minHeight = INDUCT_LERP(out->minHeight, target->minHeight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MAX_WIDTH)
    {
        out->maxWidth = INDUCT_LERP(out->maxWidth, target->maxWidth, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MAX_HEIGHT)
    {
        out->maxHeight = INDUCT_LERP(out->maxHeight, target->maxHeight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_BASIS)
    {
        out->flexBasis = (induct_flex_t)INDUCT_LERP(out->flexBasis, target->flexBasis, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_GROW)
    {
        out->flexGrow = (induct_flex_t)INDUCT_LERP(out->flexGrow, target->flexGrow, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_SHRINK)
    {
        out->flexShrink = (induct_flex_t)INDUCT_LERP(out->flexShrink, target->flexShrink, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_GAP_ROW)
    {
        out->gapRow = INDUCT_LERP(out->gapRow, target->gapRow, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_GAP_COLUMN)
    {
        out->gapColumn = INDUCT_LERP(out->gapColumn, target->gapColumn, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_LEFT)
    {
        out->margin.left = INDUCT_LERP(out->margin.left, target->margin.left, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_TOP)
    {
        out->margin.top = INDUCT_LERP(out->margin.top, target->margin.top, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_RIGHT)
    {
        out->margin.right = INDUCT_LERP(out->margin.right, target->margin.right, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_BOTTOM)
    {
        out->margin.bottom = INDUCT_LERP(out->margin.bottom, target->margin.bottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_LEFT)
    {
        out->padding.left = INDUCT_LERP(out->padding.left, target->padding.left, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_TOP)
    {
        out->padding.top = INDUCT_LERP(out->padding.top, target->padding.top, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_RIGHT)
    {
        out->padding.right = INDUCT_LERP(out->padding.right, target->padding.right, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_BOTTOM)
    {
        out->padding.bottom = INDUCT_LERP(out->padding.bottom, target->padding.bottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_LEFT)
    {
        out->borderColorLeft = INDUCT_PIXEL_LERP(out->borderColorLeft, target->borderColorLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_TOP)
    {
        out->borderColorTop = INDUCT_PIXEL_LERP(out->borderColorTop, target->borderColorTop, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_RIGHT)
    {
        out->borderColorRight = INDUCT_PIXEL_LERP(out->borderColorRight, target->borderColorRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_BOTTOM)
    {
        out->borderColorBottom = INDUCT_PIXEL_LERP(out->borderColorBottom, target->borderColorBottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_LEFT)
    {
        out->borderRadiusTopLeft = INDUCT_LERP(out->borderRadiusTopLeft, target->borderRadiusTopLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_RIGHT)
    {
        out->borderRadiusTopRight = INDUCT_LERP(out->borderRadiusTopRight, target->borderRadiusTopRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_RIGHT)
    {
        out->borderRadiusBottomRight = INDUCT_LERP(out->borderRadiusBottomRight, target->borderRadiusBottomRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_LEFT)
    {
        out->borderRadiusBottomLeft = INDUCT_LERP(out->borderRadiusBottomLeft, target->borderRadiusBottomLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_LEFT)
    {
        out->borderWidthLeft = INDUCT_LERP(out->borderWidthLeft, target->borderWidthLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_TOP)
    {
        out->borderWidthTop = INDUCT_LERP(out->borderWidthTop, target->borderWidthTop, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_RIGHT)
    {
        out->borderWidthRight = INDUCT_LERP(out->borderWidthRight, target->borderWidthRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_BOTTOM)
    {
        out->borderWidthBottom = INDUCT_LERP(out->borderWidthBottom, target->borderWidthBottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BACKGROUND)
    {
        out->background = INDUCT_PIXEL_LERP(out->background, target->background, t);
    }

    if (t >= 0.5)
    {
        if (mask & INDUCT_WIDGET_OVERRIDE_ALIGN_CONTENT)
        {
            out->alignContent = target->alignContent;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_ALIGN_SELF)
        {
            out->alignSelf = target->alignSelf;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_DIRECTION)
        {
            out->flexDirection = target->flexDirection;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_WRAP)
        {
            out->flexWrap = target->flexWrap;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_JUSTIFY_CONTENT)
        {
            out->justifyContent = target->justifyContent;
        }
    }
}

void induct_widget_get_props(induct_widget_t* widget, induct_widget_props_t* out, clock_t now)
{
    *out = widget->normal;

    for (size_t i = 0; i < widget->ruleCount; i++)
    {
        induct_widget_rule_t* rule = &widget->rules[i];

        double t = 0.0;
        if ((widget->condition & rule->condition) == rule->condition)
        {
            rule->startTime = REDUCT_MIN(rule->startTime, now);
            rule->endTime = -1;
            t = (double)(now - rule->startTime) / (double)rule->duration;
        }
        else
        {
            rule->endTime = REDUCT_MIN(rule->endTime, now);
            rule->startTime = 0;
            t = 1.0 - (double)(now - rule->endTime) / (double)rule->duration;
        }

        t = INDUCT_CLAMP(t, 0.0, 1.0);
        t = induct_widget_apply_easing(t, rule->easing);

        if (t > 0.0)
        {
            induct_widget_props_lerp(out, &rule->props, rule->overrides, t);
        }
    }
}
