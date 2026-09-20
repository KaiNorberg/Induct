#include <induct/font.h>

#include <ft2build.h>
#include FT_FREETYPE_H

#include <math.h>
#include <stdlib.h>
#include <string.h>

#define INDUCT_FONT_INITIAL_ATLAS 512 
#define INDUCT_FONT_MAX_ATLAS 2048    
#define INDUCT_FONT_PADDING 1       
#define INDUCT_FONT_INITIAL_TABLE 64 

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

struct induct_font
{
    FT_Face face;   
    induct_text_t* text;    
    bool hasCurrentSize; 
    uint32_t currentSize;  
    induct_font_size_t* sizes; 
    uint32_t sizeCount;      
    uint32_t sizeCapacity;   
};

struct induct_text
{
    reduct_t* reduct;      
    induct_renderer_t* renderer; 
    FT_Library library;        
    induct_font_t** fonts;       
    uint32_t fontCount;         
    uint32_t fontCapacity;   
};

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

static void induct_font_insert_glyph(
    induct_font_t* font, induct_font_size_t* fontSize, uint32_t codepoint, const induct_glyph_t* glyph)
{
    if (fontSize->glyphCapacity == 0 || (fontSize->glyphCount + 1) * 4 > fontSize->glyphCapacity * 3)
    {
        const uint32_t newCapacity =
            fontSize->glyphCapacity == 0 ? INDUCT_FONT_INITIAL_TABLE : fontSize->glyphCapacity * 2;
        induct_glyph_entry_t* newGlyphs = calloc(newCapacity, sizeof(induct_glyph_entry_t));
        if (newGlyphs == NULL)
        {
            REDUCT_ERROR_THROW(font->text->reduct, "out of memory");
        }

        for (uint32_t i = 0; i < fontSize->glyphCapacity; i++)
        {
            if (fontSize->glyphs[i].codepoint != 0)
            {
                const uint32_t index =
                    induct_font_probe_slot(newGlyphs, newCapacity, fontSize->glyphs[i].codepoint);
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
        REDUCT_ERROR_THROW(font->text->reduct, "failed to set font size");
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
            REDUCT_ERROR_THROW(font->text->reduct, "out of memory");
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
        REDUCT_ERROR_THROW(font->text->reduct, "font atlas exhausted");
    }

    if (newWidth > INDUCT_FONT_MAX_ATLAS || newHeight > INDUCT_FONT_MAX_ATLAS)
    {
        REDUCT_ERROR_THROW(font->text->reduct, "glyph too large for font atlas");
    }

    if (fontSize->atlas != INDUCT_TEXTURE_INVALID)
    {
        const induct_texture_t newAtlas =
            induct_renderer_create_texture(font->text->renderer, newWidth, newHeight, NULL);
        induct_renderer_push_target(font->text->renderer, newAtlas);
        induct_renderer_push_blend_mode(font->text->renderer, INDUCT_BLEND_NONE);
        induct_renderer_draw_texture(font->text->renderer,
            INDUCT_RECT(0, 0, fontSize->atlasWidth, fontSize->atlasHeight),
            INDUCT_RECT(0, 0, fontSize->atlasWidth, fontSize->atlasHeight), fontSize->atlas, INDUCT_PIXEL_WHITE);
        induct_renderer_pop_blend_mode(font->text->renderer);
        induct_renderer_pop_target(font->text->renderer);
        induct_renderer_destroy_texture(font->text->renderer, fontSize->atlas);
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

static void induct_font_bake_glyph(induct_font_t* font, induct_font_size_t* fontSize, induct_glyph_entry_t* entry)
{
    induct_font_apply_size(font, fontSize->size);

    const FT_UInt index = FT_Get_Char_Index(font->face, entry->codepoint);
    if (FT_Load_Glyph(font->face, index, FT_LOAD_DEFAULT) != 0)
    {
        REDUCT_ERROR_THROW(font->text->reduct, "failed to load glyph");
    }
    if (FT_Render_Glyph(font->face->glyph, FT_RENDER_MODE_NORMAL) != 0)
    {
        REDUCT_ERROR_THROW(font->text->reduct, "failed to render glyph");
    }

    const FT_GlyphSlot slot = font->face->glyph;
    const FT_Bitmap* bitmap = &slot->bitmap;
    if (bitmap->pixel_mode != FT_PIXEL_MODE_GRAY)
    {
        REDUCT_ERROR_THROW(font->text->reduct, "unsupported glyph pixel mode");
    }

    entry->glyph.bearingX = slot->bitmap_left;
    entry->glyph.bearingY = slot->bitmap_top;
    entry->glyph.advance = slot->metrics.horiAdvance / 64.0;

    const uint32_t width = bitmap->width;
    const uint32_t height = bitmap->rows;
    if (width == 0 || height == 0)
    {
        // Whitespace glyphs have no pixels to bake.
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
        REDUCT_ERROR_THROW(font->text->reduct, "out of memory");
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
            induct_renderer_create_texture(font->text->renderer, fontSize->atlasWidth, fontSize->atlasHeight, NULL);
    }

    induct_renderer_update_texture(
        font->text->renderer, fontSize->atlas, INDUCT_RECT(placeX, placeY, width, height), pixels);
    free(pixels);

    entry->glyph.atlas = fontSize->atlas;
    entry->glyph.rect = INDUCT_RECT(placeX, placeY, width, height);
    entry->baked = true;
}

static induct_glyph_entry_t* induct_font_intern_glyph(
    induct_font_t* font, induct_font_size_t* fontSize, uint32_t codepoint)
{
    induct_glyph_entry_t* entry = induct_font_find_glyph(fontSize, codepoint);
    if (entry != NULL)
    {
        return entry;
    }

    induct_font_apply_size(font, fontSize->size);

    const FT_UInt index = FT_Get_Char_Index(font->face, codepoint);
    if (FT_Load_Glyph(font->face, index, FT_LOAD_DEFAULT) != 0)
    {
        REDUCT_ERROR_THROW(font->text->reduct, "failed to load glyph");
    }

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

uint32_t induct_font_decode_utf8(const char* string, uint32_t* outLength)
{
    const uint8_t* bytes = (const uint8_t*)string;
    const uint8_t first = bytes[0];

    uint32_t codepoint = 0xFFFD;
    uint32_t length = 1;

    if (first < 0x80)
    {
        codepoint = first;
    }
    else if ((first & 0xE0) == 0xC0)
    {
        length = 2;
        codepoint = first & 0x1F;
    }
    else if ((first & 0xF0) == 0xE0)
    {
        length = 3;
        codepoint = first & 0x0F;
    }
    else if ((first & 0xF8) == 0xF0)
    {
        length = 4;
        codepoint = first & 0x07;
    }

    for (uint32_t i = 1; i < length; i++)
    {
        if ((bytes[i] & 0xC0) != 0x80)
        {
            *outLength = 1;
            return 0xFFFD;
        }
        codepoint = (codepoint << 6) | (bytes[i] & 0x3F);
    }

    *outLength = length;
    return codepoint;
}

induct_text_t* induct_text_new(reduct_t* reduct, induct_renderer_t* renderer)
{
    induct_text_t* text = calloc(1, sizeof(induct_text_t));
    if (text == NULL)
    {
        REDUCT_ERROR_THROW(reduct, "out of memory");
    }

    text->reduct = reduct;
    text->renderer = renderer;

    if (FT_Init_FreeType(&text->library) != 0)
    {
        free(text);
        REDUCT_ERROR_THROW(reduct, "failed to initialize FreeType");
    }

    return text;
}

void induct_text_free(induct_text_t* text)
{
    while (text->fontCount > 0)
    {
        induct_font_free(text, text->fonts[text->fontCount - 1]);
    }

    FT_Done_FreeType(text->library);
    free(text->fonts);
    free(text);
}

induct_font_t* induct_font_new(induct_text_t* text, const char* path)
{
    induct_font_t* font = calloc(1, sizeof(induct_font_t));
    if (font == NULL)
    {
        REDUCT_ERROR_THROW(text->reduct, "out of memory");
    }

    if (FT_New_Face(text->library, path, 0, &font->face) != 0)
    {
        free(font);
        REDUCT_ERROR_THROW(text->reduct, "failed to load font file");
    }

    font->text = text;

    if (text->fontCount == text->fontCapacity)
    {
        const uint32_t newCapacity = text->fontCapacity == 0 ? 4 : text->fontCapacity * 2;
        induct_font_t** newFonts = realloc(text->fonts, newCapacity * sizeof(induct_font_t*));
        if (newFonts == NULL)
        {
            REDUCT_ERROR_THROW(text->reduct, "out of memory");
        }
        text->fonts = newFonts;
        text->fontCapacity = newCapacity;
    }
    text->fonts[text->fontCount++] = font;

    return font;
}

void induct_font_free(induct_text_t* text, induct_font_t* font)
{
    for (uint32_t i = 0; i < font->sizeCount; i++)
    {
        if (font->sizes[i].atlas != INDUCT_TEXTURE_INVALID)
        {
            induct_renderer_destroy_texture(text->renderer, font->sizes[i].atlas);
        }
        free(font->sizes[i].glyphs);
    }
    free(font->sizes);

    FT_Done_Face(font->face);

    for (uint32_t i = 0; i < text->fontCount; i++)
    {
        if (text->fonts[i] == font)
        {
            memmove(&text->fonts[i], &text->fonts[i + 1], (text->fontCount - i - 1) * sizeof(induct_font_t*));
            text->fontCount--;
            break;
        }
    }

    free(font);
}

void induct_font_get_metrics(induct_font_t* font, double size, induct_font_metrics_t* metrics)
{
    induct_font_size_t* fontSize = induct_font_ensure_size(font, induct_font_quantize(size));

    metrics->size = fontSize->size;
    metrics->ascent = fontSize->ascent;
    metrics->descent = fontSize->descent;
}

void induct_font_get_glyph(induct_font_t* font, double size, uint32_t codepoint, induct_glyph_t* out)
{
    induct_font_size_t* fontSize = induct_font_ensure_size(font, induct_font_quantize(size));
    induct_glyph_entry_t* entry = induct_font_intern_glyph(font, fontSize, codepoint);
    if (!entry->baked)
    {
        induct_font_bake_glyph(font, fontSize, entry);
    }

    *out = entry->glyph;
}

void induct_font_measure(induct_font_t* font, double size, const char* string, induct_rect_t* out)
{
    induct_font_size_t* fontSize = induct_font_ensure_size(font, induct_font_quantize(size));

    double width = 0;
    const char* c = string;
    while (*c != '\0')
    {
        uint32_t length = 0;
        const uint32_t codepoint = induct_font_decode_utf8(c, &length);
        c += length;

        const induct_glyph_entry_t* entry = induct_font_intern_glyph(font, fontSize, codepoint);
        width += entry->glyph.advance;
    }

    *out = INDUCT_RECT(0, 0, width, fontSize->ascent + fontSize->descent);
}

