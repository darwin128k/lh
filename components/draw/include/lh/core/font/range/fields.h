/**
 * @file fields.h
 * @brief Member fields of ::lh_font_range_t.
 */

#ifndef LH_FONT_RANGE_FIELDS_H
#define LH_FONT_RANGE_FIELDS_H

/**
 * @def lh_font_range_fields
 * @brief One contiguous run of Unicode code points mapped to glyph indices:
 *
 * - `first`  — first code point covered by this run;
 * - `length` — number of consecutive code points in this run;
 * - `base`   — starting index in the font's glyph and mask tables.
 *
 * @param code_type  ::lh_u32_t.
 * @param index_type ::lh_u32_t.
 */
#define lh_font_range_fields(code_type, index_type)                                                \
    code_type first;                                                                               \
    code_type length;                                                                              \
    index_type base

#endif /* LH_FONT_RANGE_FIELDS_H */
