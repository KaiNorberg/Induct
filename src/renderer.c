#include <induct/paint.h>
#include <induct/rect.h>
#include <induct/renderer.h>
#include <induct/widget.h>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MULTIPLE_MASTERS_H

#include <reduct/error.h>
#include <reduct/eval.h>

#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/stat.h>
#include <sys/types.h>

#include "cache.h"
#include <induct/utf8.h>

#define INDUCT_FONT_INITIAL_ATLAS 512
#define INDUCT_FONT_MAX_ATLAS 2048
#define INDUCT_FONT_PADDING 1
#define INDUCT_FONT_INITIAL_TABLE 64

#define INDUCT_IMAGE_CACHE_CAPACITY 256
#define INDUCT_IMAGE_MAX_DECODER 8
#define INDUCT_IMAGE_REVALIDATE_INTERVAL 1000000000ULL

#define INDUCT_RENDERER_MAX_BACKEND 8

typedef struct
{
    induct_texture_t atlas;
    induct_rect_t rect;
    double bearingX;
    double bearingY;
    double advance;
} induct_glyph_t;

typedef struct
{
    uint32_t codepoint;
    induct_glyph_t glyph;
    bool baked;
} induct_glyph_entry_t;

typedef struct
{
    uint32_t size;
    double ascent;
    double descent;
    induct_texture_t atlas;
    uint32_t atlasWidth;
    uint32_t atlasHeight;
    uint32_t shelfX;
    uint32_t shelfY;
    uint32_t shelfHeight;
    induct_glyph_entry_t* glyphs;
    uint32_t glyphCount;
    uint32_t glyphCapacity;
} induct_font_size_t;

typedef struct induct_font
{
    induct_renderer_t* renderer;
    FT_Face face;
    bool hasCurrentSize;
    uint32_t currentSize;
    induct_font_size_t* sizes;
    uint32_t sizeCount;
    uint32_t sizeCapacity;
} induct_font_t;

typedef struct
{
    induct_texture_t texture;
    double width;
    double height;
    uint64_t modified;
    uint64_t checked;
} induct_image_entry_t;

typedef struct
{
    const char* name;
    induct_decoder_t decode;
} induct_image_decoder_entry_t;

static induct_image_decoder_entry_t decoders[INDUCT_IMAGE_MAX_DECODER];
static uint32_t decoderCount = 0;

static induct_renderer_backend_t backends[INDUCT_RENDERER_MAX_BACKEND];
static uint32_t backendCount = 0;

static bool induct_image_read(const char* path, reduct_t* reduct, uint8_t** outData, size_t* outLength);
static bool induct_image_decode(const char* path, const uint8_t* data, size_t length, induct_image_data_t* out);

static char* induct_path_terminate(reduct_t* reduct, const char* path, size_t pathLength)
{
    char* result = malloc(pathLength + 1);
    if (result == NULL)
    {
        if (reduct != NULL)
        {
            REDUCT_ERROR_THROW(reduct, "out of memory");
        }
        abort();
    }

    if (pathLength > 0)
    {
        memcpy(result, path, pathLength);
    }
    result[pathLength] = '\0';
    return result;
}

static void induct_font_release(void* user, const char* key, void* value)
{
    (void)key;

    induct_renderer_t* renderer = user;
    induct_font_t* font = value;

    for (uint32_t i = 0; i < font->sizeCount; i++)
    {
        if (font->sizes[i].atlas != INDUCT_TEXTURE_INVALID)
        {
            induct_renderer_destroy_texture(renderer, font->sizes[i].atlas);
        }
        free(font->sizes[i].glyphs);
    }
    free(font->sizes);

    if (font->face != NULL)
    {
        FT_Done_Face(font->face);
    }

    free(font);
}

static void induct_image_release(void* user, const char* key, void* value)
{
    (void)key;

    induct_renderer_t* renderer = user;
    induct_image_entry_t* entry = value;

    if (entry->texture != INDUCT_TEXTURE_INVALID)
    {
        induct_renderer_destroy_texture(renderer, entry->texture);
    }

    free(entry);
}

static bool induct_image_modified(const char* path, uint64_t* modified)
{
#if defined(_MSC_VER)
    struct _stat info;
    if (_stat(path, &info) != 0)
    {
        return false;
    }
#else
    struct stat info;
    if (stat(path, &info) != 0)
    {
        return false;
    }
#endif

    *modified = (uint64_t)info.st_mtime;
    return true;
}

static bool induct_image_read(const char* path, reduct_t* reduct, uint8_t** outData, size_t* outLength)
{
    *outData = NULL;
    *outLength = 0;

    FILE* file = fopen(path, "rb");
    if (file == NULL)
    {
        fprintf(stderr, "induct: image: failed to open '%s'\n", path);
        return false;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        fprintf(stderr, "induct: image: failed to read '%s'\n", path);
        return false;
    }

    const long size = ftell(file);
    if (size <= 0)
    {
        fclose(file);
        fprintf(stderr, "induct: image: '%s' is empty\n", path);
        return false;
    }

    rewind(file);

    uint8_t* data = malloc((size_t)size);
    if (data == NULL)
    {
        fclose(file);

        if (reduct != NULL)
        {
            REDUCT_ERROR_THROW(reduct, "out of memory");
        }

        abort();
    }

    if (fread(data, 1, (size_t)size, file) != (size_t)size)
    {
        fclose(file);
        free(data);
        fprintf(stderr, "induct: image: failed to read '%s'\n", path);
        return false;
    }

    fclose(file);

    *outData = data;
    *outLength = (size_t)size;

    return true;
}

static bool induct_image_decode(const char* path, const uint8_t* data, size_t length, induct_image_data_t* out)
{
    *out = (induct_image_data_t){0};

    for (uint32_t i = 0; i < decoderCount; i++)
    {
        if (decoders[i].decode(data, length, out))
        {
            if (out->pixels == NULL || out->width == 0 || out->height == 0)
            {
                free(out->pixels);
                *out = (induct_image_data_t){0};
                fprintf(stderr, "induct: image: decoder returned an empty image for '%s'\n", path);
                return false;
            }

            return true;
        }
    }

    fprintf(stderr, "induct: image: no decoder recognized '%s'\n", path);
    return false;
}

static bool induct_image_entry_load(induct_renderer_t* renderer, induct_image_entry_t* entry, const char* path)
{
    uint8_t* data = NULL;
    size_t length = 0;
    if (!induct_image_read(path, renderer->reduct, &data, &length))
    {
        return false;
    }

    induct_image_data_t image = {0};
    const bool decoded = induct_image_decode(path, data, length, &image);

    free(data);

    if (!decoded)
    {
        return false;
    }

    const induct_texture_t texture = induct_renderer_create_texture(renderer, image.width, image.height, image.pixels);

    free(image.pixels);

    if (texture == INDUCT_TEXTURE_INVALID)
    {
        fprintf(stderr, "induct: image: failed to create a texture for '%s'\n", path);
        return false;
    }

    entry->texture = texture;
    entry->width = (double)image.width;
    entry->height = (double)image.height;

    return true;
}

static void induct_image_entry_clear(induct_renderer_t* renderer, induct_image_entry_t* entry)
{
    if (entry->texture != INDUCT_TEXTURE_INVALID)
    {
        induct_renderer_destroy_texture(renderer, entry->texture);
    }

    entry->texture = INDUCT_TEXTURE_INVALID;
    entry->width = 0.0;
    entry->height = 0.0;
}

static induct_image_entry_t* induct_image_entry_get(induct_renderer_t* renderer, const char* path, size_t pathLength,
    uint64_t now)
{
    induct_image_entry_t* entry = induct_cache_get(renderer->images, path, pathLength, now);

    char* terminated = NULL;
    if (entry == NULL)
    {
        terminated = induct_path_terminate(renderer->reduct, path, pathLength);

        entry = calloc(1, sizeof(induct_image_entry_t));
        if (entry == NULL)
        {
            free(terminated);
            REDUCT_ERROR_THROW(renderer->reduct, "out of memory");
        }

        entry->texture = INDUCT_TEXTURE_INVALID;
        entry->checked = now;
        induct_image_modified(terminated, &entry->modified);
        induct_image_entry_load(renderer, entry, terminated);

        if (!induct_cache_put(renderer->images, path, pathLength, entry, now))
        {
            induct_image_release(renderer, terminated, entry);
            free(terminated);
            return NULL;
        }

        free(terminated);
        return entry;
    }

    if (now >= entry->checked && now - entry->checked >= INDUCT_IMAGE_REVALIDATE_INTERVAL)
    {
        entry->checked = now;

        terminated = induct_path_terminate(renderer->reduct, path, pathLength);

        uint64_t modified = 0;
        if (induct_image_modified(terminated, &modified) && modified != entry->modified)
        {
            entry->modified = modified;

            induct_image_entry_clear(renderer, entry);
            induct_image_entry_load(renderer, entry, terminated);
        }

        free(terminated);
    }

    return entry;
}

