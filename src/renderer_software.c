#include <induct/error.h>
#include <induct/pixel.h>
#include <induct/rect.h>
#include <induct/region.h>
#include <induct/renderer.h>
#include <induct/window.h>

#include <reduct/reduct.h>

#include <errno.h>
#include <math.h>
#include <stdint.h>

static void* induct_software_memset_pixel(void* s, induct_pixel_t c, size_t n)
{
    uint32_t* p = s;
    uint64_t c64 = ((uint64_t)c.argb << 32) | (uint64_t)c.argb;

    while (((uintptr_t)p & 3) && n)
    {
        *p++ = c.argb;
        n--;
    }

    while (n >= 16)
    {
        ((uint64_t*)p)[0] = c64;
        ((uint64_t*)p)[1] = c64;
        ((uint64_t*)p)[2] = c64;
        ((uint64_t*)p)[3] = c64;
        ((uint64_t*)p)[4] = c64;
        ((uint64_t*)p)[5] = c64;
        ((uint64_t*)p)[6] = c64;
        ((uint64_t*)p)[7] = c64;
        p += 16;
        n -= 16;
    }

    while (n >= 4)
    {
        ((uint64_t*)p)[0] = c64;
        ((uint64_t*)p)[1] = c64;
        p += 4;
        n -= 4;
    }

    while (n)
    {
        *p++ = c.argb;
        n--;
    }

    return s;
}

#define INDUCT_SOFTWARE_COVERAGE(_d) ((_d) <= -0.5 ? 1.0 : ((_d) >= 0.5 ? 0.0 : 0.5 - (_d)))

static double induct_software_rrect_sdf(double px, double py, double left, double top, double right, double bottom,
    double rTL, double rTR, double rBR, double rBL)
{
    double dx, dy;

    if (px <= left + rTL && py <= top + rTL)
    {
        dx = px - (left + rTL);
        dy = py - (top + rTL);
        return sqrt(dx * dx + dy * dy) - rTL;
    }

    if (px >= right - rTR && py <= top + rTR)
    {
        dx = px - (right - rTR);
        dy = py - (top + rTR);
        return sqrt(dx * dx + dy * dy) - rTR;
    }
    if (px >= right - rBR && py >= bottom - rBR)
    {
        dx = px - (right - rBR);
        dy = py - (bottom - rBR);
        return sqrt(dx * dx + dy * dy) - rBR;
    }
    if (px <= left + rBL && py >= bottom - rBL)
    {
        dx = px - (left + rBL);
        dy = py - (bottom - rBL);
        return sqrt(dx * dx + dy * dy) - rBL;
    }

    double dIn = fmin(fmin(px - left, right - px), fmin(py - top, bottom - py));
    return -dIn;
}

static inline induct_pixel_t induct_software_border_color_at(const induct_box_t* box, double px, double py, double cx,
    double cy, double hw, double hh)
{
    double nx = (hw > 0.0) ? ((px - cx) / hw) : 0.0;
    double ny = (hh > 0.0) ? ((py - cy) / hh) : 0.0;

    if (fabs(ny) >= fabs(nx))
    {
        return (ny < 0.0) ? box->borderColorTop : box->borderColorBottom;
    }

    return (nx < 0.0) ? box->borderColorLeft : box->borderColorRight;
}

#define INDUCT_SOFTWARE_MAX_STACK 64
#define INDUCT_SOFTWARE_MAX_TEXTURES 1024

typedef struct induct_software_texture
{
    induct_pixel_t* pixels;
    uint32_t width;
    uint32_t height;
    uint32_t stride;
} induct_software_texture_t;

typedef struct induct_software
{
    induct_renderer_t base;
    induct_window_t* window;
    induct_texture_t targets[INDUCT_SOFTWARE_MAX_STACK];
    uint32_t targetCount;
    induct_rect_t clips[INDUCT_SOFTWARE_MAX_STACK];
    uint32_t clipCount;
    induct_blend_mode_t blendModes[INDUCT_SOFTWARE_MAX_STACK];
    uint32_t blendModeCount;
    induct_software_texture_t textures[INDUCT_SOFTWARE_MAX_TEXTURES];
} induct_software_t;

