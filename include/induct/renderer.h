#pragma once

#include <induct/pixel.h>
#include <induct/rect.h>
#include <induct/region.h>
#include <induct/window.h>

#include <assert.h>
#include <reduct/reduct.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

struct induct_widget;
struct induct_renderer_backend;
struct induct_cache;

/**
 * @file renderer.h
 * @brief Renderer Abstraction
 * @defgroup renderer Renderer
 *
 * The Renderer Abstraction allows wrappers to be implemented by various backends, allowing them to be switched between
 * at runtime.
 *
 * @{
 */

/**
 * @brief Texture structure.
 *
 * A unique ID representing a renderer defined texture.
 */
typedef uint32_t induct_texture_t;

#define INDUCT_TEXTURE_INVALID ((induct_texture_t) - 1) ///< Invalid texture constant.

/**
 * @brief Blend mode enumeration.
 * @enum induct_blend_mode_t
 */
typedef enum
{
    INDUCT_BLEND_NONE,  ///< Directly copies pixels.
    INDUCT_BLEND_ALPHA, ///< Blends using alpha blending.
} induct_blend_mode_t;

/**
 * @brief Texture filter enumeration.
 * @enum induct_filter_t
 */
typedef enum
{
    INDUCT_FILTER_NEAREST,
    INDUCT_FILTER_LINEAR,
} induct_filter_t;

/**
 * @brief How an image is fitted into its destination rectangle.
 * @enum induct_image_fit_t
 */
typedef enum
{
    INDUCT_IMAGE_FIT_FILL,    ///< The image is stretched to fill the destination.
    INDUCT_IMAGE_FIT_CONTAIN, ///< The image is scaled to fit inside the destination, preserving its aspect ratio.
    INDUCT_IMAGE_FIT_COVER,   ///< The image is scaled to cover the destination, cropping the overflow.
    INDUCT_IMAGE_FIT_NONE,    ///< The image is drawn at its natural size, centered in the destination.
} induct_image_fit_t;

/**
 * @brief Box structure for rendering widgets.
 * @struct induct_box_t
 */
typedef struct
{
    union {
        induct_pixel_t borderColor[4];
        struct
        {
            induct_pixel_t borderColorLeft;
            induct_pixel_t borderColorTop;
            induct_pixel_t borderColorRight;
            induct_pixel_t borderColorBottom;
        };
    };
    union {
        double borderRadius[4];
        struct
        {
            double borderRadiusTopLeft;
            double borderRadiusTopRight;
            double borderRadiusBottomRight;
            double borderRadiusBottomLeft;
        };
    };
    union {
        double borderWidth[4];
        struct
        {
            double borderWidthLeft;
            double borderWidthTop;
            double borderWidthRight;
            double borderWidthBottom;
        };
    };
    induct_pixel_t background;
} induct_box_t;

/**
 * @brief Decoded image data.
 * @struct induct_image_data_t
 */
typedef struct
{
    uint32_t width;         ///< The width of the image in pixels.
    uint32_t height;        ///< The height of the image in pixels.
    induct_pixel_t* pixels; ///< The decoded pixels, allocated with `malloc()` and freed by the caller.
} induct_image_data_t;

/**
 * @brief Decode image data.
 *
 * The decoder must return `false`, without writing to `out`, when the data is not in the format it handles.
 *
 * @param data The encoded image data.
 * @param length The length of the encoded data in bytes.
 * @param out Output pointer for the decoded image.
 * @return `true` if the data was decoded, `false` otherwise.
 */
typedef bool (*induct_decoder_t)(const uint8_t* data, size_t length, induct_image_data_t* out);

/**
 * @brief Renderer instance structure.
 * @struct induct_renderer_t
 */