static void induct_image_fit(induct_image_fit_t fit, double textureWidth, double textureHeight, induct_rect_t dest,
    induct_rect_t* src, induct_rect_t* target)
{
    assert(src != NULL);
    assert(target != NULL);

    const double destWidth = INDUCT_RECT_WIDTH(dest);
    const double destHeight = INDUCT_RECT_HEIGHT(dest);
    const double centerX = dest.left + destWidth * 0.5;
    const double centerY = dest.top + destHeight * 0.5;

    *src = INDUCT_RECT(0, 0, textureWidth, textureHeight);
    *target = INDUCT_RECT_EMPTY;

    if (textureWidth <= 0.0 || textureHeight <= 0.0 || destWidth <= 0.0 || destHeight <= 0.0)
    {
        *src = INDUCT_RECT_EMPTY;
        return;
    }

    switch (fit)
    {
    case INDUCT_IMAGE_FIT_CONTAIN:
    {
        const double scale = fmin(destWidth / textureWidth, destHeight / textureHeight);
        *target = INDUCT_RECT_FROM_CENTER(centerX, centerY, textureWidth * scale, textureHeight * scale);
        break;
    }
    case INDUCT_IMAGE_FIT_COVER:
    {
        const double destAspect = destWidth / destHeight;
        const double textureAspect = textureWidth / textureHeight;

        if (textureAspect > destAspect)
        {
            const double width = textureHeight * destAspect;
            *src = INDUCT_RECT((textureWidth - width) * 0.5, 0.0, width, textureHeight);
        }
        else
        {
            const double height = textureWidth / destAspect;
            *src = INDUCT_RECT(0.0, (textureHeight - height) * 0.5, textureWidth, height);
        }

        *target = dest;
        break;
    }
    case INDUCT_IMAGE_FIT_NONE:
    {
        *target = INDUCT_RECT_FROM_CENTER(centerX, centerY, textureWidth, textureHeight);
        break;
    }
    case INDUCT_IMAGE_FIT_FILL:
    default:
    {
        *target = dest;
        break;
    }
    }
}

static double induct_font_normalize_weight(double weight)
{
    if (weight < 100.0)
    {
        return 100.0;
    }

    if (weight > 900.0)
    {
        return 900.0;
    }

    return weight;
}

static double induct_font_effective_weight(const induct_renderer_t* renderer, double weight)
{
    if (weight <= 0.0)
    {
        weight = renderer->defaultFontWeight;
    }

    if (weight <= 0.0)
    {
        weight = 400.0;
    }

    return induct_font_normalize_weight(weight);
}

static uint32_t induct_font_quantize(double size)
{
    if (size < 1.0)
    {
        return 1;
    }

    return (uint32_t)floor(size + 0.5);
}

static uint32_t induct_font_hash(uint32_t codepoint)
{
    return codepoint * 2654435761u;
}

static uint32_t induct_font_probe_slot(const induct_glyph_entry_t* glyphs, uint32_t capacity, uint32_t codepoint)
{
    const uint32_t mask = capacity - 1;
    uint32_t index = induct_font_hash(codepoint) & mask;

    while (glyphs[index].codepoint != 0)
    {
        index = (index + 1) & mask;
    }

    return index;
}

static induct_glyph_entry_t* induct_font_find_glyph(induct_font_size_t* fontSize, uint32_t codepoint)
{
    if (fontSize->glyphCapacity == 0)
    {
        return NULL;
    }

    const uint32_t mask = fontSize->glyphCapacity - 1;
    uint32_t index = induct_font_hash(codepoint) & mask;

    while (fontSize->glyphs[index].codepoint != 0)
    {
        if (fontSize->glyphs[index].codepoint == codepoint)
        {
            return &fontSize->glyphs[index];
        }
        index = (index + 1) & mask;
    }

    return NULL;
}

static void induct_font_insert_glyph(induct_font_t* font, induct_font_size_t* fontSize, uint32_t codepoint,
    const induct_glyph_t* glyph)
{
    if (fontSize->glyphCapacity == 0 || (fontSize->glyphCount + 1) * 4 > fontSize->glyphCapacity * 3)
    {
        const uint32_t newCapacity =
            fontSize->glyphCapacity == 0 ? INDUCT_FONT_INITIAL_TABLE : fontSize->glyphCapacity * 2;
        induct_glyph_entry_t* newGlyphs = calloc(newCapacity, sizeof(induct_glyph_entry_t));
        if (newGlyphs == NULL)
        {
            REDUCT_ERROR_THROW(font->renderer->reduct, "out of memory");
        }

        for (uint32_t i = 0; i < fontSize->glyphCapacity; i++)
        {
            if (fontSize->glyphs[i].codepoint != 0)
            {
                const uint32_t index = induct_font_probe_slot(newGlyphs, newCapacity, fontSize->glyphs[i].codepoint);
                newGlyphs[index] = fontSize->glyphs[i];
            }
        }

        free(fontSize->glyphs);
        fontSize->glyphs = newGlyphs;
        fontSize->glyphCapacity = newCapacity;
    }

    const uint32_t index = induct_font_probe_slot(fontSize->glyphs, fontSize->glyphCapacity, codepoint);
    fontSize->glyphs[index].codepoint = codepoint;
    fontSize->glyphs[index].glyph = *glyph;
    fontSize->glyphs[index].baked = false;
    fontSize->glyphCount++;
}

static void induct_font_apply_size(induct_font_t* font, uint32_t size)
{
    if (font->hasCurrentSize && font->currentSize == size)
    {
        return;
    }

    if (FT_Set_Pixel_Sizes(font->face, 0, size) != 0)
    {
        REDUCT_ERROR_THROW(font->renderer->reduct, "failed to set font size");
    }

    font->currentSize = size;
    font->hasCurrentSize = true;
}

static induct_font_size_t* induct_font_ensure_size(induct_font_t* font, uint32_t size)
{
    for (uint32_t i = 0; i < font->sizeCount; i++)
    {
        if (font->sizes[i].size == size)
        {
            return &font->sizes[i];
        }
    }

    if (font->sizeCount == font->sizeCapacity)
    {
        const uint32_t newCapacity = font->sizeCapacity == 0 ? 4 : font->sizeCapacity * 2;
        induct_font_size_t* newSizes = realloc(font->sizes, newCapacity * sizeof(induct_font_size_t));
        if (newSizes == NULL)
        {
            REDUCT_ERROR_THROW(font->renderer->reduct, "out of memory");
        }
        font->sizes = newSizes;
        font->sizeCapacity = newCapacity;
    }

    induct_font_size_t* fontSize = &font->sizes[font->sizeCount++];
    memset(fontSize, 0, sizeof(induct_font_size_t));
    fontSize->size = size;
    fontSize->atlas = INDUCT_TEXTURE_INVALID;
    fontSize->atlasWidth = INDUCT_FONT_INITIAL_ATLAS;
    fontSize->atlasHeight = INDUCT_FONT_INITIAL_ATLAS;

    induct_font_apply_size(font, size);
    fontSize->ascent = font->face->size->metrics.ascender / 64.0;
    fontSize->descent = -(font->face->size->metrics.descender / 64.0);

    return fontSize;
}

static void induct_font_grow_atlas(induct_font_t* font, induct_font_size_t* fontSize, uint32_t cellWidth)
{
    uint32_t newWidth = fontSize->atlasWidth;
    uint32_t newHeight = fontSize->atlasHeight;

    if (cellWidth > newWidth)
    {
        while (newWidth < cellWidth)
        {
            newWidth *= 2;
        }
    }
    else if (newHeight < INDUCT_FONT_MAX_ATLAS)
    {
        newHeight *= 2;
    }
    else if (newWidth < INDUCT_FONT_MAX_ATLAS)
    {
        newWidth *= 2;
    }
    else
    {
        REDUCT_ERROR_THROW(font->renderer->reduct, "font atlas exhausted");
    }

    if (newWidth > INDUCT_FONT_MAX_ATLAS || newHeight > INDUCT_FONT_MAX_ATLAS)
    {
        REDUCT_ERROR_THROW(font->renderer->reduct, "glyph too large for font atlas");
    }

    if (fontSize->atlas != INDUCT_TEXTURE_INVALID)
    {
        const induct_texture_t newAtlas = induct_renderer_create_texture(font->renderer, newWidth, newHeight, NULL);
        induct_renderer_push_target(font->renderer, newAtlas);
        induct_renderer_push_blend_mode(font->renderer, INDUCT_BLEND_NONE);
        induct_renderer_draw_texture(font->renderer, INDUCT_RECT(0, 0, fontSize->atlasWidth, fontSize->atlasHeight),
            INDUCT_RECT(0, 0, fontSize->atlasWidth, fontSize->atlasHeight), fontSize->atlas, INDUCT_PIXEL_WHITE);
        induct_renderer_pop_blend_mode(font->renderer);
        induct_renderer_pop_target(font->renderer);
        induct_renderer_destroy_texture(font->renderer, fontSize->atlas);
        fontSize->atlas = newAtlas;

        for (uint32_t i = 0; i < fontSize->glyphCapacity; i++)
        {
            if (fontSize->glyphs[i].codepoint != 0)
            {
                fontSize->glyphs[i].glyph.atlas = newAtlas;
            }
        }
    }

    fontSize->atlasWidth = newWidth;
    fontSize->atlasHeight = newHeight;
}

