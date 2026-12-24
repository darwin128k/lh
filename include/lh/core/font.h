/**
 * @file font.h
 * @brief A non-owning bitmap font and glyph mask atlas: ::lh_font_t.
 *
 * Only data, lookup and measurement. A font pairs an ordered array of
 * code-point runs (lh/core/font/range.h), per-glyph placement/advance metrics
 * (lh/core/font/glyph.h) and a parallel array of 8-bit coverage masks
 * (lh/core/draw/mask.h). None of the tables or pixel buffers are owned; they
 * live in static data or a caller-managed arena and outlive the font.
 *
 * Drawing is separated from the font: a UI label (lh/ui/label.h) emits
 * `blit_mask` commands with glyph indices into ::lh_font_get_masks, and the
 * machine plays them with ::lh_draw_machine_try_play_with_masks.
 */

#ifndef LH_FONT_H
#define LH_FONT_H

#include <lh/core/draw/mask.h>
#include <lh/core/font/fields.h>
#include <lh/core/font/glyph.h>
#include <lh/core/font/range.h>
#include <lh/core/math/size.h>
#include <lh/core/str/view.h>

/**
 * @struct lh_font
 * @brief Non-owning glyph metrics, coverage masks and code-point ranges.
 */
struct lh_font
{
    /** Members: ::lh_font_fields. */
    lh_font_fields(lh_font_range_t, lh_font_glyph_t, lh_draw_mask_t, lh_s32_t, lh_usize_t);
};

/** @copybrief lh_font */
typedef struct lh_font lh_font_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The non-owned code-point runs of @p self. */
const lh_font_range_t *
lh_font_get_ranges(const lh_font_t *self);

/** @brief Store the non-owned code-point runs of @p self. */
lh_void
lh_font_set_ranges(lh_font_t *self, const lh_font_range_t *ranges);

/** @brief Number of entries in ::lh_font_get_ranges. */
lh_usize_t
lh_font_get_range_count(const lh_font_t *self);

/** @brief Store the number of entries in ::lh_font_get_ranges. */
lh_void
lh_font_set_range_count(lh_font_t *self, lh_usize_t range_count);

/** @brief The non-owned glyph metrics array of @p self. */
const lh_font_glyph_t *
lh_font_get_glyphs(const lh_font_t *self);

/** @brief Store the non-owned glyph metrics array of @p self. */
lh_void
lh_font_set_glyphs(lh_font_t *self, const lh_font_glyph_t *glyphs);

/** @brief The non-owned coverage mask array of @p self (for `blit_mask`). */
const lh_draw_mask_t *
lh_font_get_masks(const lh_font_t *self);

/** @brief Store the non-owned coverage mask array of @p self. */
lh_void
lh_font_set_masks(lh_font_t *self, const lh_draw_mask_t *masks);

/** @brief Number of entries in ::lh_font_get_glyphs and ::lh_font_get_masks. */
lh_usize_t
lh_font_get_glyph_count(const lh_font_t *self);

/** @brief Store the number of entries in ::lh_font_get_glyphs and ::lh_font_get_masks. */
lh_void
lh_font_set_glyph_count(lh_font_t *self, lh_usize_t glyph_count);

/** @brief Ascent of @p self: baseline from the top of the line, in pixels. */
lh_s32_t
lh_font_get_ascent(const lh_font_t *self);

/** @brief Store the ascent of @p self, in pixels. */
lh_void
lh_font_set_ascent(lh_font_t *self, lh_s32_t ascent);

/** @brief Height of one line of @p self, in pixels. */
lh_s32_t
lh_font_get_line_height(const lh_font_t *self);

/** @brief Store the line height of @p self, in pixels. */
lh_void
lh_font_set_line_height(lh_font_t *self, lh_s32_t line_height);

/** @brief Cap height of @p self: baseline up to a capital letter, in pixels. */
lh_s32_t
lh_font_get_cap_height(const lh_font_t *self);

/** @brief Store the cap height of @p self, in pixels. */
lh_void
lh_font_set_cap_height(lh_font_t *self, lh_s32_t cap_height);

/**
 * @brief Initialize @p self with non-owning tables and vertical metrics.
 */
lh_void
lh_font_init(lh_font_t *self, const lh_font_range_t *ranges, lh_usize_t range_count,
             const lh_font_glyph_t *glyphs, const lh_draw_mask_t *masks, lh_usize_t glyph_count,
             lh_s32_t ascent, lh_s32_t line_height, lh_s32_t cap_height);

/**
 * @brief Look up @p code in @p self and return its 16-bit glyph/mask index.
 *
 * @return ::lh_bool_true and writes `*out_index` when @p code maps to a valid
 *         entry in `[0, glyph_count)` that fits in ::lh_u16_t; ::lh_bool_false
 *         otherwise.
 */
lh_bool_t
lh_font_try_find_glyph(const lh_font_t *self, lh_u32_t code, lh_u16_t *out_index);

/**
 * @brief Measure the single-line advance width and line height of UTF-8 @p text.
 *
 * Code points with no glyph in @p self contribute `0` advance. An empty @p text
 * yields `(0, 0)`; a non-empty one yields `(sum_of_advances, line_height)`.
 */
lh_void
lh_font_measure_text(const lh_font_t *self, lh_str_view_t text, lh_math_size_t *out_size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_FONT_H */
