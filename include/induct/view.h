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
 * The state itself is user-defined, but will always contain some Induct defined values whose keys always start with the "ui-" prefix, as such that prefix should be considered reserved.
 *
 * Included below is a list of all global UI state keys.
 *
 * ### ui-hover-id
 *
 * The ID of the widget currently under the mouse cursor.
 *
 * ### ui-focus-id
 *
 * The ID of the widget that currently has keyboard focus.
 *
 * ### ui-active-id
 *
 * The ID of the widget currently being interacted with (e.g., a button being held down).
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
 * - **Required:** Yes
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
 * - **Initial:** 0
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
 * ## background
 *
 * - **Value:** number
 * - **Units:** ARGB
 * - **Initial:** 0x00000000
 * - **Required:** No
 *
 * @{
 */

/**
 * @brief Call a view function and update the widget tree.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param callable Handle to the view function to call.
 * @param state Handle of the current application state to pass to the view function.
 * @param root Output pointer to the root of a widget tree, this tree will be updated to the new widget tree, can be `NULL`.
 */
void induct_view_call(reduct_t* reduct, reduct_handle_t callable, reduct_handle_t state, induct_widget_t** root);

/** @} */

#endif
