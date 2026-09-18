#ifndef INDUCT_WINDOW_H
#define INDUCT_WINDOW_H 1

#include <reduct/reduct.h>

#include <induct/pixel.h>
#include <induct/rect.h>

#include <stdbool.h>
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
 * @brief Snapshot of the current input state.
 * @struct induct_window_input_t
 */
typedef struct induct_window_input
{
    double mouseX;
    double mouseY;
    bool mousePressed;
    bool mouseInside;
} induct_window_input_t;

/**
 * @brief Allocate and initialize a new window.
 *
 * @warning The window will not be collected by the garbage collector and must be manually freed.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param title The title of the window.
 * @param width The initial width of the window.
 * @param height The initial height of the window.
 * @return Pointer to the created window.
 */
induct_window_t* induct_window_new(reduct_t* reduct, const char* title, int32_t width, int32_t height);

/**
 * @brief Deallocate and deinitialize a window.
 *
 * @param window The window to free.
 */
void induct_window_free(induct_window_t* window);

/**
 * @brief Check if the window should close.
 *
 * @param window The window instance.
 * @return `true` if the window should close, `false` otherwise.
 */
bool induct_window_should_close(induct_window_t* window);

/**
 * @brief Set the window to close.
 *
 * @param window The window instance.
 */
void induct_window_close(induct_window_t* window);

/**
 * @brief Get the currently cached size of the window.
 *
 * @param window The window instance.
 * @param width Pointer to store the width.
 * @param height Pointer to store the height.
 */
void induct_window_get_size(induct_window_t* window, int32_t* width, int32_t* height);

/**
 * @brief Get the reduct structure associated with the window.
 *
 * @param window The window instance.
 * @return Pointer to the associated reduct instance.
 */
reduct_t* induct_window_get_reduct(induct_window_t* window);

/**
 * @brief Blit pixel data directly to the window's surface.
 *
 * @param window The window instance.
 * @param pixels The raw pixel data to blit.
 * @param src The source rectangle within the pixel data.
 * @param dest The destination rectangle on the window.
 */
void induct_window_blit(induct_window_t* window, induct_pixel_t* pixels, induct_rect_t src, induct_rect_t dest);

/**
 * @brief Poll for window events.
 *
 * @param window The window instance.
 * @param timeout The maximum time to wait for events in nanoseconds.
 */
void induct_window_poll_events(induct_window_t* window, uint64_t timeout);

/**
 * @brief Get the current input state of the window.
 *
 * @param window The window instance.
 * @param input Pointer to an `induct_window_input_t` structure to fill.
 */
void induct_window_get_input(induct_window_t* window, induct_window_input_t* input);

#define INDUCT_NSEC_PER_SEC 1000000000ULL ///< Number of nanoseconds per second.

/**
 * @brief Get the current monotonic wall time.
 *
 * @param window The window instance, not used but some platforms might want it.
 * @return The current monotonic time in nanoseconds.
 */
uint64_t induct_window_now(induct_window_t* window);

/** @} */

#endif