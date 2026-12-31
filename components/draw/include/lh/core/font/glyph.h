/**
 * @file glyph.h
 * @brief Placement and advance metrics of one glyph: ::lh_font_glyph_t.
 *
 * The glyph's pixel dimensions and coverage bytes live in the font's parallel
 * ::lh_draw_mask_t table at the same index; ::lh_font_glyph_t stores only
 * where the mask sits relative to the pen `(x, baseline)` and how far the pen
 * advances after it.
 */

#ifndef LH_FONT_GLYPH_H
#define LH_FONT_GLYPH_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/font/glyph/fields.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/void.h>

/**
 * @struct lh_font_glyph
 * @brief Bearing and advance metrics for one glyph.
 */
struct lh_font_glyph
{
    /** Members: ::lh_font_glyph_fields. */
    lh_font_glyph_fields(lh_s16_t, lh_u16_t);
};

/** @copybrief lh_font_glyph */
typedef struct lh_font_glyph lh_font_glyph_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Horizontal bearing from pen X to the mask's left edge, in pixels. */
lh_s16_t
lh_font_glyph_get_left(const lh_font_glyph_t *self);

/** @brief Store the horizontal bearing in pixels. */
lh_void
lh_font_glyph_set_left(lh_font_glyph_t *self, lh_s16_t left);

/** @brief Vertical offset from baseline to the mask's top edge (up is negative). */
lh_s16_t
lh_font_glyph_get_top(const lh_font_glyph_t *self);

/** @brief Store the vertical offset from baseline in pixels. */
lh_void
lh_font_glyph_set_top(lh_font_glyph_t *self, lh_s16_t top);

/** @brief Horizontal pen advance in pixels. */
lh_u16_t
lh_font_glyph_get_advance(const lh_font_glyph_t *self);

/** @brief Store the horizontal pen advance in pixels. */
lh_void
lh_font_glyph_set_advance(lh_font_glyph_t *self, lh_u16_t advance);

/** @brief Initialize @p self with @p left, @p top, and @p advance. */
lh_void
lh_font_glyph_init(lh_font_glyph_t *self, lh_s16_t left, lh_s16_t top, lh_u16_t advance);

LH_COMPILER_EXTERN_C_END

#endif /* LH_FONT_GLYPH_H */