static induct_success_t induct_software_create_instance(struct induct_renderer_backend* backend,
    induct_window_t* window, struct induct_renderer** out, induct_error_t* error)
{
    assert(out != NULL);

    induct_software_t* renderer = calloc(1, sizeof(induct_software_t));
    if (renderer == NULL)
    {
        INDUCT_ERROR(error, ENOMEM, "out of memory");
        return false;
    }
    renderer->base.backend = backend;
    renderer->window = window;

    *out = (induct_renderer_t*)renderer;
    return true;
}

static void induct_software_destroy_instance(induct_renderer_t* renderer)
{
    induct_software_t* softwareRenderer = (induct_software_t*)renderer;
    for (uint32_t i = 0; i < INDUCT_SOFTWARE_MAX_TEXTURES; i++)
    {
        induct_software_texture_t* texture = &softwareRenderer->textures[i];
        if (texture->pixels != NULL)
        {
            free(texture->pixels);
        }
    }
    free(softwareRenderer);
}

static induct_success_t induct_software_create_texture(induct_renderer_t* renderer, uint32_t width, uint32_t height,
    const induct_pixel_t* pixels, induct_texture_t* out, induct_error_t* error)
{
    induct_software_t* software = (induct_software_t*)renderer;

    induct_texture_t textureId = 0;
    for (; textureId < INDUCT_SOFTWARE_MAX_TEXTURES; textureId++)
    {
        if (software->textures[textureId].pixels == NULL)
        {
            break;
        }
    }

    if (textureId >= INDUCT_SOFTWARE_MAX_TEXTURES)
    {
        INDUCT_ERROR(error, ENOMEM, "maximum texture count reached");
        return false;
    }

    induct_software_texture_t* texture = &software->textures[textureId];
    texture->width = width;
    texture->height = height;
    texture->pixels = malloc(width * height * sizeof(induct_pixel_t));
    if (texture->pixels == NULL)
    {
        INDUCT_ERROR(error, ENOMEM, "out of memory");
        return false;
    }

    if (pixels != NULL)
    {
        memcpy(texture->pixels, pixels, width * height * sizeof(induct_pixel_t));
    }
    else
    {
        memset(texture->pixels, 0, width * height * sizeof(induct_pixel_t));
    }

    *out = textureId;
    return true;
}

static void induct_software_destroy_texture(induct_renderer_t* renderer, induct_texture_t texture)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (texture >= INDUCT_SOFTWARE_MAX_TEXTURES)
    {
        return;
    }

    if (software->textures[texture].pixels != NULL)
    {
        free(software->textures[texture].pixels);
        software->textures[texture].pixels = NULL;
    }
    software->textures[texture].width = 0;
    software->textures[texture].height = 0;
}

static induct_success_t induct_software_push_target(induct_renderer_t* renderer, induct_texture_t texture,
    induct_error_t* error)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->targetCount >= INDUCT_SOFTWARE_MAX_STACK)
    {
        INDUCT_ERROR(error, ENOSPC, "maximum target stack reached");
        return false;
    }

    if (texture >= INDUCT_SOFTWARE_MAX_TEXTURES || software->textures[texture].pixels == NULL)
    {
        INDUCT_ERROR(error, EINVAL, "invalid texture handle");
        return false;
    }

    software->targets[software->targetCount++] = texture;
    return true;
}

static void induct_software_pop_target(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->targetCount > 0)
    {
        software->targetCount--;
    }
}

static induct_success_t induct_software_push_clip(induct_renderer_t* renderer, induct_rect_t clip,
    induct_error_t* error)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->clipCount >= INDUCT_SOFTWARE_MAX_STACK)
    {
        INDUCT_ERROR(error, ENOSPC, "maximum clip stack reached");
        return false;
    }

    if (software->clipCount > 0)
    {
        induct_rect_t current = software->clips[software->clipCount - 1];
        software->clips[software->clipCount] = INDUCT_RECT_INTERSECTION(current, clip);
    }
    else
    {
        software->clips[software->clipCount] = clip;
    }

    software->clipCount++;
    return true;
}

