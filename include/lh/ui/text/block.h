/**
 * @file block.h
 * @brief ::lh_ui_text_block_t — a styled text object with word wrapping.
 *
 * The text bytes and style are borrowed. The block wraps at word boundaries
 * using the bound painter's font metrics and its current content width. If the
 * painter cannot measure its font, painting falls back to unwrapped text.
 */

#ifndef LH_UI_TEXT_BLOCK_H
#define LH_UI_TEXT_BLOCK_H

#include <lh/ui/object.h>
#include <lh/ui/painter.h>
#include <lh/ui/text/block/fields.h>

typedef struct lh_ui_text_block
{
    lh_ui_text_block_fields(lh_ui_object_t, const char *, lh_u16_t);
} lh_ui_text_block_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_text_block_get_object_mut(lh_ui_text_block_t *self);

const char *
lh_ui_text_block_get_text(const lh_ui_text_block_t *self);

lh_u16_t
lh_ui_text_block_get_length(const lh_ui_text_block_t *self);

/**
 * @brief Find the next line of @p text that fits @p maximum_width in @p font,
 *        breaking at spaces and at `\n`, starting at @p offset.
 * @param text          The text; read by @p length.
 * @param length        Its bytes.
 * @param offset        In: where to start; out: where the line after starts.
 * @param painter       Measures the words.
 * @param font          The font.
 * @param maximum_width The room for a line.
 * @param line_start    Receives where the line starts.
 * @param line_length   Receives its bytes.
 * @return ::lh_bool_false at the end of the text or when measuring fails.
 */
lh_bool_t
lh_ui_text_block_next_line(const char *text, lh_u16_t length, lh_u32_t *offset,
                           lh_ui_painter_t *painter, lh_u16_t font, lh_u16_t maximum_width,
                           lh_u16_t *line_start, lh_u16_t *line_length);

/** @brief The object of the text block. @param self Not ::lh_null. */
const lh_ui_object_t *
lh_ui_text_block_get_object(const lh_ui_text_block_t *self);

/** @brief Store @p length as the length of the text block. @param self Not ::lh_null. */
void
lh_ui_text_block_set_length(lh_ui_text_block_t *self, lh_u16_t length);

/** @brief Store @p text as the text of the text block. @param self Not ::lh_null. */
void
lh_ui_text_block_set_text(lh_ui_text_block_t *self, const char *text);

const lh_ui_object_t *
lh_ui_text_block_get_object_const(const lh_ui_text_block_t *self);

/** @brief Initialize a detached, word-wrapped text block. */
void
lh_ui_text_block_init(lh_ui_text_block_t *self, const lh_math_rect_t *bounds, const char *utf8,
                      lh_u16_t length, const lh_ui_style_t *style);

/** @brief Replace borrowed UTF-8 text and invalidate the object's bounds. */
void
lh_ui_text_block_change_text(lh_ui_text_block_t *self, const char *utf8, lh_u16_t length);

/**
 * @brief How many lines the text of @p self takes at @p maximum_width, and how tall
 *        one is.
 * @param self          The text block.
 * @param painter       Measures.
 * @param font          The font.
 * @param maximum_width The room for a line.
 * @param line_count    Receives the lines.
 * @param line_height   Receives the height of one.
 * @return ::lh_bool_false when measuring fails.
 */
lh_bool_t
lh_ui_text_block_measure_lines(const lh_ui_text_block_t *self, lh_ui_painter_t *painter,
                               lh_u16_t font, lh_u16_t maximum_width, lh_u16_t *line_count,
                               lh_u16_t *line_height);

/**
 * @brief Lay the lines of the text block in @p content, wrapped to its width, one
 *        under the other from its top, in the foreground of @p state and font
 *        @p font -- the content of the block, painted by ::lh_ui_text_block_paint
 *        inside its box. Without line metrics the text goes in as one call.
 * @param object  The text block's object.
 * @param painter The painter.
 * @param content The rectangle the lines lie in, in scene pixels.
 * @param state   Its style state.
 * @param font    The font.
 */
void
lh_ui_text_block_paint_lines(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                             const lh_math_rect_t *content, lh_ui_style_state_t state,
                             lh_u16_t font);

/** @brief Measure wrapped text against the current object width and set preferred size. */
lh_bool_t
lh_ui_text_block_measure(lh_ui_text_block_t *self, lh_ui_painter_t *painter);

/** @brief Paint style background and text lines through the generic painter. */
void
lh_ui_text_block_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
