#include <induct/pixel.h>
#include <induct/rect.h>
#include <induct/region.h>
#include <induct/renderer.h>
#include <induct/window.h>

#include <reduct/reduct.h>

#include <math.h>
#include <stdint.h>
#include <string.h>

static void* induct_software_memset_pixel(void* s, induct_pixel_t c, size_t n)
{
    uint32_t* p = (uint32_t*)s;
    uint64_t c64 = ((uint64_t)c.argb << 32) | (uint64_t)c.argb;

    if (((uintptr_t)p & 7) && n > 0)
    {
        *p++ = c.argb;
        n--;
    }

    uint64_t* p64 = (uint64_t*)p;
    while (n >= 16)
    {
        p64[0] = c64;
        p64[1] = c64;
        p64[2] = c64;
        p64[3] = c64;
        p64[4] = c64;
        p64[5] = c64;
        p64[6] = c64;
        p64[7] = c64;
        p64 += 8;
        n -= 16;
    }

    while (n >= 4)
    {
        p64[0] = c64;
        p64[1] = c64;
        p64 += 2;
        n -= 4;
    }

    p = (uint32_t*)p64;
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
    double cy, double invHw, double invHh)
{
    double nx = (px - cx) * invHw;
    double ny = (py - cy) * invHh;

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
    induct_filter_t filters[INDUCT_SOFTWARE_MAX_STACK];
    uint32_t filterCount;
    induct_software_texture_t textures[INDUCT_SOFTWARE_MAX_TEXTURES];
} induct_software_t;

induct_renderer_t* induct_software_create_instance(induct_window_t* window, struct induct_renderer_backend* backend)
{
    induct_software_t* renderer = calloc(1, sizeof(induct_software_t));
    if (renderer == NULL)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(window), "out of memory");
    }

    renderer->base.backend = backend;
    renderer->window = window;

    return (induct_renderer_t*)renderer;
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

static induct_texture_t induct_software_create_texture(induct_renderer_t* renderer, uint32_t width, uint32_t height,
    const induct_pixel_t* pixels)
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
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "maximum texture count reached");
    }

    induct_software_texture_t* texture = &software->textures[textureId];
    texture->width = width;
    texture->height = height;
    texture->pixels = malloc(width * height * sizeof(induct_pixel_t));
    if (texture->pixels == NULL)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "out of memory");
    }

    if (pixels != NULL)
    {
        memcpy(texture->pixels, pixels, width * height * sizeof(induct_pixel_t));
    }
    else
    {
        memset(texture->pixels, 0, width * height * sizeof(induct_pixel_t));
    }

    return textureId;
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

static void induct_software_push_target(induct_renderer_t* renderer, induct_texture_t texture)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->targetCount >= INDUCT_SOFTWARE_MAX_STACK)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "maximum target stack reached");
    }

    if (texture >= INDUCT_SOFTWARE_MAX_TEXTURES || software->textures[texture].pixels == NULL)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "invalid texture handle");
    }

    software->targets[software->targetCount++] = texture;
}

static void induct_software_pop_target(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->targetCount > 0)
    {
        software->targetCount--;
    }
}

static void induct_software_push_clip(induct_renderer_t* renderer, induct_rect_t clip)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->clipCount >= INDUCT_SOFTWARE_MAX_STACK)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "maximum clip stack reached");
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
}

static void induct_software_pop_clip(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->clipCount > 0)
    {
        software->clipCount--;
    }
}

static void induct_software_push_blend_mode(induct_renderer_t* renderer, induct_blend_mode_t blendMode)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->blendModeCount >= INDUCT_SOFTWARE_MAX_STACK)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "maximum blend mode stack reached");
    }

    software->blendModes[software->blendModeCount++] = blendMode;
}

static void induct_software_pop_blend_mode(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->blendModeCount > 0)
    {
        software->blendModeCount--;
    }
}

static void induct_software_push_filter(induct_renderer_t* renderer, induct_filter_t filter)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->filterCount >= INDUCT_SOFTWARE_MAX_STACK)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "maximum filter stack reached");
    }

    software->filters[software->filterCount++] = filter;
}

static void induct_software_pop_filter(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (software->filterCount > 0)
    {
        software->filterCount--;
    }
}

