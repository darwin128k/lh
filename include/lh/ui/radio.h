/**
 * @file radio.h
 * @brief An OS-free UI radio button group: ::lh_ui_radio_t.
 *
 * Non-owning single-choice selector over caller-owned @p items. Supports
 * pointer click selection, keyboard `navigate` stepping when focused, rounded
 * radio indicators, optional ::lh_font_t labels, and a synchronous change
 * callback.
 */

#ifndef LH_UI_RADIO_H
#define LH_UI_RADIO_H

#include <lh/core/font.h>
#include <lh/ui/radio/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_radio */
typedef struct lh_ui_radio lh_ui_radio_t;

/** @brief Called when @p radio selection changes. */
typedef lh_void
lh_ui_radio_change_fn(lh_ui_radio_t *radio, lh_usize_t index, lh_ptr context);

/** @copybrief lh_ui_radio_change_fn */
typedef lh_ui_radio_change_fn *lh_ui_radio_change_fn_ptr;

/**
 * @struct lh_ui_radio
 * @brief Non-owning 1-of-N radio button group widget.
 */
struct lh_ui_radio
{
    /** Members: ::lh_ui_radio_fields. */
    lh_ui_radio_fields(lh_math_rect_t, lh_str_view_t, lh_usize_t, lh_sindex_t, lh_math_scalar_t,
                       lh_font_t, lh_bool_t, lh_u32_t, lh_ui_radio_change_fn, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_radio_get_rect(const lh_ui_radio_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_radio_set_rect(lh_ui_radio_t *self, const lh_math_rect_t *rect);

/** @brief Number of options in @p self. */
lh_usize_t
lh_ui_radio_get_count(const lh_ui_radio_t *self);

/** @brief Currently selected option index, or `-1` when none/empty. */
lh_sindex_t
lh_ui_radio_get_selected(const lh_ui_radio_t *self);

/** @brief Set selected option index clamped to `[0, count)` without firing callback. */
lh_void
lh_ui_radio_set_selected(lh_ui_radio_t *self, lh_sindex_t index);

/** @brief Height of one option row in pixels. */
lh_math_scalar_t
lh_ui_radio_get_row_height(const lh_ui_radio_t *self);

/** @brief Font used for option labels, or ::lh_null. */
const lh_font_t *
lh_ui_radio_get_font(const lh_ui_radio_t *self);

/** @brief Set font used for option labels. */
lh_void
lh_ui_radio_set_font(lh_ui_radio_t *self, const lh_font_t *font);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_radio_is_active(const lh_ui_radio_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_radio_set_active(lh_ui_radio_t *self, lh_bool_t active);

/** @brief Set outer circle, inner dot, text, and focus border colours. */
lh_void
lh_ui_radio_set_colors(lh_ui_radio_t *self, lh_u32_t circle_color, lh_u32_t dot_color,
                       lh_u32_t text_color, lh_u32_t focus_color);

/** @brief Set selection change callback and its @p context. */
lh_void
lh_ui_radio_set_on_change(lh_ui_radio_t *self, lh_ui_radio_change_fn_ptr fn, lh_ptr context);

/**
 * @brief Initialize @p self at @p rect over @p count @p items with @p row_height.
 */
lh_void
lh_ui_radio_init(lh_ui_radio_t *self, const lh_math_rect_t *rect, const lh_str_view_t *items,
                 lh_usize_t count, lh_math_scalar_t row_height, const lh_font_t *font);

/** @brief Measure desired size within @p available (`rect.w`, `count * row_height`). */
lh_void
lh_ui_radio_measure(const lh_ui_radio_t *self, const lh_math_size_t *available,
                    lh_math_size_t *out_desired);

/** @brief Paint radio options into @p canvas. */
lh_void
lh_ui_radio_paint(const lh_ui_radio_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle click selection and keyboard navigation. */
lh_bool_t
lh_ui_radio_try_handle(lh_ui_radio_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_radio_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_radio_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_RADIO_H */
