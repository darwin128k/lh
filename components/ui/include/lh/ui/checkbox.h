/**
 * @file checkbox.h
 * @brief An OS-free UI checkbox widget with optional label: ::lh_ui_checkbox_t.
 *
 * Non-owning checkbox combining a clickable indicator square, optional UTF-8
 * text label, hover and keyboard focus states, and a synchronous change
 * callback.
 */

#ifndef LH_UI_CHECKBOX_H
#define LH_UI_CHECKBOX_H

#include <lh/core/font.h>
#include <lh/ui/checkbox/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_checkbox */
typedef struct lh_ui_checkbox lh_ui_checkbox_t;

/** @brief Called when @p checkbox checked state changes. */
typedef lh_void
lh_ui_checkbox_change_fn(lh_ui_checkbox_t *checkbox, lh_bool_t checked, lh_ptr context);

/** @copybrief lh_ui_checkbox_change_fn */
typedef lh_ui_checkbox_change_fn *lh_ui_checkbox_change_fn_ptr;

/**
 * @struct lh_ui_checkbox
 * @brief OS-free checkbox widget with optional label.
 */
struct lh_ui_checkbox
{
    /** Members: ::lh_ui_checkbox_fields. */
    lh_ui_checkbox_fields(lh_math_rect_t, lh_bool_t, lh_font_t, lh_str_view_t, lh_u32_t,
                          lh_ui_checkbox_change_fn, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_checkbox_get_rect(const lh_ui_checkbox_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_checkbox_set_rect(lh_ui_checkbox_t *self, const lh_math_rect_t *rect);

/** @brief True when @p self is checked. */
lh_bool_t
lh_ui_checkbox_is_checked(const lh_ui_checkbox_t *self);

/** @brief Set checked state without firing the callback. */
lh_void
lh_ui_checkbox_set_checked(lh_ui_checkbox_t *self, lh_bool_t checked);

/** @brief True when pointer hovers @p self. */
lh_bool_t
lh_ui_checkbox_is_hovered(const lh_ui_checkbox_t *self);

/** @brief Set hover state of @p self. */
lh_void
lh_ui_checkbox_set_hovered(lh_ui_checkbox_t *self, lh_bool_t hovered);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_checkbox_is_active(const lh_ui_checkbox_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_checkbox_set_active(lh_ui_checkbox_t *self, lh_bool_t active);

/** @brief Set optional font and text label. */
lh_void
lh_ui_checkbox_set_label(lh_ui_checkbox_t *self, const lh_font_t *font, lh_str_view_t text);

/** @brief Set box, check mark, border, text, and focus colours. */
lh_void
lh_ui_checkbox_set_colors(lh_ui_checkbox_t *self, lh_u32_t box_color, lh_u32_t check_color,
                          lh_u32_t border_color, lh_u32_t text_color, lh_u32_t focus_color);

/** @brief Set change callback and its @p context. */
lh_void
lh_ui_checkbox_set_on_change(lh_ui_checkbox_t *self, lh_ui_checkbox_change_fn_ptr fn,
                             lh_ptr context);

/** @brief Initialize @p self at @p rect with @p checked state, @p font, and @p text. */
lh_void
lh_ui_checkbox_init(lh_ui_checkbox_t *self, const lh_math_rect_t *rect, lh_bool_t checked,
                    const lh_font_t *font, lh_str_view_t text);

/** @brief Paint checkbox square, check mark, focus border, and label into @p canvas. */
lh_void
lh_ui_checkbox_paint(const lh_ui_checkbox_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle pointer, click, and activate events; returns true if visual state changed. */
lh_bool_t
lh_ui_checkbox_try_handle(lh_ui_checkbox_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_checkbox_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_checkbox_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_CHECKBOX_H */