static void induct_font_load_glyph(induct_font_t* font, uint32_t size, uint32_t codepoint)
{
    induct_font_apply_size(font, size);

    const FT_UInt index = FT_Get_Char_Index(font->face, codepoint);
    if (FT_Load_Glyph(font->face, index, FT_LOAD_DEFAULT) != 0)
    {
        REDUCT_ERROR_THROW(font->renderer->reduct, "failed to load glyph");
    }
}

static void induct_font_bake_glyph(induct_font_t* font, induct_font_size_t* fontSize, induct_glyph_entry_t* entry)
{
    induct_font_load_glyph(font, fontSize->size, entry->codepoint);

    if (FT_Render_Glyph(font->face->glyph, FT_RENDER_MODE_NORMAL) != 0)
    {
        REDUCT_ERROR_THROW(font->renderer->reduct, "failed to render glyph");
    }

    const FT_GlyphSlot slot = font->face->glyph;
    const FT_Bitmap* bitmap = &slot->bitmap;
    if (bitmap->pixel_mode != FT_PIXEL_MODE_GRAY)
    {
        REDUCT_ERROR_THROW(font->renderer->reduct, "unsupported glyph pixel mode");
    }

    entry->glyph.bearingX = slot->bitmap_left;
    entry->glyph.bearingY = slot->bitmap_top;
    entry->glyph.advance = slot->metrics.horiAdvance / 64.0;

    const uint32_t width = bitmap->width;
    const uint32_t height = bitmap->rows;
    if (width == 0 || height == 0)
    {
        entry->glyph.rect = INDUCT_RECT_EMPTY;
        entry->glyph.atlas = INDUCT_TEXTURE_INVALID;
        entry->baked = true;
        return;
    }

    const uint32_t cellWidth = width + INDUCT_FONT_PADDING * 2;
    const uint32_t cellHeight = height + INDUCT_FONT_PADDING * 2;
    uint32_t placeX = 0;
    uint32_t placeY = 0;

    while (true)
    {
        if (fontSize->shelfX + cellWidth > fontSize->atlasWidth)
        {
            fontSize->shelfY += fontSize->shelfHeight;
            fontSize->shelfX = 0;
            fontSize->shelfHeight = 0;
        }

        if (cellWidth > fontSize->atlasWidth || fontSize->shelfY + cellHeight > fontSize->atlasHeight)
        {
            induct_font_grow_atlas(font, fontSize, cellWidth);
            continue;
        }

        placeX = fontSize->shelfX + INDUCT_FONT_PADDING;
        placeY = fontSize->shelfY + INDUCT_FONT_PADDING;
        fontSize->shelfX += cellWidth;
        if (cellHeight > fontSize->shelfHeight)
        {
            fontSize->shelfHeight = cellHeight;
        }
        break;
    }

    induct_pixel_t* pixels = malloc((size_t)width * height * sizeof(induct_pixel_t));
    if (pixels == NULL)
    {
        REDUCT_ERROR_THROW(font->renderer->reduct, "out of memory");
    }

    const uint32_t stride = (uint32_t)(bitmap->pitch < 0 ? -bitmap->pitch : bitmap->pitch);
    for (uint32_t y = 0; y < height; y++)
    {
        const uint32_t srcY = bitmap->pitch < 0 ? height - 1 - y : y;
        const uint8_t* row = bitmap->buffer + (size_t)srcY * stride;
        for (uint32_t x = 0; x < width; x++)
        {
            pixels[y * width + x] = INDUCT_PIXEL(row[x], 255, 255, 255);
        }
    }

    if (fontSize->atlas == INDUCT_TEXTURE_INVALID)
    {
        fontSize->atlas =
            induct_renderer_create_texture(font->renderer, fontSize->atlasWidth, fontSize->atlasHeight, NULL);
    }

    induct_renderer_update_texture(font->renderer, fontSize->atlas, INDUCT_RECT(placeX, placeY, width, height), pixels);
    free(pixels);

    entry->glyph.atlas = fontSize->atlas;
    entry->glyph.rect = INDUCT_RECT(placeX, placeY, width, height);
    entry->baked = true;
}

static induct_glyph_entry_t* induct_font_intern_glyph(induct_font_t* font, induct_font_size_t* fontSize,
    uint32_t codepoint)
{
    induct_glyph_entry_t* entry = induct_font_find_glyph(fontSize, codepoint);
    if (entry != NULL)
    {
        return entry;
    }

    induct_font_load_glyph(font, fontSize->size, codepoint);

    const induct_glyph_t glyph = {
        .atlas = INDUCT_TEXTURE_INVALID,
        .rect = INDUCT_RECT_EMPTY,
        .bearingX = font->face->glyph->metrics.horiBearingX / 64.0,
        .bearingY = font->face->glyph->metrics.horiBearingY / 64.0,
        .advance = font->face->glyph->metrics.horiAdvance / 64.0,
    };
    induct_font_insert_glyph(font, fontSize, codepoint, &glyph);

    return induct_font_find_glyph(fontSize, codepoint);
}

static induct_font_t* induct_renderer_load_font(induct_renderer_t* renderer, const char* family, size_t familyLength,
    double weight)
{
    const char* path = NULL;
    size_t pathLength = 0;

    if (family != NULL && familyLength > 0)
    {
        path = family;
        pathLength = familyLength;
    }
    else if (renderer->defaultFont != NULL)
    {
        path = renderer->defaultFont;
        pathLength = strlen(renderer->defaultFont);
    }

    if (path == NULL)
    {
        return NULL;
    }

    const double effectiveWeight = induct_font_effective_weight(renderer, weight);
    char weightKey[32];
    const int weightKeyLength = snprintf(weightKey, sizeof(weightKey), "#wght=%08.3f", effectiveWeight);
    if (weightKeyLength < 0)
    {
        REDUCT_ERROR_THROW(renderer->reduct, "failed to format font weight key");
    }

    const size_t keyLength = pathLength + (size_t)weightKeyLength;
    char* key = malloc(keyLength);
    if (key == NULL)
    {
        REDUCT_ERROR_THROW(renderer->reduct, "out of memory");
    }
    memcpy(key, path, pathLength);
    memcpy(key + pathLength, weightKey, (size_t)weightKeyLength);

    induct_font_t* font = induct_cache_get(renderer->fonts, key, keyLength, 0);
    if (font != NULL)
    {
        free(key);
        return font->face != NULL ? font : NULL;
    }

    font = calloc(1, sizeof(induct_font_t));
    if (font == NULL)
    {
        free(key);
        REDUCT_ERROR_THROW(renderer->reduct, "out of memory");
    }

    font->renderer = renderer;

    char* terminated = induct_path_terminate(renderer->reduct, path, pathLength);
    if (FT_New_Face(renderer->library, terminated, 0, &font->face) != 0)
    {
        fprintf(stderr, "induct: font: failed to load '%s'\n", terminated);
        font->face = NULL;
    }
    free(terminated);

    if (font->face != NULL)
    {
        FT_Fixed coordinate = (FT_Fixed)llround(effectiveWeight * 65536.0);
        FT_Set_Var_Design_Coordinates(font->face, 1, &coordinate);
    }

    if (!induct_cache_put(renderer->fonts, key, keyLength, font, 0))
    {
        induct_font_release(renderer, key, font);
        free(key);
        return NULL;
    }
    free(key);

    return font->face != NULL ? font : NULL;
}

void induct_renderer_register(induct_renderer_backend_t* backend)
{
    if (backendCount >= INDUCT_RENDERER_MAX_BACKEND)
    {
        fprintf(stderr, "induct: maximum renderer backend count reached\n");
        abort();
    }

    backends[backendCount++] = *backend;
}

void induct_renderer_decoder_register(const char* name, induct_decoder_t decoder)
{
    if (name == NULL || decoder == NULL)
    {
        return;
    }

    if (decoderCount >= INDUCT_IMAGE_MAX_DECODER)
    {
        fprintf(stderr, "induct: image: maximum decoder count reached, '%s' is ignored\n", name);
        return;
    }

    decoders[decoderCount].name = name;
    decoders[decoderCount].decode = decoder;
    decoderCount++;
}

induct_renderer_t* induct_renderer_new(induct_window_t* window, const char* name)
{
    for (uint32_t i = 0; i < backendCount; i++)
    {
        if (strcmp(backends[i].name, name) == 0)
        {
            induct_renderer_t* renderer = backends[i].create_instance(window, &backends[i]);

            renderer->reduct = (window != NULL) ? induct_window_get_reduct(window) : NULL;
            renderer->defaultFont = NULL;
            renderer->defaultFontWeight = 400.0;

            renderer->fonts = induct_cache_new(renderer->reduct, 0, induct_font_release, renderer);
            renderer->images =
                induct_cache_new(renderer->reduct, INDUCT_IMAGE_CACHE_CAPACITY, induct_image_release, renderer);

            if (FT_Init_FreeType(&renderer->library) != 0)
            {
                induct_cache_free(renderer->fonts);
                induct_cache_free(renderer->images);
                renderer->backend->destroy_instance(renderer);

                REDUCT_ERROR_THROW(renderer->reduct, "failed to initialize FreeType");
            }

            return renderer;
        }
    }

    REDUCT_ERROR_THROW(induct_window_get_reduct(window), "renderer backend not found");
}

