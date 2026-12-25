/**
 * @file slider.h
 * @brief An OS-free horizontal integer slider control: ::lh_ui_slider_t.
 *
 * Non-owning integer range slider supporting pointer dragging, click-to-seek,
 * and keyboard `navigate` stepping when focused. Uses integer-only arithmetic.
 */

#ifndef LH_UI_SLIDER_H
#define LH_UI_SLIDER_H

#include <lh/ui/slider/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_slider */
typedef struct lh_ui_slider lh_ui_slider_t;

/** @brief Called when @p slider value changes. */
typedef lh_void
lh_ui_slider_change_fn(lh_ui_slider_t *slider, lh_s32_t value, lh_ptr context);

/** @copybrief lh_ui_slider_change_fn */
typedef lh_ui_slider_change_fn *lh_ui_slider_change_fn_ptr;

/**
 * @struct lh_ui_slider
 * @brief OS-free horizontal integer slider widget.
 */
struct lh_ui_slider
{
    /** Members: ::lh_ui_slider_fields. */
    lh_ui_slider_fields(lh_math_rect_t, lh_s32_t, lh_bool_t, lh_u32_t, lh_ui_slider_change_fn,
                        lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_slider_get_rect(const lh_ui_slider_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_slider_set_rect(lh_ui_slider_t *self, const lh_math_rect_t *rect);

/** @brief Minimum value of the range. */
lh_s32_t
lh_ui_slider_get_min(const lh_ui_slider_t *self);

/** @brief Maximum value of the range. */
lh_s32_t
lh_ui_slider_get_max(const lh_ui_slider_t *self);

/** @brief Set `[min_value, max_value]` and clamp current value. */
lh_void
lh_ui_slider_set_range(lh_ui_slider_t *self, lh_s32_t min_value, lh_s32_t max_value);

/** @brief Current value in `[min_value, max_value]`. */
lh_s32_t
lh_ui_slider_get_value(const lh_ui_slider_t *self);

/** @brief Set current value clamped to `[min_value, max_value]` without firing callback. */
lh_void
lh_ui_slider_set_value(lh_ui_slider_t *self, lh_s32_t value);

/** @brief Step size for keyboard navigation (`>= 1`). */
lh_s32_t
lh_ui_slider_get_step(const lh_ui_slider_t *self);

/** @brief Set step size (`>= 1`). */
lh_void
lh_ui_slider_set_step(lh_ui_slider_t *self, lh_s32_t step);

/** @brief True while pointer drag is in progress. */
lh_bool_t
lh_ui_slider_is_dragging(const lh_ui_slider_t *self);

/** @brief Set pointer drag state. */
lh_void
lh_ui_slider_set_dragging(lh_ui_slider_t *self, lh_bool_t dragging);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_slider_is_active(const lh_ui_slider_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_slider_set_active(lh_ui_slider_t *self, lh_bool_t active);

/** @brief Track background colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_slider_get_track_color(const lh_ui_slider_t *self);

/** @brief Active filled portion colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_slider_get_fill_color(const lh_ui_slider_t *self);

/** @brief Thumb colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_slider_get_thumb_color(const lh_ui_slider_t *self);

/** @brief Focus border colour (`0xRRGGBBAA`). */
lh_u32_t
lh_ui_slider_get_focus_color(const lh_ui_slider_t *self);

/** @brief Set track, fill, and thumb colours. */
lh_void
lh_ui_slider_set_colors(lh_ui_slider_t *self, lh_u32_t track_color, lh_u32_t fill_color,
                        lh_u32_t thumb_color);

/** @brief Set keyboard focus border colour. */
lh_void
lh_ui_slider_set_focus_color(lh_ui_slider_t *self, lh_u32_t focus_color);

/** @brief Change callback of @p self, or ::lh_null. */
lh_ui_slider_change_fn_ptr
lh_ui_slider_get_on_change(const lh_ui_slider_t *self);

/** @brief User context passed to the change callback. */
lh_ptr
lh_ui_slider_get_change_context(const lh_ui_slider_t *self);

/** @brief Set change callback and its @p context. */
lh_void
lh_ui_slider_set_on_change(lh_ui_slider_t *self, lh_ui_slider_change_fn_ptr fn, lh_ptr context);

/** @brief Initialize @p self at @p rect with `[min_value, max_value]` and @p value. */
lh_void
lh_ui_slider_init(lh_ui_slider_t *self, const lh_math_rect_t *rect, lh_s32_t min_value,
                  lh_s32_t max_value, lh_s32_t value);

/** @brief Paint track, fill, thumb, and focus border into @p canvas. */
lh_void
lh_ui_slider_paint(const lh_ui_slider_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle pointer drag and keyboard navigation; returns true if visual state changed. */
lh_bool_t
lh_ui_slider_try_handle(lh_ui_slider_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_slider_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_slider_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_SLIDER_H */