static void induct_software_begin_frame(induct_renderer_t* renderer)
{
    REDUCT_UNUSED(renderer);
}

static void induct_software_blit_to_window(induct_renderer_t* renderer, induct_texture_t textureId, induct_rect_t src,
    induct_rect_t dest)
{
    induct_software_t* software = (induct_software_t*)renderer;

    if (textureId >= INDUCT_SOFTWARE_MAX_TEXTURES || software->textures[textureId].pixels == NULL)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "invalid texture handle for blit");
    }

    induct_software_texture_t* tex = &software->textures[textureId];
    return induct_window_blit(software->window, tex->pixels, src, dest);
}

static void induct_software_end_frame(induct_renderer_t* renderer)
{
    induct_software_t* software = (induct_software_t*)renderer;

    software->targetCount = 0;
}

static inline induct_filter_t induct_software_get_filter(const induct_software_t* software)
{
    return software->filterCount > 0 ? software->filters[software->filterCount - 1] : INDUCT_FILTER_LINEAR;
}

static inline void induct_software_get_target(induct_software_t* software, induct_rect_t rect,
    induct_software_texture_t** outTexture, induct_rect_t* outRect, induct_blend_mode_t* outBlendMode)
{
    if (software->targetCount == 0)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "no render target set");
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
}

static inline induct_rect_t induct_software_snap_rect(induct_rect_t rect)
{
    return (induct_rect_t){
        .left = round(rect.left),
        .top = round(rect.top),
        .right = round(rect.right),
        .bottom = round(rect.bottom),
    };
}

static void induct_software_draw_rect(induct_renderer_t* renderer, induct_rect_t rect, induct_pixel_t color)
{
    induct_software_t* software = (induct_software_t*)renderer;
    rect = induct_software_snap_rect(rect);

    induct_software_texture_t* target;
    induct_rect_t clipped;
    induct_blend_mode_t blendMode;
    induct_software_get_target(software, rect, &target, &clipped, &blendMode);

    if (blendMode == INDUCT_BLEND_NONE || color.a == 0xFF)
    {
        for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
        {
            induct_software_memset_pixel(target->pixels + y * target->width + (int32_t)clipped.left, color,
                (size_t)((int32_t)clipped.right - (int32_t)clipped.left));
        }
        return;
    }

    for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
    {
        induct_pixel_t* row = target->pixels + y * target->width;
        for (int32_t x = (int32_t)clipped.left; x < (int32_t)clipped.right; x++)
        {
            row[x] = INDUCT_PIXEL_BLEND(row[x], color);
        }
    }
}

static void induct_software_draw_rect_border(induct_renderer_t* renderer, induct_rect_t rect, double thickness,
    induct_pixel_t color)
{
    if (thickness <= 0.0)
    {
        return;
    }

    rect = induct_software_snap_rect(rect);

    induct_rect_t top = INDUCT_RECT(rect.left, rect.top, rect.right, rect.top + thickness);
    induct_rect_t bottom = INDUCT_RECT(rect.left, rect.bottom - thickness, rect.right, rect.bottom);
    induct_rect_t left = INDUCT_RECT(rect.left, rect.top + thickness, rect.left + thickness, rect.bottom - thickness);
    induct_rect_t right =
        INDUCT_RECT(rect.right - thickness, rect.top + thickness, rect.right, rect.bottom - thickness);

    induct_software_draw_rect(renderer, top, color);
    induct_software_draw_rect(renderer, bottom, color);
    induct_software_draw_rect(renderer, left, color);
    induct_software_draw_rect(renderer, right, color);
}