typedef struct induct_renderer
{
    struct induct_renderer_backend* backend; ///< Associated backend.
    reduct_t* reduct;                        ///< The Reduct context of the window, if any.
    struct induct_cache* fonts;              ///< Owned map of font paths to opened faces.
    struct induct_cache* images;             ///< Owned map of image paths to decoded textures.
    struct FT_LibraryRec_* library;          ///< Owned FreeType library, `FT_Library` from FreeType.
    char* defaultFont;                       ///< Owned path to the default font, or `NULL`.
    double defaultFontWeight;                ///< Default weight for text without its own, 100 to 900.
    uint32_t targetDepth;                    ///< The number of render targets currently pushed.
    uint32_t clipDepth;                      ///< The number of clipping rectangles currently pushed.
    uint32_t blendDepth;                     ///< The number of blend modes currently pushed.
    uint32_t filterDepth;                    ///< The number of texture filters currently pushed.
} induct_renderer_t;

/**
 * @brief Metrics that apply to all glyphs of a specified size.
 * @struct induct_font_metrics_t
 */
typedef struct
{
    double size;    ///< The size the metrics apply to, in pixels.
    double ascent;  ///< Distance from the baseline to the top of the line, in pixels.
    double descent; ///< Distance from the baseline to the bottom of the line, positive, in pixels.
} induct_font_metrics_t;

/**
 * @brief Renderer backend structure.
 * @struct induct_renderer_backend_t
 *
 * This structure defines the interface for a specific renderer backend.
 */
typedef struct induct_renderer_backend
{
    const char* name; ///< Name of the renderer.
    struct induct_renderer* (*create_instance)(induct_window_t* window, struct induct_renderer_backend* backend);
    void (*destroy_instance)(struct induct_renderer* renderer);
    induct_texture_t (*create_texture)(struct induct_renderer* renderer, uint32_t width, uint32_t height,
        const induct_pixel_t* pixels);
    void (*destroy_texture)(struct induct_renderer* renderer, induct_texture_t texture);
    void (*update_texture)(struct induct_renderer* renderer, induct_texture_t texture, induct_rect_t rect,
        const induct_pixel_t* pixels);
    void (*read_texture)(struct induct_renderer* renderer, induct_texture_t texture, induct_rect_t rect,
        induct_pixel_t* pixels);
    void (*push_target)(struct induct_renderer* renderer, induct_texture_t texture);
    void (*pop_target)(struct induct_renderer* renderer);
    void (*push_clip)(struct induct_renderer* renderer, induct_rect_t rect);
    void (*pop_clip)(struct induct_renderer* renderer);
    void (*push_blend_mode)(struct induct_renderer* renderer, induct_blend_mode_t mode);
    void (*pop_blend_mode)(struct induct_renderer* renderer);
    void (*push_filter)(struct induct_renderer* renderer, induct_filter_t filter);
    void (*pop_filter)(struct induct_renderer* renderer);
    void (*begin_frame)(struct induct_renderer* renderer);
    void (*end_frame)(struct induct_renderer* renderer);
    void (*blit_to_window)(struct induct_renderer* renderer, induct_texture_t texture, induct_rect_t src,
        induct_rect_t dest);
    void (*draw_rect)(struct induct_renderer* renderer, induct_rect_t rect, induct_pixel_t color);
    void (*draw_rect_border)(struct induct_renderer* renderer, induct_rect_t rect, double thickness,
        induct_pixel_t color);
    void (*draw_box)(struct induct_renderer* renderer, induct_rect_t rect, const induct_box_t* box);
    void (*draw_line)(struct induct_renderer* renderer, double x1, double y1, double x2, double y2, double thickness,
        induct_pixel_t color);
    void (*draw_circle)(struct induct_renderer* renderer, double x, double y, double radius, induct_pixel_t color);
    void (*draw_arc)(struct induct_renderer* renderer, double x, double y, double radius, double startAngle,
        double sweepAngle, double thickness, induct_pixel_t color);
    void (*draw_texture)(struct induct_renderer* renderer, induct_rect_t dest, induct_rect_t src,
        induct_texture_t texture, induct_pixel_t tint);
} induct_renderer_backend_t;

/**
 * @brief Register a new renderer backend.
 *
 * @param backend The backend to register.
 */
void induct_renderer_register(induct_renderer_backend_t* backend);

/**
 * @brief Register an image decoder.
 *
 * Decoders are shared by every renderer and are tried in registration order. The built in formats are always tried
 * before decoders registered by the application.
 *
 * @param name The name of the format, used in diagnostics.
 * @param decoder The decoder.
 */
