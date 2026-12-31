/**
 * @file spinbox.h
 * @brief An OS-free integer spinbox widget: ::lh_ui_spinbox_t.
 *
 * Combines `-` / `+` step buttons, an optional ::lh_font_t numeric readout,
 * keyboard `navigate` stepping when focused, and a synchronous change
 * callback.
 */

#ifndef LH_UI_SPINBOX_H
#define LH_UI_SPINBOX_H

#include <lh/core/font.h>
#include <lh/ui/spinbox/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_spinbox */
typedef struct lh_ui_spinbox lh_ui_spinbox_t;

/** @brief Called when @p spinbox value changes. */
typedef lh_void
lh_ui_spinbox_change_fn(lh_ui_spinbox_t *spinbox, lh_s32_t value, lh_ptr context);

/** @copybrief lh_ui_spinbox_change_fn */
typedef lh_ui_spinbox_change_fn *lh_ui_spinbox_change_fn_ptr;

/**
 * @struct lh_ui_spinbox
 * @brief OS-free integer `- [value] +` spinbox widget.
 */
struct lh_ui_spinbox
{
    /** Members: ::lh_ui_spinbox_fields. */
    lh_ui_spinbox_fields(lh_math_rect_t, lh_s32_t, lh_font_t, lh_bool_t, lh_u32_t,
                         lh_ui_spinbox_change_fn, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_spinbox_get_rect(const lh_ui_spinbox_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_spinbox_set_rect(lh_ui_spinbox_t *self, const lh_math_rect_t *rect);

/** @brief Minimum value. */
lh_s32_t
lh_ui_spinbox_get_min(const lh_ui_spinbox_t *self);

/** @brief Maximum value. */
lh_s32_t
lh_ui_spinbox_get_max(const lh_ui_spinbox_t *self);

/** @brief Set `[min_value, max_value]` and clamp current value. */
lh_void
lh_ui_spinbox_set_range(lh_ui_spinbox_t *self, lh_s32_t min_value, lh_s32_t max_value);

/** @brief Current value clamped to `[min_value, max_value]`. */
lh_s32_t
lh_ui_spinbox_get_value(const lh_ui_spinbox_t *self);

/** @brief Set current value clamped to `[min_value, max_value]` without firing callback. */
lh_void
lh_ui_spinbox_set_value(lh_ui_spinbox_t *self, lh_s32_t value);

/** @brief Step size (`>= 1`). */
lh_s32_t
lh_ui_spinbox_get_step(const lh_ui_spinbox_t *self);

/** @brief Set step size (`>= 1`). */
lh_void
lh_ui_spinbox_set_step(lh_ui_spinbox_t *self, lh_s32_t step);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_spinbox_is_active(const lh_ui_spinbox_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_spinbox_set_active(lh_ui_spinbox_t *self, lh_bool_t active);

/** @brief Set background, button, border, text, and focus colours. */
lh_void
lh_ui_spinbox_set_colors(lh_ui_spinbox_t *self, lh_u32_t bg_color, lh_u32_t btn_color,
                         lh_u32_t border_color, lh_u32_t text_color, lh_u32_t focus_color);

/** @brief Set change callback and its @p context. */
lh_void
lh_ui_spinbox_set_on_change(lh_ui_spinbox_t *self, lh_ui_spinbox_change_fn_ptr fn, lh_ptr context);

/** @brief Initialize @p self at @p rect with `[min_value, max_value]`, @p value, and @p font. */
lh_void
lh_ui_spinbox_init(lh_ui_spinbox_t *self, const lh_math_rect_t *rect, lh_s32_t min_value,
                   lh_s32_t max_value, lh_s32_t value, const lh_font_t *font);

/** @brief Paint `-` button, value text, `+` button, and border into @p canvas. */
lh_void
lh_ui_spinbox_paint(const lh_ui_spinbox_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle `-`/`+` clicks and keyboard navigation. */
lh_bool_t
lh_ui_spinbox_try_handle(lh_ui_spinbox_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_spinbox_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_spinbox_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_SPINBOX_H */
