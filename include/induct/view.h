#pragma once

#include <reduct/reduct.h>

#include <induct/widget.h>

#include <float.h>
#include <stdbool.h>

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
 * ## UI Event State
 *
 * When an event handler is invoked, it receives the application state with the global UI state and the included event
 * only keys.
 *
 * ### ui-button
 *
 * The one-based index of the button that triggered the event, present on `on-press`, `on-release`,
 * `on-click`, `on-drag` and pointer-triggered `on-activate` payloads.
 *
 * ### ui-click-count
 *
 * The number of consecutive clicks in a sequence, present on `on-press`, `on-click` and pointer-triggered
 * `on-activate` payloads. A double click reports `2`, a triple click `3`, and so on.
 *
 * ### ui-key / ui-modifiers
 *
 * Present on `on-key-down` and `on-key-up` payloads. `ui-key` is a platform-independent
 * @ref induct_key_t USB HID keyboard usage value and `ui-modifiers` is a bitmask of
 * @ref induct_window_modifiers_t values held during the event.
 *
 * ### ui-text
 *
 * The UTF-8 string committed by a text input event, present on `on-text-input` payloads. It may
 * contain one or more Unicode code points and is distinct from key events.
 *
 * ---
 *
 * ## Event Handlers
 *
 * Event handlers are properties whose value is a callable taking the current state, with the global
 * UI state and UI event state injected, and returning the new application state.
 *
 * Handlers are resolved by walking from the event target widget towards the root and dispatching to
 * the nearest self-or-ancestor with the relevant handler, such that an activation on the label of a
 * button invokes the `on-activate` or `on-click` of the button. Dispatch stops at the first handler found.
 *
 * Included below is a list of all event handler properties.
 *
 * ### on-activate
 *
 * Invoked either when the primary button is released over the same widget, or a descendant of the widget, that the
 * press occurred on, or when Enter is pressed or Space is released on a focused widget or one of its ancestors. If both
 * `on-activate` and `on-click` are present, pointer clicks invoke `on-activate` and not `on-click`. Pointer-triggered
 * activation receives the click payload while keyboard-triggered activation receives an empty payload. Focused widgets
 * with `on-key-down` or `on-key-up` handlers manage their own keyboard behavior and do not receive generic keyboard
 * activation.
 *
 * ### on-submit
 *
 * Invoked when Enter is pressed on a focused widget or one of its ancestors. If both `on-submit` and `on-activate` are
 * present, Enter invokes `on-submit` while Space still invokes `on-activate`.
 *
 * Receives an empty payload. Focused widgets with `on-key-down` or `on-key-up` handlers manage their own keyboard
 * behavior and do not receive generic submission.
 *
 * ### on-click
 *
 * Invoked when the primary button is released over the same widget, or a descendant of the widget,
 * that the press occurred on. Moving the pointer off of the widget between press and release
 * cancels the click. This is a pointer event meaning that keyboard activation does not invoke it, use
 * `on-activate` for activation from both pointer and keyboard input.
 *
 * ### on-press / on-release
 *
 * Invoked when any button is pressed over, or released over, the widget or one of its descendants.
 *
 * ### on-drag
 *
 * Invoked on pointer motion while the widget, or one of its descendants, is active, i.e. while a
 * button that was pressed on the widget is held.
 *
 * ### on-enter / on-leave
 *
 * Invoked when the hovered widget changes. `on-leave` is invoked on the previously hovered chain
 * before `on-enter` is invoked on the newly hovered chain.
 *
 * ### on-focus / on-blur
 *
 * Invoked when the focused widget changes. `on-blur` is invoked on the previously focused chain
 * before `on-focus` is invoked on the newly focused chain.
 *
 * ### on-text-input
 *
 * Invoked when committed UTF-8 text input arrives for the focused widget.
 * Receives `ui-text`, a UTF-8 string containing the committed text. Text input is separate from key
 * events: character insertion should be handled here, while commands such as Enter, Backspace and
 * shortcuts are handled through `on-key-down` / `on-key-up`.
 *
 * ### on-key-down / on-key-up
 *
 * Invoked when a key is pressed or released on the focused widget or one of its ancestors.
 * Receives `ui-key`, the @ref induct_key_t USB HID keyboard usage identifier for the key, and
 * `ui-modifiers`, the modifier bitmask active during the event.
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
 * - **Value:** string
 * - **Initial:** None
 * - **Required:** No
 *
 * ### children
 *
 * A list of child widgets that are contained within this widget.
 *
 * - **Value:** list
 * - **Initial:** `none`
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
 * - **Value:** string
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
 * ## font
 *
 * Path to the font text is drawn with, overriding the default font of the renderer.
 *
 * - **Value:** string
 * - **Initial:** None, the default font of the renderer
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
 * ## font-weight
 *
 * The weight of the text.
 *
 * - **Value:** number
 * - **Values:** 100 to 900
 * - **Initial:** 0, inherit the default font weight of the renderer
 * - **Required:** No
 *
 * ## image
 *
 * Path to an image drawn in the content box, behind any text.
 *
 * - **Value:** string
 * - **Initial:** None
 * - **Required:** No
 *
 * ## image-fit
 *
 * How the image is fitted into the content box. `fill` stretches the image, `contain` scales it down to fit while
 * preserving its aspect ratio, `cover` scales it up to cover the box and crops the overflow, and `none` draws it at
 * its natural size, centered.
 *
 * - **Value:** string
 * - **Values:** `fill`, `contain`, `cover`, `none`
 * - **Initial:** `fill`
 * - **Required:** No
 *
 * ## image-tint
 *
 * Color the image is multiplied by.
 *
 * - **Value:** number
 * - **Units:** ARGB
 * - **Initial:** 0xFFFFFFFF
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
 * - **Value:** string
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
 * ## paint
 *
 * - **Value:** native
 * - **Initial:** none
 * - **Required:** No
 *
 * A native Reduct function invoked while the widget is rendered, for content that properties cannot express, such as
 * procedurally drawn icons, indicators and diagrams.
 *
 * @see [paint.h](@ref paint)
 *
 * ## paint-args
 *
 * - **Value:** any
 * - **Initial:** `none`
 * - **Required:** No
 *
 * The argument the painter is called with. Changing it repaints the widget.
 *
 * ## overflow
 *
 * - **Value:** string
 * - **Values:** `visible`, `hidden`
 * - **Initial:** `visible`
 * - **Required:** No
 *
 * @{
 */

/**
 * @brief Call a view function and update the widget tree.
 *
 * @note Errors thrown by the view, and errors raised while applying the model it returned, are caught and printed
 * rather than propagated.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param callable Handle to the view function to call.
 * @param state Handle of the current application state to pass to the view function.
 * @param now The current monotonic time in nanoseconds, used to start transitions on changed properties.
 * @param root Output pointer to the root of a widget tree, this tree will be updated to the new widget tree, can be
 * `NULL`.
 * @return `true` if the view returned and the tree was updated, `false` if the view failed and the frame should be
 * skipped.
 */
bool induct_view_call(reduct_t* reduct, reduct_handle_t callable, reduct_handle_t state, uint64_t now,
    induct_widget_t** root);

/**
 * @brief Update the UI state of the widget tree from user input.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param root The root widget of the tree, or `NULL`.
 * @param input Pointer to an `induct_window_input_t` describing the current input.
 */
void induct_view_input(reduct_t* reduct, induct_widget_t* root, const induct_window_input_t* input);

/**
 * @brief Resolve the cursor for the hovered widget.
 *
 * Walks from the widget under the pointer to the root, returning the first cursor that is not
 * `INDUCT_CURSOR_INHERIT`.
 *
 * @param root The root widget.
 * @return The cursor request for the window.
 */
induct_cursor_t induct_view_cursor(induct_widget_t* root);

/**
 * @brief Refresh the condition chains of the widget tree.
 *
 * Clears all hover, active and focus conditions and re-applies them from the current context. Called
 * automatically by `induct_view_input()` and `induct_view_dispatch()`.
 *
 * @param root The root widget of the tree, or `NULL`.
 */
void induct_view_conditions_update(induct_widget_t* root);

/**
 * @brief Build the global UI state association list of the widget tree.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param root The root widget of the tree, or `NULL`, which produces `none`.
 * @return Handle to the association list of `ui-*` keys.
 */
reduct_handle_t induct_view_ui_state(reduct_t* reduct, induct_widget_t* root);

/**
 * @brief Dispatch the events of the last poll to the event handlers of the widget tree.
 *
 * @param reduct Pointer to the Reduct structure.
 * @param root The root widget of the tree, or `NULL`, which leaves the state untouched.
 * @param events Array of events collected by the last call to `induct_window_poll_events()`.
 * @param count The number of events in `events`.
 * @param state Handle of the current application state.
 * @param now The current monotonic time in nanoseconds, used for multi-click detection.
 * @return The new application state.
 */
reduct_handle_t induct_view_dispatch(reduct_t* reduct, induct_widget_t* root, const induct_window_event_t* events,
    size_t count, reduct_handle_t state, uint64_t now);

/** @} */