void induct_renderer_decoder_register(const char* name, induct_decoder_t decoder);

/**
 * @brief Allocate and initialize a new renderer instance using a specific backend.
 *
 * @warning The renderer will not be collected by the garbage collector and must be manually freed.
 *
 * @param window The window associated with the renderer.
 * @param name The name of the backend to use.
 * @return Pointer to the created renderer.
 */
induct_renderer_t* induct_renderer_new(induct_window_t* window, const char* name);

/**
 * @brief Deallocate and deinitialize a renderer instance.
 *
 * @param renderer The renderer instance to free.
 */
void induct_renderer_free(induct_renderer_t* renderer);

/**
 * @brief Set the font used by text that does not specify one.
 *
 * Fonts are opened on first use, so setting a path does not read the file.
 *
 * @param renderer The renderer instance.
 * @param path Path to the font file, or `NULL` to remove the default font.
 */
void induct_renderer_set_default_font(induct_renderer_t* renderer, const char* path);

/**
 * @brief Set the weight used by text that does not specify one.
 *
 * Variable fonts apply the weight along their weight axis; static fonts ignore it. A weight of 0 resets the default
 * to 400.
 *
 * @param renderer The renderer instance.
 * @param weight The default font weight, from 100 to 900.
 */
void induct_renderer_set_default_font_weight(induct_renderer_t* renderer, double weight);

/**
 * @brief Retrieve the metrics that apply to all glyphs of a specified size.
 *
 * The size is quantized to whole pixels. No glyphs are rasterized by this function. Variable fonts apply the weight
 * along their weight axis; static fonts ignore it.
 *
 * @param renderer The renderer instance.
 * @param font Font path bytes to use, or `NULL` for the default font of the renderer.
 * @param fontLength Length of `font` in bytes.
 * @param size The size of the glyphs the metrics apply to, in pixels.
 * @param weight The font weight from 100 to 900, or 0 for the default font weight.
 * @param out Output pointer for the retrieved metrics.
 * @return Whether the font was available.
 */
bool induct_renderer_text_metrics(induct_renderer_t* renderer, const char* font, size_t fontLength, double size,
    double weight, induct_font_metrics_t* out);

/**
 * @brief Measure a string of text.
 *
 * Returns the layout box of the string, with its top-left corner at the origin, a width equal to the sum of the glyph
 * advances and a height of `ascent + descent`, where the baseline is located at `ascent` from the top. The box is empty
 * when the font is not available.
 *
 * @param renderer The renderer instance.
 * @param font Font path bytes to use, or `NULL` for the default font of the renderer.
 * @param fontLength Length of `font` in bytes.
 * @param size The size of the text in pixels.
 * @param weight The font weight from 100 to 900, or 0 for the default font weight.
 * @param string The UTF-8 byte range to measure.
 * @param stringLength Length of `string` in bytes.
 * @param out Output pointer for the measured layout box.
 */
void induct_renderer_measure_text(induct_renderer_t* renderer, const char* font, size_t fontLength, double size,
    double weight, const char* string, size_t stringLength, induct_rect_t* out);

/**
 * @brief Measure an image.
 *
 * @param renderer The renderer instance.
 * @param path Path bytes to the image file.
 * @param pathLength Length of `path` in bytes.
 * @param now Current monotonic time in nanoseconds, used to decide when to check the file for modifications.
 * @param width Output pointer for the width of the image in pixels.
 * @param height Output pointer for the height of the image in pixels.
 * @return Whether the image was available and decoded.
 */
bool induct_renderer_measure_image(induct_renderer_t* renderer, const char* path, size_t pathLength, uint64_t now,
    double* width, double* height);

/**
 * @brief Draw an image into a rectangle according to a fit rule.
 *
 * The tint is applied such that each channel of the sampled texel is multiplied by the corresponding channel of the
 * tint, meaning `INDUCT_PIXEL_WHITE` leaves the image unchanged. The current blend mode and filter are applied, and the
 * image is clipped to the destination rectangle.
 *
 * @param renderer The renderer instance.
 * @param path Path bytes to the image file.
 * @param pathLength Length of `path` in bytes.
 * @param dest The destination rectangle.
 * @param fit How the image is fitted into the destination.
 * @param tint The color to tint the image with.
 * @param now Current monotonic time in nanoseconds.
 */