static void induct_software_draw_box(induct_renderer_t* renderer, induct_rect_t rect, const induct_box_t* box)
{
    induct_software_t* software = (induct_software_t*)renderer;
    rect = induct_software_snap_rect(rect);

    induct_software_texture_t* target;
    induct_rect_t clipped;
    induct_blend_mode_t blendMode;
    induct_software_get_target(software, rect, &target, &clipped, &blendMode);

    const double left = rect.left;
    const double top = rect.top;
    const double right = rect.right;
    const double bottom = rect.bottom;
    const double w = right - left;
    const double h = bottom - top;
    const double cx = left + w * 0.5;
    const double cy = top + h * 0.5;

    const double invHw = (w > 0.0) ? (2.0 / w) : 0.0;
    const double invHh = (h > 0.0) ? (2.0 / h) : 0.0;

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

    const bool safeValid = INDUCT_RECT_VALID(safeRect);

    if (safeValid && hasInner)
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
                induct_pixel_t* row = target->pixels + y * target->width;
                for (int32_t x = (int32_t)safeRect.left; x < (int32_t)safeRect.right; x++)
                {
                    row[x] = INDUCT_PIXEL_BLEND(row[x], box->background);
                }
            }
        }
    }

    // Only pixels within the corner squares need the rounded corner SDF, the safe rect interior has
    // already been filled above, and the straight bands in between are drawn analytically further down.
    induct_rect_t pixelParts[4];
    uint32_t pixelPartCount;

    if (safeValid)
    {
        pixelParts[0] =
            INDUCT_RECT_INTERSECTION(clipped, INDUCT_RECT_FROM_CORNERS(left, top, safeRect.left, safeRect.top));
        pixelParts[1] = INDUCT_RECT_INTERSECTION(clipped,
            INDUCT_RECT_FROM_CORNERS(safeRect.right, top, right, safeRect.top));
        pixelParts[2] = INDUCT_RECT_INTERSECTION(clipped,
            INDUCT_RECT_FROM_CORNERS(left, safeRect.bottom, safeRect.left, bottom));
        pixelParts[3] = INDUCT_RECT_INTERSECTION(clipped,
            INDUCT_RECT_FROM_CORNERS(safeRect.right, safeRect.bottom, right, bottom));
        pixelPartCount = 4;

        // Top band.
        const induct_rect_t topBand = INDUCT_RECT_INTERSECTION(clipped,
            INDUCT_RECT_FROM_CORNERS(safeRect.left, top, safeRect.right, safeRect.top));
        if (INDUCT_RECT_VALID(topBand))
        {
            for (int32_t y = (int32_t)topBand.top; y < (int32_t)topBand.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;
                const double py = (double)y + 0.5;
                const double alphaInner = INDUCT_SOFTWARE_COVERAGE(iTop - py);

                if (alphaInner >= 1.0)
                {
                    if (box->background.a == 0xFF)
                    {
                        induct_software_memset_pixel(row + (int32_t)topBand.left, box->background,
                            (size_t)((int32_t)topBand.right - (int32_t)topBand.left));
                    }
                    else
                    {
                        for (int32_t x = (int32_t)topBand.left; x < (int32_t)topBand.right; x++)
                        {
                            row[x] = INDUCT_PIXEL_BLEND(row[x], box->background);
                        }
                    }
                }
                else
                {
                    for (int32_t x = (int32_t)topBand.left; x < (int32_t)topBand.right; x++)
                    {
                        const double px = (double)x + 0.5;
                        const induct_pixel_t bc =
                            induct_software_border_color_at(box, px, py, cx, cy, invHw, invHh);

                        if (alphaInner <= 0.0)
                        {
                            row[x] = INDUCT_PIXEL_BLEND(row[x], bc);
                        }
                        else
                        {
                            row[x] =
                                INDUCT_PIXEL_BLEND(row[x], INDUCT_PIXEL_LERP(bc, box->background, alphaInner));
                        }
                    }
                }
            }
        }

        // Bottom band.
        const induct_rect_t bottomBand = INDUCT_RECT_INTERSECTION(clipped,
            INDUCT_RECT_FROM_CORNERS(safeRect.left, safeRect.bottom, safeRect.right, bottom));
        if (INDUCT_RECT_VALID(bottomBand))
        {
            for (int32_t y = (int32_t)bottomBand.top; y < (int32_t)bottomBand.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;
                const double py = (double)y + 0.5;
                const double alphaInner = INDUCT_SOFTWARE_COVERAGE(py - iBottom);

                if (alphaInner >= 1.0)
                {
                    if (box->background.a == 0xFF)
                    {
                        induct_software_memset_pixel(row + (int32_t)bottomBand.left, box->background,
                            (size_t)((int32_t)bottomBand.right - (int32_t)bottomBand.left));
                    }
                    else
                    {
                        for (int32_t x = (int32_t)bottomBand.left; x < (int32_t)bottomBand.right; x++)
                        {
                            row[x] = INDUCT_PIXEL_BLEND(row[x], box->background);
                        }
                    }
                }
                else
                {
                    for (int32_t x = (int32_t)bottomBand.left; x < (int32_t)bottomBand.right; x++)
                    {
                        const double px = (double)x + 0.5;
                        const induct_pixel_t bc =
                            induct_software_border_color_at(box, px, py, cx, cy, invHw, invHh);

                        if (alphaInner <= 0.0)
                        {
                            row[x] = INDUCT_PIXEL_BLEND(row[x], bc);
                        }
                        else
                        {
                            row[x] =
                                INDUCT_PIXEL_BLEND(row[x], INDUCT_PIXEL_LERP(bc, box->background, alphaInner));
                        }
                    }
                }
            }
        }

        // Left band.
        const induct_rect_t leftBand = INDUCT_RECT_INTERSECTION(clipped,
            INDUCT_RECT_FROM_CORNERS(left, safeRect.top, safeRect.left, safeRect.bottom));
        if (INDUCT_RECT_VALID(leftBand))
        {
            for (int32_t y = (int32_t)leftBand.top; y < (int32_t)leftBand.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;
                const double py = (double)y + 0.5;

                for (int32_t x = (int32_t)leftBand.left; x < (int32_t)leftBand.right; x++)
                {
                    const double px = (double)x + 0.5;
                    const double alphaInner = INDUCT_SOFTWARE_COVERAGE(iLeft - px);

                    if (alphaInner >= 1.0)
                    {
                        row[x] = (box->background.a == 0xFF) ? box->background
                                                            : INDUCT_PIXEL_BLEND(row[x], box->background);
                        continue;
                    }

                    const induct_pixel_t bc = induct_software_border_color_at(box, px, py, cx, cy, invHw, invHh);

                    if (alphaInner <= 0.0)
                    {
                        row[x] = INDUCT_PIXEL_BLEND(row[x], bc);
                    }
                    else
                    {
                        row[x] = INDUCT_PIXEL_BLEND(row[x], INDUCT_PIXEL_LERP(bc, box->background, alphaInner));
                    }
                }
            }
        }

        // Right band.
        const induct_rect_t rightBand = INDUCT_RECT_INTERSECTION(clipped,
            INDUCT_RECT_FROM_CORNERS(safeRect.right, safeRect.top, right, safeRect.bottom));
        if (INDUCT_RECT_VALID(rightBand))
        {
            for (int32_t y = (int32_t)rightBand.top; y < (int32_t)rightBand.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;
                const double py = (double)y + 0.5;

                for (int32_t x = (int32_t)rightBand.left; x < (int32_t)rightBand.right; x++)
                {
                    const double px = (double)x + 0.5;
                    const double alphaInner = INDUCT_SOFTWARE_COVERAGE(px - iRight);

                    if (alphaInner >= 1.0)
                    {
                        row[x] = (box->background.a == 0xFF) ? box->background
                                                            : INDUCT_PIXEL_BLEND(row[x], box->background);
                        continue;
                    }

                    const induct_pixel_t bc = induct_software_border_color_at(box, px, py, cx, cy, invHw, invHh);

                    if (alphaInner <= 0.0)
                    {
                        row[x] = INDUCT_PIXEL_BLEND(row[x], bc);
                    }
                    else
                    {
                        row[x] = INDUCT_PIXEL_BLEND(row[x], INDUCT_PIXEL_LERP(bc, box->background, alphaInner));
                    }
                }
            }
        }
    }
    else
    {
        pixelParts[0] = clipped;
        pixelPartCount = 1;
    }

    if (!hasBorder)
    {
        for (uint32_t i = 0; i < pixelPartCount; i++)
        {
            induct_rect_t part = pixelParts[i];
            for (int32_t y = (int32_t)part.top; y < (int32_t)part.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;
                for (int32_t x = (int32_t)part.left; x < (int32_t)part.right; x++)
                {
                    const double px = (double)x + 0.5;
                    const double py = (double)y + 0.5;

                    const double dOuter =
                        induct_software_rrect_sdf(px, py, left, top, right, bottom, rTL, rTR, rBR, rBL);
                    const double alphaOuter = INDUCT_SOFTWARE_COVERAGE(dOuter);

                    if (alphaOuter > 0.0)
                    {
                        induct_pixel_t src = box->background;
                        src.a = (uint8_t)(src.a * alphaOuter + 0.5);
                        row[x] = INDUCT_PIXEL_BLEND(row[x], src);
                    }
                }
            }
        }
    }
    else if (!hasInner)
    {
        for (uint32_t i = 0; i < pixelPartCount; i++)
        {
            induct_rect_t part = pixelParts[i];
            for (int32_t y = (int32_t)part.top; y < (int32_t)part.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;
                for (int32_t x = (int32_t)part.left; x < (int32_t)part.right; x++)
                {
                    const double px = (double)x + 0.5;
                    const double py = (double)y + 0.5;

                    const double dOuter =
                        induct_software_rrect_sdf(px, py, left, top, right, bottom, rTL, rTR, rBR, rBL);
                    const double alphaOuter = INDUCT_SOFTWARE_COVERAGE(dOuter);

                    if (alphaOuter > 0.0)
                    {
                        induct_pixel_t bc = induct_software_border_color_at(box, px, py, cx, cy, invHw, invHh);
                        bc.a = (uint8_t)(bc.a * alphaOuter + 0.5);
                        row[x] = INDUCT_PIXEL_BLEND(row[x], bc);
                    }
                }
            }
        }
    }
    else
    {
        for (uint32_t i = 0; i < pixelPartCount; i++)
        {
            induct_rect_t part = pixelParts[i];
            for (int32_t y = (int32_t)part.top; y < (int32_t)part.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;
                for (int32_t x = (int32_t)part.left; x < (int32_t)part.right; x++)
                {
                    const double px = (double)x + 0.5;
                    const double py = (double)y + 0.5;

                    const double dOuter =
                        induct_software_rrect_sdf(px, py, left, top, right, bottom, rTL, rTR, rBR, rBL);
                    const double alphaOuter = INDUCT_SOFTWARE_COVERAGE(dOuter);

                    if (alphaOuter > 0.0)
                    {
                        const double dInner =
                            induct_software_rrect_sdf(px, py, iLeft, iTop, iRight, iBottom, irTL, irTR, irBR, irBL);
                        const double alphaInner = INDUCT_SOFTWARE_COVERAGE(dInner);

                        induct_pixel_t bc = induct_software_border_color_at(box, px, py, cx, cy, invHw, invHh);
                        induct_pixel_t src = INDUCT_PIXEL_LERP(bc, box->background, alphaInner);

                        src.a = (uint8_t)(src.a * alphaOuter + 0.5);
                        row[x] = INDUCT_PIXEL_BLEND(row[x], src);
                    }
                }
            }
        }
    }
}