void induct_renderer_free(induct_renderer_t* renderer)
{
    induct_cache_free(renderer->fonts);
    induct_cache_free(renderer->images);
    FT_Done_FreeType(renderer->library);
    free(renderer->defaultFont);
    renderer->backend->destroy_instance(renderer);
}

void induct_renderer_set_default_font(induct_renderer_t* renderer, const char* path)
{
    assert(renderer != NULL);

    if (renderer->defaultFont != NULL && path != NULL && strcmp(renderer->defaultFont, path) == 0)
    {
        return;
    }

    free(renderer->defaultFont);
    renderer->defaultFont = NULL;

    if (path != NULL && path[0] != '\0')
    {
        const size_t length = strlen(path) + 1;
        renderer->defaultFont = malloc(length);
        if (renderer->defaultFont == NULL)
        {
            REDUCT_ERROR_THROW(renderer->reduct, "out of memory");
        }
        memcpy(renderer->defaultFont, path, length);
    }
}

void induct_renderer_set_default_font_weight(induct_renderer_t* renderer, double weight)
{
    assert(renderer != NULL);

    if (weight <= 0.0)
    {
        weight = 400.0;
    }

    renderer->defaultFontWeight = induct_font_normalize_weight(weight);
}

bool induct_renderer_text_metrics(induct_renderer_t* renderer, const char* family, size_t familyLength, double size,
    double weight, induct_font_metrics_t* out)
{
    assert(out != NULL);
    assert(renderer != NULL);

    induct_font_t* font = induct_renderer_load_font(renderer, family, familyLength, weight);
    if (font == NULL)
    {
        return false;
    }

    const induct_font_size_t* fontSize = induct_font_ensure_size(font, induct_font_quantize(size));

    out->size = fontSize->size;
    out->ascent = fontSize->ascent;
    out->descent = fontSize->descent;

    return true;
}

void induct_renderer_measure_text(induct_renderer_t* renderer, const char* family, size_t familyLength, double size,
    double weight, const char* string, size_t stringLength, induct_rect_t* out)
{
    assert(out != NULL);
    assert(renderer != NULL);

    *out = INDUCT_RECT_EMPTY;

    if (string == NULL || stringLength == 0)
    {
        return;
    }

    induct_font_t* font = induct_renderer_load_font(renderer, family, familyLength, weight);
    if (font == NULL)
    {
        return;
    }

    induct_font_size_t* fontSize = induct_font_ensure_size(font, induct_font_quantize(size));

    double width = 0;
    size_t offset = 0;
    while (offset < stringLength)
    {
        uint32_t codepoint = 0;
        size_t codepointLength = 0;
        induct_utf8_decode(string + offset, stringLength - offset, &codepoint, &codepointLength);
        offset += codepointLength;

        const induct_glyph_entry_t* entry = induct_font_intern_glyph(font, fontSize, codepoint);
        width += entry->glyph.advance;
    }

    *out = INDUCT_RECT(0, 0, width, fontSize->ascent + fontSize->descent);
}


bool induct_renderer_measure_image(induct_renderer_t* renderer, const char* path, size_t pathLength, uint64_t now,
    double* width, double* height)
{
    assert(renderer != NULL);
    assert(width != NULL);
    assert(height != NULL);

    *width = 0.0;
    *height = 0.0;

    if (path == NULL || pathLength == 0)
    {
        return false;
    }

    induct_image_entry_t* entry = induct_image_entry_get(renderer, path, pathLength, now);

    if (entry == NULL || entry->texture == INDUCT_TEXTURE_INVALID)
    {
        return false;
    }

    *width = entry->width;
    *height = entry->height;

    return true;
}

void induct_renderer_draw_image(induct_renderer_t* renderer, const char* path, size_t pathLength, induct_rect_t dest,
    induct_image_fit_t fit, induct_pixel_t tint, uint64_t now)
{
    assert(renderer != NULL);

    if (path == NULL || pathLength == 0 || !INDUCT_RECT_VALID(dest))
    {
        return;
    }

    induct_image_entry_t* entry = induct_image_entry_get(renderer, path, pathLength, now);

    if (entry == NULL || entry->texture == INDUCT_TEXTURE_INVALID)
    {
        return;
    }

    induct_rect_t src;
    induct_rect_t target;
    induct_image_fit(fit, entry->width, entry->height, dest, &src, &target);

    if (!INDUCT_RECT_VALID(src) || !INDUCT_RECT_VALID(target))
    {
        return;
    }

    induct_renderer_push_clip(renderer, dest);
    induct_renderer_draw_texture(renderer, target, src, entry->texture, tint);
    induct_renderer_pop_clip(renderer);
}

void induct_renderer_draw_text(induct_renderer_t* renderer, const char* family, size_t familyLength, double size,
    double weight, double x, double y, const char* string, size_t stringLength, induct_pixel_t color)
{
    assert(renderer != NULL);

    if (string == NULL || stringLength == 0)
    {
        return;
    }

    induct_font_t* font = induct_renderer_load_font(renderer, family, familyLength, weight);
    if (font == NULL)
    {
        return;
    }

    const uint32_t quantized = induct_font_quantize(size);
    induct_font_size_t* fontSize = induct_font_ensure_size(font, quantized);

    double pen = 0;
    size_t offset = 0;
    while (offset < stringLength)
    {
        uint32_t codepoint = 0;
        size_t codepointLength = 0;
        induct_utf8_decode(string + offset, stringLength - offset, &codepoint, &codepointLength);
        offset += codepointLength;

        induct_glyph_entry_t* entry = induct_font_intern_glyph(font, fontSize, codepoint);
        if (!entry->baked)
        {
            induct_font_bake_glyph(font, fontSize, entry);
        }

        if (INDUCT_RECT_VALID(entry->glyph.rect))
        {
            const double left = floor(x + pen + entry->glyph.bearingX + 0.5);
            const double top = floor(y - entry->glyph.bearingY + 0.5);
            induct_renderer_draw_texture(renderer,
                INDUCT_RECT(left, top, INDUCT_RECT_WIDTH(entry->glyph.rect), INDUCT_RECT_HEIGHT(entry->glyph.rect)),
                entry->glyph.rect, entry->glyph.atlas, color);
        }

        pen += entry->glyph.advance;
    }
}

static void induct_renderer_draw_widget_text(induct_renderer_t* renderer, const induct_widget_t* widget,
    const induct_widget_props_t* props, induct_rect_t content)
{
    if (widget->content == NULL || !INDUCT_RECT_VALID(content))
    {
        return;
    }

    const char* font = widget->font != NULL ? widget->font->chars : NULL;
    const size_t fontLength = widget->font != NULL ? widget->font->length : 0;

    induct_font_metrics_t metrics;
    if (!induct_renderer_text_metrics(renderer, font, fontLength, props->fontSize, props->fontWeight, &metrics))
    {
        return;
    }

    induct_rect_t textBox;
    induct_renderer_measure_text(renderer, font, fontLength, props->fontSize, props->fontWeight, widget->content->chars,
        widget->content->length, &textBox);

    const double textWidth = INDUCT_RECT_WIDTH(textBox);
    const double textHeight = metrics.ascent + metrics.descent;

    const bool column = (props->flexDirection == INDUCT_FLEX_DIRECTION_COLUMN ||
        props->flexDirection == INDUCT_FLEX_DIRECTION_COLUMN_REVERSE);

    const double mainSpace =
        column ? INDUCT_RECT_HEIGHT(content) - textHeight : INDUCT_RECT_WIDTH(content) - textWidth;
    const double crossSpace =
        column ? INDUCT_RECT_WIDTH(content) - textWidth : INDUCT_RECT_HEIGHT(content) - textHeight;

    double mainOffset = 0.0;
    if (props->justifyContent == INDUCT_JUSTIFY_CONTENT_CENTER)
    {
        mainOffset = mainSpace * 0.5;
    }
    else if (props->justifyContent == INDUCT_JUSTIFY_CONTENT_FLEX_END)
    {
        mainOffset = mainSpace;
    }

    double crossOffset = 0.0;
    if (props->alignItems == INDUCT_ALIGN_ITEMS_CENTER)
    {
        crossOffset = crossSpace * 0.5;
    }
    else if (props->alignItems == INDUCT_ALIGN_ITEMS_FLEX_END)
    {
        crossOffset = crossSpace;
    }

    induct_renderer_push_clip(renderer, content);
    induct_renderer_draw_text(renderer, font, fontLength, props->fontSize, props->fontWeight,
        content.left + (column ? crossOffset : mainOffset), content.top + (column ? mainOffset : crossOffset) + metrics.ascent,
        widget->content->chars, widget->content->length, props->color);
    induct_renderer_pop_clip(renderer);
}

static void induct_renderer_widget_name(const induct_widget_t* widget, char* buffer, size_t size)
{
    if (widget->id == NULL)
    {
        snprintf(buffer, size, "(unnamed)");
        return;
    }

    const size_t length = widget->id->length < size - 1 ? widget->id->length : size - 1;
    memcpy(buffer, widget->id->chars, length);
    buffer[length] = '\0';
}

