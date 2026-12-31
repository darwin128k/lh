/**
 * @file textarea.h
 * @brief An OS-free multi-line text editor widget: ::lh_ui_textarea_t.
 *
 * Edits a caller-owned UTF-8 character buffer with zero dynamic allocation,
 * supports word-wrapping (::lh_font_wrap_next), click & drag selection
 * (::lh_font_hit_test), vertical scrolling, keyboard navigation (`left`,
 * `right`, `up`, `down`, `home`, `end` with optional `Shift` selection),
 * `enter`/`tab`/`backspace`/`delete`, and optional clipboard integration
 * (::lh_os_clipboard_t) for `copy` / `cut` / `paste`.
 */

#ifndef LH_UI_TEXTAREA_H
#define LH_UI_TEXTAREA_H

#include <lh/core/font.h>
#include <lh/os/clipboard.h>
#include <lh/ui/textarea/fields.h>
#include <lh/ui/widget/api.h>

/** @copybrief lh_ui_textarea */
typedef struct lh_ui_textarea lh_ui_textarea_t;

/** @brief Called when the text content of @p textarea changes. */
typedef lh_void
lh_ui_textarea_change_fn(lh_ui_textarea_t *textarea, lh_str_view_t text, lh_ptr context);

/** @copybrief lh_ui_textarea_change_fn */
typedef lh_ui_textarea_change_fn *lh_ui_textarea_change_fn_ptr;

/**
 * @struct lh_ui_textarea
 * @brief OS-free multi-line text editor over a caller-owned buffer.
 */
struct lh_ui_textarea
{
    /** Members: ::lh_ui_textarea_fields. */
    lh_ui_textarea_fields(lh_math_rect_t, lh_char_t, lh_usize_t, lh_font_t, lh_os_clipboard_t,
                          lh_bool_t, lh_u32_t, lh_math_scalar_t, lh_ui_textarea_change_fn, lh_ptr);
};

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Placement rectangle of @p self. */
const lh_math_rect_t *
lh_ui_textarea_get_rect(const lh_ui_textarea_t *self);

/** @brief Store placement rectangle of @p self. */
lh_void
lh_ui_textarea_set_rect(lh_ui_textarea_t *self, const lh_math_rect_t *rect);

/** @brief Caller-owned text buffer. */
lh_char_t *
lh_ui_textarea_get_buffer(const lh_ui_textarea_t *self);

/** @brief Usable byte capacity of the buffer. */
lh_usize_t
lh_ui_textarea_get_capacity(const lh_ui_textarea_t *self);

/** @brief Current text length in bytes. */
lh_usize_t
lh_ui_textarea_get_length(const lh_ui_textarea_t *self);

/** @brief Current cursor byte offset in `[0, length]`. */
lh_usize_t
lh_ui_textarea_get_cursor(const lh_ui_textarea_t *self);

/** @brief Set cursor byte offset clamped to `[0, length]` and collapse selection. */
lh_void
lh_ui_textarea_set_cursor(lh_ui_textarea_t *self, lh_usize_t cursor);

/** @brief Selection anchor byte offset in `[0, length]`. */
lh_usize_t
lh_ui_textarea_get_selection_anchor(const lh_ui_textarea_t *self);

/** @brief Set explicit selection range `[anchor, cursor]` clamped to `[0, length]`. */
lh_void
lh_ui_textarea_set_selection(lh_ui_textarea_t *self, lh_usize_t anchor, lh_usize_t cursor);

/** @brief True when a non-empty selection exists (`selection_anchor != cursor`). */
lh_bool_t
lh_ui_textarea_has_selection(const lh_ui_textarea_t *self);

/** @brief Return selected text view, or empty view when nothing is selected. */
lh_str_view_t
lh_ui_textarea_get_selected_text(const lh_ui_textarea_t *self);

/** @brief View of the full current text in @p self. */
lh_str_view_t
lh_ui_textarea_get_text(const lh_ui_textarea_t *self);

/** @brief Font used to paint, wrap, and hit-test text, or ::lh_null. */
const lh_font_t *
lh_ui_textarea_get_font(const lh_ui_textarea_t *self);

