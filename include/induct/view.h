#ifndef INDUCT_VIEW_H
#define INDUCT_VIEW_H 1

#include <reduct/reduct.h>

#include <induct/widget.h>

#include <float.h>

/**
 * @file view.h
 * @brief View Function
 * @defgroup View View
 *
 * The widget tree, or "model" is a hierarchical structure of widgets produced by the applications "view" function.
 *
 * The view is expected to be pure, meaning it ought to return the same model for the same provided state.
 *
 * For example:
 *
 * ```lisp
 * (def view (lambda (state) (list
 *     ("id"   "my-widget")
 *     ("background" (if (some-condition? state) 0xFFFF0000 0xFF0000FF))
 * )))
 * ```
 *
 * Event handlers within the model take in the current state and return the new state.
 *
 * ---
 *
 * ## UI State
 *
 * The state itself is user-defined, but will always contain some Induct defined values whose keys always start with the
 * "ui-" prefix, as such that prefix should be considered reserved.
 *
 * Included below is a list of all global UI state keys.
 *
 * ### ui-hover-id
 *
 * The ID of the widget currently under the mouse cursor, or false if the pointer is over no widget.
 * A hovered widget without an ID resolves to the nearest self-or-ancestor with an ID, such that
 * hovering the label of a button reports the button.
 *
 * ### ui-focus-id
 *
 * The ID of the widget that currently has keyboard focus, or false if no widget has focus. Focus is
 * acquired by clicking a widget, or one of its descendants, whose nearest self-or-ancestor is
 * `focusable`.
 *
 * ### ui-active-id
 *
 * The ID of the widget currently being interacted with (e.g., a button being held down), or false if
 * no widget is active. The active widget persists from press until release, even if the pointer moves
 * off of it.
 *
 * ### ui-mouse-x
 *
 * The current X coordinate of the mouse relative to the window.
 *
 * ### ui-mouse-y
 *
 * The current Y coordinate of the mouse relative to the window.
 *
 * ### ui-mouse-pressed
 *
 * A boolean indicating if the primary mouse button is currently pressed.
 *
 * ---
 *
 * ## Properties
 *
 * Included below is a list of all widget properties.
 *
 * ### id
 *
 * A unique identifier for the widget.
 *
 * - **Value:** atom
 * - **Initial:** None
 * - **Required:** No
 *
 * ### children
 *
 * A list of child widgets that are contained within this widget.
 *
 * - **Value:** list
 * - **Initial:** nil
 * - **Required:** No
 *
 * ### min-width/height
 *
 * The minimum width and height of the widget.
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### max-width/height
 *
 * The maximum width and height of the widget.
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** DBL_MAX
 * - **Required:** No
 *
 * ### width
 *
 * The range of allowed widths of the widget.
 *
 * - **Value:** number number
 * - **Units:** Logical pixels
 * - **Initial:** 0 DBL_MAX
 * - **Required:** No
 *
 * ### height
 *
 * The range of allowed heights of the widget.
 *
 * - **Value:** number number
 * - **Units:** Logical pixels
 * - **Initial:** 0 DBL_MAX
 * - **Required:** No
 *
 * ### align-content
 *
 * Alignment properties for flexbox layout.
 *
 * - **Value:** "flex-start" | "flex-end" | "center" | "baseline" | "space-between" | "space-around" | "stretch"
 * - **Initial:** "stretch"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#align-content-property](W3 CSS Flexbox 1 Align Content Property)
 *
 * ### align-self
 *
 * Alignment properties for flexbox layout.
 *
 * - **Value:** "flex-start" | "flex-end" | "center" | "baseline" | "stretch"
 * - **Initial:** "stretch"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#align-self-property](W3 CSS Flexbox 1 Align Self Property)
 *
 * ### flex-basis
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** Auto
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-basis-property](W3 CSS Flexbox 1 Flex Basis Property)
 *
 * ### flex-direction
 *
 * - **Value:** "row" | "row-reverse" | "column" | "column-reverse"
 * - **Initial:** "row"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-direction-property](W3 CSS Flexbox 1 Flex Direction Property)
 *
 * ### flex-grow
 *
 * - **Value:** number
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-grow-property](W3 CSS Flexbox 1 Flex Grow Property)
 *
 * ### flex-shrink
 *
 * - **Value:** number
 * - **Initial:** 1
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-shrink-property](W3 CSS Flexbox 1 Flex Shrink Property)
 *
 * ### flex-wrap
 *
 * - **Value:** "nowrap" | "wrap" | "wrap-reverse"
 * - **Initial:** "nowrap"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-wrap-property](W3 CSS Flexbox 1 Flex Wrap Property)
 *
 * ### flex
 *
 * - **Value:** number number number
 * - **Units:** Logical pixels (flex-grow flex-shrink flex-basis)
 * - **Initial:** 0 1 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#flex-property](W3 CSS Flexbox 1 Flex Property)
 *
 * ### gap
 *
 * - **Value:** number number
 * - **Units:** Logical pixels (horizontal vertical)
 * - **Initial:** 0 0
 * - **Required:** No
 *
 * ### row-gap
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### column-gap
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### justify-content
 *
 * - **Value:** "flex-start" | "flex-end" | "center" | "space-between" | "space-around"
 * - **Initial:** "flex-start"
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-flexbox-1/#justify-content-property](W3 CSS Flexbox 1 Justify Content Property)
 *
 * ### margin
 *
 * - **Value:** number number number number
 * - **Units:** Logical pixels (left top right bottom)
 * - **Initial:** 0 0 0 0
 * - **Required:** No
 *
 * ### margin-left/top/right/bottom
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-box-3/#margin-physical](W3 CSS Box 3 Margin Physical)
 *
 * ### padding
 *
 * - **Value:** number number number number
 * - **Units:** Logical pixels (left top right bottom)
 * - **Initial:** 0 0 0 0
 * - **Required:** No
 *
 * ### padding-left/top/right/bottom
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-box-3/#padding-physical](W3 CSS Box 3 Padding Physical)
 *
 * ### border-color
 *
 * - **Value:** number
 * - **Units:** ARGB
 * - **Initial:** 0x00000000
 * - **Required:** No
 *
 * ### border-color-left/top/right/bottom
 *
 * - Value: number
 * - Units: ARGB
 * - Initial: 0x00000000
 * - Required: No
 *
 * @see [https://www.w3.org/TR/css-backgrounds-3/#propdef-border-color](W3 CSS Backgrounds 3 Border Color)
 *
 * ### border-radius
 *
 * - **Value:** number number number number
 * - **Units:** Logical pixels (topLeft topRight bottomRight bottomLeft)
 * - **Initial:** 0 0 0 0
 * - **Required:** No
 *
 * ### border-radius-top-left/top-right/bottom-right/bottom-left
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-backgrounds-3/#propdef-border-radius](W3 CSS Backgrounds 3 Border Radius)
 *
 * ### border-width
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * ### border-width-left/top/right/bottom
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 0
 * - **Required:** No
 *
 * @see [https://www.w3.org/TR/css-backgrounds-3/#propdef-border-width](W3 CSS Backgrounds 3 Border Width)
 *
 * ## content
 *
 * Text content of the widget.
 *
 * - **Value:** atom
 * - **Initial:** None
 * - **Required:** No
 *
 * ## color
 *
 * The color text is drawn with.
 *
 * - **Value:** number
 * - **Units:** ARGB
 * - **Initial:** 0xFFFFFFFF
 * - **Required:** No
 *
 * ## font-size
 *
 * The size text is drawn with.
 *
 * - **Value:** number
 * - **Units:** Logical pixels
 * - **Initial:** 16.0
 * - **Required:** No
 *
 * ## background
 *
 * - **Value:** number
 * - **Units:** ARGB
 * - **Initial:** 0x00000000
 * - **Required:** No
 *
 * ## transition
 *
 * - **Value:** number
 * - **Units:** Milliseconds
 * - **Initial:** 0
 * - **Required:** No
 *
 * Duration of the transition applied when the properties of the widget change. When zero, changed
 * properties apply immediately. When positive, all changed properties transition from their current
 * effective values to the new ones over this duration, following `transition-easing`. Properties that
 * cannot be interpolated, such as enums and integers, are applied immediately.
 *
 * @see [https://www.w3.org/TR/css-transitions-1/#transition-duration-property](W3 CSS Transitions 1)
 *
 * ## transition-easing
 *
 * - **Value:** atom
 * - **Values:** `linear`, `ease-in`, `ease-out`, `ease-in-out`
 * - **Initial:** `ease-in-out` when `transition` is positive, `linear` otherwise
 * - **Required:** No
 *
 * Easing curve applied to the transition. Following a cubic bezier from (0, 0) to (1, 1).
 *
 * @see [https://www.w3.org/TR/css-easing-1/](W3 CSS Easing 1)
 *
 * ## focusable
 *
 * - **Value:** bool
 * - **Initial:** `false`
 * - **Required:** No
 *
 * Whether the widget may receive keyboard focus. Clicking a widget, or one of its descendants,
 * focuses the nearest self-or-ancestor with a `focusable` value of `true`.
 *
 * @{
 */

/**
 * @brief Call a view function and update the widget tree.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param callable Handle to the view function to call.
 * @param state Handle of the current application state to pass to the view function.
 * @param now The current monotonic time in nanoseconds, used to start transitions on changed properties.
 * @param root Output pointer to the root of a widget tree, this tree will be updated to the new widget tree, can be
 * `NULL`.
 */
void induct_view_call(reduct_t* reduct, reduct_handle_t callable, reduct_handle_t state, uint64_t now,
    induct_widget_t** root);

/**
 * @brief Update the UI state of the widget tree from user input.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param root The root widget of the tree, or `NULL`.
 * @param input Pointer to an `induct_view_input_t` describing the current input.
 */
void induct_view_input(reduct_t* reduct, induct_widget_t* root, const induct_window_input_t* input);

/** @} */

#endif
