/**
 * @file fields.h
 * @brief Member fields of ::lh_font_t.
 */

#ifndef LH_FONT_FIELDS_H
#define LH_FONT_FIELDS_H

/**
 * @def lh_font_fields
 * @brief Non-owning bitmap font tables and vertical line metrics:
 *
 * - `ranges`      — ordered, non-overlapping code-point runs;
 * - `range_count` — number of entries in `ranges`;
 * - `glyphs`      — glyph placement and advance metrics;
 * - `masks`       — parallel 8-bit coverage masks (`glyph_count` entries);
 * - `glyph_count` — number of entries in `glyphs` and `masks`;
 * - `ascent`      — distance from line top to baseline, in pixels;
 * - `line_height` — full line height (`ascent + descent`), in pixels;
 * - `cap_height`  — distance from baseline to capital letter top, in pixels.
 *
 * @param range_type  ::lh_font_range_t.
 * @param glyph_type  ::lh_font_glyph_t.
 * @param mask_type   ::lh_draw_mask_t.
 * @param metric_type ::lh_s32_t.
 * @param size_type   ::lh_usize_t.
 */
#define lh_font_fields(range_type, glyph_type, mask_type, metric_type, size_type)                  \
    const range_type *ranges;                                                                      \
    size_type range_count;                                                                         \
    const glyph_type *glyphs;                                                                      \
    const mask_type *masks;                                                                        \
    size_type glyph_count;                                                                         \
    metric_type ascent;                                                                            \
    metric_type line_height;                                                                       \
    metric_type cap_height

#endif /* LH_FONT_FIELDS_H */