static bool induct_renderer_paint_widget(induct_renderer_t* renderer, induct_widget_t* widget, induct_rect_t content,
    uint64_t now)
{
    if (REDUCT_HANDLE_IS_NONE(widget->painter.function) || widget->paintFailed || !INDUCT_RECT_VALID(content))
    {
        return false;
    }

    reduct_t* reduct = widget->ctx->reduct;

    induct_paint_t paint;
    paint.renderer = renderer;
    paint.widget = widget;
    paint.rect = content;

    paint.now = now;
    paint.request = false;

    const uint32_t targetDepth = renderer->targetDepth;
    const uint32_t clipDepth = renderer->clipDepth;
    const uint32_t blendDepth = renderer->blendDepth;
    const uint32_t filterDepth = renderer->filterDepth;

    induct_renderer_push_clip(renderer, content);

    reduct_handle_t args = widget->painter.args;
    induct_paint_t* previous = induct_paint_enter(&paint);

    reduct_error_t error = REDUCT_ERROR();
    REDUCT_ERROR_TRY(reduct, &error)
    {
        reduct_eval_call(reduct, widget->painter.function, 1, &args);
    }

    induct_paint_leave(previous);

    induct_renderer_pop_clip(renderer);

    const bool balanced = renderer->targetDepth == targetDepth && renderer->clipDepth == clipDepth &&
        renderer->blendDepth == blendDepth && renderer->filterDepth == filterDepth;

    while (renderer->targetDepth > targetDepth)
    {
        induct_renderer_pop_target(renderer);
    }
    while (renderer->clipDepth > clipDepth)
    {
        induct_renderer_pop_clip(renderer);
    }
    while (renderer->blendDepth > blendDepth)
    {
        induct_renderer_pop_blend_mode(renderer);
    }
    while (renderer->filterDepth > filterDepth)
    {
        induct_renderer_pop_filter(renderer);
    }

    if (!balanced)
    {
        char name[64];
        induct_renderer_widget_name(widget, name, sizeof(name));

        fprintf(stderr, "induct: painter: '%s' left the renderer stacks unbalanced, the painter is disabled\n", name);
        widget->paintFailed = true;
    }

    if (!REDUCT_ERROR_SUCCESS(&error))
    {
        char name[64];
        induct_renderer_widget_name(widget, name, sizeof(name));

        fprintf(stderr, "induct: painter: '%s' failed, the painter is disabled\n", name);
        reduct_error_print(&error, stderr);
        widget->paintFailed = true;
    }

    return balanced && REDUCT_ERROR_SUCCESS(&error) && paint.request;
}

