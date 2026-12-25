/**
 * @file dropdown.h
 * @brief An OS-free dropdown selector widget: ::lh_ui_dropdown_t.
 *
 * Non-owning selector over caller-owned ::lh_str_view_t options. Displays the
 * current option inside its header rectangle and opens an option popup list
 * directly below when clicked or activated.
 */

#ifndef LH_UI_DROPDOWN_H
#define LH_UI_DROPDOWN_H

#include <lh/core/font.h>
#include <lh/ui/dropdown/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_dropdown */
typedef struct lh_ui_dropdown lh_ui_dropdown_t;

/** @brief Called when @p dropdown selected index changes. */
typedef lh_void
lh_ui_dropdown_change_fn(lh_ui_dropdown_t *dropdown, lh_usize_t index, lh_ptr context);

/** @copybrief lh_ui_dropdown_change_fn */
typedef lh_ui_dropdown_change_fn *lh_ui_dropdown_change_fn_ptr;

/**
 * @struct lh_ui_dropdown
 * @brief Non-owning dropdown selector widget.
 */
struct lh_ui_dropdown
{
    /** Members: ::lh_ui_dropdown_fields. */
    lh_ui_dropdown_fields(lh_math_rect_t, lh_str_view_t, lh_usize_t, lh_sindex_t, lh_math_scalar_t,
                          lh_bool_t, lh_font_t, lh_u32_t, lh_ui_dropdown_change_fn, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Header placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_dropdown_get_rect(const lh_ui_dropdown_t *self);

/** @brief Store header placement rectangle of @p self. */
lh_void
lh_ui_dropdown_set_rect(lh_ui_dropdown_t *self, const lh_math_rect_t *rect);

/** @brief Number of options. */
lh_usize_t
lh_ui_dropdown_get_count(const lh_ui_dropdown_t *self);

/** @brief Selected option index, or `-1` when empty. */
lh_sindex_t
lh_ui_dropdown_get_selected(const lh_ui_dropdown_t *self);

/** @brief Set selected option index clamped to `[0, count)` without firing callback. */
lh_void
lh_ui_dropdown_set_selected(lh_ui_dropdown_t *self, lh_sindex_t index);

/** @brief True when the option popup is open. */
lh_bool_t
lh_ui_dropdown_is_open(const lh_ui_dropdown_t *self);

/** @brief Open or close the option popup. */
lh_void
lh_ui_dropdown_set_open(lh_ui_dropdown_t *self, lh_bool_t open);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_dropdown_is_active(const lh_ui_dropdown_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_dropdown_set_active(lh_ui_dropdown_t *self, lh_bool_t active);

/** @brief Set popup row height in pixels. */
lh_void
lh_ui_dropdown_set_row_height(lh_ui_dropdown_t *self, lh_math_scalar_t row_height);

/** @brief Set header, popup, hover, selected, border, text, and focus colours. */
lh_void
lh_ui_dropdown_set_colors(lh_ui_dropdown_t *self, lh_u32_t bg_color, lh_u32_t popup_color,
                          lh_u32_t hover_color, lh_u32_t selected_color, lh_u32_t border_color,
                          lh_u32_t text_color, lh_u32_t focus_color);

/** @brief Set selection change callback and its @p context. */
lh_void
lh_ui_dropdown_set_on_change(lh_ui_dropdown_t *self, lh_ui_dropdown_change_fn_ptr fn,
                             lh_ptr context);

/** @brief Initialize @p self at @p rect over @p count @p items with optional @p font. */
lh_void
lh_ui_dropdown_init(lh_ui_dropdown_t *self, const lh_math_rect_t *rect, const lh_str_view_t *items,
                    lh_usize_t count, const lh_font_t *font);

/** @brief Paint dropdown header and open popup list (if open) into @p canvas. */
lh_void
lh_ui_dropdown_paint(const lh_ui_dropdown_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle toggle click, popup selection, hover, activate, and navigate. */
lh_bool_t
lh_ui_dropdown_try_handle(lh_ui_dropdown_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_dropdown_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_dropdown_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_DROPDOWN_H */