static void induct_software_pop_clip(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->clipCount > 0)
    {
        software->clipCount--;
    }
}

static induct_success_t induct_software_push_blend_mode(induct_renderer_t* renderer, induct_blend_mode_t blendMode,
    induct_error_t* error)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->blendModeCount >= INDUCT_SOFTWARE_MAX_STACK)
    {
        INDUCT_ERROR(error, ENOSPC, "maximum blend mode stack reached");
        return false;
    }

    software->blendModes[software->blendModeCount++] = blendMode;
    return true;
}

static void induct_software_pop_blend_mode(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->blendModeCount > 0)
    {
        software->blendModeCount--;
    }
}

static induct_success_t induct_software_begin_frame(induct_renderer_t* renderer, induct_error_t* error)
{
    REDUCT_UNUSED(renderer);
    REDUCT_UNUSED(error);
    return true;
}

static induct_success_t induct_software_blit_to_window(induct_renderer_t* renderer, induct_texture_t textureId,
    induct_rect_t src, induct_rect_t dest, induct_error_t* error)
{
    induct_software_t* software = (induct_software_t*)renderer;

    if (textureId >= INDUCT_SOFTWARE_MAX_TEXTURES || software->textures[textureId].pixels == NULL)
    {
        INDUCT_ERROR(error, EINVAL, "invalid texture handle for blit");
        return false;
    }

    induct_software_texture_t* tex = &software->textures[textureId];
    return induct_window_blit(software->window, tex->pixels, src, dest, error);
}

static induct_success_t induct_software_end_frame(induct_renderer_t* renderer, induct_error_t* error)
{
    REDUCT_UNUSED(error);

    induct_software_t* software = (induct_software_t*)renderer;

    software->targetCount = 0;
    return true;
}

static inline induct_success_t induct_software_get_target(induct_software_t* software, induct_rect_t rect,
    induct_software_texture_t** outTexture, induct_rect_t* outRect, induct_blend_mode_t* outBlendMode,
    induct_error_t* error)
{
    if (software->targetCount == 0)
    {
        INDUCT_ERROR(error, EINVAL, "no render target set");
        return false;
    }

    induct_texture_t targetId = software->targets[software->targetCount - 1];
    *outTexture = &software->textures[targetId];

    induct_rect_t clippedRect = rect;
    if (software->clipCount > 0)
    {
        clippedRect = INDUCT_RECT_INTERSECTION(rect, software->clips[software->clipCount - 1]);
    }

    induct_rect_t textureRect = INDUCT_RECT(0, 0, (double)(*outTexture)->width, (double)(*outTexture)->height);
    clippedRect = INDUCT_RECT_INTERSECTION(clippedRect, textureRect);

    *outRect = clippedRect;
    *outBlendMode =
        software->blendModeCount > 0 ? software->blendModes[software->blendModeCount - 1] : INDUCT_BLEND_NONE;
    return true;
}

static induct_success_t induct_software_draw_rect(induct_renderer_t* renderer, induct_rect_t rect, induct_pixel_t color,
    induct_error_t* error)
{
    induct_software_t* software = (induct_software_t*)renderer;

    induct_software_texture_t* target;
    induct_rect_t clipped;
    induct_blend_mode_t blendMode;
    if (!induct_software_get_target(software, rect, &target, &clipped, &blendMode, error))
    {
        return false;
    }

    if (blendMode == INDUCT_BLEND_NONE || color.a == 0xFF)
    {
        for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
        {
            induct_software_memset_pixel(target->pixels + y * target->width + (int32_t)clipped.left, color,
                (size_t)((int32_t)clipped.right - (int32_t)clipped.left));
        }
        return true;
    }

    for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
    {
        for (int32_t x = (int32_t)clipped.left; x < (int32_t)clipped.right; x++)
        {
            induct_pixel_t* dest = &target->pixels[y * target->width + x];
            *dest = INDUCT_PIXEL_BLEND(*dest, color);
        }
    }

    return true;
}

