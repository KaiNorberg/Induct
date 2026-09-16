#include <induct/widget.h>
#include <reduct/reduct.h>

#include <assert.h>
#include <stddef.h>
#include <string.h>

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
        widget->ctx->flex = reduct_atom_lookup(reduct, "flex", 4, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->grid = reduct_atom_lookup(reduct, "grid", 4, REDUCT_ATOM_LOOKUP_QUOTED);
        widget->ctx->widget = reduct_atom_lookup(reduct, "widget", 6, REDUCT_ATOM_LOOKUP_QUOTED);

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
        reduct_atom_retain(reduct, widget->ctx->flex);
        reduct_atom_retain(reduct, widget->ctx->grid);
        reduct_atom_retain(reduct, widget->ctx->widget);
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
    reduct_atom_release(widget->ctx->reduct, widget->ctx->flex);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->grid);
    reduct_atom_release(widget->ctx->reduct, widget->ctx->widget);

    free(widget->ctx);
    free(widget);
}

void induct_widget_get_props(induct_widget_t* widget, induct_widget_props_t* out, uint64_t now)
{
    REDUCT_UNUSED(now);

    *out = widget->props;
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
    REDUCT_UNUSED(reduct);

    if (widget == NULL)
    {
        return;
    }

    memcpy(&widget->props, props, sizeof(induct_widget_props_t));
}
