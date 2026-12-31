/**
 * @file range.h
 * @brief A contiguous run of code points in a font: ::lh_font_range_t.
 *
 * Fonts rarely cover Unicode without gaps, so a font keeps an ordered array of
 * non-overlapping ::lh_font_range_t entries rather than one flat table. Each
 * entry maps `[first, first + length)` to `[base, base + length)` in the font's
 * glyph and mask arrays.
 */

#ifndef LH_FONT_RANGE_H
#define LH_FONT_RANGE_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>
#include <lh/core/font/range/fields.h>
#include <lh/core/size.h>
#include <lh/core/void.h>

/**
 * @struct lh_font_range
 * @brief @p length consecutive code points from @p first, glyphs at @p base.
 */
struct lh_font_range
{
    /** Members: ::lh_font_range_fields. */
    lh_font_range_fields(lh_u32_t, lh_u32_t);
};

/** @copybrief lh_font_range */
typedef struct lh_font_range lh_font_range_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief First code point covered by @p self. */
lh_u32_t
lh_font_range_get_first(const lh_font_range_t *self);

/** @brief Store the first code point covered by @p self. */
lh_void
lh_font_range_set_first(lh_font_range_t *self, lh_u32_t first);

/** @brief Number of consecutive code points covered by @p self. */
lh_u32_t
lh_font_range_get_length(const lh_font_range_t *self);

/** @brief Store the number of consecutive code points covered by @p self. */
lh_void
lh_font_range_set_length(lh_font_range_t *self, lh_u32_t length);

/** @brief Starting index in the font's glyph and mask tables for @p first. */
lh_u32_t
lh_font_range_get_base(const lh_font_range_t *self);

/** @brief Store the starting glyph index for @p first. */
lh_void
lh_font_range_set_base(lh_font_range_t *self, lh_u32_t base);

/**
 * @brief Initialize @p self with a code-point run `[first, first + length)`
 *        mapped to `[base, base + length)`.
 */
lh_void
lh_font_range_init(lh_font_range_t *self, lh_u32_t first, lh_u32_t length, lh_u32_t base);

/** @brief True when @p code lies inside `[first, first + length)`. */
lh_bool_t
lh_font_range_contains(const lh_font_range_t *self, lh_u32_t code);

/**
 * @brief Map @p code to its glyph index when @p self contains it.
 *
 * @return ::lh_bool_true and writes `*out_index` when @p code is in @p self;
 *         ::lh_bool_false otherwise (leaving `*out_index` untouched).
 */
lh_bool_t
lh_font_range_try_get_glyph_index(const lh_font_range_t *self, lh_u32_t code, lh_u32_t *out_index);

/**
 * @brief True when every run in @p ranges is non-empty, sorted by `first`, and
 *        does not overlap the run before it.
 */
lh_bool_t
lh_font_ranges_are_valid(const lh_font_range_t *ranges, lh_usize_t count);

/**
 * @brief Look up @p code across @p count runs in @p ranges.
 *
 * @return ::lh_bool_true and writes `*out_index` on match; ::lh_bool_false
 *         when @p code is not covered by any run.
 */
lh_bool_t
lh_font_ranges_try_find_glyph_index(const lh_font_range_t *ranges, lh_usize_t count, lh_u32_t code,
                                    lh_u32_t *out_index);

LH_COMPILER_EXTERN_C_END

#endif /* LH_FONT_RANGE_H */
