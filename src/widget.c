#include <reduct/reduct.h>
#include <induct/widget.h>

#include <stddef.h>
#include <string.h>

induct_widget_t* induct_widget_new_child(reduct_t* reduct, induct_widget_t* parent)
{
    induct_widget_t* child = malloc(sizeof(induct_widget_t));
    if (child == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }
    memset(child, 0, sizeof(induct_widget_t));
    child->parent = parent;
    child->ctx = parent->ctx;

    if (parent->childrenTail == NULL)
    {
        parent->children = child;
    }
    else
    {
        parent->childrenTail->next = child;
    }
    parent->childrenTail = child;

    return child;
}

static inline void induct_widget_free_child(induct_widget_t* child)
{
    induct_widget_t* current = child->parent->children;
    induct_widget_t* prev = NULL;

    while (current != NULL && current != child)
    {
        prev = current;
        current = current->next;
    }

    if (current == NULL)
    {
        return;
    }

    if (prev == NULL)
    {
        child->parent->children = child->next;
    }
    else
    {
        prev->next = child->next;
    }

    if (child->parent->childrenTail == child)
    {
        child->parent->childrenTail = prev;
    }
}

static inline void induct_widget_props_retain(reduct_t* reduct, induct_widget_props_t* props)
{
    reduct_atom_retain(reduct, props->alignContent);
    reduct_atom_retain(reduct, props->alignSelf);
    reduct_atom_retain(reduct, props->flexDirection);
    reduct_atom_retain(reduct, props->flexWrap);
    reduct_atom_retain(reduct, props->justifyContent);
}

static inline void induct_widget_props_release(reduct_t* reduct, induct_widget_props_t* props)
{
    reduct_atom_release(reduct, props->alignContent);
    reduct_atom_release(reduct, props->alignSelf);
    reduct_atom_release(reduct, props->flexDirection);
    reduct_atom_release(reduct, props->flexWrap);
    reduct_atom_release(reduct, props->justifyContent);
}

