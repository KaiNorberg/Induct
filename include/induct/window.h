#ifndef INDUCT_WINDOW_H
#define INDUCT_WINDOW_H 1

#include <induct/error.h>
#include <induct/pixel.h>
#include <induct/rect.h>

#include <stdint.h>

#ifdef _WIN32
#error "Windows not supported"
#elif defined(__linux__)
#define INDUCT_PLATFORM_LINUX 1
#elif defined(__APPLE__)
#error "Apple not supported"
#else
#error "Unsupported platform"
#endif

/**
 * @file window.h
 * @brief Window Abstraction
 * @defgroup Window Platform
 *
 * @todo Implement Windows and macOS support.
 *
 * @{
 */

/**
 * @brief Hidden window structure.
 * @struct induct_window_t
 */
typedef struct induct_window induct_window_t;

/**
 * @brief Allocate and initialize a new window.
 *
 * @param title The title of the window.
 * @param width The initial width of the window.
 * @param height The initial height of the window.
 * @param out Output pointer where a pointer to the created window will be stored.
 * @param error Output pointer to store errors.
 * @return On success, `true`. On failure, `false` and an error is stored in `error`.
 */
induct_success_t induct_window_new(const char* title, int32_t width, int32_t height, induct_window_t** out,
    induct_error_t* error);

/**
 * @brief Deallocate and deinitialize a window.
 *
 * @param window The window to free.
 */
void induct_window_free(induct_window_t* window);

/**
 * @brief Get the current size of the window.
 *
 * @param window The window instance.
 * @param width Pointer to store the width.
 * @param height Pointer to store the height.
 * @param error Output pointer to store errors.
 * @return On success, `true`. On failure, `false` and an error is stored in `error`.
 */
induct_success_t induct_window_get_size(induct_window_t* window, int32_t* width, int32_t* height,
    induct_error_t* error);

/**
 * @brief Blit pixel data directly to the window's surface.
 *
 * @param window The window instance.
 * @param pixels The raw pixel data to blit.
 * @param src The source rectangle within the pixel data.
 * @param dest The destination rectangle on the window.
 * @param error Output pointer to store errors.
 * @return On success, `true`. On failure, `false` and an error is stored in `error`.
 */
induct_success_t induct_window_blit(induct_window_t* window, induct_pixel_t* pixels, induct_rect_t src,
    induct_rect_t dest, induct_error_t* error);

/**
 * @brief Run the window's event loop.
 *
 * @param window The window instance.
 * @param error Output pointer to store errors.
 * @return On success, `true`. On failure, `false` and an error is stored in `error`.
 */
induct_success_t induct_window_run(induct_window_t* window, induct_error_t* error);

/** @} */

#endif