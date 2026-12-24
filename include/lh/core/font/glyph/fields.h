/**
 * @file fields.h
 * @brief Member fields of ::lh_font_glyph_t.
 */

#ifndef LH_FONT_GLYPH_FIELDS_H
#define LH_FONT_GLYPH_FIELDS_H

/**
 * @def lh_font_glyph_fields
 * @brief Placement and advance metrics of one glyph in an ::lh_font_t:
 *
 * - `left`    — horizontal offset from pen X to glyph mask left edge;
 * - `top`     — vertical offset from baseline to glyph mask top edge (up is negative);
 * - `advance` — horizontal pen advance in pixels after drawing this glyph.
 *
 * @param bearing_type ::lh_s16_t.
 * @param advance_type ::lh_u16_t.
 */
#define lh_font_glyph_fields(bearing_type, advance_type)                                           \
    bearing_type left;                                                                             \
    bearing_type top;                                                                              \
    advance_type advance

#endif /* LH_FONT_GLYPH_FIELDS_H */
