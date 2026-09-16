#include "induct/rect.h"
#include <induct/renderer.h>
#include <induct/widget.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define INDUCT_RENDERER_MAX_BACKEND 8

static induct_renderer_backend_t backends[INDUCT_RENDERER_MAX_BACKEND];
static uint32_t backendCount = 0;

void induct_renderer_register(induct_renderer_backend_t* backend)
{
    if (backendCount >= INDUCT_RENDERER_MAX_BACKEND)
    {
        printf("maximum backend count reached");
        abort();
    }

    backends[backendCount++] = *backend;
}

induct_renderer_t* induct_renderer_new(induct_window_t* window, const char* name)
{
    for (uint32_t i = 0; i < backendCount; i++)
    {
        if (strcmp(backends[i].name, name) == 0)
        {
            return backends[i].create_instance(window, &backends[i]);
        }
    }

    REDUCT_ERROR_THROW(induct_window_get_reduct(window), "renderer backend not found");
}

void induct_renderer_free(induct_renderer_t* renderer)
{
    for (uint32_t i = 0; i < backendCount; i++)
    {
        if (renderer->backend == &backends[i])
        {
            backends[i].destroy_instance(renderer);
            return;
        }
    }

    free(renderer);
}

static void induct_renderer_render_widget(induct_renderer_t* renderer, induct_widget_t* widget, uint64_t now)
{
    induct_box_t box;

    induct_widget_props_t props;
    induct_widget_get_props(widget, &props, now);
    memcpy(box.borderColor, props.borderColor, sizeof(box.borderColor));
    memcpy(box.borderRadius, props.borderRadius, sizeof(box.borderRadius));
    memcpy(box.borderWidth, props.borderWidth, sizeof(box.borderWidth));
    box.background = props.background;

    induct_renderer_draw_box(renderer, widget->layout, &box);

    induct_widget_t* child = widget->children;
    while (child != NULL)
    {
        induct_renderer_render_widget(renderer, child, now);
        child = child->sibling;
    }

    widget->dirty = INDUCT_DIRTY_NONE;
}

bool induct_renderer_render(induct_renderer_t* renderer, induct_widget_t* widget, uint64_t now)
{
    // Dirtiness always propagates to the root.
    if (widget == NULL || (widget->dirty & INDUCT_DIRTY_RENDER) == 0)
    {
        return false;
    }

    induct_renderer_render_widget(renderer, widget, now);
    return true;
}