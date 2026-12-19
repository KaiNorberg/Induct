#include <induct/pixel.h>
#include <induct/widget.h>
#include <reduct/reduct.h>

#include <assert.h>
#include <float.h>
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
    INDUCT_WIDGET_FIELD(fontWeight, INDUCT_WIDGET_FIELD_DOUBLE, true),
    INDUCT_WIDGET_FIELD(color, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(imageTint, INDUCT_WIDGET_FIELD_PIXEL, false),
    INDUCT_WIDGET_FIELD(imageFit, INDUCT_WIDGET_FIELD_DISCRETE, false),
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

    induct_widget_handlers_clear(&child->handlers);
    induct_widget_painter_clear(&child->painter);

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

induct_dirty_t induct_widget_dirty(const induct_widget_t* widget)
{
    return widget != NULL ? widget->dirty : INDUCT_DIRTY_NONE;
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

    for (induct_widget_t* parent = widget->parent; parent != NULL; parent = parent->parent)
    {
        if ((parent->dirty & invalidate) == invalidate)
        {
            break;
        }

        parent->dirty |= invalidate;
    }
}

static inline void induct_widget_unlink(induct_widget_t* child)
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
    widget->ctx->lastModel = REDUCT_HANDLE_NONE();
    widget->dirty = INDUCT_DIRTY_ALL;

    induct_widget_handlers_clear(&widget->handlers);
    induct_widget_painter_clear(&widget->painter);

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

    reduct_string_release(widget->ctx->reduct, widget->id);
    reduct_string_release(widget->ctx->reduct, widget->content);
    reduct_string_release(widget->ctx->reduct, widget->font);
    reduct_string_release(widget->ctx->reduct, widget->image);
    reduct_string_release(widget->ctx->reduct, widget->cursorImage);
    REDUCT_HANDLE_RELEASE(widget->ctx->reduct, widget->painter.function);
    REDUCT_HANDLE_RELEASE(widget->ctx->reduct, widget->painter.args);

    if (widget->ctx->hovered == widget)
    {
        widget->ctx->hovered = NULL;
    }
    if (widget->ctx->prevHovered == widget)
    {
        widget->ctx->prevHovered = NULL;
    }
    if (widget->ctx->active == widget)
    {
        widget->ctx->active = NULL;
    }
    if (widget->ctx->focused == widget)
    {
        widget->ctx->focused = NULL;
    }
    if (widget->ctx->lastClickTarget == widget)
    {
        widget->ctx->lastClickTarget = NULL;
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
        induct_widget_unlink(widget);
        free(widget);
        return;
    }

    if (!REDUCT_HANDLE_IS_NONE(widget->ctx->lastModel))
    {
        REDUCT_HANDLE_RELEASE(widget->ctx->reduct, widget->ctx->lastModel);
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

induct_rect_t induct_widget_content_rect(const induct_widget_props_t* props, induct_rect_t layout)
{
    assert(props != NULL);

    const double left = layout.left + props->borderWidthLeft + props->paddingLeft;
    const double top = layout.top + props->borderWidthTop + props->paddingTop;
    const double right = layout.right - props->borderWidthRight - props->paddingRight;
    const double bottom = layout.bottom - props->borderWidthBottom - props->paddingBottom;

    return INDUCT_RECT(left, top, right > left ? right - left : 0.0, bottom > top ? bottom - top : 0.0);
}

void induct_widget_painter_clear(induct_widget_painter_t* painter)
{
    assert(painter != NULL);

    painter->function = REDUCT_HANDLE_NONE();
    painter->args = REDUCT_HANDLE_NONE();
}

void induct_widget_set_painter(induct_widget_t* widget, const induct_widget_painter_t* painter)
{
    if (widget == NULL)
    {
        return;
    }

    assert(painter != NULL);

    if (REDUCT_HANDLE_IS_SAME(widget->painter.function, painter->function) &&
        REDUCT_HANDLE_IS_SAME(widget->painter.args, painter->args))
    {
        return;
    }

    REDUCT_HANDLE_RETAIN(widget->ctx->reduct, painter->function);
    REDUCT_HANDLE_RETAIN(widget->ctx->reduct, painter->args);
    REDUCT_HANDLE_RELEASE(widget->ctx->reduct, widget->painter.function);
    REDUCT_HANDLE_RELEASE(widget->ctx->reduct, widget->painter.args);

    widget->painter = *painter;
    widget->paintFailed = false;

    induct_widget_mark_dirty(widget, INDUCT_DIRTY_RENDER);
}

void induct_widget_set_id(induct_widget_t* widget, reduct_string_t* id)
{
    if (widget == NULL || widget->id == id)
    {
        return;
    }

    reduct_string_t* old = widget->id;
    widget->id = id;
    reduct_string_retain(widget->ctx->reduct, id);
    reduct_string_release(widget->ctx->reduct, old);
}

static void induct_widget_set_string(induct_widget_t* widget, reduct_string_t** field, reduct_string_t* value)
{
    assert(widget != NULL);
    assert(field != NULL);

    if (*field == value)
    {
        return;
    }

    reduct_t* reduct = widget->ctx->reduct;
    reduct_string_t* old = *field;

    reduct_string_retain(reduct, value);
    *field = value;
    reduct_string_release(reduct, old);

    induct_widget_mark_dirty(widget, INDUCT_DIRTY_PROPS);
}

void induct_widget_set_content(induct_widget_t* widget, reduct_string_t* content)
{
    if (widget == NULL)
    {
        return;
    }

    induct_widget_set_string(widget, &widget->content, content);
}

void induct_widget_set_font(induct_widget_t* widget, reduct_string_t* font)
{
    if (widget == NULL)
    {
        return;
    }

    induct_widget_set_string(widget, &widget->font, font);
}

void induct_widget_set_image(induct_widget_t* widget, reduct_string_t* image)
{
    if (widget == NULL)
    {
        return;
    }

    induct_widget_set_string(widget, &widget->image, image);
}

void induct_widget_set_cursor_image(induct_widget_t* widget, reduct_string_t* image)
{
    if (widget == NULL)
    {
        return;
    }

    induct_widget_set_string(widget, &widget->cursorImage, image);
}

void induct_widget_handlers_clear(induct_widget_handlers_t* handlers)
{
    assert(handlers != NULL);

    reduct_handle_t none = REDUCT_HANDLE_NONE();
    for (size_t i = 0; i < sizeof(induct_widget_handlers_t) / sizeof(reduct_handle_t); i++)
    {
        ((reduct_handle_t*)handlers)[i] = none;
    }
}

void induct_widget_set_handlers(induct_widget_t* widget, const induct_widget_handlers_t* handlers)
{
    if (widget == NULL)
    {
        return;
    }

#ifndef NDEBUG
    for (size_t i = 0; i < sizeof(induct_widget_handlers_t) / sizeof(reduct_handle_t); i++)
    {
        reduct_handle_t handler = ((const reduct_handle_t*)handlers)[i];
        assert(REDUCT_HANDLE_IS_NONE(handler) || REDUCT_HANDLE_IS_CALLABLE(handler));
    }
#endif

    widget->handlers = *handlers;
}

void induct_widget_props_init(induct_widget_props_t* props)
{
    assert(props != NULL);

    memset(props, 0, sizeof(induct_widget_props_t));

    props->maxWidth = DBL_MAX;
    props->maxHeight = DBL_MAX;
    props->color = INDUCT_PIXEL_WHITE;
    props->imageTint = INDUCT_PIXEL_WHITE;
    props->fontSize = 16.0;
    props->fontWeight = 0.0;
    props->alignContent = INDUCT_ALIGN_CONTENT_INITIAL;
    props->alignItems = INDUCT_ALIGN_ITEMS_INITIAL;
    props->flexBasis = INDUCT_FLEX_BASIS_INITIAL;
    props->flexShrink = INDUCT_FLEX_SHRINK_INITIAL;
    props->transitionEasing = INDUCT_WIDGET_EASING_LINEAR;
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

    if (!INDUCT_RECT_CONTAINS(widget->layout, x, y))
    {
        return NULL;
    }

    if (widget->animTarget.overflow == INDUCT_OVERFLOW_HIDDEN)
    {
        const induct_rect_t content = induct_widget_content_rect(&widget->animTarget, widget->layout);
        if (!INDUCT_RECT_CONTAINS(content, x, y))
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
