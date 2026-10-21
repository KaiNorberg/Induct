#include <induct/pixel.h>
#include <induct/widget.h>
#include <reduct/reduct.h>

#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

// https://www.w3.org/TR/css-easing-1
static const double easingPoints[][4] = {
    [INDUCT_WIDGET_EASING_LINEAR] = {0.0, 0.0, 1.0, 1.0},
    [INDUCT_WIDGET_EASING_IN] = {0.42, 0.0, 1.0, 1.0},
    [INDUCT_WIDGET_EASING_OUT] = {0.0, 0.0, 0.58, 1.0},
    [INDUCT_WIDGET_EASING_IN_OUT] = {0.42, 0.0, 0.58, 1.0},
};

#define EASING_LUT_SIZE 256

static float easingLut[INDUCT_WIDGET_EASING_IN_OUT + 1][EASING_LUT_SIZE + 1];
static bool easingInitialized = false;

static inline double induct_easing_axis(double t, double p1, double p2)
{
    double s = 1.0 - t;
    return 3.0 * s * s * t * p1 + 3.0 * s * t * t * p2 + t * t * t;
}

static double induct_easing_solve(const double points[4], double x)
{
    double low = 0.0;
    double high = 1.0;
    for (int i = 0; i < 64; i++)
    {
        double mid = (low + high) * 0.5;
        if (induct_easing_axis(mid, points[0], points[2]) < x)
        {
            low = mid;
        }
        else
        {
            high = mid;
        }
    }

    return (low + high) * 0.5;
}

static void induct_easing_init(void)
{
    for (size_t easing = 0; easing <= (size_t)INDUCT_WIDGET_EASING_IN_OUT; easing++)
    {
        const double* points = easingPoints[easing];
        for (size_t i = 0; i <= EASING_LUT_SIZE; i++)
        {
            double x = (double)i / (double)EASING_LUT_SIZE;
            double t = induct_easing_solve(points, x);
            easingLut[easing][i] = (float)induct_easing_axis(t, points[1], points[3]);
        }
    }

    easingInitialized = true;
}

double induct_easing_apply(induct_widget_easing_t easing, double progress)
{
    if (!easingInitialized)
    {
        induct_easing_init();
    }

    if (easing < INDUCT_WIDGET_EASING_LINEAR || easing > INDUCT_WIDGET_EASING_IN_OUT)
    {
        easing = INDUCT_WIDGET_EASING_LINEAR;
    }

    if (progress <= 0.0)
    {
        return 0.0;
    }
    if (progress >= 1.0)
    {
        return 1.0;
    }

    double x = progress * (double)EASING_LUT_SIZE;
    size_t index = (size_t)x;
    double t = x - (double)index;
    return (double)easingLut[easing][index] +
        ((double)easingLut[easing][index + 1] - (double)easingLut[easing][index]) * t;
}

typedef enum
{
    INDUCT_WIDGET_FIELD_DOUBLE,
    INDUCT_WIDGET_FIELD_PIXEL,
    INDUCT_WIDGET_FIELD_DISCRETE,
} induct_widget_field_kind_t;

typedef struct
{
    size_t offset;
    size_t size;
    induct_widget_field_kind_t kind;
    bool layout;
} induct_widget_field_t;

#define INDUCT_WIDGET_FIELD(_name, _kind, _layout) \
    {offsetof(induct_widget_props_t, _name), sizeof(((induct_widget_props_t*)NULL)->_name), (_kind), (_layout)}