static void induct_software_update_texture(induct_renderer_t* renderer, induct_texture_t textureId, induct_rect_t rect,
    const induct_pixel_t* pixels)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (textureId >= INDUCT_SOFTWARE_MAX_TEXTURES || software->textures[textureId].pixels == NULL)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "invalid texture handle");
    }

    if (pixels == NULL)
    {
        return;
    }

    induct_software_texture_t* texture = &software->textures[textureId];
    rect = induct_software_snap_rect(rect);

    const induct_rect_t bounds = INDUCT_RECT(0, 0, (double)texture->width, (double)texture->height);
    if (!INDUCT_RECT_VALID(rect) || rect.left < bounds.left || rect.top < bounds.top || rect.right > bounds.right ||
        rect.bottom > bounds.bottom)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "update rectangle out of bounds");
    }

    const int32_t left = (int32_t)rect.left;
    const int32_t top = (int32_t)rect.top;
    const int32_t width = (int32_t)INDUCT_RECT_WIDTH(rect);
    const int32_t height = (int32_t)INDUCT_RECT_HEIGHT(rect);

    for (int32_t y = 0; y < height; y++)
    {
        memcpy(texture->pixels + (size_t)((top + y) * (int32_t)texture->width + left), pixels + (size_t)(y * width),
            (size_t)width * sizeof(induct_pixel_t));
    }
}