void induct_renderer_draw_image(induct_renderer_t* renderer, const char* path, size_t pathLength, induct_rect_t dest,
    induct_image_fit_t fit, induct_pixel_t tint, uint64_t now);

/**
 * @brief Draw a string of text.
 *
 * The point (x, y) specifies the start of the pen, positioned on the baseline.
 *
 * @param renderer The renderer instance.
 * @param font Font path bytes to use, or `NULL` for the default font of the renderer.
 * @param fontLength Length of `font` in bytes.
 * @param size The size of the text in pixels.
 * @param weight The font weight from 100 to 900, or 0 for the default font weight.
 * @param x Horizontal coordinate of the pen start, on the baseline.
 * @param y Vertical coordinate of the pen start, on the baseline.
 * @param string The UTF-8 byte range to draw.
 * @param stringLength Length of `string` in bytes.
 * @param color The color to draw the text with.
 */
void induct_renderer_draw_text(induct_renderer_t* renderer, const char* font, size_t fontLength, double size,
    double weight, double x, double y, const char* string, size_t stringLength, induct_pixel_t color);

/**
 * @brief Recursively render a widget tree assuming the root widget to be at the origin of the coordinate system.
 *
 * The tree is only redrawn when it has been marked as damaged since the previous call.
 *
 * @param renderer The renderer instance.
 * @param widget The root widget to draw.
 * @param now Current monotonic time in nanoseconds.
 * @return Whether the tree was damaged and has been redrawn. When false, the previous frame is still
 * valid and does not need to be presented to the window.
 */
bool induct_renderer_draw_widget(induct_renderer_t* renderer, struct induct_widget* widget, uint64_t now);

/**
 * @brief Create a texture from raw pixel data.
 *
 * Textures cannot be resized in place. To resize a texture, create a new texture with the desired size and
 * destroy the old one.
 *
 * @param renderer The renderer instance.
 * @param width The width of the texture.
 * @param height The height of the texture.
 * @param pixels The raw pixel data, can be `NULL`.
 * @return The ID of the created texture.
 */
static inline induct_texture_t induct_renderer_create_texture(induct_renderer_t* renderer, uint32_t width,
    uint32_t height, const induct_pixel_t* pixels)
{
    return renderer->backend->create_texture(renderer, width, height, pixels);
}

/**
 * @brief Destroy a texture.
 *
 * The texture ID may be reused by later texture creations.
 *
 * @param renderer The renderer instance.
 * @param texture The ID of the texture to destroy.
 */
static inline void induct_renderer_destroy_texture(induct_renderer_t* renderer, induct_texture_t texture)
{
    renderer->backend->destroy_texture(renderer, texture);
}

/**
 * @brief Update a region of a texture with new pixel data.
 *
 * The rectangle must be fully within the bounds of the texture. The pixel data is expected to be tightly
 * packed, row-major, with a width of `INDUCT_RECT_WIDTH(rect)` pixels and a height of
 * `INDUCT_RECT_HEIGHT(rect)` rows.
 *
 * @param renderer The renderer instance.
 * @param texture The ID of the texture to update.
 * @param rect The rectangle within the texture to update.
 * @param pixels The raw pixel data.
 */
static inline void induct_renderer_update_texture(induct_renderer_t* renderer, induct_texture_t texture,
    induct_rect_t rect, const induct_pixel_t* pixels)
{
    renderer->backend->update_texture(renderer, texture, rect, pixels);
}

/**
 * @brief Read a region of a texture into pixel data.
 *
 * The rectangle must be fully within the bounds of the texture. The output is tightly packed, row-major, with a width
 * of `INDUCT_RECT_WIDTH(rect)` pixels and a height of `INDUCT_RECT_HEIGHT(rect)` rows.
 *
 * @param renderer The renderer instance.
 * @param texture The ID of the texture to read.
 * @param rect The rectangle within the texture to read.
 * @param pixels Output buffer receiving the pixels.
 */
