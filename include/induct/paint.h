#ifndef INDUCT_PAINT_H
#define INDUCT_PAINT_H 1

#include <induct/defs.h>
#include <induct/rect.h>

#include <stdbool.h>
#include <stdint.h>

/**
 * @file paint.h
 * @brief Custom widget painting
 * @defgroup paint Paint
 *
 * A painter can be assigned to widgets via the `paint` property which allow for arbitrary rendering by allowing a
 * native C function to be invoked during rendering.
 *
 * The native function is called with the value of the widgets `paint-args` property while rendering. Data such as the
 * current time or the context box can be retrieved via the current `induct_paint_t` paint context via
 * `induct_paint_current()`.
 *
 * @see `examples/spinner.rdt` and `examples/spinner.c` for an example implementation.
 *
 * @{
 */

struct induct_renderer;
struct induct_widget;

/**
 * @brief Paint context stucture.
 * @struct induct_paint_t
 *
 * Available through `induct_paint_current()` for the duration of a paint call, and `NULL` at any other point.
 */
typedef struct induct_paint
{
    struct induct_renderer* renderer; ///< The renderer of the frame being drawn.
    struct induct_widget* widget;     ///< The widget being painted.
    induct_rect_t rect;               ///< The content box of the widget, in window coordinates.
    uint64_t now;                     ///< The current monotonic time in nanoseconds.
    bool request;                     ///< Whether the painter requested another frame.
} induct_paint_t;

/**
 * @brief Get the paint call in progress.
 *
 * @return The paint context of the call in progress, or `NULL` when no painter is being invoked.
 */
const induct_paint_t* induct_paint_current(void);

/**
 * @brief Request that the tree be rendered again on the next frame.
 */
void induct_paint_request_frame(void);

/**
 * @brief Set a paint context as the current one.
 *
 * @param paint The context to set.
 * @return The previously published context, to be passed to `induct_paint_leave()`.
 */
induct_paint_t* induct_paint_enter(induct_paint_t* paint);

/**
 * @brief Restore the previous paint context from before a `induct_paint_enter()` call.
 *
 * @param previous The context returned by `induct_paint_enter()`.
 */
void induct_paint_leave(induct_paint_t* previous);

/** @} */

#endif // INDUCT_PAINT_H