induct_widget_t* induct_widget_new(reduct_t* reduct, induct_widget_t* parent)
{
    if (parent != NULL)
    {
        return induct_widget_new_child(reduct, parent);
    }

    induct_widget_t* widget = calloc(1, sizeof(induct_widget_t));
    if (widget == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    widget->ctx = calloc(1, sizeof(induct_widget_ctx_t));
    if (widget->ctx == NULL)
    {
        free(widget);
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        widget->ctx->row = reduct_atom_lookup(reduct, "row", 3, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->rowReverse = reduct_atom_lookup(reduct, "row-reverse", 11, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->column = reduct_atom_lookup(reduct, "column", 7, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->columnReverse = reduct_atom_lookup(reduct, "column-reverse", 15, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->nowrap = reduct_atom_lookup(reduct, "nowrap", 7, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->wrap = reduct_atom_lookup(reduct, "wrap", 5, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->wrapReverse = reduct_atom_lookup(reduct, "wrap-reverse", 13, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->flexStart = reduct_atom_lookup(reduct, "flex-start", 11, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->flexEnd = reduct_atom_lookup(reduct, "flex-end", 9, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->center = reduct_atom_lookup(reduct, "center", 7, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->baseline = reduct_atom_lookup(reduct, "baseline", 9, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->spaceBetween = reduct_atom_lookup(reduct, "space-between", 14, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->spaceAround = reduct_atom_lookup(reduct, "space-around", 13, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->stretch = reduct_atom_lookup(reduct, "stretch", 8, REDUCT_ATOM_LOOKUP_QUOTED);

        reduct_atom_retain(reduct, widget->ctx->row);
        reduct_atom_retain(reduct, widget->ctx->rowReverse);
        reduct_atom_retain(reduct, widget->ctx->column);
        reduct_atom_retain(reduct, widget->ctx->columnReverse);
        reduct_atom_retain(reduct, widget->ctx->nowrap);
        reduct_atom_retain(reduct, widget->ctx->wrap);
        reduct_atom_retain(reduct, widget->ctx->wrapReverse);
        reduct_atom_retain(reduct, widget->ctx->flexStart);
        reduct_atom_retain(reduct, widget->ctx->flexEnd);
        reduct_atom_retain(reduct, widget->ctx->center);
        reduct_atom_retain(reduct, widget->ctx->baseline);
        reduct_atom_retain(reduct, widget->ctx->spaceBetween);
        reduct_atom_retain(reduct, widget->ctx->spaceAround);
        reduct_atom_retain(reduct, widget->ctx->stretch);
    }

    if (!REDUCT_ERROR_SUCCESS(&error))
    {
        free(widget->ctx);
        free(widget);
        REDUCT_ERROR_RETHROW(reduct, &error);
    }

    return widget;
}

void induct_widget_free(induct_widget_t* widget)
{
    if (widget == NULL)
    {
        return;
    }

    reduct_atom_release(widget->ctx->reduct, widget->id);

    induct_widget_props_release(widget->ctx->reduct, &widget->props);

    induct_widget_t* child = widget->children;
    while (child != NULL)
    {
        induct_widget_t* next = child->next;
        induct_widget_free(child);
        child = next;
    }

    if (widget->parent != NULL)
    {
        induct_widget_free_child(widget);
        free(widget);
        return;
    }

    reduct_atom_release(widget->ctx->reduct, widget->ctx->row);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->rowReverse);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->column);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->columnReverse);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->nowrap);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->wrap);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->wrapReverse);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->flexStart);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->flexEnd);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->center);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->baseline);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->spaceBetween);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->spaceAround);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->stretch);

    free(widget->ctx);
    free(widget);
}

/*static double induct_widget_apply_easing(double t, induct_widget_easing_t easing)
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

static void induct_widget_props_lerp(induct_widget_props_t* source, const induct_widget_props_t* target,
    induct_widget_overrides_t mask, double t)
{
    if (mask & INDUCT_WIDGET_OVERRIDE_MIN_WIDTH)
    {
        source->minWidth = REDUCT_LERP(source->minWidth, target->minWidth, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MIN_HEIGHT)
    {
        source->minHeight = REDUCT_LERP(source->minHeight, target->minHeight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MAX_WIDTH)
    {
        source->maxWidth = REDUCT_LERP(source->maxWidth, target->maxWidth, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MAX_HEIGHT)
    {
        source->maxHeight = REDUCT_LERP(source->maxHeight, target->maxHeight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_BASIS)
    {
        source->flexBasis = (induct_flex_t)REDUCT_LERP(source->flexBasis, target->flexBasis, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_GROW)
    {
        source->flexGrow = (induct_flex_t)REDUCT_LERP(source->flexGrow, target->flexGrow, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_SHRINK)
    {
        source->flexShrink = (induct_flex_t)REDUCT_LERP(source->flexShrink, target->flexShrink, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_GAP_ROW)
    {
        source->rowGap = REDUCT_LERP(source->rowGap, target->rowGap, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_GAP_COLUMN)
    {
        source->columnGap = REDUCT_LERP(source->columnGap, target->columnGap, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_LEFT)
    {
        source->marginLeft = REDUCT_LERP(source->marginLeft, target->marginLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_TOP)
    {
        source->marginTop = REDUCT_LERP(source->marginTop, target->marginTop, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_RIGHT)
    {
        source->marginRight = REDUCT_LERP(source->marginRight, target->marginRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_MARGIN_BOTTOM)
    {
        source->marginBottom = REDUCT_LERP(source->marginBottom, target->marginBottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_LEFT)
    {
        source->paddingLeft = REDUCT_LERP(source->paddingLeft, target->paddingLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_TOP)
    {
        source->paddingTop = REDUCT_LERP(source->paddingTop, target->paddingTop, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_RIGHT)
    {
        source->paddingRight = REDUCT_LERP(source->paddingRight, target->paddingRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_PADDING_BOTTOM)
    {
        source->paddingBottom = REDUCT_LERP(source->paddingBottom, target->paddingBottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_LEFT)
    {
        source->borderColorLeft = INDUCT_PIXEL_LERP(source->borderColorLeft, target->borderColorLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_TOP)
    {
        source->borderColorTop = INDUCT_PIXEL_LERP(source->borderColorTop, target->borderColorTop, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_RIGHT)
    {
        source->borderColorRight = INDUCT_PIXEL_LERP(source->borderColorRight, target->borderColorRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_COLOR_BOTTOM)
    {
        source->borderColorBottom = INDUCT_PIXEL_LERP(source->borderColorBottom, target->borderColorBottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_LEFT)
    {
        source->borderRadiusTopLeft = REDUCT_LERP(source->borderRadiusTopLeft, target->borderRadiusTopLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_TOP_RIGHT)
    {
        source->borderRadiusTopRight = REDUCT_LERP(source->borderRadiusTopRight, target->borderRadiusTopRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_RIGHT)
    {
        source->borderRadiusBottomRight =
            REDUCT_LERP(source->borderRadiusBottomRight, target->borderRadiusBottomRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_RADIUS_BOTTOM_LEFT)
    {
        source->borderRadiusBottomLeft = REDUCT_LERP(source->borderRadiusBottomLeft, target->borderRadiusBottomLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_LEFT)
    {
        source->borderWidthLeft = REDUCT_LERP(source->borderWidthLeft, target->borderWidthLeft, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_TOP)
    {
        source->borderWidthTop = REDUCT_LERP(source->borderWidthTop, target->borderWidthTop, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_RIGHT)
    {
        source->borderWidthRight = REDUCT_LERP(source->borderWidthRight, target->borderWidthRight, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BORDER_WIDTH_BOTTOM)
    {
        source->borderWidthBottom = REDUCT_LERP(source->borderWidthBottom, target->borderWidthBottom, t);
    }
    if (mask & INDUCT_WIDGET_OVERRIDE_BACKGROUND)
    {
        source->background = INDUCT_PIXEL_LERP(source->background, target->background, t);
    }

    if (t >= 0.5)
    {
        if (mask & INDUCT_WIDGET_OVERRIDE_ALIGN_CONTENT)
        {
            source->alignContent = target->alignContent;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_ALIGN_SELF)
        {
            source->alignSelf = target->alignSelf;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_DIRECTION)
        {
            source->flexDirection = target->flexDirection;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_FLEX_WRAP)
        {
            source->flexWrap = target->flexWrap;
        }
        if (mask & INDUCT_WIDGET_OVERRIDE_JUSTIFY_CONTENT)
        {
            source->justifyContent = target->justifyContent;
        }
    }
}*/

void induct_widget_get_props(induct_widget_t* widget, induct_widget_props_t* out, clock_t now)
{
    REDUCT_UNUSED(now);

    *out = widget->props;

    /*induct_widget_rule_t* rule = widget->rules;
    while (rule != NULL)
    {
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

        t = REDUCT_CLAMP(t, 0.0, 1.0);
        t = induct_widget_apply_easing(t, rule->easing);

        if (t > 0.0)
        {
            induct_widget_props_lerp(out, &rule->props, rule->overrides, t);
        }

        rule = rule->next;
    }*/
}

void induct_widget_render(induct_widget_t* widget, induct_renderer_t* renderer, clock_t now)
{
    REDUCT_UNUSED(renderer);
    REDUCT_UNUSED(now);

    if (widget == NULL)
    {
        return;
    }

    induct_widget_props_t props;
    induct_widget_get_props(widget, &props, now);

    induct_box_t box;
    memcpy(box.borderColor, props.borderColor, sizeof(box.borderColor));
    memcpy(box.borderRadius, props.borderRadius, sizeof(box.borderRadius));
    memcpy(box.borderWidth, props.borderWidth, sizeof(box.borderWidth));
    box.background = props.background;

    induct_rect_t bounds = INDUCT_RECT(0, 0, 100, 100);

    induct_renderer_draw_box(renderer, bounds, &box);

    induct_widget_t* child = widget->children;
    while (child != NULL)
    {
        induct_widget_render(child, renderer, now);
        child = child->next;
    }
}

void induct_widget_set_id(reduct_t* reduct, induct_widget_t* widget, reduct_atom_t* id)
{
    if (widget == NULL)
    {
        return;
    }
    reduct_atom_release(reduct, widget->id);
    widget->id = id;
    reduct_atom_retain(reduct, widget->id);
}

void induct_widget_set_props(reduct_t* reduct, induct_widget_t* widget, induct_widget_props_t* props)
{
    if (widget == NULL)
    {
        return;
    }
    induct_widget_props_release(reduct, &widget->props);
    memcpy(&widget->props, props, sizeof(induct_widget_props_t));
    induct_widget_props_retain(reduct, &widget->props);
}
