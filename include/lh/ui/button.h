/**
 * @file button.h
 * @brief An OS-free UI button: ::lh_ui_button_t.
 *
 * The button owns its rectangle, its visual state (idle / hover / pressed),
 * its colours and its activate callback. It consumes semantic input events
 * (::lh_input_event_t) and paints one rectangle to a ::lh_draw_canvas_t. It
 * knows nothing about windows, OS handles, threads, time or how pixels reach
 * a screen.
 *
 * Input follows the recognizer's split (lh/core/input/recognizer.h); the
 * button does not re-recognize gestures:
 *
 * - pointer move / enter / leave and down / up only move the visual state
 *   (hover, pressed). A `pointer_cancel` returns the button to idle.
 * - ::lh_input_kind_click — the recognizer's gesture, with its `count` —
 *   activates the button when the click is inside the rectangle.
 * - ::lh_input_kind_activate activates the button when the focus owner has
 *   made it active (::lh_ui_button_set_active). Which widget is active is a
 *   scene-level decision; the button keeps only the answer it is given.
 * - ::lh_input_kind_navigate and everything else is not the button's: moving
 *   the focus is the scene's.
 *
 * When ::lh_ui_button_try_handle returns true the button's look may have
 * changed; the damaged area is then the button's rectangle
 * (::lh_ui_button_get_rect) — a button draws nowhere else.
 *
 * The activate callback runs inside ::lh_ui_button_try_handle, on the
 * caller's thread, before it returns. A null callback (the default) makes
 * activation a no-op; the visual state still changes.
 */

#ifndef LH_UI_BUTTON_H
#define LH_UI_BUTTON_H

#include <lh/ui/button/fields.h>
#include <lh/ui/button/state.h>
#include <lh/ui/widget/ops.h>

/** @copybrief lh_ui_button */
typedef struct lh_ui_button lh_ui_button_t;

/**
 * @brief The button's activation.
 *
 * @param button  The button that was activated.
 * @param count   The click number of the activation (::lh_input_kind_click,
 *                `1`, `2` …; `1` for an ::lh_input_kind_activate).
 * @param context The context given with the callback
 *                (::lh_ui_button_set_activate).
 */
typedef lh_void
lh_ui_button_activate_fn(lh_ui_button_t *button, lh_u32_t count, lh_ptr context);

/** @copybrief lh_ui_button_activate_fn */
typedef lh_ui_button_activate_fn *lh_ui_button_activate_fn_ptr;

struct lh_ui_button
{
    /** Members: ::lh_ui_button_fields. */
    lh_ui_button_fields(lh_math_rect_t, lh_ui_button_state_t, lh_u32_t, lh_u16_t, lh_bool_t,
                        lh_ui_button_activate_fn, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

const lh_math_rect_t *
lh_ui_button_get_rect(const lh_ui_button_t *self);

lh_ui_button_state_t
lh_ui_button_get_state(const lh_ui_button_t *self);

lh_bool_t
lh_ui_button_is_active(const lh_ui_button_t *self);

lh_u32_t
lh_ui_button_get_color(const lh_ui_button_t *self, lh_ui_button_state_t state);

/** @brief The colour used for the active focus frame. */
lh_u32_t
lh_ui_button_get_focus_color(const lh_ui_button_t *self);

/** @brief Corner radius in pixels (`0` for sharp rectangle). */
lh_u16_t
lh_ui_button_get_corner_radius(const lh_ui_button_t *self);

lh_void
lh_ui_button_set_rect(lh_ui_button_t *self, const lh_math_rect_t *rect);

lh_void
lh_ui_button_set_state(lh_ui_button_t *self, lh_ui_button_state_t state);

lh_void
lh_ui_button_set_active(lh_ui_button_t *self, lh_bool_t active);

lh_void
lh_ui_button_set_colors(lh_ui_button_t *self, lh_u32_t idle_color, lh_u32_t hover_color,
                        lh_u32_t pressed_color);

/** @brief Set the colour used for the active focus frame. */
lh_void
lh_ui_button_set_focus_color(lh_ui_button_t *self, lh_u32_t color);

/** @brief Set corner radius in pixels (`0` for sharp rectangle, `> 0` uses `fill_round`). */
lh_void
lh_ui_button_set_corner_radius(lh_ui_button_t *self, lh_u16_t radius);

/**
 * @brief Store the activation callback and its context (both may be null).
 */
lh_void
lh_ui_button_set_activate(lh_ui_button_t *self, lh_ui_button_activate_fn_ptr fn, lh_ptr context);

lh_void
lh_ui_button_init(lh_ui_button_t *self, const lh_math_rect_t *rect, lh_u32_t idle_color,
                  lh_u32_t hover_color, lh_u32_t pressed_color);

/**
 * @brief Apply one semantic input event.
 *
 * @return ::lh_bool_true when the button's look may have changed; the damaged
 *         area is then the button's rectangle.
 */
lh_bool_t
lh_ui_button_try_handle(lh_ui_button_t *self, const lh_input_event_t *event);

/**
 * @brief Paint the current visual state, with a focus frame when active.
 */
lh_void
lh_ui_button_paint(const lh_ui_button_t *self, lh_draw_canvas_t *canvas);

/** @brief Shared widget contract table for ::lh_ui_button_t instances. */
const lh_ui_widget_ops_t *
lh_ui_button_get_widget_ops(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_BUTTON_H */