static void induct_software_draw_texture(induct_renderer_t* renderer, induct_rect_t dest, induct_rect_t src,
    induct_texture_t textureId, induct_pixel_t tint)
{
    induct_software_t* software = (induct_software_t*)renderer;
    if (textureId >= INDUCT_SOFTWARE_MAX_TEXTURES || software->textures[textureId].pixels == NULL)
    {
        REDUCT_ERROR_THROW(induct_window_get_reduct(software->window), "invalid texture handle");
    }

    induct_software_texture_t* texture = &software->textures[textureId];

    dest = induct_software_snap_rect(dest);

    induct_software_texture_t* target;
    induct_rect_t clipped;
    induct_blend_mode_t blendMode;
    induct_software_get_target(software, dest, &target, &clipped, &blendMode);

    if (!INDUCT_RECT_VALID(clipped) || !INDUCT_RECT_VALID(src))
    {
        return;
    }

    const double scaleX = INDUCT_RECT_WIDTH(src) / INDUCT_RECT_WIDTH(dest);
    const double scaleY = INDUCT_RECT_HEIGHT(src) / INDUCT_RECT_HEIGHT(dest);

    const induct_rect_t visible = {
        .left = src.left + (clipped.left - dest.left) * scaleX,
        .top = src.top + (clipped.top - dest.top) * scaleY,
        .right = src.right - (dest.right - clipped.right) * scaleX,
        .bottom = src.bottom - (dest.bottom - clipped.bottom) * scaleY,
    };

    const bool untinted = (tint.argb == INDUCT_PIXEL_WHITE.argb);
    const bool blendNone = (blendMode == INDUCT_BLEND_NONE);

    if (blendNone && untinted && scaleX == 1.0 && scaleY == 1.0 && visible.left == floor(visible.left) &&
        visible.top == floor(visible.top) && visible.left >= 0.0 && visible.top >= 0.0 &&
        visible.right <= (double)texture->width && visible.bottom <= (double)texture->height)
    {
        const int32_t sourceX = (int32_t)visible.left;
        const int32_t sourceY = (int32_t)visible.top;
        const size_t rowWidth = (size_t)((int32_t)clipped.right - (int32_t)clipped.left) * sizeof(induct_pixel_t);

        for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
        {
            const int32_t sy = sourceY + (y - (int32_t)clipped.top);
            memcpy(target->pixels + y * target->width + (int32_t)clipped.left,
                texture->pixels + sy * texture->width + sourceX, rowWidth);
        }

        return;
    }

    const induct_filter_t filter = induct_software_get_filter(software);
    const int32_t textureWidth = (int32_t)texture->width;
    const int32_t textureHeight = (int32_t)texture->height;

    if (scaleX == 1.0 && scaleY == 1.0)
    {
        const double offsetU = visible.left - clipped.left;
        const double offsetV = visible.top - clipped.top;

        if (offsetU == floor(offsetU) && offsetV == floor(offsetV))
        {
            const int32_t offsetX = (int32_t)offsetU;
            const int32_t offsetY = (int32_t)offsetV;

            for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
            {
                induct_pixel_t* row = target->pixels + y * target->width;

                int32_t sy = offsetY + y;
                if (sy < 0)
                {
                    sy = 0;
                }
                else if (sy >= textureHeight)
                {
                    sy = textureHeight - 1;
                }

                const induct_pixel_t* sourceRow = texture->pixels + (size_t)sy * textureWidth;

                for (int32_t x = (int32_t)clipped.left; x < (int32_t)clipped.right; x++)
                {
                    int32_t sx = offsetX + x;
                    if (sx < 0)
                    {
                        sx = 0;
                    }
                    else if (sx >= textureWidth)
                    {
                        sx = textureWidth - 1;
                    }

                    induct_pixel_t sample = sourceRow[sx];

                    if (!untinted)
                    {
                        sample.r = (uint8_t)(((uint16_t)sample.r * tint.r + 127) / 255);
                        sample.g = (uint8_t)(((uint16_t)sample.g * tint.g + 127) / 255);
                        sample.b = (uint8_t)(((uint16_t)sample.b * tint.b + 127) / 255);
                        sample.a = (uint8_t)(((uint16_t)sample.a * tint.a + 127) / 255);
                    }

                    row[x] = blendNone ? sample : INDUCT_PIXEL_BLEND(row[x], sample);
                }
            }

            return;
        }
    }

    for (int32_t y = (int32_t)clipped.top; y < (int32_t)clipped.bottom; y++)
    {
        induct_pixel_t* row = target->pixels + y * target->width;
        const double v = visible.top + ((double)y + 0.5 - clipped.top) * scaleY;

        for (int32_t x = (int32_t)clipped.left; x < (int32_t)clipped.right; x++)
        {
            const double u = visible.left + ((double)x + 0.5 - clipped.left) * scaleX;

            induct_pixel_t sample;
            if (filter == INDUCT_FILTER_NEAREST)
            {
                int32_t sx = (int32_t)floor(u);
                int32_t sy = (int32_t)floor(v);
                if (sx < 0)
                {
                    sx = 0;
                }
                if (sx >= textureWidth)
                {
                    sx = textureWidth - 1;
                }
                if (sy < 0)
                {
                    sy = 0;
                }
                if (sy >= textureHeight)
                {
                    sy = textureHeight - 1;
                }
                sample = texture->pixels[sy * textureWidth + sx];
            }
            else
            {
                const double fu = u - 0.5;
                const double fv = v - 0.5;
                const int32_t x0 = (int32_t)floor(fu);
                const int32_t y0 = (int32_t)floor(fv);
                const double tx = fu - (double)x0;
                const double ty = fv - (double)y0;
                const int32_t x1 = x0 + 1;
                const int32_t y1 = y0 + 1;

                const int32_t cx0 = x0 < 0 ? 0 : (x0 >= textureWidth ? textureWidth - 1 : x0);
                const int32_t cx1 = x1 < 0 ? 0 : (x1 >= textureWidth ? textureWidth - 1 : x1);
                const int32_t cy0 = y0 < 0 ? 0 : (y0 >= textureHeight ? textureHeight - 1 : y0);
                const int32_t cy1 = y1 < 0 ? 0 : (y1 >= textureHeight ? textureHeight - 1 : y1);

                sample = INDUCT_PIXEL_LERP(INDUCT_PIXEL_LERP(texture->pixels[cy0 * textureWidth + cx0],
                                               texture->pixels[cy0 * textureWidth + cx1], tx),
                    INDUCT_PIXEL_LERP(texture->pixels[cy1 * textureWidth + cx0],
                        texture->pixels[cy1 * textureWidth + cx1], tx),
                    ty);
            }

            if (!untinted)
            {
                sample.r = (uint8_t)(((uint16_t)sample.r * tint.r + 127) / 255);
                sample.g = (uint8_t)(((uint16_t)sample.g * tint.g + 127) / 255);
                sample.b = (uint8_t)(((uint16_t)sample.b * tint.b + 127) / 255);
                sample.a = (uint8_t)(((uint16_t)sample.a * tint.a + 127) / 255);
            }

            if (blendNone)
            {
                row[x] = sample;
            }
            else
            {
                row[x] = INDUCT_PIXEL_BLEND(row[x], sample);
            }
        }
    }
}

static induct_renderer_backend_t softwareBackend = {
    .name = "software",
    .create_instance = induct_software_create_instance,
    .destroy_instance = induct_software_destroy_instance,
    .create_texture = induct_software_create_texture,
    .destroy_texture = induct_software_destroy_texture,
    .update_texture = induct_software_update_texture,
    .push_target = induct_software_push_target,
    .pop_target = induct_software_pop_target,
    .push_clip = induct_software_push_clip,
    .pop_clip = induct_software_pop_clip,
    .push_blend_mode = induct_software_push_blend_mode,
    .pop_blend_mode = induct_software_pop_blend_mode,
    .push_filter = induct_software_push_filter,
    .pop_filter = induct_software_pop_filter,
    .begin_frame = induct_software_begin_frame,
    .blit_to_window = induct_software_blit_to_window,
    .end_frame = induct_software_end_frame,
    .draw_rect = induct_software_draw_rect,
    .draw_rect_border = induct_software_draw_rect_border,
    .draw_box = induct_software_draw_box,
    .draw_texture = induct_software_draw_texture,
};

__attribute__((constructor)) static void induct_software_init()
{
    induct_renderer_register(&softwareBackend);
}