static const induct_widget_field_t fields[] = {
    INDUCT_WIDGET_FIELD(minWidth, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(maxWidth, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(minHeight, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(maxHeight, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(display, INDUCT_WIDGET_FIELD_DISCRETE, true),
    INDUCT_WIDGET_FIELD(overflow, INDUCT_WIDGET_FIELD_DISCRETE, false),
    INDUCT_WIDGET_FIELD(alignContent, INDUCT_WIDGET_FIELD_DISCRETE, false),
    INDUCT_WIDGET_FIELD(alignItems, INDUCT_WIDGET_FIELD_DISCRETE, false),
    INDUCT_WIDGET_FIELD(alignSelf, INDUCT_WIDGET_FIELD_DISCRETE, false),
    INDUCT_WIDGET_FIELD(flexDirection, INDUCT_WIDGET_FIELD_DISCRETE, true),
    INDUCT_WIDGET_FIELD(flexWrap, INDUCT_WIDGET_FIELD_DISCRETE, true),
    INDUCT_WIDGET_FIELD(justifyContent, INDUCT_WIDGET_FIELD_DISCRETE, false),
    INDUCT_WIDGET_FIELD(flexBasis, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(flexGrow, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(flexShrink, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(rowGap, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(columnGap, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(marginLeft, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(marginTop, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(marginRight, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(marginBottom, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(paddingLeft, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(paddingTop, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(paddingRight, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(paddingBottom, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(borderColorLeft, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(borderColorTop, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(borderColorRight, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(borderColorBottom, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(borderRadiusTopLeft, INDUCT_WIDGET_FIELD_DOUBLE, false),
    INDUCT_WIDGET_FIELD(borderRadiusTopRight, INDUCT_WIDGET_FIELD_DOUBLE, false),
    INDUCT_WIDGET_FIELD(borderRadiusBottomRight, INDUCT_WIDGET_FIELD_DOUBLE, false),
    INDUCT_WIDGET_FIELD(borderRadiusBottomLeft, INDUCT_WIDGET_FIELD_DOUBLE, false),
    INDUCT_WIDGET_FIELD(borderWidthLeft, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(borderWidthTop, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(borderWidthRight, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(borderWidthBottom, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(background, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(fontSize, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(color, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(focusable, INDUCT_WIDGET_FIELD_DISCRETE, false),
    INDUCT_WIDGET_FIELD(transition, INDUCT_WIDGET_FIELD_DISCRETE, false),
    INDUCT_WIDGET_FIELD(transitionEasing, INDUCT_WIDGET_FIELD_DISCRETE, false),
};

#define FIELD_COUNT (sizeof(fields) / sizeof(fields[0]))

static bool initialized = false;
static uint64_t animatableFieldMask = 0;
static uint64_t layoutFieldMask = 0;

static void induct_widget_ensure_init(void)
{
    if (initialized)
    {
        return;
    }

    induct_easing_init();

    for (size_t i = 0; i < FIELD_COUNT; i++)
    {
        if (fields[i].kind == INDUCT_WIDGET_FIELD_DISCRETE)
        {
            continue;
        }

        animatableFieldMask |= (uint64_t)1 << i;
        if (fields[i].layout)
        {
            layoutFieldMask |= (uint64_t)1 << i;
        }
    }

    initialized = true;
}

static uint64_t induct_widget_diff(const induct_widget_props_t* from, const induct_widget_props_t* to)
{
    uint64_t diff = 0;
    for (size_t i = 0; i < FIELD_COUNT; i++)
    {
        const char* a = (const char*)from + fields[i].offset;
        const char* b = (const char*)to + fields[i].offset;
        if (memcmp(a, b, fields[i].size) != 0)
        {
            diff |= (uint64_t)1 << i;
        }
    }

    return diff;
}

static void induct_widget_lerp_field(induct_widget_props_t* out, size_t index, const induct_widget_props_t* from,
    const induct_widget_props_t* to, double t)
{
    char* dst = (char*)out + fields[index].offset;
    const char* src = (const char*)from + fields[index].offset;
    const char* target = (const char*)to + fields[index].offset;

    switch (fields[index].kind)
    {
    case INDUCT_WIDGET_FIELD_DOUBLE:
    {
        double a = *(const double*)src;
        double b = *(const double*)target;
        *(double*)dst = a + (b - a) * t;
        break;
    }
    case INDUCT_WIDGET_FIELD_PIXEL:
    {
        *(induct_pixel_t*)dst = INDUCT_PIXEL_LERP(*(const induct_pixel_t*)src, *(const induct_pixel_t*)target, t);
        break;
    }
    case INDUCT_WIDGET_FIELD_DISCRETE:
    default:
    {
        break;
    }
    }
}

static inline double induct_widget_progress(const induct_widget_t* widget, uint64_t now)
{
    double duration = widget->animTarget.transition;
    if (duration <= 0.0)
    {
        return 1.0;
    }

    double elapsed = (now > widget->animStart) ? (double)(now - widget->animStart) : 0.0;
    return elapsed / (duration * 1000000.0);
}

induct_widget_t* induct_widget_new_child(reduct_t* reduct, induct_widget_t* parent)
{
    induct_widget_t* child = calloc(1, sizeof(induct_widget_t));
    if (child == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }
    child->parent = parent;
    child->ctx = parent->ctx;
    child->dirty = INDUCT_DIRTY_ALL;

    child->handlers.onClick = REDUCT_HANDLE_NIL(reduct);
    child->handlers.onPress = child->handlers.onClick;
    child->handlers.onRelease = child->handlers.onClick;
    child->handlers.onDrag = child->handlers.onClick;
    child->handlers.onEnter = child->handlers.onClick;
    child->handlers.onLeave = child->handlers.onClick;
    child->handlers.onFocus = child->handlers.onClick;
    child->handlers.onBlur = child->handlers.onClick;
    child->handlers.onKeyDown = child->handlers.onClick;
    child->handlers.onKeyUp = child->handlers.onClick;

    if (parent->childrenTail == NULL)
    {
        parent->children = child;
    }
    else
    {
        parent->childrenTail->sibling = child;
    }
    parent->childrenTail = child;
    induct_widget_mark_dirty(parent, INDUCT_DIRTY_STRUCTURE);

    return child;
}

void induct_widget_mark_dirty(induct_widget_t* widget, induct_dirty_t flags)
{
    assert(widget != NULL);

    induct_dirty_t invalidate = flags | INDUCT_DIRTY_RENDER;
    if ((flags & (INDUCT_DIRTY_PROPS | INDUCT_DIRTY_STRUCTURE)) != 0)
    {
        invalidate |= INDUCT_DIRTY_MEASURE_WIDTH | INDUCT_DIRTY_MEASURE_HEIGHT | INDUCT_DIRTY_LAYOUT;
    }

    widget->dirty |= invalidate;

    induct_dirty_t propagated =
        INDUCT_DIRTY_MEASURE_WIDTH | INDUCT_DIRTY_MEASURE_HEIGHT | INDUCT_DIRTY_LAYOUT | INDUCT_DIRTY_RENDER;
    for (induct_widget_t* parent = widget->parent; parent != NULL; parent = parent->parent)
    {
        if ((parent->dirty & propagated) == propagated)
        {
            break;
        }

        parent->dirty |= propagated;
    }
}

static inline void induct_widget_free_child(induct_widget_t* child)
{
    induct_widget_t* current = child->parent->children;
    induct_widget_t* prev = NULL;

    while (current != NULL && current != child)
    {
        prev = current;
        current = current->sibling;
    }

    if (current == NULL)
    {
        return;
    }

    if (prev == NULL)
    {
        child->parent->children = child->sibling;
    }
    else
    {
        prev->sibling = child->sibling;
    }

    if (child->parent->childrenTail == child)
    {
        child->parent->childrenTail = prev;
    }
}

induct_widget_t* induct_widget_new(reduct_t* reduct, induct_widget_t* parent)
{
    induct_widget_ensure_init();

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
    widget->ctx->reduct = reduct;
    widget->ctx->lastModel = REDUCT_HANDLE_NIL(reduct);
    widget->dirty = INDUCT_DIRTY_ALL;

    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        widget->ctx->row = reduct_atom_lookup(reduct, "row", 3, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->rowReverse = reduct_atom_lookup(reduct, "row-reverse", 11, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->column = reduct_atom_lookup(reduct, "column", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->columnReverse = reduct_atom_lookup(reduct, "column-reverse", 14, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->nowrap = reduct_atom_lookup(reduct, "nowrap", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->wrap = reduct_atom_lookup(reduct, "wrap", 4, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->wrapReverse = reduct_atom_lookup(reduct, "wrap-reverse", 12, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->flexStart = reduct_atom_lookup(reduct, "flex-start", 10, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->flexEnd = reduct_atom_lookup(reduct, "flex-end", 8, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->center = reduct_atom_lookup(reduct, "center", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->baseline = reduct_atom_lookup(reduct, "baseline", 8, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->spaceBetween = reduct_atom_lookup(reduct, "space-between", 13, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->spaceAround = reduct_atom_lookup(reduct, "space-around", 12, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->stretch = reduct_atom_lookup(reduct, "stretch", 7, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->none = reduct_atom_lookup(reduct, "none", 4, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->visible = reduct_atom_lookup(reduct, "visible", 7, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->hidden = reduct_atom_lookup(reduct, "hidden", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->flex = reduct_atom_lookup(reduct, "flex", 4, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->grid = reduct_atom_lookup(reduct, "grid", 4, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->widget = reduct_atom_lookup(reduct, "widget", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->linear = reduct_atom_lookup(reduct, "linear", 6, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->easeIn = reduct_atom_lookup(reduct, "ease-in", 7, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->easeOut = reduct_atom_lookup(reduct, "ease-out", 8, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->easeInOut = reduct_atom_lookup(reduct, "ease-in-out", 11, REDUCT_ATOM_LOOKUP_QUOTED);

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
        reduct_atom_retain(reduct, widget->ctx->none);
        reduct_atom_retain(reduct, widget->ctx->visible);
        reduct_atom_retain(reduct, widget->ctx->hidden);
        reduct_atom_retain(reduct, widget->ctx->flex);
        reduct_atom_retain(reduct, widget->ctx->grid);
        reduct_atom_retain(reduct, widget->ctx->widget);
        reduct_atom_retain(reduct, widget->ctx->linear);
        reduct_atom_retain(reduct, widget->ctx->easeIn);
        reduct_atom_retain(reduct, widget->ctx->easeOut);
        reduct_atom_retain(reduct, widget->ctx->easeInOut);

        widget->handlers.onClick = REDUCT_HANDLE_NIL(reduct);
        widget->handlers.onPress = widget->handlers.onClick;
        widget->handlers.onRelease = widget->handlers.onClick;
        widget->handlers.onDrag = widget->handlers.onClick;
        widget->handlers.onEnter = widget->handlers.onClick;
        widget->handlers.onLeave = widget->handlers.onClick;
        widget->handlers.onFocus = widget->handlers.onClick;
        widget->handlers.onBlur = widget->handlers.onClick;
        widget->handlers.onKeyDown = widget->handlers.onClick;
        widget->handlers.onKeyUp = widget->handlers.onClick;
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

    assert(widget->ctx != NULL);
    assert(widget->ctx->reduct != NULL);

    reduct_atom_release(widget->ctx->reduct, widget->id);

    if (widget->ctx->hovered == widget)
    {
        widget->ctx->hovered = NULL;
    }
    if (widget->ctx->active == widget)
    {
        widget->ctx->active = NULL;
    }
    if (widget->ctx->focused == widget)
    {
        widget->ctx->focused = NULL;
    }

    induct_widget_t* child = widget->children;
    while (child != NULL)
    {
        induct_widget_t* next = child->sibling;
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
    reduct_atom_release(widget->ctx->reduct, widget->ctx->none);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->visible);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->hidden);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->flex);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->grid);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->widget);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->linear);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->easeIn);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->easeOut);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->easeInOut);

    if (!REDUCT_HANDLE_IS_NIL(widget->ctx->lastModel))
    {
        REDUCT_HANDLE_RELEASE(reduct, widget->ctx->lastModel);
    }

    free(widget->ctx);
    free(widget);
}

void induct_widget_get_props(induct_widget_t* widget, induct_widget_props_t* out, uint64_t now)
{
    assert(widget != NULL);
    assert(out != NULL);

    *out = widget->animTarget;
    if (widget->animMask == 0)
    {
        return;
    }

    double progress = induct_widget_progress(widget, now);
    if (progress >= 1.0)
    {
        widget->animMask = 0;
        return;
    }

    double t = induct_easing_apply(widget->animTarget.transitionEasing, progress);
    for (uint64_t bits = widget->animMask; bits != 0; bits &= bits - 1)
    {
        size_t index = (size_t)__builtin_ctzll(bits);
        induct_widget_lerp_field(out, index, &widget->animFrom, &widget->animTarget, t);
    }
}

void induct_widget_set_id(induct_widget_t* widget, reduct_atom_t* id)
{
    if (widget == NULL)
    {
        return;
    }

    widget->id = id;
}

void induct_widget_set_content(induct_widget_t* widget, reduct_atom_t* content)
{
    if (widget == NULL)
    {
        return;
    }

    if (widget->content == content)
    {
        return;
    }

    widget->content = content;

    induct_widget_mark_dirty(widget, INDUCT_DIRTY_PROPS);
}

void induct_widget_set_handlers(induct_widget_t* widget, const induct_widget_handlers_t* handlers)
{
    if (widget == NULL)
    {
        return;
    }

    widget->handlers = *handlers;
}

void induct_widget_set_text(induct_widget_t* root, induct_text_t* text, induct_font_t* font)
{
    assert(root != NULL);
    assert(root->parent == NULL);

    root->ctx->text = text;
    root->ctx->font = font;
}

void induct_widget_set_props(induct_widget_t* widget, induct_widget_props_t* props, uint64_t now)
{
    if (widget == NULL)
    {
        return;
    }

    induct_widget_ensure_init();

    if (!widget->animTargetSet)
    {
        widget->animTarget = *props;
        widget->animMask = 0;
        widget->animTargetSet = true;
        return;
    }

    uint64_t changed = induct_widget_diff(&widget->animTarget, props);
    if (changed == 0)
    {
        return;
    }

    if (props->transition <= 0.0)
    {
        widget->animTarget = *props;
        widget->animMask = 0;
        return;
    }

    induct_widget_props_t current;
    induct_widget_get_props(widget, &current, now);
    widget->animFrom = current;

    widget->animTarget = *props;
    widget->animStart = now;
    widget->animMask = (widget->animMask | changed) & animatableFieldMask;
}

static void induct_widget_advance_one(induct_widget_t* widget, uint64_t now)
{
    if (widget == NULL)
    {
        return;
    }

    if (widget->animMask == 0)
    {
        return;
    }

    if (induct_widget_progress(widget, now) >= 1.0)
    {
        widget->animMask = 0;
        induct_widget_mark_dirty(widget, INDUCT_DIRTY_RENDER);
        return;
    }

    if ((widget->animMask & layoutFieldMask) != 0)
    {
        induct_widget_mark_dirty(widget,
            INDUCT_DIRTY_MEASURE_WIDTH | INDUCT_DIRTY_MEASURE_HEIGHT | INDUCT_DIRTY_LAYOUT);
        return;
    }

    induct_widget_mark_dirty(widget, INDUCT_DIRTY_RENDER);
}

void induct_widget_advance(induct_widget_t* widget, uint64_t now)
{
    if (widget == NULL)
    {
        return;
    }

    induct_widget_advance_one(widget, now);
    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_widget_advance(child, now);
    }
}

uint64_t induct_widget_deadline(induct_widget_t* widget)
{
    if (widget == NULL)
    {
        return 0;
    }

    uint64_t deadline = 0;
    if (widget->animMask != 0)
    {
        double end = (double)widget->animStart + widget->animTarget.transition * 1000000.0;
        deadline = (end >= (double)UINT64_MAX) ? UINT64_MAX : (uint64_t)end;
    }

    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        uint64_t childDeadline = induct_widget_deadline(child);
        if (childDeadline != 0 && (deadline == 0 || childDeadline < deadline))
        {
            deadline = childDeadline;
        }
    }

    return deadline;
}

induct_widget_t* induct_widget_hit_test(induct_widget_t* widget, double x, double y)
{
    if (widget == NULL)
    {
        return NULL;
    }

    if (widget->animTarget.display == INDUCT_DISPLAY_NONE)
    {
        return NULL;
    }

    if (x < widget->layout.left || x >= widget->layout.right || y < widget->layout.top || y >= widget->layout.bottom)
    {
        return NULL;
    }

    if (widget->animTarget.overflow == INDUCT_OVERFLOW_HIDDEN)
    {
        const double contentLeft =
            widget->layout.left + widget->animTarget.borderWidthLeft + widget->animTarget.paddingLeft;
        const double contentTop =
            widget->layout.top + widget->animTarget.borderWidthTop + widget->animTarget.paddingTop;
        const double contentRight =
            widget->layout.right - widget->animTarget.borderWidthRight - widget->animTarget.paddingRight;
        const double contentBottom =
            widget->layout.bottom - widget->animTarget.borderWidthBottom - widget->animTarget.paddingBottom;

        if (x < contentLeft || x >= contentRight || y < contentTop || y >= contentBottom)
        {
            return widget;
        }
    }

    x += widget->scrollX;
    y += widget->scrollY;

    for (induct_widget_t* child = widget->children; child != NULL; child = child->sibling)
    {
        induct_widget_t* hit = induct_widget_hit_test(child, x, y);
        if (hit != NULL)
        {
            return hit;
        }
    }

    return widget;
}

#ifdef INDUCT_TESTING

#include "test.h"

INDUCT_TEST_DEFINE(widget_easing)
{
    INDUCT_TEST_ASSERT_NEAR(induct_easing_apply(INDUCT_WIDGET_EASING_LINEAR, 0.5), 0.5, 0.000001);
    for (size_t easing = 0; easing <= (size_t)INDUCT_WIDGET_EASING_IN_OUT; easing++)
    {
        INDUCT_TEST_ASSERT_NEAR(induct_easing_apply((induct_widget_easing_t)easing, 0.0), 0.0, 0.000001);
        INDUCT_TEST_ASSERT_NEAR(induct_easing_apply((induct_widget_easing_t)easing, 1.0), 1.0, 0.000001);
    }

    INDUCT_TEST_ASSERT(induct_easing_apply(INDUCT_WIDGET_EASING_IN, 0.25) < 0.25);
    INDUCT_TEST_ASSERT(induct_easing_apply(INDUCT_WIDGET_EASING_OUT, 0.25) > 0.25);
    INDUCT_TEST_ASSERT_NEAR(induct_easing_apply(INDUCT_WIDGET_EASING_IN_OUT, 0.5), 0.5, 0.000001);

    INDUCT_TEST_ASSERT_NEAR(induct_easing_apply(INDUCT_WIDGET_EASING_IN, -1.0), 0.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(induct_easing_apply(INDUCT_WIDGET_EASING_IN, 2.0), 1.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(induct_easing_apply((induct_widget_easing_t)123, 0.5), 0.5, 0.000001);
}

INDUCT_TEST_DEFINE(widget_props_immediate)
{
    induct_widget_t* widget = induct_widget_new(inductTestReduct, NULL);

    induct_widget_props_t props = {0};
    props.flexBasis = 50.0;
    props.transition = 0.0;

    induct_widget_set_props(widget, &props, 1000);
    INDUCT_TEST_ASSERT(widget->animTargetSet);
    INDUCT_TEST_ASSERT_EQ(widget->animMask, 0);

    induct_widget_props_t out;
    induct_widget_get_props(widget, &out, 1000);
    INDUCT_TEST_ASSERT_NEAR(out.flexBasis, 50.0, 0.000001);

    props.flexBasis = 80.0;
    induct_widget_set_props(widget, &props, 2000);
    INDUCT_TEST_ASSERT_EQ(widget->animMask, 0);
    induct_widget_get_props(widget, &out, 2000);
    INDUCT_TEST_ASSERT_NEAR(out.flexBasis, 80.0, 0.000001);

    induct_widget_set_props(widget, &props, 3000);
    INDUCT_TEST_ASSERT_EQ(widget->animMask, 0);

    induct_widget_free(widget);
}

INDUCT_TEST_DEFINE(widget_props_transition)
{
    induct_widget_t* widget = induct_widget_new(inductTestReduct, NULL);

    induct_widget_props_t from = {0};
    from.flexBasis = 0.0;
    induct_widget_set_props(widget, &from, 0);

    uint64_t start = 1000000000;
    induct_widget_props_t to = from;
    to.flexBasis = 100.0;
    to.transition = 100.0; // Milliseconds.
    to.display = INDUCT_DISPLAY_NONE;
    induct_widget_set_props(widget, &to, start);

    INDUCT_TEST_ASSERT(widget->animMask != 0);
    INDUCT_TEST_ASSERT_EQ(widget->animStart, start);
    INDUCT_TEST_ASSERT_EQ(induct_widget_deadline(widget), start + 100000000);

    induct_widget_props_t out;
    induct_widget_get_props(widget, &out, start + 50000000);
    INDUCT_TEST_ASSERT_NEAR(out.flexBasis, 50.0, 0.001);

    INDUCT_TEST_ASSERT(out.display == INDUCT_DISPLAY_NONE);

    induct_widget_advance(widget, start + 100000000);
    INDUCT_TEST_ASSERT_EQ(widget->animMask, 0);
    induct_widget_get_props(widget, &out, start + 100000000);
    INDUCT_TEST_ASSERT_NEAR(out.flexBasis, 100.0, 0.000001);

    induct_widget_free(widget);
}

INDUCT_TEST_DEFINE(widget_dirty_propagation)
{
    induct_widget_t* root = induct_widget_new(inductTestReduct, NULL);
    induct_widget_t* child = induct_widget_new(inductTestReduct, root);
    induct_widget_t* grandChild = induct_widget_new(inductTestReduct, child);

    induct_widget_mark_dirty(grandChild, INDUCT_DIRTY_PROPS);

    INDUCT_TEST_ASSERT((grandChild->dirty & INDUCT_DIRTY_PROPS) != 0);
    INDUCT_TEST_ASSERT(
        (child->dirty &
            (INDUCT_DIRTY_MEASURE_WIDTH | INDUCT_DIRTY_MEASURE_HEIGHT | INDUCT_DIRTY_LAYOUT | INDUCT_DIRTY_RENDER)) ==
        (INDUCT_DIRTY_MEASURE_WIDTH | INDUCT_DIRTY_MEASURE_HEIGHT | INDUCT_DIRTY_LAYOUT | INDUCT_DIRTY_RENDER));
    INDUCT_TEST_ASSERT((root->dirty & INDUCT_DIRTY_LAYOUT) != 0);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(widget_free_middle_child)
{
    induct_widget_t* root = induct_widget_new(inductTestReduct, NULL);
    induct_widget_t* first = induct_widget_new(inductTestReduct, root);
    induct_widget_t* middle = induct_widget_new(inductTestReduct, root);
    induct_widget_t* last = induct_widget_new(inductTestReduct, root);

    induct_widget_free(middle);

    INDUCT_TEST_ASSERT(root->children == first);
    INDUCT_TEST_ASSERT(first->sibling == last);
    INDUCT_TEST_ASSERT(last->sibling == NULL);
    INDUCT_TEST_ASSERT(root->childrenTail == last);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(widget_hit_test)
{
    induct_widget_t* root = induct_widget_new(inductTestReduct, NULL);
    induct_widget_t* child = induct_widget_new(inductTestReduct, root);
    induct_widget_t* hidden = induct_widget_new(inductTestReduct, root);

    root->layout = INDUCT_RECT(0, 0, 200, 100);
    child->layout = INDUCT_RECT(0, 0, 50, 100);
    hidden->layout = INDUCT_RECT(100, 0, 150, 100);
    hidden->animTarget.display = INDUCT_DISPLAY_NONE;

    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 25, 25) == child);
    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 75, 25) == root);
    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 125, 25) == root);
    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 300, 300) == NULL);
    INDUCT_TEST_ASSERT(induct_widget_hit_test(NULL, 0, 0) == NULL);

    induct_widget_free(root);
}

INDUCT_TEST_DEFINE(widget_hit_test_scrolled)
{
    induct_widget_t* root = induct_widget_new(inductTestReduct, NULL);
    induct_widget_t* container = induct_widget_new(inductTestReduct, root);
    induct_widget_t* child = induct_widget_new(inductTestReduct, container);

    root->layout = INDUCT_RECT(0, 0, 200, 100);
    container->layout = INDUCT_RECT(0, 0, 200, 100);
    container->animTarget.overflow = INDUCT_OVERFLOW_HIDDEN;
    child->layout = INDUCT_RECT(0, 0, 200, 300);

    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 100, 50) == child);

    container->scrollY = 50.0;
    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 100, 50) == child);

    induct_widget_t* below = induct_widget_new(inductTestReduct, container);
    below->layout = INDUCT_RECT(0, 250, 200, 300);
    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 100, 50) == child);

    container->scrollY = 260.0;
    INDUCT_TEST_ASSERT(induct_widget_hit_test(root, 100, 50) == below);

    induct_widget_free(root);
}

#endif /* INDUCT_TESTING */