static induct_success_t induct_software_draw_rect_border(induct_renderer_t* renderer, induct_rect_t rect,
    double thickness, induct_pixel_t color, induct_error_t* error)
{
    if (thickness <= 0.0)
    {
        return true;
    }

    induct_rect_t top = INDUCT_RECT(rect.left, rect.top, rect.right, rect.top + thickness);
    induct_rect_t bottom = INDUCT_RECT(rect.left, rect.bottom - thickness, rect.right, rect.bottom);
    induct_rect_t left = INDUCT_RECT(rect.left, rect.top + thickness, rect.left + thickness, rect.bottom - thickness);
    induct_rect_t right =
        INDUCT_RECT(rect.right - thickness, rect.top + thickness, rect.right, rect.bottom - thickness);

    if (!induct_software_draw_rect(renderer, top, color, error))
    {
        return false;
    }
    if (!induct_software_draw_rect(renderer, bottom, color, error))
    {
        return false;
    }
    if (!induct_software_draw_rect(renderer, left, color, error))
    {
        return false;
    }
    if (!induct_software_draw_rect(renderer, right, color, error))
    {
        return false;
    }

    return true;
}

static induct_success_t induct_software_draw_box(induct_renderer_t* renderer, induct_rect_t rect,
    const induct_box_t* box, induct_error_t* error)
{
    induct_software_t* software = (induct_software_t*)renderer;

    induct_software_texture_t* target;
    induct_rect_t clipped;
    induct_blend_mode_t blendMode;
    if (!induct_software_get_target(software, rect, &target, &clipped, &blendMode, error))
    {
        return false;
    }

    const double left = rect.left;
    const double top = rect.top;
    const double right = rect.right;
    const double bottom = rect.bottom;
    const double w = right - left;
    const double h = bottom - top;
    const double cx = left + w * 0.5;
    const double cy = top + h * 0.5;

    double rTL = fmax(box->borderRadiusTopLeft, 0.0);
    double rTR = fmax(box->borderRadiusTopRight, 0.0);
    double rBR = fmax(box->borderRadiusBottomRight, 0.0);
    double rBL = fmax(box->borderRadiusBottomLeft, 0.0);

    double f = 1.0;
    if (rTL + rTR > 0.0)
    {
        f = fmin(f, w / (rTL + rTR));
    }
    if (rBL + rBR > 0.0)
    {
        f = fmin(f, w / (rBL + rBR));
    }
    if (rTL + rBL > 0.0)
    {
        f = fmin(f, h / (rTL + rBL));
    }
    if (rTR + rBR > 0.0)
    {
        f = fmin(f, h / (rTR + rBR));
    }
    if (f < 1.0)
    {
        rTL *= f;
        rTR *= f;
        rBR *= f;
        rBL *= f;
    }

    const double bwL = fmax(box->borderWidthLeft, 0.0);
    const double bwT = fmax(box->borderWidthTop, 0.0);
    const double bwR = fmax(box->borderWidthRight, 0.0);
    const double bwB = fmax(box->borderWidthBottom, 0.0);
    const bool hasBorder = (bwL > 0.0 || bwT > 0.0 || bwR > 0.0 || bwB > 0.0);

    const double iLeft = left + bwL;
    const double iTop = top + bwT;
    const double iRight = right - bwR;
    const double iBottom = bottom - bwB;
    const double irTL = fmax(rTL - fmax(bwL, bwT), 0.0);
    const double irTR = fmax(rTR - fmax(bwR, bwT), 0.0);
    const double irBR = fmax(rBR - fmax(bwR, bwB), 0.0);
    const double irBL = fmax(rBL - fmax(bwL, bwB), 0.0);
    const bool hasInner = (iRight > iLeft && iBottom > iTop);

    const double maxR = fmax(fmax(rTL, rTR), fmax(rBR, rBL));
    induct_rect_t safeRect = {
        .left = ceil(iLeft + maxR + 1.0),
        .top = ceil(iTop + maxR + 1.0),
        .right = floor(iRight - maxR - 1.0),
        .bottom = floor(iBottom - maxR - 1.0),
    };
    safeRect = INDUCT_RECT_INTERSECTION(safeRect, clipped);

    if (INDUCT_RECT_VALID(safeRect) && hasInner)
    {
        if (blendMode == INDUCT_BLEND_NONE || box->background.a == 0xFF)
        {
            for (int32_t y = (int32_t)safeRect.top; y < (int32_t)safeRect.bottom; y++)
            {
                induct_software_memset_pixel(target->pixels + y * target->width + (int32_t)safeRect.left,
                    box->background, (size_t)INDUCT_RECT_WIDTH(safeRect));
            }
        }
        else
        {
            for (int32_t y = (int32_t)safeRect.top; y < (int32_t)safeRect.bottom; y++)
            {
                for (int32_t x = (int32_t)safeRect.left; x < (int32_t)safeRect.right; x++)
                {
                    induct_pixel_t* dest = &target->pixels[y * target->width + x];
                    *dest = INDUCT_PIXEL_BLEND(*dest, box->background);
                }
            }
        }
    }

    const bool safeValid = INDUCT_RECT_VALID(safeRect);

    for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
    {
        for (int32_t x = (int32_t)clipped.left; x < (int32_t)clipped.right; x++)
        {
            if (safeValid && INDUCT_RECT_CONTAINS(safeRect, (double)x, (double)y))
            {
                continue;
            }

            const double px = (double)x + 0.5;
            const double py = (double)y + 0.5;

            const double dOuter = induct_software_rrect_sdf(px, py, left, top, right, bottom, rTL, rTR, rBR, rBL);
            const double alphaOuter = INDUCT_SOFTWARE_COVERAGE(dOuter);

            if (alphaOuter == 0.0)
            {
                continue;
            }

            induct_pixel_t* dest = &target->pixels[y * target->width + x];

            if (!hasBorder)
            {
                induct_pixel_t src = box->background;
                src.a = (uint8_t)(src.a * alphaOuter + 0.5);
                *dest = INDUCT_PIXEL_BLEND(*dest, src);
            }
            else if (!hasInner)
            {
                induct_pixel_t bc = induct_software_border_color_at(box, px, py, cx, cy, w * 0.5, h * 0.5);
                bc.a = (uint8_t)(bc.a * alphaOuter + 0.5);
                *dest = INDUCT_PIXEL_BLEND(*dest, bc);
            }
            else
            {
                const double dInner =
                    induct_software_rrect_sdf(px, py, iLeft, iTop, iRight, iBottom, irTL, irTR, irBR, irBL);
                const double alphaInner = INDUCT_SOFTWARE_COVERAGE(dInner);

                induct_pixel_t bc = induct_software_border_color_at(box, px, py, cx, cy, w * 0.5, h * 0.5);
                induct_pixel_t src = INDUCT_PIXEL_LERP(bc, box->background, alphaInner);

                src.a = (uint8_t)(src.a * alphaOuter + 0.5);
                *dest = INDUCT_PIXEL_BLEND(*dest, src);
            }
        }
    }

    return true;
}

static induct_renderer_backend_t softwareBackend = {
    .name = "software",
    .create_instance = induct_software_create_instance,
    .destroy_instance = induct_software_destroy_instance,
    .create_texture = induct_software_create_texture,
    .destroy_texture = induct_software_destroy_texture,
    .push_target = induct_software_push_target,
    .pop_target = induct_software_pop_target,
    .push_clip = induct_software_push_clip,
    .pop_clip = induct_software_pop_clip,
    .push_blend_mode = induct_software_push_blend_mode,
    .pop_blend_mode = induct_software_pop_blend_mode,
    .begin_frame = induct_software_begin_frame,
    .blit_to_window = induct_software_blit_to_window,
    .end_frame = induct_software_end_frame,
    .draw_rect = induct_software_draw_rect,
    .draw_rect_border = induct_software_draw_rect_border,
    .draw_box = induct_software_draw_box,
};

__attribute__((constructor)) static void induct_software_init()
{
    induct_renderer_register(&softwareBackend, NULL);
}