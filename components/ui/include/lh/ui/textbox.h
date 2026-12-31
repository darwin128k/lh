/**
 * @file textbox.h
 * @brief An OS-free single-line text input widget: ::lh_ui_textbox_t.
 *
 * Edits a caller-owned character buffer with zero dynamic allocation,
 * supports cursor movement (`left`, `right`, `home`, `end`), `backspace`,
 * `delete`, `enter` submit, and text insertion, and paints via ::lh_ui_label_t
 * clipped to the inner padding rectangle.
 */

#ifndef LH_UI_TEXTBOX_H
#define LH_UI_TEXTBOX_H

#include <lh/core/font.h>
#include <lh/ui/textbox/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_textbox */
typedef struct lh_ui_textbox lh_ui_textbox_t;

/** @brief Called when the text content of @p textbox changes. */
typedef lh_void
lh_ui_textbox_change_fn(lh_ui_textbox_t *textbox, lh_str_view_t text, lh_ptr context);

/** @copybrief lh_ui_textbox_change_fn */
typedef lh_ui_textbox_change_fn *lh_ui_textbox_change_fn_ptr;

/** @brief Called when `enter` is pressed while @p textbox is active. */
typedef lh_void
lh_ui_textbox_submit_fn(lh_ui_textbox_t *textbox, lh_str_view_t text, lh_ptr context);

/** @copybrief lh_ui_textbox_submit_fn */
typedef lh_ui_textbox_submit_fn *lh_ui_textbox_submit_fn_ptr;

/**
 * @struct lh_ui_textbox
 * @brief OS-free single-line text input box over a caller-owned buffer.
 */
struct lh_ui_textbox
{
    /** Members: ::lh_ui_textbox_fields. */
    lh_ui_textbox_fields(lh_math_rect_t, lh_char_t, lh_usize_t, lh_font_t, lh_bool_t, lh_u32_t,
                         lh_math_scalar_t, lh_ui_textbox_change_fn, lh_ui_textbox_submit_fn,
                         lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_textbox_get_rect(const lh_ui_textbox_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_textbox_set_rect(lh_ui_textbox_t *self, const lh_math_rect_t *rect);

/** @brief Caller-owned text buffer. */
lh_char_t *
lh_ui_textbox_get_buffer(const lh_ui_textbox_t *self);

/** @brief Usable byte capacity of the buffer (excluding optional NUL). */
lh_usize_t
lh_ui_textbox_get_capacity(const lh_ui_textbox_t *self);

/** @brief Current text length in bytes. */
lh_usize_t
lh_ui_textbox_get_length(const lh_ui_textbox_t *self);

/** @brief Current cursor byte offset in `[0, length]`. */
lh_usize_t
lh_ui_textbox_get_cursor(const lh_ui_textbox_t *self);

/** @brief Set cursor byte offset clamped to `[0, length]`. */
lh_void
lh_ui_textbox_set_cursor(lh_ui_textbox_t *self, lh_usize_t cursor);

/** @brief View of the current text in @p self. */
lh_str_view_t
lh_ui_textbox_get_text(const lh_ui_textbox_t *self);

/** @brief Font used to paint and measure text, or ::lh_null. */
const lh_font_t *
lh_ui_textbox_get_font(const lh_ui_textbox_t *self);

/** @brief Set the font used to paint and measure text. */
lh_void
lh_ui_textbox_set_font(lh_ui_textbox_t *self, const lh_font_t *font);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_textbox_is_active(const lh_ui_textbox_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_textbox_set_active(lh_ui_textbox_t *self, lh_bool_t active);

/** @brief Inner padding in pixels. */
lh_math_scalar_t
lh_ui_textbox_get_padding(const lh_ui_textbox_t *self);

/** @brief Set inner padding in pixels. */
lh_void
lh_ui_textbox_set_padding(lh_ui_textbox_t *self, lh_math_scalar_t padding);

/** @brief Horizontal scroll offset in pixels. */
lh_math_scalar_t
lh_ui_textbox_get_scroll_x(const lh_ui_textbox_t *self);

/** @brief Set background, border, focus, text, and cursor colours. */
lh_void
lh_ui_textbox_set_colors(lh_ui_textbox_t *self, lh_u32_t bg_color, lh_u32_t border_color,
                         lh_u32_t focus_color, lh_u32_t text_color, lh_u32_t cursor_color);

/** @brief Set the change callback and its @p context. */
lh_void
lh_ui_textbox_set_on_change(lh_ui_textbox_t *self, lh_ui_textbox_change_fn_ptr fn, lh_ptr context);

/** @brief Set the submit (`enter`) callback and its @p context. */
lh_void
lh_ui_textbox_set_on_submit(lh_ui_textbox_t *self, lh_ui_textbox_submit_fn_ptr fn, lh_ptr context);

/**
 * @brief Initialize @p self at @p rect over caller-owned @p buffer of @p capacity
 *        usable bytes, with @p initial_length bytes already in @p buffer.
 */
lh_void
lh_ui_textbox_init(lh_ui_textbox_t *self, const lh_math_rect_t *rect, lh_char_t *buffer,
                   lh_usize_t capacity, lh_usize_t initial_length, const lh_font_t *font);

/** @brief Paint background, border, clipped text, and active cursor into @p canvas. */
lh_void
lh_ui_textbox_paint(const lh_ui_textbox_t *self, lh_draw_canvas_t *canvas);

/** @brief Handle pointer focus and keyboard/text editing events. */
lh_bool_t
lh_ui_textbox_try_handle(lh_ui_textbox_t *self, const lh_input_event_t *event);

/** @brief Component contract table for binding ::lh_ui_textbox_t as ::lh_ui_widget_t. */
const lh_ui_widget_api_t *
lh_ui_textbox_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_TEXTBOX_H */
