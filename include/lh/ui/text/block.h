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
lh_ui_text_block_get_object(lh_ui_text_block_t *self);

const lh_ui_object_t *
lh_ui_text_block_get_object_const(const lh_ui_text_block_t *self);

const char *
lh_ui_text_block_get_text(const lh_ui_text_block_t *self);

lh_u16_t
lh_ui_text_block_get_length(const lh_ui_text_block_t *self);

/** @brief Measure wrapped text against the current object width and set preferred size. */
lh_bool_t
lh_ui_text_block_measure(lh_ui_text_block_t *self, lh_ui_painter_t *painter);

/** @brief Paint style background and text lines through the generic painter. */
void
lh_ui_text_block_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_ui_rect_t *bounds, lh_bool_t focused);
/** @brief Initialize a detached, word-wrapped text block. */
void
lh_ui_text_block_init(lh_ui_text_block_t *self, const lh_ui_rect_t *bounds, const char *utf8,
                      lh_u16_t length, const lh_ui_style_t *style);
/** @brief Replace borrowed UTF-8 text and invalidate the object's bounds. */
void
lh_ui_text_block_set_text(lh_ui_text_block_t *self, const char *utf8, lh_u16_t length);

LH_COMPILER_EXTERN_C_END

#endif
