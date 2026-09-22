#ifndef INDUCT_FONT_H
#define INDUCT_FONT_H 1

#include <induct/rect.h>
#include <induct/renderer.h>

#include <stdint.h>

/**
 * @file font.h
 * @brief Font definitions
 * @defgroup font Font
 *
 * The font system provides a backend agnostic system for font management. Primarily using FreeType.
 *
 * @{
 */

/**
 * @brief Stores metrics that apply to all glyphs of a specified size.
 * @struct induct_font_metrics_t
 */
typedef struct
{
    double size;    ///< The quantized size the metrics apply to, in pixels.
    double ascent;  ///< Distance from the baseline to the top of the line, in pixels.
    double descent; ///< Distance from the baseline to the bottom of the line, positive, in pixels.
} induct_font_metrics_t;

/**
 * @brief Stores per-glyph metrics and data.
 * @struct induct_glyph_t
 */
typedef struct
{
    induct_texture_t atlas; ///< The atlas storing the rasterized glyph.
    induct_rect_t rect;     ///< Glyph region within the size's atlas texture, or empty.
    double bearingX;        ///< Offset from the pen position to the glyph's left edge.
    double bearingY;        ///< Offset from the baseline to the glyph's top edge.
    double advance;         ///< Horizontal advance, in pixels.
} induct_glyph_t;

typedef struct induct_text induct_text_t; ///< Opaque global text management structure.
typedef struct induct_font induct_font_t; ///< Opaque font structure.

/**
 * @brief Decode a utf8 string to a unicode codepoint.
 *
 * A single codepoint may span a variable number of bytes, hence it is important to advance by the number of bytes
 * actually consumed while parsing a utf8 string.
 *
 * @see [https://man7.org/linux/man-pages/man7/utf-8.7.html](utf-8(7)) for more information.
 *
 * @param string The current location in the utf8 string.
 * @param outLength Output pointer for the amount of bytes consumed.
 * @return The codepoint.
 */
uint32_t induct_font_decode_utf8(const char* string, uint32_t* outLength);

/**
 * @brief Create a new global text management context.
 *
 * Primarily used with FreeType to be responsible for the `FT_Library` structure.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param renderer Pointer to the renderer, used to manage the atlas textures.
 * @return The new global text management context.
 */
induct_text_t* induct_text_new(reduct_t* reduct, induct_renderer_t* renderer);

/**
 * @brief Free a global text management context.
 *
 * This will also destroy all fonts created from this context.
 *
 * @param text The global text management context.
 */
void induct_text_free(induct_text_t* text);

/**
 * @brief Load a font file.
 *
 * @param text The global text management context.
 * @param path Path to the font file to load, must be a format supported by FreeType.
 * @return The newly loaded font structure.
 */
induct_font_t* induct_font_new(induct_text_t* text, const char* path);

/**
 * @brief Free a font structure.
 *
 * @param text The global text management context.
 * @param font The font to free.
 */
void induct_font_free(induct_text_t* text, induct_font_t* font);

/**
 * @brief Retrieve a glyph, rasterizing it into the size's atlas if it is not already present.
 *
 * If a glyph of the specified size has not yet been retrieved from the font, a new atlas will be generated.
 *
 * @param font The font.
 * @param size The size of the glyph in pixels.
 * @param codepoint The Unicode codepoint of the glyph.
 * @param out Output pointer for the retrieved glyph.
 */
void induct_font_get_glyph(induct_font_t* font, double size, uint32_t codepoint, induct_glyph_t* out);

/**
 * @brief Retrieve the metrics that apply to all glyphs of a specified size.
 *
 * The size is quantized to whole pixels. No glyphs are rasterized by this function.
 *
 * @param font The font.
 * @param size The size of the glyphs the metrics apply to, in pixels.
 * @param out Output pointer for the retrieved metrics.
 */
void induct_font_get_metrics(induct_font_t* font, double size, induct_font_metrics_t* out);

/**
 * @brief Measure a string of text.
 *
 * Returns the layout box of the string, with its top-left corner at the origin, a width equal to the sum of
 * the glyph advances and a height of `ascent + descent`, where the baseline is located at `ascent` from the
 * top.
 *
 * @param font The font.
 * @param size The size of the text in pixels.
 * @param string The string to measure.
 * @param length The length of the string.
 * @param out Output pointer for the measured layout box.
 */
void induct_font_measure(induct_font_t* font, double size, const char* string, size_t length, induct_rect_t* out);

/** @} */

#endif // INDUCT_FONT_H