static void induct_renderer_draw_widget_recursive(induct_renderer_t* renderer, induct_widget_t* widget, uint64_t now,
    double offsetX, double offsetY)
{
    induct_box_t box;
    widget->dirty = INDUCT_DIRTY_NONE;

    induct_widget_props_t props;
    induct_widget_get_props(widget, &props, now);
    memcpy(box.borderColor, props.borderColor, sizeof(box.borderColor));
    memcpy(box.borderRadius, props.borderRadius, sizeof(box.borderRadius));
    memcpy(box.borderWidth, props.borderWidth, sizeof(box.borderWidth));
    box.background = props.background;

    const induct_rect_t layout = INDUCT_RECT_OFFSET(widget->layout, offsetX, offsetY);
    const induct_rect_t content = induct_widget_content_rect(&props, layout);

    induct_renderer_push_blend_mode(renderer, INDUCT_BLEND_ALPHA);

    induct_renderer_draw_box(renderer, layout, &box);

    if (widget->image != NULL)
    {
        induct_renderer_draw_image(renderer, widget->image->chars, widget->image->length, content, props.imageFit,
            props.imageTint, now);
    }

    induct_renderer_draw_widget_text(renderer, widget, &props, content);

    const bool requested = induct_renderer_paint_widget(renderer, widget, content, now);

    induct_renderer_pop_blend_mode(renderer);

    bool clipped = false;

    induct_widget_t* child = widget->children;
    if (child != NULL && props.overflow == INDUCT_OVERFLOW_HIDDEN)
    {
        if (INDUCT_RECT_VALID(content))
        {
            induct_renderer_push_clip(renderer, content);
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

        induct_renderer_draw_widget_recursive(renderer, child, now, offsetX - widget->scrollX,
            offsetY - widget->scrollY);
        child = child->sibling;
    }

    if (clipped)
    {
        induct_renderer_pop_clip(renderer);
    }

    if (requested)
    {
        induct_widget_mark_dirty(widget, INDUCT_DIRTY_RENDER);
    }
}

bool induct_renderer_draw_widget(induct_renderer_t* renderer, induct_widget_t* widget, uint64_t now)
{
    if (widget == NULL || (widget->dirty & INDUCT_DIRTY_RENDER) == 0)
    {
        return false;
    }

    induct_renderer_draw_widget_recursive(renderer, widget, now, 0.0, 0.0);
    return true;
}

#ifdef INDUCT_TESTING

#include <float.h>

#include <induct/format.h>

#include "test.h"

typedef struct
{
    int32_t targetPush;
    int32_t targetPop;
    int32_t clipPush;
    int32_t clipPop;
    int32_t blendPush;
    int32_t blendPop;
    int32_t filterPush;
    int32_t filterPop;
    int32_t boxDraws;
    int32_t boxDrawsUnblended;
    int32_t circleDraws;
    int32_t arcDraws;
    double arcX;
    double arcY;
    double arcRadius;
    double arcStartAngle;
    double arcSweepAngle;
    double arcThickness;
    induct_pixel_t arcColor;
    int32_t textureCreates;
    int32_t textureDestroys;
    int32_t textureDraws;
    int32_t textureReads;
} induct_test_calls_t;

static induct_test_calls_t inductTestCalls;

static induct_renderer_t* induct_test_create_instance(induct_window_t* window, struct induct_renderer_backend* backend)
{
    (void)window;

    induct_renderer_t* renderer = calloc(1, sizeof(induct_renderer_t));
    if (renderer == NULL)
    {
        abort();
    }

    renderer->backend = backend;
    return renderer;
}

static void induct_test_destroy_instance(induct_renderer_t* renderer)
{
    free(renderer);
}

static induct_texture_t induct_test_create_texture(induct_renderer_t* renderer, uint32_t width, uint32_t height,
    const induct_pixel_t* pixels)
{
    (void)renderer;
    (void)width;
    (void)height;
    (void)pixels;

    return (induct_texture_t)(++inductTestCalls.textureCreates);
}

static void induct_test_destroy_texture(induct_renderer_t* renderer, induct_texture_t texture)
{
    (void)renderer;
    (void)texture;

    inductTestCalls.textureDestroys++;
}

static void induct_test_update_texture(induct_renderer_t* renderer, induct_texture_t texture, induct_rect_t rect,
    const induct_pixel_t* pixels)
{
    (void)renderer;
    (void)texture;
    (void)rect;
    (void)pixels;
}

static void induct_test_read_texture(induct_renderer_t* renderer, induct_texture_t texture, induct_rect_t rect,
    induct_pixel_t* pixels)
{
    (void)renderer;
    (void)texture;
    (void)rect;

    inductTestCalls.textureReads++;
    if (pixels != NULL)
    {
        pixels[0] = INDUCT_PIXEL(128, 255, 0, 0);
    }
}

static void induct_test_push_target(induct_renderer_t* renderer, induct_texture_t texture)
{
    (void)renderer;
    (void)texture;

    inductTestCalls.targetPush++;
}

static void induct_test_pop_target(induct_renderer_t* renderer)
{
    (void)renderer;

    inductTestCalls.targetPop++;
}

static void induct_test_push_clip(induct_renderer_t* renderer, induct_rect_t rect)
{
    (void)renderer;
    (void)rect;

    inductTestCalls.clipPush++;
}

static void induct_test_pop_clip(induct_renderer_t* renderer)
{
    (void)renderer;

    inductTestCalls.clipPop++;
}

static void induct_test_push_blend_mode(induct_renderer_t* renderer, induct_blend_mode_t mode)
{
    (void)renderer;
    (void)mode;

    inductTestCalls.blendPush++;
}

static void induct_test_pop_blend_mode(induct_renderer_t* renderer)
{
    (void)renderer;

    inductTestCalls.blendPop++;
}

static void induct_test_push_filter(induct_renderer_t* renderer, induct_filter_t filter)
{
    (void)renderer;
    (void)filter;

    inductTestCalls.filterPush++;
}

static void induct_test_pop_filter(induct_renderer_t* renderer)
{
    (void)renderer;

    inductTestCalls.filterPop++;
}

static void induct_test_begin_frame(induct_renderer_t* renderer)
{
    (void)renderer;
}

static void induct_test_end_frame(induct_renderer_t* renderer)
{
    (void)renderer;
}

static void induct_test_blit_to_window(induct_renderer_t* renderer, induct_texture_t texture, induct_rect_t src,
    induct_rect_t dest)
{
    (void)renderer;
    (void)texture;
    (void)src;
    (void)dest;
}

static void induct_test_draw_rect(induct_renderer_t* renderer, induct_rect_t rect, induct_pixel_t color)
{
    (void)renderer;
    (void)rect;
    (void)color;
}

static void induct_test_draw_rect_border(induct_renderer_t* renderer, induct_rect_t rect, double thickness,
    induct_pixel_t color)
{
    (void)renderer;
    (void)rect;
    (void)thickness;
    (void)color;
}

static void induct_test_draw_box(induct_renderer_t* renderer, induct_rect_t rect, const induct_box_t* box)
{
    (void)rect;
    (void)box;

    if (renderer->blendDepth == 0)
    {
        inductTestCalls.boxDrawsUnblended++;
    }

    inductTestCalls.boxDraws++;
}

static void induct_test_draw_line(induct_renderer_t* renderer, double x1, double y1, double x2, double y2,
    double thickness, induct_pixel_t color)
{
    (void)renderer;
    (void)x1;
    (void)y1;
    (void)x2;
    (void)y2;
    (void)thickness;
    (void)color;
}

static void induct_test_draw_circle(induct_renderer_t* renderer, double x, double y, double radius,
    induct_pixel_t color)
{
    (void)renderer;
    (void)x;
    (void)y;
    (void)radius;
    (void)color;

    inductTestCalls.circleDraws++;
}

static void induct_test_draw_arc(induct_renderer_t* renderer, double x, double y, double radius, double startAngle,
    double sweepAngle, double thickness, induct_pixel_t color)
{
    (void)renderer;

    inductTestCalls.arcDraws++;
    inductTestCalls.arcX = x;
    inductTestCalls.arcY = y;
    inductTestCalls.arcRadius = radius;
    inductTestCalls.arcStartAngle = startAngle;
    inductTestCalls.arcSweepAngle = sweepAngle;
    inductTestCalls.arcThickness = thickness;
    inductTestCalls.arcColor = color;
}

static induct_rect_t inductTestTextureDest;
static induct_rect_t inductTestTextureSrc;
static induct_texture_t inductTestTexture;

static void induct_test_draw_texture(induct_renderer_t* renderer, induct_rect_t dest, induct_rect_t src,
    induct_texture_t texture, induct_pixel_t tint)
{
    (void)renderer;
    (void)tint;

    inductTestCalls.textureDraws++;
    inductTestTextureDest = dest;
    inductTestTextureSrc = src;
    inductTestTexture = texture;
}

induct_renderer_t* induct_test_renderer_new(void)
{
    static bool registered = false;
    if (!registered)
    {
        induct_renderer_backend_t backend;
        memset(&backend, 0, sizeof(backend));
        backend.name = "test";
        backend.create_instance = induct_test_create_instance;
        backend.destroy_instance = induct_test_destroy_instance;
        backend.create_texture = induct_test_create_texture;
        backend.destroy_texture = induct_test_destroy_texture;
        backend.update_texture = induct_test_update_texture;
        backend.read_texture = induct_test_read_texture;
        backend.push_target = induct_test_push_target;
        backend.pop_target = induct_test_pop_target;
        backend.push_clip = induct_test_push_clip;
        backend.pop_clip = induct_test_pop_clip;
        backend.push_blend_mode = induct_test_push_blend_mode;
        backend.pop_blend_mode = induct_test_pop_blend_mode;
        backend.push_filter = induct_test_push_filter;
        backend.pop_filter = induct_test_pop_filter;
        backend.begin_frame = induct_test_begin_frame;
        backend.end_frame = induct_test_end_frame;
        backend.blit_to_window = induct_test_blit_to_window;
        backend.draw_rect = induct_test_draw_rect;
        backend.draw_rect_border = induct_test_draw_rect_border;
        backend.draw_box = induct_test_draw_box;
        backend.draw_line = induct_test_draw_line;
        backend.draw_circle = induct_test_draw_circle;
        backend.draw_arc = induct_test_draw_arc;
        backend.draw_texture = induct_test_draw_texture;

        induct_renderer_register(&backend);
        registered = true;
    }

    memset(&inductTestCalls, 0, sizeof(inductTestCalls));
    inductTestTexture = INDUCT_TEXTURE_INVALID;

    induct_renderer_t* renderer = induct_renderer_new(NULL, "test");
    renderer->reduct = inductTestReduct;

    return renderer;
}

int32_t induct_test_texture_creates(void)
{
    return inductTestCalls.textureCreates;
}

int32_t induct_test_texture_destroys(void)
{
    return inductTestCalls.textureDestroys;
}

int32_t induct_test_texture_draws(void)
{
    return inductTestCalls.textureDraws;
}

int32_t induct_test_texture_reads(void)
{
    return inductTestCalls.textureReads;
}

void induct_test_texture_draw(induct_rect_t* dest, induct_rect_t* src, induct_texture_t* texture)
{
    if (dest != NULL)
    {
        *dest = inductTestTextureDest;
    }

    if (src != NULL)
    {
        *src = inductTestTextureSrc;
    }

    if (texture != NULL)
    {
        *texture = inductTestTexture;
    }
}

static induct_widget_t* induct_test_widget_new(void)
{
    induct_widget_t* widget = induct_widget_new(inductTestReduct, NULL);

    induct_widget_props_t props;
    induct_widget_props_init(&props);
    props.paddingLeft = 4.0;
    props.paddingTop = 6.0;
    props.paddingRight = 8.0;
    props.paddingBottom = 10.0;
    induct_widget_set_props(widget, &props, 0);

    widget->layout = INDUCT_RECT(10.0, 20.0, 100.0, 50.0);
    return widget;
}

static int32_t inductTestPaintCalls = 0;
static bool inductTestPaintRequest = false;
static induct_rect_t inductTestPaintRect;
static double inductTestPaintArg = 0.0;

static reduct_handle_t induct_test_painter(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    (void)reduct;

    const induct_paint_t* paint = induct_paint_current();

    inductTestPaintCalls++;

    if (paint == NULL)
    {
        return REDUCT_HANDLE_NONE();
    }

    inductTestPaintRect = paint->rect;

    if (argc > 0 && REDUCT_HANDLE_IS_NUMBER(argv[0]))
    {
        inductTestPaintArg = REDUCT_HANDLE_TO_NUMBER(argv[0]);
    }

    induct_renderer_draw_circle(paint->renderer, INDUCT_RECT_WIDTH(paint->rect) * 0.5,
        INDUCT_RECT_HEIGHT(paint->rect) * 0.5, 4.0, INDUCT_PIXEL_ARGB(0xFFFFFFFF));

    if (inductTestPaintRequest)
    {
        induct_paint_request_frame();
    }

    return REDUCT_HANDLE_NONE();
}

INDUCT_TEST_DEFINE(paint_invokes_painter)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    induct_widget_t* widget = induct_test_widget_new();

    induct_widget_painter_t painter;
    painter.function = REDUCT_HANDLE_CREATE_NATIVE(inductTestReduct, induct_test_painter);
    painter.args = REDUCT_HANDLE_FROM_NUMBER(0.25);
    induct_widget_set_painter(widget, &painter);

    inductTestPaintCalls = 0;
    inductTestPaintRequest = false;
    inductTestPaintRect = INDUCT_RECT_EMPTY;
    inductTestPaintArg = 0.0;

    INDUCT_TEST_ASSERT(induct_paint_current() == NULL);
    INDUCT_TEST_ASSERT(induct_renderer_draw_widget(renderer, widget, 0));
    INDUCT_TEST_ASSERT(induct_paint_current() == NULL);

    INDUCT_TEST_ASSERT_EQ(inductTestPaintCalls, 1);
    INDUCT_TEST_ASSERT_RECT(inductTestPaintRect, 14.0, 26.0, 102.0, 60.0);
    INDUCT_TEST_ASSERT_NEAR(inductTestPaintArg, 0.25, 0.000001);
    INDUCT_TEST_ASSERT_EQ(inductTestCalls.circleDraws, 1);
    INDUCT_TEST_ASSERT_EQ(renderer->targetDepth, 0);
    INDUCT_TEST_ASSERT_EQ(renderer->clipDepth, 0);
    INDUCT_TEST_ASSERT_EQ(renderer->blendDepth, 0);
    INDUCT_TEST_ASSERT_EQ(renderer->filterDepth, 0);

    INDUCT_TEST_ASSERT_EQ(induct_widget_dirty(widget) & INDUCT_DIRTY_RENDER, 0);

    inductTestPaintRequest = true;
    induct_widget_mark_dirty(widget, INDUCT_DIRTY_RENDER);

    INDUCT_TEST_ASSERT(induct_renderer_draw_widget(renderer, widget, 0));
    INDUCT_TEST_ASSERT_EQ(inductTestPaintCalls, 2);

    INDUCT_TEST_ASSERT((induct_widget_dirty(widget) & INDUCT_DIRTY_RENDER) != 0);

    induct_widget_free(widget);
    induct_renderer_free(renderer);
}

static int32_t inductTestUnbalancedCalls = 0;

static reduct_handle_t induct_test_unbalanced_painter(reduct_t* reduct, size_t argc, reduct_handle_t* argv)
{
    (void)reduct;
    (void)argc;
    (void)argv;

    const induct_paint_t* paint = induct_paint_current();
    inductTestUnbalancedCalls++;

    if (paint != NULL)
    {
        induct_renderer_push_clip(paint->renderer, paint->rect);
    }

    return REDUCT_HANDLE_NONE();
}

