/**
 * @file field.h
 * @brief ::lh_ui_text_field_t — a fixed-capacity, caller-buffered UTF-8 editor.
 *
 * The buffer is borrowed and never allocated or retained elsewhere. Capacity
 * includes the trailing NUL. Cursor positions are UTF-8 byte offsets at scalar
 * boundaries. The field supports insertion, deletion, cursor navigation and
 * horizontal scrolling to keep the cursor visible;
 * selection, clipboard, and IME composition belong to higher-level adapters.
 */

#ifndef LH_UI_TEXT_FIELD_H
#define LH_UI_TEXT_FIELD_H

#include <lh/ui/object.h>
#include <lh/ui/painter.h>
#include <lh/ui/text/field/fields.h>

typedef struct lh_ui_text_field
{
    lh_ui_text_field_fields(lh_ui_object_t, char *, lh_u16_t);
} lh_ui_text_field_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Get the embedded object used to attach the field to a scene. */
lh_ui_object_t *
lh_ui_text_field_get_object_mut(lh_ui_text_field_t *self);

/** @brief Get the borrowed UTF-8 text; the field retains the caller's buffer. */
const char *
lh_ui_text_field_get_text(const lh_ui_text_field_t *self);

/**
 * @brief Get the borrowed mutable buffer for a low-level field operation.
 *
 * The caller must preserve valid printable UTF-8, the trailing NUL, length,
 * capacity, cursor boundary, and damage invalidation. Prefer the editing API.
 */
char *
lh_ui_text_field_get_buffer_mut(lh_ui_text_field_t *self);

/**
 * @brief Replace the borrowed buffer pointer without changing other state.
 * @param buffer Caller-owned storage that remains alive while bound.
 * The caller must preserve the field's length, capacity, terminator and text.
 */
void
lh_ui_text_field_set_buffer(lh_ui_text_field_t *self, char *buffer);

/** @brief Get capacity in bytes, including the trailing NUL. */
lh_u16_t
lh_ui_text_field_get_capacity(const lh_ui_text_field_t *self);

/** @brief Set capacity in bytes; it must remain greater than the text length. */
void
lh_ui_text_field_set_capacity(lh_ui_text_field_t *self, lh_u16_t capacity);

lh_u16_t
lh_ui_text_field_get_length(const lh_ui_text_field_t *self);

/** @brief Set byte length without validation; keep the NUL and cursor consistent. */
void
lh_ui_text_field_set_length(lh_ui_text_field_t *self, lh_u16_t length);

lh_u16_t
lh_ui_text_field_get_cursor(const lh_ui_text_field_t *self);

/** @brief Set a cursor byte offset without validation; it must be a scalar boundary. */
void
lh_ui_text_field_set_cursor(lh_ui_text_field_t *self, lh_u16_t cursor);

/**
 * @brief Whether the @p length bytes of @p text are valid UTF-8 with no control
 *        character (below `0x20`, or `0x7F..0x9F`): what a text field may hold.
 * @param text   The text; read by length.
 * @param length Its bytes.
 */
lh_bool_t
lh_ui_text_field_is_printable_utf8(const char *text, lh_u16_t length);

/**
 * @brief Class slot `text_input` of a text field: inserts @p codepoint at the cursor
 *        (::lh_ui_text_field_try_insert).
 * @param object    The field's object.
 * @param codepoint The character.
 * @return ::lh_bool_true: the field took it, inserted or not.
 */
lh_bool_t
lh_ui_text_field_receive_scalar(lh_ui_object_t *object, lh_u32_t codepoint);

/** @brief The object of the text field. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_text_field_get_object(const lh_ui_text_field_t *self);

/** @brief Get the embedded object through a const field. */
const lh_ui_object_t *
lh_ui_text_field_get_object_const(const lh_ui_text_field_t *self);

/** @brief Initialize an empty field over a caller-owned buffer.
 * @param capacity Buffer size including the required trailing NUL; must be nonzero.
 * @return ::lh_bool_false if the buffer or capacity is invalid.
 */
lh_bool_t
lh_ui_text_field_try_init(lh_ui_text_field_t *self, const lh_math_rect_t *bounds, char *buffer,
                          lh_u16_t capacity, const lh_ui_style_t *style);

/** @brief Replace the value with printable UTF-8 that fits in the caller buffer. */
lh_bool_t
lh_ui_text_field_try_set_text(lh_ui_text_field_t *self, const char *utf8, lh_u16_t length);

/** @brief Set the cursor to a UTF-8 scalar boundary within the current text. */
lh_bool_t
lh_ui_text_field_try_set_cursor(lh_ui_text_field_t *self, lh_u16_t byte_offset);

/** @brief Measure one line and include the style's padding. */
lh_bool_t
lh_ui_text_field_measure(lh_ui_text_field_t *self, lh_ui_painter_t *painter);

/**
 * @brief The character boundary before @p offset in the field's text
 *        (::lh_str_utf8_get_prev_boundary). @param self The field. @param offset A byte offset.
 */
lh_u16_t
lh_ui_text_field_get_previous_boundary(const lh_ui_text_field_t *self, lh_u16_t offset);

/**
 * @brief The character boundary after @p offset in the field's text
 *        (::lh_str_utf8_get_next_boundary). @param self The field. @param offset A byte offset.
 */
lh_u16_t
lh_ui_text_field_get_next_boundary(const lh_ui_text_field_t *self, lh_u16_t offset);

/**
 * @brief Remove the bytes from @p start up to @p end from the field's text, the
 *        terminator moving with the rest.
 * @param self  The field.
 * @param start First byte to remove.
 * @param end   One past the last; at least @p start, at most the length.
 */
void
lh_ui_text_field_remove(lh_ui_text_field_t *self, lh_u16_t start, lh_u16_t end);

/**
 * @brief The first byte of the text to show so the caret stays inside
 *        @p content_width less the caret.
 * @param self          The field.
 * @param painter       Measures.
 * @param font          The font.
 * @param content_width The room for text.
 * @param caret_width   The caret's width.
 */
lh_u16_t
lh_ui_text_field_get_visible_start(const lh_ui_text_field_t *self, lh_ui_painter_t *painter,
                                   lh_u16_t font, lh_u16_t content_width, lh_u16_t caret_width);

/**
 * @brief Class slot `text_action` of a text field: moves the cursor (left, right,
 *        home, end) or deletes (backspace, delete) by whole characters.
 * @param object The field's object.
 * @param action A `LH_UI_TEXT_ACTION_*`.
 * @return ::lh_bool_true when the action applies to a field.
 */
lh_bool_t
lh_ui_text_field_receive_action(lh_ui_object_t *object, lh_u8_t action);

/** @brief Paint the value and a caret while focused. */
void
lh_ui_text_field_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused);

/** @brief Insert one printable Unicode scalar; controls and invalid scalars are rejected. */
lh_bool_t
lh_ui_text_field_try_insert(lh_ui_text_field_t *self, lh_u32_t codepoint);

LH_COMPILER_EXTERN_C_END

#endif