/** @brief Set the font used to paint, wrap, and hit-test text. */
lh_void
lh_ui_textarea_set_font(lh_ui_textarea_t *self, const lh_font_t *font);

/** @brief Optional clipboard used for copy/cut/paste, or ::lh_null. */
const lh_os_clipboard_t *
lh_ui_textarea_get_clipboard(const lh_ui_textarea_t *self);

/** @brief Attach an optional non-owning clipboard for copy/cut/paste. */
lh_void
lh_ui_textarea_set_clipboard(lh_ui_textarea_t *self, const lh_os_clipboard_t *clipboard);

/** @brief True when @p self holds keyboard focus. */
lh_bool_t
lh_ui_textarea_is_active(const lh_ui_textarea_t *self);

/** @brief Set keyboard focus state. */
lh_void
lh_ui_textarea_set_active(lh_ui_textarea_t *self, lh_bool_t active);

/** @brief Inner padding in pixels. */
lh_math_scalar_t
lh_ui_textarea_get_padding(const lh_ui_textarea_t *self);

/** @brief Set inner padding in pixels. */
lh_void
lh_ui_textarea_set_padding(lh_ui_textarea_t *self, lh_math_scalar_t padding);

/** @brief Vertical scroll offset in pixels (`>= 0`). */
lh_math_scalar_t
lh_ui_textarea_get_scroll_y(const lh_ui_textarea_t *self);

/** @brief Set vertical scroll offset in pixels (`>= 0`). */
lh_void
lh_ui_textarea_set_scroll_y(lh_ui_textarea_t *self, lh_math_scalar_t scroll_y);

/** @brief Set background, border, focus, text, cursor, and selection colours. */
lh_void
lh_ui_textarea_set_colors(lh_ui_textarea_t *self, lh_u32_t bg_color, lh_u32_t border_color,
                          lh_u32_t focus_color, lh_u32_t text_color, lh_u32_t cursor_color,
                          lh_u32_t selection_color);

/** @brief Set the change callback and its @p context. */
lh_void
lh_ui_textarea_set_on_change(lh_ui_textarea_t *self, lh_ui_textarea_change_fn_ptr fn,
                             lh_ptr context);

/**
 * @brief Initialize @p self over caller-owned @p buffer of @p capacity bytes.
 */
lh_void
lh_ui_textarea_init(lh_ui_textarea_t *self, const lh_math_rect_t *rect, lh_char_t *buffer,
                    lh_usize_t capacity, lh_usize_t initial_length, const lh_font_t *font);

/** @brief Select all text `[0, length]`. */
lh_void
lh_ui_textarea_select_all(lh_ui_textarea_t *self);

/** @brief Insert UTF-8 @p text at cursor (replacing any active selection). */
lh_bool_t
lh_ui_textarea_insert_text(lh_ui_textarea_t *self, lh_str_view_t text);

/** @brief Delete the active selection if non-empty. */
lh_bool_t
lh_ui_textarea_delete_selection(lh_ui_textarea_t *self);

/** @brief Copy selected text to the attached clipboard. */
lh_bool_t
lh_ui_textarea_copy(const lh_ui_textarea_t *self);

/** @brief Copy selected text to the attached clipboard and delete it. */
lh_bool_t
lh_ui_textarea_cut(lh_ui_textarea_t *self);

/** @brief Paste UTF-8 text from the attached clipboard at cursor. */
lh_bool_t
lh_ui_textarea_paste(lh_ui_textarea_t *self);

/** @brief Paint background, border, selection, wrapped lines, and cursor. */
lh_void
lh_ui_textarea_paint(const lh_ui_textarea_t *self, lh_draw_canvas_t *canvas);

/** @brief Consume pointer, wheel, key, and text input events. */
lh_bool_t
lh_ui_textarea_try_handle(lh_ui_textarea_t *self, const lh_input_event_t *event);

/** @brief Shared widget contract table for ::lh_ui_textarea_t instances. */
const lh_ui_widget_api_t *
lh_ui_textarea_get_widget_api(void);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_TEXTAREA_H */