static inline void induct_renderer_read_texture(induct_renderer_t* renderer, induct_texture_t texture,
    induct_rect_t rect, induct_pixel_t* pixels)
{
    renderer->backend->read_texture(renderer, texture, rect, pixels);
}

/**
 * @brief Push a render target onto the stack.
 *
 * @param renderer The renderer instance.
 * @param texture The ID of the texture to use as a render target.
 */
static inline void induct_renderer_push_target(induct_renderer_t* renderer, induct_texture_t texture)
{
    renderer->backend->push_target(renderer, texture);
    renderer->targetDepth++;
}

/**
 * @brief Pop a render target from the stack.
 *
 * @param renderer The renderer instance.
 */
static inline void induct_renderer_pop_target(induct_renderer_t* renderer)
{
    assert(renderer->targetDepth > 0);
    renderer->backend->pop_target(renderer);
    renderer->targetDepth--;
}

/**
 * @brief Push a clipping rectangle onto the stack.
 *
 * Future rendering calls will only ever modify the area within this and previously pushed rectangles, until
 * `pop_clip()` is called.
 *
 * @param renderer The renderer instance.
 * @param rect The clipping rectangle.
 */
static inline void induct_renderer_push_clip(induct_renderer_t* renderer, induct_rect_t rect)
{
    renderer->backend->push_clip(renderer, rect);
    renderer->clipDepth++;
}

/**
 * @brief Pop a clipping rectangle from the stack.
 *
 * @param renderer The renderer instance.
 */
static inline void induct_renderer_pop_clip(induct_renderer_t* renderer)
{
    assert(renderer->clipDepth > 0);
    renderer->backend->pop_clip(renderer);
    renderer->clipDepth--;
}

/**
 * @brief Push a blend mode onto the stack.
 *
 * @param renderer The renderer instance.
 * @param mode The blend mode to push.
 */
static inline void induct_renderer_push_blend_mode(induct_renderer_t* renderer, induct_blend_mode_t mode)
{
    renderer->backend->push_blend_mode(renderer, mode);
    renderer->blendDepth++;
}

/**
 * @brief Pop a blend mode from the stack.
 *
 * @param renderer The renderer instance.
 */
static inline void induct_renderer_pop_blend_mode(induct_renderer_t* renderer)
{
    assert(renderer->blendDepth > 0);
    renderer->backend->pop_blend_mode(renderer);
    renderer->blendDepth--;
}

/**
 * @brief Push a texture filter onto the stack.
 *
 * The filter controls how textures are sampled by `induct_renderer_draw_texture()`. When the stack is empty,
 * the default filter is `INDUCT_FILTER_LINEAR`.
 *
 * @param renderer The renderer instance.
 * @param filter The filter to push.
 */
static inline void induct_renderer_push_filter(induct_renderer_t* renderer, induct_filter_t filter)
{
    renderer->backend->push_filter(renderer, filter);
    renderer->filterDepth++;
}

/**
 * @brief Pop a texture filter from the stack.
 *
 * @param renderer The renderer instance.
 */
static inline void induct_renderer_pop_filter(induct_renderer_t* renderer)
{
    assert(renderer->filterDepth > 0);
    renderer->backend->pop_filter(renderer);
    renderer->filterDepth--;
}

/**
 * @brief Begin a new frame.
 *
 * @param renderer The renderer instance.
 */
static inline void induct_renderer_begin_frame(induct_renderer_t* renderer)
{
    renderer->backend->begin_frame(renderer);
}

/**
 * @brief End the current frame.
 *
 * @param renderer The renderer instance.
 */
static inline void induct_renderer_end_frame(induct_renderer_t* renderer)
{
    renderer->backend->end_frame(renderer);
}

/**
 * @brief Blit a texture to the window.
 *
 * @param renderer The renderer instance.
 * @param texture The ID of the texture to blit.
 * @param src The source rectangle within the texture.
 * @param dest The destination rectangle on the window.
 */
static inline void induct_renderer_blit_to_window(induct_renderer_t* renderer, induct_texture_t texture,
    induct_rect_t src, induct_rect_t dest)
{
    renderer->backend->blit_to_window(renderer, texture, src, dest);
}

