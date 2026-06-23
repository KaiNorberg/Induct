#ifndef INDUCT_RENDERER_H
#define INDUCT_RENDERER_H 1

#include <induct/pixel.h>
#include <induct/rect.h>
#include <induct/region.h>
#include <induct/window.h>

#include <reduct/reduct.h>
#include <stdint.h>

struct induct_renderer_backend;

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
    INDUCT_BLEND_NONE,
    INDUCT_BLEND_ALPHA,
} induct_blend_mode_t;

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
 * @brief Renderer instance structure.
 * @struct induct_renderer_t
 */
typedef struct induct_renderer
{
    struct induct_renderer_backend* backend; ///< Associated backend.
} induct_renderer_t;

/**
 * @brief Renderer backend structure.
 * @struct induct_renderer_backend_t
 *
 * This structure defines the interface for a specific renderer backend.
 */
typedef struct induct_renderer_backend
{
    const char* name; ///< Name of the renderer.
    /**
     * @brief Create a new renderer instance.
     *
     * @param window The window associated with the renderer instance.
     * @param backend The backend to use for the instance.
     * @return Pointer to the created renderer instance.
     */
    struct induct_renderer* (*create_instance)(induct_window_t* window, struct induct_renderer_backend* backend);
    /**
     * @brief Destroy a renderer instance.
     *
     * @param renderer The renderer instance.
     */
    void (*destroy_instance)(struct induct_renderer* renderer);
    /**
     * @brief Create a texture from raw pixel data.
     *
     * @param renderer The renderer instance.
     * @param width The width of the texture.
     * @param height The height of the texture.
     * @param pixels The raw pixel data, can be `NULL`.
     * @return The ID of the created texture.
     */
    induct_texture_t (*create_texture)(struct induct_renderer* renderer, uint32_t width, uint32_t height,
        const induct_pixel_t* pixels);
    /**
     * @brief Destroy a texture.
     *
     * @param renderer The renderer instance.
     * @param texture The ID of the texture to destroy.
     */
    void (*destroy_texture)(struct induct_renderer* renderer, induct_texture_t texture);
    /**
     * @brief Push a render target onto the stack.
     *
     * @param renderer The renderer instance.
     * @param texture The ID of the texture to use as a render target.
     */
    void (*push_target)(struct induct_renderer* renderer, induct_texture_t texture);
    /**
     * @brief Pop a render target from the stack.
     *
     * @param renderer The renderer instance.
     */
    void (*pop_target)(struct induct_renderer* renderer);
    /**
     * @brief Push a clipping rectangle onto the stack.
     *
     * Future rendering calls will only ever modify the area within this and previously pushed rectangles, until
     * `pop_clip()` is called.
     *
     * @param renderer The renderer instance.
     * @param rect The clipping rectangle.
     */
    void (*push_clip)(struct induct_renderer* renderer, induct_rect_t rect);
    /**
     * @brief Pop a clipping rectangle from the stack.
     *
     * @param renderer The renderer instance.
     */
    void (*pop_clip)(struct induct_renderer* renderer);
    /**
     * @brief Push a blend mode onto the stack.
     *
     * @param renderer The renderer instance.
     * @param mode The blend mode to push.
     */
    void (*push_blend_mode)(struct induct_renderer* renderer, induct_blend_mode_t mode);
    /**
     * @brief Pop a blend mode from the stack.
     *
     * @param renderer The renderer instance.
     */
    void (*pop_blend_mode)(struct induct_renderer* renderer);
    /**
     * @brief Begin a new frame.
     *
     * @param renderer The renderer instance.
     */
    void (*begin_frame)(struct induct_renderer* renderer);
    /**
     * @brief End the current frame.
     *
     * @param renderer The renderer instance.
     */
    void (*end_frame)(struct induct_renderer* renderer);
    /**
     * @brief Blit a texture to the window.
     *
     * @param renderer The renderer instance.
     * @param texture The ID of the texture to blit.
     * @param src The source rectangle within the texture.
     * @param dest The destination rectangle on the window.
     */
    void (*blit_to_window)(struct induct_renderer* renderer, induct_texture_t texture, induct_rect_t src,
        induct_rect_t dest);
    /**
     * @brief Draw a rectangle with a specific color.
     *
     * @param renderer The renderer instance.
     * @param rect The rectangle to draw.
     * @param color The color to draw with.
     */
    void (*draw_rect)(struct induct_renderer* renderer, induct_rect_t rect, induct_pixel_t color);
    /**
     * @brief Draw a rectangle border with a specific thickness and color.
     *
     * @param renderer The renderer instance.
     * @param rect The rectangle to outline.
     * @param thickness The thickness of the outline.
     * @param color The color to draw with.
     */
    void (*draw_rect_border)(struct induct_renderer* renderer, induct_rect_t rect, double thickness,
        induct_pixel_t color);
    /**
     * @brief Draw a box with a background and rounded border.
     *
     * @param renderer The renderer instance.
     * @param rect The rectangle defining the box's outer bounds.
     * @param box The box properties.
     */
    void (*draw_box)(struct induct_renderer* renderer, induct_rect_t rect, const induct_box_t* box);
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
    void (*draw_line)(struct induct_renderer* renderer, double x1, double y1, double x2, double y2, double thickness,
        induct_pixel_t color);
    /**
     * @brief Draw a circle.
     *
     * @param renderer The renderer instance.
     * @param x The x-coordinate of the center.
     * @param y The y-coordinate of the center.
     * @param radius The radius of the circle.
     * @param color The color to draw with.
     */
    void (*draw_circle)(struct induct_renderer* renderer, double x, double y, double radius, induct_pixel_t color);
    /**
     * @brief Draw a circle border.
     *
     * @param renderer The renderer instance.
     * @param x The x-coordinate of the center.
     * @param y The y-coordinate of the center.
     * @param radius The radius of the circle.
     * @param thickness The thickness of the border.
     * @param color The color to draw with.
     */
    void (*draw_circle_border)(struct induct_renderer* renderer, double x, double y, double radius, double thickness,
        induct_pixel_t color);
    /**
     * @brief Draw a texture to a destination rectangle.
     *
     * @param renderer The renderer instance.
     * @param dest The destination rectangle.
     * @param src The source rectangle within the texture.
     * @param texture The ID of the backend-specific texture.
     * @param tint The color to tint the texture with, if `INDUCT_PIXEL_WHITE` no tint is applied.
     */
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

static inline induct_texture_t induct_renderer_create_texture(induct_renderer_t* renderer, uint32_t width,
    uint32_t height, const induct_pixel_t* pixels)
{
    return renderer->backend->create_texture(renderer, width, height, pixels);
}

static inline void induct_renderer_destroy_texture(induct_renderer_t* renderer, induct_texture_t texture)
{
    renderer->backend->destroy_texture(renderer, texture);
}

static inline void induct_renderer_push_target(induct_renderer_t* renderer, induct_texture_t texture)
{
    return renderer->backend->push_target(renderer, texture);
}

static inline void induct_renderer_pop_target(induct_renderer_t* renderer)
{
    renderer->backend->pop_target(renderer);
}

static inline void induct_renderer_push_clip(induct_renderer_t* renderer, induct_rect_t rect)
{
    return renderer->backend->push_clip(renderer, rect);
}

static inline void induct_renderer_pop_clip(induct_renderer_t* renderer)
{
    renderer->backend->pop_clip(renderer);
}

static inline void induct_renderer_push_blend_mode(induct_renderer_t* renderer, induct_blend_mode_t mode)
{
    return renderer->backend->push_blend_mode(renderer, mode);
}

static inline void induct_renderer_pop_blend_mode(induct_renderer_t* renderer)
{
    renderer->backend->pop_blend_mode(renderer);
}

static inline void induct_renderer_begin_frame(induct_renderer_t* renderer)
{
    return renderer->backend->begin_frame(renderer);
}

static inline void induct_renderer_end_frame(induct_renderer_t* renderer)
{
    return renderer->backend->end_frame(renderer);
}

static inline void induct_renderer_blit_to_window(induct_renderer_t* renderer, induct_texture_t texture,
    induct_rect_t src, induct_rect_t dest)
{
    return renderer->backend->blit_to_window(renderer, texture, src, dest);
}

static inline void induct_renderer_draw_rect(induct_renderer_t* renderer, induct_rect_t rect, induct_pixel_t color)
{
    return renderer->backend->draw_rect(renderer, rect, color);
}

static inline void induct_renderer_draw_rect_border(induct_renderer_t* renderer, induct_rect_t rect, double thickness,
    induct_pixel_t color)
{
    return renderer->backend->draw_rect_border(renderer, rect, thickness, color);
}

static inline void induct_renderer_draw_box(induct_renderer_t* renderer, induct_rect_t rect, const induct_box_t* box)
{
    return renderer->backend->draw_box(renderer, rect, box);
}

static inline void induct_renderer_draw_line(induct_renderer_t* renderer, double x1, double y1, double x2, double y2,
    double thickness, induct_pixel_t color)
{
    return renderer->backend->draw_line(renderer, x1, y1, x2, y2, thickness, color);
}

static inline void induct_renderer_draw_circle(induct_renderer_t* renderer, double x, double y, double radius,
    induct_pixel_t color)
{
    return renderer->backend->draw_circle(renderer, x, y, radius, color);
}

static inline void induct_renderer_draw_circle_border(induct_renderer_t* renderer, double x, double y, double radius,
    double thickness, induct_pixel_t color)
{
    return renderer->backend->draw_circle_border(renderer, x, y, radius, thickness, color);
}

static inline void induct_renderer_draw_texture(induct_renderer_t* renderer, induct_rect_t dest, induct_rect_t src,
    induct_texture_t texture, induct_pixel_t tint)
{
    return renderer->backend->draw_texture(renderer, dest, src, texture, tint);
}

/** @} */

#endif