INDUCT_TEST_DEFINE(paint_unbalanced_stack)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    induct_widget_t* widget = induct_test_widget_new();

    induct_widget_painter_t painter;
    painter.function = REDUCT_HANDLE_CREATE_NATIVE(inductTestReduct, induct_test_unbalanced_painter);
    painter.args = REDUCT_HANDLE_NONE();
    induct_widget_set_painter(widget, &painter);

    inductTestUnbalancedCalls = 0;

    INDUCT_TEST_ASSERT(induct_renderer_draw_widget(renderer, widget, 0));

    INDUCT_TEST_ASSERT_EQ(inductTestUnbalancedCalls, 1);
    INDUCT_TEST_ASSERT_EQ(inductTestCalls.clipPush, inductTestCalls.clipPop);
    INDUCT_TEST_ASSERT_EQ(renderer->targetDepth, 0);
    INDUCT_TEST_ASSERT_EQ(renderer->clipDepth, 0);
    INDUCT_TEST_ASSERT_EQ(renderer->blendDepth, 0);
    INDUCT_TEST_ASSERT_EQ(renderer->filterDepth, 0);

    induct_widget_mark_dirty(widget, INDUCT_DIRTY_RENDER);
    INDUCT_TEST_ASSERT(induct_renderer_draw_widget(renderer, widget, 0));
    INDUCT_TEST_ASSERT_EQ(inductTestUnbalancedCalls, 1);

    induct_widget_free(widget);
    induct_renderer_free(renderer);
}

INDUCT_TEST_DEFINE(renderer_draw_arc)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    const induct_pixel_t color = INDUCT_PIXEL(0xFF, 0x10, 0x20, 0x30);
    induct_renderer_draw_arc(renderer, 10.0, 20.0, 7.5, 0.25, 1.75, 2.5, color);

    INDUCT_TEST_ASSERT_EQ(inductTestCalls.arcDraws, 1);
    INDUCT_TEST_ASSERT_NEAR(inductTestCalls.arcX, 10.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(inductTestCalls.arcY, 20.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(inductTestCalls.arcRadius, 7.5, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(inductTestCalls.arcStartAngle, 0.25, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(inductTestCalls.arcSweepAngle, 1.75, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(inductTestCalls.arcThickness, 2.5, 0.000001);
    INDUCT_TEST_ASSERT_EQ(inductTestCalls.arcColor.argb, color.argb);

    induct_renderer_free(renderer);
}

INDUCT_TEST_DEFINE(render_widget_blends)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    induct_widget_t* root = induct_test_widget_new();
    induct_widget_t* child = induct_widget_new(inductTestReduct, root);
    INDUCT_TEST_ASSERT(child != NULL);

    child->layout = INDUCT_RECT(20.0, 20.0, 40.0, 30.0);

    INDUCT_TEST_ASSERT(induct_renderer_draw_widget(renderer, root, 0));

    INDUCT_TEST_ASSERT_EQ(inductTestCalls.boxDraws, 2);
    INDUCT_TEST_ASSERT_EQ(inductTestCalls.boxDrawsUnblended, 0);
    INDUCT_TEST_ASSERT_EQ(inductTestCalls.blendPush, inductTestCalls.blendPop);
    INDUCT_TEST_ASSERT_EQ(renderer->blendDepth, 0);

    induct_widget_free(root);
    induct_renderer_free(renderer);
}

static bool induct_test_image_decode(const uint8_t* data, size_t length, induct_image_data_t* out)
{
    (void)data;

    if (length == 0)
    {
        return false;
    }

    induct_pixel_t* pixels = malloc(2 * 4 * sizeof(induct_pixel_t));
    if (pixels == NULL)
    {
        return false;
    }

    for (size_t i = 0; i < 2 * 4; i++)
    {
        pixels[i] = INDUCT_PIXEL(255, 255, 0, 0);
    }

    out->width = 2;
    out->height = 4;
    out->pixels = pixels;

    return true;
}

static reduct_string_t* induct_test_string(const char* chars)
{
    reduct_handle_t handle = REDUCT_HANDLE_CREATE_STRING(inductTestReduct, chars);
    reduct_string_t* interned = reduct_string_ensure_interned(inductTestReduct, REDUCT_HANDLE_TO_STRING(handle));

    reduct_string_retain(inductTestReduct, interned);
    REDUCT_HANDLE_RELEASE(inductTestReduct, handle);

    return interned;
}

INDUCT_TEST_DEFINE(image_fit_rules)
{
    induct_rect_t src;
    induct_rect_t target;
    const induct_rect_t dest = INDUCT_RECT(10.0, 20.0, 100.0, 50.0);

    induct_image_fit(INDUCT_IMAGE_FIT_FILL, 40.0, 40.0, dest, &src, &target);
    INDUCT_TEST_ASSERT_NEAR(src.left, 0.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(src), 40.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(target.left, 10.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(target), 100.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_HEIGHT(target), 50.0, 0.000001);

    induct_image_fit(INDUCT_IMAGE_FIT_CONTAIN, 40.0, 40.0, dest, &src, &target);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(src), 40.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(target), 50.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_HEIGHT(target), 50.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(target.left, 35.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(target.top, 20.0, 0.000001);

    induct_image_fit(INDUCT_IMAGE_FIT_COVER, 40.0, 40.0, dest, &src, &target);
    INDUCT_TEST_ASSERT_NEAR(src.left, 0.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(src.top, 10.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(src), 40.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_HEIGHT(src), 20.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(target.left, 10.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(target), 100.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_HEIGHT(target), 50.0, 0.000001);

    induct_image_fit(INDUCT_IMAGE_FIT_NONE, 30.0, 10.0, dest, &src, &target);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(src), 30.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(target), 30.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_HEIGHT(target), 10.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(target.left, 45.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(target.top, 40.0, 0.000001);

    induct_image_fit(INDUCT_IMAGE_FIT_FILL, 0.0, 10.0, dest, &src, &target);
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(src));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(target));

    induct_image_fit(INDUCT_IMAGE_FIT_CONTAIN, 10.0, 10.0, INDUCT_RECT(0.0, 0.0, 0.0, 0.0), &src, &target);
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(src));
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(target));
}

INDUCT_TEST_DEFINE(image_map_and_draw)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    const char* imagePath = INDUCT_ASSET_DIR "/images/icons/check.png";
    const size_t imagePathLength = strlen(imagePath);

    double width = 0.0;
    double height = 0.0;
    INDUCT_TEST_ASSERT(
        induct_renderer_measure_image(renderer, imagePath, imagePathLength, 0, &width, &height));
    INDUCT_TEST_ASSERT_NEAR(width, 32.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(height, 32.0, 0.000001);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_creates(), 1);

    INDUCT_TEST_ASSERT(
        induct_renderer_measure_image(renderer, imagePath, imagePathLength, 0, &width, &height));
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_creates(), 1);

    induct_renderer_draw_image(renderer, imagePath, imagePathLength, INDUCT_RECT(0.0, 0.0, 64.0, 48.0),
        INDUCT_IMAGE_FIT_CONTAIN, INDUCT_PIXEL_WHITE, 0);

    INDUCT_TEST_ASSERT_EQ(induct_test_texture_creates(), 1);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_draws(), 1);

    induct_rect_t src;
    induct_rect_t target;
    induct_test_texture_draw(&target, &src, NULL);

    INDUCT_TEST_ASSERT_RECT(target, 8.0, 0.0, 56.0, 48.0);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(src), 32.0, 0.000001);

    const char* missingPath = INDUCT_ASSET_DIR "/images/missing.png";
    INDUCT_TEST_ASSERT(
        !induct_renderer_measure_image(renderer, missingPath, strlen(missingPath), 0, &width, &height));

    induct_renderer_free(renderer);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_destroys(), 1);
}

INDUCT_TEST_DEFINE(image_decoder_registry)
{
    induct_renderer_decoder_register("test-raw", induct_test_image_decode);

    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    double width = 0.0;
    double height = 0.0;

    INDUCT_TEST_ASSERT(induct_renderer_measure_image(renderer, INDUCT_ASSET_DIR "/images/test/pattern.png",
        strlen(INDUCT_ASSET_DIR "/images/test/pattern.png"), 0, &width, &height));
    INDUCT_TEST_ASSERT_NEAR(width, 8.0, 0.000001);

    INDUCT_TEST_ASSERT(induct_renderer_measure_image(renderer, INDUCT_ASSET_DIR "/fonts/GeistMono.ttf",
        strlen(INDUCT_ASSET_DIR "/fonts/GeistMono.ttf"), 0, &width, &height));
    INDUCT_TEST_ASSERT_NEAR(width, 2.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(height, 4.0, 0.000001);

    induct_renderer_free(renderer);
}

INDUCT_TEST_DEFINE(image_widget_intrinsic_size)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    induct_widget_t* root = induct_widget_new(inductTestReduct, NULL);
    induct_widget_t* child = induct_widget_new(inductTestReduct, root);

    induct_widget_props_t props;
    induct_widget_props_init(&props);
    induct_widget_set_props(root, &props, 0);

    props.flexBasis = INDUCT_FLEX_BASIS_INITIAL;
    induct_widget_set_props(child, &props, 0);

    reduct_string_t* image = induct_test_string(INDUCT_ASSET_DIR "/images/icons/check.png");
    induct_widget_set_image(child, image);
    reduct_string_release(inductTestReduct, image);

    induct_format_layout(renderer, root, 100.0, 100.0, 0);

    INDUCT_TEST_ASSERT_NEAR(child->intrinsicWidth, 32.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(child->intrinsicHeight, 32.0, 0.000001);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_WIDTH(child->layout), 32.0, 0.000001);

    induct_widget_free(root);
    induct_renderer_free(renderer);
}