/**
 * @brief Draw a rectangle with a specific color.
 *
 * @param renderer The renderer instance.
 * @param rect The rectangle to draw.
 * @param color The color to draw with.
 */
static inline void induct_renderer_draw_rect(induct_renderer_t* renderer, induct_rect_t rect, induct_pixel_t color)
{
    renderer->backend->draw_rect(renderer, rect, color);
}

/**
 * @brief Draw a rectangle border with a specific thickness and color.
 *
 * @param renderer The renderer instance.
 * @param rect The rectangle to outline.
 * @param thickness The thickness of the outline.
 * @param color The color to draw with.
 */
static inline void induct_renderer_draw_rect_border(induct_renderer_t* renderer, induct_rect_t rect, double thickness,
    induct_pixel_t color)
{
    renderer->backend->draw_rect_border(renderer, rect, thickness, color);
}

/**
 * @brief Draw a box with a background and rounded border.
 *
 * @param renderer The renderer instance.
 * @param rect The rectangle defining the box's outer bounds.
 * @param box The box properties.
 */
static inline void induct_renderer_draw_box(induct_renderer_t* renderer, induct_rect_t rect, const induct_box_t* box)
{
    renderer->backend->draw_box(renderer, rect, box);
}

/**
 * @brief Draw a line between two points.
 *
 * @param renderer The renderer instance.
 * @param x1 The x-coordinate of the start point.
 * @param y1 The y-coordinate of the start point.
 * @param x2 The x-coordinate of the end point.
 * @param y2 The y-coordinate of the end point.
 * @param thickness The thickness of the line.
 * @param color The color to draw with.
 */
static inline void induct_renderer_draw_line(induct_renderer_t* renderer, double x1, double y1, double x2, double y2,
    double thickness, induct_pixel_t color)
{
    renderer->backend->draw_line(renderer, x1, y1, x2, y2, thickness, color);
}

/**
 * @brief Draw a circle.
 *
 * @param renderer The renderer instance.
 * @param x The x-coordinate of the center.
 * @param y The y-coordinate of the center.
 * @param radius The radius of the circle.
 * @param color The color to draw with.
 */
static inline void induct_renderer_draw_circle(induct_renderer_t* renderer, double x, double y, double radius,
    induct_pixel_t color)
{
    renderer->backend->draw_circle(renderer, x, y, radius, color);
}

/**
 * @brief Draw a circular arc with rounded ends.
 *
 * Angles are in radians and increase clockwise on screen because the y-axis points downward. A sweep of
 * `2 * M_PI` draws a full ring.
 *
 * @param renderer The renderer instance.
 * @param x The x-coordinate of the center.
 * @param y The y-coordinate of the center.
 * @param radius The radius of the arc's centerline.
 * @param startAngle The angle at which the arc begins.
 * @param sweepAngle The angle covered by the arc.
 * @param thickness The full thickness of the stroke.
 * @param color The color to draw with.
 */
static inline void induct_renderer_draw_arc(induct_renderer_t* renderer, double x, double y, double radius,
    double startAngle, double sweepAngle, double thickness, induct_pixel_t color)
{
    renderer->backend->draw_arc(renderer, x, y, radius, startAngle, sweepAngle, thickness, color);
}

/**
 * @brief Draw a texture to a destination rectangle.
 *
 * The tint is applied such that each channel of the sampled texel is multiplied by the
 * corresponding channel of the tint, meaning `INDUCT_PIXEL_WHITE` leaves the texel unchanged.
 *
 * The current blend mode and filter will be applied.
 *
 * @param renderer The renderer instance.
 * @param dest The destination rectangle.
 * @param src The source rectangle within the texture.
 * @param texture The ID of the backend-specific texture.
 * @param tint The color to tint the texture with, if `INDUCT_PIXEL_WHITE` no tint is applied.
 */
static inline void induct_renderer_draw_texture(induct_renderer_t* renderer, induct_rect_t dest, induct_rect_t src,
    induct_texture_t texture, induct_pixel_t tint)
{
    renderer->backend->draw_texture(renderer, dest, src, texture, tint);
}

/** @} */