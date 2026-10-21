#include "induct/rect.h"
#include <induct/font.h>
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

static void induct_renderer_draw_widget_widget(induct_renderer_t* renderer, induct_widget_t* widget, uint64_t now,
    double offsetX, double offsetY)
{
    induct_box_t box;

    induct_widget_props_t props;
    induct_widget_get_props(widget, &props, now);
    memcpy(box.borderColor, props.borderColor, sizeof(box.borderColor));
    memcpy(box.borderRadius, props.borderRadius, sizeof(box.borderRadius));
    memcpy(box.borderWidth, props.borderWidth, sizeof(box.borderWidth));
    box.background = props.background;

    const induct_rect_t layout = INDUCT_RECT_OFFSET(widget->layout, offsetX, offsetY);

    induct_renderer_draw_box(renderer, layout, &box);

    if (widget->content != NULL && widget->ctx->font != NULL)
    {
        induct_font_metrics_t metrics;
        induct_font_get_metrics(widget->ctx->font, props.fontSize, &metrics);

        induct_rect_t box;
        induct_font_measure(widget->ctx->font, props.fontSize, widget->content->string, widget->content->length, &box);
        const double textWidth = INDUCT_RECT_WIDTH(box);
        const double textHeight = metrics.ascent + metrics.descent;

        const double left = layout.left + props.borderWidthLeft + props.paddingLeft;
        const double top = layout.top + props.borderWidthTop + props.paddingTop;
        const double right = layout.right - props.borderWidthRight - props.paddingRight;
        const double bottom = layout.bottom - props.borderWidthBottom - props.paddingBottom;
        const double width = right > left ? right - left : 0.0;
        const double height = bottom > top ? bottom - top : 0.0;

        const bool column = (props.flexDirection == INDUCT_FLEX_DIRECTION_COLUMN ||
            props.flexDirection == INDUCT_FLEX_DIRECTION_COLUMN_REVERSE);

        const double mainSpace = column ? height - textHeight : width - textWidth;
        const double crossSpace = column ? width - textWidth : height - textHeight;

        double mainOffset = 0.0;
        if (props.justifyContent == INDUCT_JUSTIFY_CONTENT_CENTER)
        {
            mainOffset = mainSpace * 0.5;
        }
        else if (props.justifyContent == INDUCT_JUSTIFY_CONTENT_FLEX_END)
        {
            mainOffset = mainSpace;
        }

        double crossOffset = 0.0;
        if (props.alignItems == INDUCT_ALIGN_ITEMS_CENTER)
        {
            crossOffset = crossSpace * 0.5;
        }
        else if (props.alignItems == INDUCT_ALIGN_ITEMS_FLEX_END)
        {
            crossOffset = crossSpace;
        }

        const induct_rect_t clip = INDUCT_RECT(left, top, width, height);

        induct_renderer_push_clip(renderer, clip);
        induct_renderer_push_blend_mode(renderer, INDUCT_BLEND_ALPHA);
        induct_renderer_draw_text(renderer, widget->ctx->font, props.fontSize,
            clip.left + (column ? crossOffset : mainOffset),
            clip.top + (column ? mainOffset : crossOffset) + metrics.ascent, widget->content->string,
            widget->content->length, props.color);
        induct_renderer_pop_blend_mode(renderer);
        induct_renderer_pop_clip(renderer);
    }

    bool clipped = false;

    induct_widget_t* child = widget->children;
    if (child != NULL && props.overflow == INDUCT_OVERFLOW_HIDDEN)
    {
        const induct_rect_t childClip =
            INDUCT_RECT_FROM_CORNERS(layout.left + props.borderWidthLeft + props.paddingLeft,
                layout.top + props.borderWidthTop + props.paddingTop,
                layout.right - props.borderWidthRight - props.paddingRight,
                layout.bottom - props.borderWidthBottom - props.paddingBottom);

        if (INDUCT_RECT_VALID(childClip))
        {
            induct_renderer_push_clip(renderer, childClip);
            clipped = true;
        }
    }

    while (child != NULL)
    {
        induct_widget_props_t childProps;
        induct_widget_get_props(child, &childProps, now);

        if (childProps.display == INDUCT_DISPLAY_NONE)
        {
            child = child->sibling;
            continue;
        }

        induct_renderer_draw_widget_widget(renderer, child, now, offsetX - widget->scrollX, offsetY - widget->scrollY);
        child = child->sibling;
    }

    if (clipped)
    {
        induct_renderer_pop_clip(renderer);
    }

    widget->dirty = INDUCT_DIRTY_NONE;
}

bool induct_renderer_draw_widget(induct_renderer_t* renderer, induct_widget_t* widget, uint64_t now)
{
    // Dirtiness always propagates to the root.
    if (widget == NULL || (widget->dirty & INDUCT_DIRTY_RENDER) == 0)
    {
        return false;
    }

    induct_renderer_draw_widget_widget(renderer, widget, now, 0.0, 0.0);
    return true;
}

void induct_renderer_draw_text(induct_renderer_t* renderer, induct_font_t* font, double size, double x, double y,
    const char* string, size_t length, induct_pixel_t color)
{
    if (string == NULL)
    {
        return;
    }

    double pen = 0;
    const char* c = string;
    while ((size_t)c - (size_t)string < length)
    {
        uint32_t codepointLength = 0;
        const uint32_t codepoint = induct_font_decode_utf8(c, &codepointLength);
        c += codepointLength;

        induct_glyph_t glyph;
        induct_font_get_glyph(font, size, codepoint, &glyph);

        if (INDUCT_RECT_VALID(glyph.rect))
        {
            const double left = floor(x + pen + glyph.bearingX + 0.5);
            const double top = floor(y - glyph.bearingY + 0.5);
            induct_renderer_draw_texture(renderer,
                INDUCT_RECT(left, top, INDUCT_RECT_WIDTH(glyph.rect), INDUCT_RECT_HEIGHT(glyph.rect)), glyph.rect,
                glyph.atlas, color);
        }

        pen += glyph.advance;
    }
}