INDUCT_TEST_DEFINE(image_widget_renders)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    induct_widget_t* widget = induct_widget_new(inductTestReduct, NULL);

    induct_widget_props_t props;
    induct_widget_props_init(&props);
    induct_widget_set_props(widget, &props, 0);

    reduct_string_t* image = induct_test_string(INDUCT_ASSET_DIR "/images/icons/plus.png");
    induct_widget_set_image(widget, image);
    reduct_string_release(inductTestReduct, image);

    induct_format_layout(renderer, widget, 100.0, 60.0, 0);

    INDUCT_TEST_ASSERT(induct_renderer_draw_widget(renderer, widget, 0));
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_draws(), 1);

    induct_rect_t target;
    induct_test_texture_draw(&target, NULL, NULL);
    INDUCT_TEST_ASSERT_RECT(target, 0.0, 0.0, 100.0, 60.0);

    induct_widget_free(widget);
    induct_renderer_free(renderer);
}

INDUCT_TEST_DEFINE(font_induct_utf8_decode)
{
    uint32_t codepoint = 0;
    size_t length = 0;

    INDUCT_TEST_ASSERT(induct_utf8_decode("A", 1, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 'A');
    INDUCT_TEST_ASSERT_EQ(length, 1);

    INDUCT_TEST_ASSERT(induct_utf8_decode("\xC3\xA9", 2, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0xE9);
    INDUCT_TEST_ASSERT_EQ(length, 2);

    INDUCT_TEST_ASSERT(induct_utf8_decode("\xE2\x82\xAC", 3, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0x20AC);
    INDUCT_TEST_ASSERT_EQ(length, 3);

    INDUCT_TEST_ASSERT(induct_utf8_decode("\xF0\x9F\x98\x80", 4, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0x1F600);
    INDUCT_TEST_ASSERT_EQ(length, 4);

    INDUCT_TEST_ASSERT(!induct_utf8_decode("\xC3\x28", 2, &codepoint, &length));
    INDUCT_TEST_ASSERT_EQ(codepoint, 0xFFFD);
    INDUCT_TEST_ASSERT_EQ(length, 1);
}

INDUCT_TEST_DEFINE(font_without_face)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    induct_rect_t box;
    induct_renderer_measure_text(renderer, NULL, 0, 16.0, 0.0, "text", 4, &box);
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(box));

    induct_font_metrics_t metrics;
    INDUCT_TEST_ASSERT(!induct_renderer_text_metrics(renderer, NULL, 0, 16.0, 0.0, &metrics));

    const uint32_t draws = (uint32_t)induct_test_texture_draws();
    induct_renderer_draw_text(renderer, NULL, 0, 16.0, 0.0, 0.0, 0.0, "text", 4, INDUCT_PIXEL_WHITE);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_draws(), draws);

    induct_renderer_set_default_font(renderer, "/nonexistent/induct_font.ttf");
    induct_renderer_measure_text(renderer, NULL, 0, 16.0, 0.0, "text", 4, &box);
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(box));

    induct_renderer_free(renderer);
}

INDUCT_TEST_DEFINE(font_measures_bundled_face)
{
    const char* path = INDUCT_ASSET_DIR "/fonts/GeistSans.ttf";

    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    induct_renderer_set_default_font(renderer, path);

    const size_t pathLength = strlen(path);

    induct_font_metrics_t metrics;
    INDUCT_TEST_ASSERT(induct_renderer_text_metrics(renderer, NULL, 0, 16.0, 0.0, &metrics));
    INDUCT_TEST_ASSERT(metrics.ascent > 0.0);
    INDUCT_TEST_ASSERT(metrics.descent >= 0.0);

    induct_rect_t box;
    induct_renderer_measure_text(renderer, NULL, 0, 16.0, 0.0, "IIII", 4, &box);
    INDUCT_TEST_ASSERT(INDUCT_RECT_VALID(box));
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_HEIGHT(box), metrics.ascent + metrics.descent, 0.000001);

    induct_rect_t wide;
    induct_renderer_measure_text(renderer, NULL, 0, 16.0, 0.0, "IIIIIIII", 8, &wide);
    INDUCT_TEST_ASSERT(INDUCT_RECT_WIDTH(wide) > INDUCT_RECT_WIDTH(box));

    induct_rect_t overridden;
    induct_renderer_measure_text(renderer, path, pathLength, 16.0, 0.0, "I", 1, &overridden);
    INDUCT_TEST_ASSERT(INDUCT_RECT_VALID(overridden));

    const char* monoPath = INDUCT_ASSET_DIR "/fonts/GeistMono.ttf";
    induct_rect_t mono;
    induct_renderer_measure_text(renderer, monoPath, strlen(monoPath), 16.0, 0.0, "iiii", 4, &mono);

    induct_rect_t sans;
    induct_renderer_measure_text(renderer, NULL, 0, 16.0, 0.0, "iiii", 4, &sans);

    INDUCT_TEST_ASSERT(INDUCT_RECT_WIDTH(mono) > INDUCT_RECT_WIDTH(sans));

    const char* missingPath = INDUCT_ASSET_DIR "/fonts/missing.ttf";
    induct_rect_t missing;
    induct_renderer_measure_text(renderer, missingPath, strlen(missingPath), 16.0, 0.0, "I", 1, &missing);
    INDUCT_TEST_ASSERT(!INDUCT_RECT_VALID(missing));

    induct_renderer_draw_text(renderer, NULL, 0, 16.0, 0.0, 0.0, 0.0, "I", 1, INDUCT_PIXEL_WHITE);
    INDUCT_TEST_ASSERT(induct_test_texture_creates() > 0);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_draws(), 1);

    const int32_t renders = induct_test_texture_creates();
    induct_renderer_draw_text(renderer, NULL, 0, 16.0, 700.0, 0.0, 0.0, "I", 1, INDUCT_PIXEL_WHITE);
    INDUCT_TEST_ASSERT(induct_test_texture_creates() > renders);

    induct_renderer_set_default_font_weight(renderer, 200.0);
    INDUCT_TEST_ASSERT(induct_renderer_text_metrics(renderer, NULL, 0, 16.0, 0.0, &metrics));

    induct_renderer_free(renderer);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_destroys(), induct_test_texture_creates());
}

INDUCT_TEST_DEFINE(font_measures_lucide_icon)
{
    const char* path = INDUCT_ASSET_DIR "/fonts/lucide.ttf";
    const char* glyph = "\xEE\x81\xAC"; // Lucide check, U+E06C

    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    const size_t pathLength = strlen(path);

    induct_font_metrics_t metrics;
    INDUCT_TEST_ASSERT(induct_renderer_text_metrics(renderer, path, pathLength, 16.0, 0.0, &metrics));
    INDUCT_TEST_ASSERT_NEAR(metrics.ascent + metrics.descent, 16.0, 0.000001);

    induct_rect_t box;
    induct_renderer_measure_text(renderer, path, pathLength, 16.0, 0.0, glyph, 3, &box);
    INDUCT_TEST_ASSERT(INDUCT_RECT_VALID(box));
    INDUCT_TEST_ASSERT(INDUCT_RECT_WIDTH(box) > 0.0);
    INDUCT_TEST_ASSERT_NEAR(INDUCT_RECT_HEIGHT(box), metrics.ascent + metrics.descent, 0.000001);

    induct_renderer_draw_text(renderer, path, pathLength, 16.0, 0.0, 0.0, 0.0, glyph, 3, INDUCT_PIXEL_WHITE);
    INDUCT_TEST_ASSERT(induct_test_texture_creates() > 0);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_draws(), 1);

    induct_renderer_free(renderer);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_destroys(), induct_test_texture_creates());
}

INDUCT_TEST_DEFINE(renderer_read_texture)
{
    induct_renderer_t* renderer = induct_test_renderer_new();
    INDUCT_TEST_ASSERT(renderer != NULL);

    const induct_texture_t texture = induct_renderer_create_texture(renderer, 4, 4, NULL);
    INDUCT_TEST_ASSERT(texture != INDUCT_TEXTURE_INVALID);

    induct_pixel_t pixel = INDUCT_PIXEL_TRANSPARENT;
    induct_renderer_read_texture(renderer, texture, INDUCT_RECT(0, 0, 4, 4), &pixel);
    INDUCT_TEST_ASSERT_EQ(induct_test_texture_reads(), 1);
    INDUCT_TEST_ASSERT_EQ(pixel.r, 255);
    INDUCT_TEST_ASSERT_EQ(pixel.a, 128);

    induct_renderer_destroy_texture(renderer, texture);
    induct_renderer_free(renderer);
}
#endif
