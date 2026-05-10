#include "error.h"
#ifndef INDUCT_RENDERER_H
#define INDUCT_RENDERER_H 1

#include "pixel.h"
#include "rect.h"
#include "region.h"
#include "platform.h"

#include <stdint.h>
#include <reduct/reduct.h>

struct induct_renderer_backend;

/**
 * @file renderer.h
 * @brief Renderer Abstraction
 * @defgroup renderer Renderer
 * 
 * The Renderer Abstraction allows wrappers to be implemented by various backends, allowing them to be switched between at runtime.
 * 
 * @{
 */

/**
 * @brief Texture structure.
 * 
 * A unique ID representing a renderer defined texture.
 */
typedef uint32_t induct_texture_t;

/**
 * @brief Blend mode enumeration.
 * @enum induct_blend_mode_t
 */
typedef enum 
{
    INDUCT_BLEND_NONE, 
    INDUCT_BLEND_ALPHA,
    INDUCT_BLEND_MULTIPLY,
    INDUCT_BLEND_ADDITIVE,
} induct_blend_mode_t;

/**
 * @brief Renderer instance structure.
 * @struct induct_renderer_t
 */
typedef struct induct_renderer
{
    struct induct_renderer_backend* backend; ///< Associated backend.
    induct_window_t* window; ///< Associated window.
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
     * @param backend The backend to use for the instance.
     * @param window The window to associate with the renderer.
     * @param out Output pointer where a pointer to the created renderer will be stored.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*create_instance)(struct induct_renderer_backend* backend, induct_window_t* window, struct induct_renderer** out, induct_error_t* error);
    /**
     * @brief Destroy a renderer instance.
     * 
     * @param renderer The renderer instance.
     */
    void (*destroy_instance)(struct induct_renderer* renderer);
    /**
     * @brief Get the current size of the render target.
     * 
     * @param renderer The renderer instance.
     * @param width Pointer to store the current width.
     * @param height Pointer to store the current height.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*get_size)(struct induct_renderer* renderer, int32_t* width, int32_t* height, induct_error_t* error);
    /**
     * @brief Create a texture from raw pixel data.
     * 
     * @param renderer The renderer instance.
     * @param width The width of the texture.
     * @param height The height of the texture.
     * @param pixels The raw pixel data.
     * @param out Output pointer where the ID of the created texture will be stored.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*create_texture)(struct induct_renderer* renderer, uint32_t width, uint32_t height, const induct_pixel_t* pixels, induct_texture_t* out, induct_error_t* error);
    /**
     * @brief Destroy a texture.
     * 
     * @param renderer The renderer instance.
     * @param texture The ID of the texture to destroy.
     */
    void (*destroy_texture)(struct induct_renderer* renderer, induct_texture_t texture);
    /**
     * @brief Update a texture with new pixel data.
     * 
     * @param renderer The renderer instance.
     * @param texture The ID of the texture to update.
     * @param rect The area within the texture to update.
     * @param pixels The raw pixel data for the update area.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*update_texture)(struct induct_renderer* renderer, induct_texture_t texture, induct_rect_t rect, const induct_pixel_t* pixels, induct_error_t* error);
    /**
     * @brief Push a render target onto the stack.
     * 
     * @param renderer The renderer instance.
     * @param texture The ID of the texture to use as a render target.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*push_target)(struct induct_renderer* renderer, induct_texture_t texture, induct_error_t* error);
    /**
     * @brief Pop a render target from the stack.
     * 
     * @param renderer The renderer instance.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*pop_target)(struct induct_renderer* renderer, induct_error_t* error);
    /**
     * @brief Push a clipping rectangle onto the stack.
     * 
     * Future rendering calls will only ever modify the area within this and previously pushed rectangles, until `pop_clip()` is called.
     * 
     * @param renderer The renderer instance.
     * @param rect The clipping rectangle.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*push_clip)(struct induct_renderer* renderer, induct_rect_t rect, induct_error_t* error);
    /**
     * @brief Pop a clipping rectangle from the stack.
     * 
     * @param renderer The renderer instance.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*pop_clip)(struct induct_renderer* renderer, induct_error_t* error);
    /**
     * @brief Push a blend mode onto the stack.
     * 
     * @param renderer The renderer instance.
     * @param mode The blend mode to push.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*push_blend_mode)(struct induct_renderer* renderer, induct_blend_mode_t mode, induct_error_t* error);
    /**
     * @brief Pop a blend mode from the stack.
     * 
     * @param renderer The renderer instance.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*pop_blend_mode)(struct induct_renderer* renderer, induct_error_t* error);
    /**
     * @brief Begin a new frame.
     * 
     * @param renderer The renderer instance.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*begin_frame)(struct induct_renderer* renderer, induct_error_t* error);
    /**
     * @brief End the current frame and present it.
     * 
     * @param renderer The renderer instance.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*end_frame)(struct induct_renderer* renderer, induct_error_t* error);
    /**
     * @brief Clear a region with a specific color.
     *
     * @param renderer The renderer instance.
     * @param region The region to clear.
     * @param color The color to clear with.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*clear)(struct induct_renderer* renderer, const induct_region_t* region, induct_pixel_t color, induct_error_t* error);
    /**
     * @brief Draw a rectangle with a specific color.
     *
     * @param renderer The renderer instance.
     * @param rect The rectangle to draw.
     * @param color The color to draw with.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_rect)(struct induct_renderer* renderer, induct_rect_t rect, induct_pixel_t color, induct_error_t* error);
    /**
     * @brief Draw a rectangle outline with a specific thickness and color.
     *
     * @param renderer The renderer instance.
     * @param rect The rectangle to outline.
     * @param thickness The thickness of the outline.
     * @param color The color to draw with.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_rect_outline)(struct induct_renderer* renderer, induct_rect_t rect, uint32_t thickness, induct_pixel_t color, induct_error_t* error);
    /**
     * @brief Draw a rectangle with rounded corners.
     *
     * @param renderer The renderer instance.
     * @param rect The rectangle to draw.
     * @param radius The radius of the corners.
     * @param color The color to draw with.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_smooth_rect)(struct induct_renderer* renderer, induct_rect_t rect, uint32_t radius, induct_pixel_t color, induct_error_t* error);
    /**
     * @brief Draw a rectangle outline with rounded corners.
     *
     * @param renderer The renderer instance.
     * @param rect The rectangle to outline.
     * @param radius The radius of the corners.
     * @param thickness The thickness of the outline.
     * @param color The color to draw with.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_smooth_rect_outline)(struct induct_renderer* renderer, induct_rect_t rect, uint32_t radius, uint32_t thickness, induct_pixel_t color, induct_error_t* error);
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
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_line)(struct induct_renderer* renderer, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t thickness, induct_pixel_t color, induct_error_t* error);
    /**
     * @brief Draw a circle.
     *
     * @param renderer The renderer instance.
     * @param x The x-coordinate of the center.
     * @param y The y-coordinate of the center.
     * @param radius The radius of the circle.
     * @param color The color to draw with.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_circle)(struct induct_renderer* renderer, int32_t x, int32_t y, uint32_t radius, induct_pixel_t color, induct_error_t* error);
    /**
     * @brief Draw a circle outline.
     *
     * @param renderer The renderer instance.
     * @param x The x-coordinate of the center.
     * @param y The y-coordinate of the center.
     * @param radius The radius of the circle.
     * @param thickness The thickness of the outline.
     * @param color The color to draw with.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_circle_outline)(struct induct_renderer* renderer, int32_t x, int32_t y, uint32_t radius, uint32_t thickness, induct_pixel_t color, induct_error_t* error);
    /**
     * @brief Draw a texture to a destination rectangle.
     *
     * @param renderer The renderer instance.
     * @param dst The destination rectangle.
     * @param src The source rectangle within the texture.
     * @param texture The ID of the backend-specific texture.
     * @param tint The color to tint the texture with, if `INDUCT_PIXEL_WHITE` no tint is applied.
     * @param error Output pointer to store errors.
     * @return On success, `true`. On failure, `false` and an error is stored in `error`.
     */
    induct_success_t (*draw_texture)(struct induct_renderer* renderer, induct_rect_t dst, induct_rect_t src, induct_texture_t texture, induct_pixel_t tint, induct_error_t* error);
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
 * @param name The name of the backend to use.
 * @param window The window to associate with the renderer.
 * @param out Output pointer where a pointer to the created renderer will be stored.
 * @param error Output pointer to store errors.
 * @return On success, `true`. On failure, `false` and an error is stored in `error`.
 */
induct_success_t induct_renderer_new(const char* name, induct_window_t* window, induct_renderer_t** out, induct_error_t* error);

/**
 * @brief Deallocate and deinitialize a renderer instance.
 * 
 * @param renderer The renderer instance to free.
 */
void induct_renderer_free(induct_renderer_t* renderer);

/** @} */

#endif