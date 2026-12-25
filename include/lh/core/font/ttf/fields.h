/**
 * @file fields.h
 * @brief Field layout macro for ::lh_font_ttf_t.
 */

#ifndef LH_FONT_TTF_FIELDS_H
#define LH_FONT_TTF_FIELDS_H

/**
 * @def lh_font_ttf_fields(DATA, SIZE, U16, S16)
 * @brief Declares all fields of ::lh_font_ttf.
 */
#define lh_font_ttf_fields(DATA, SIZE, U16, S16)                                                   \
    DATA data;                                                                                     \
    SIZE size;                                                                                     \
    SIZE cmap_offset;                                                                              \
    SIZE cmap_length;                                                                              \
    SIZE hmtx_offset;                                                                              \
    SIZE hmtx_length;                                                                              \
    SIZE loca_offset;                                                                              \
    SIZE loca_length;                                                                              \
    SIZE glyf_offset;                                                                              \
    SIZE glyf_length;                                                                              \
    U16 units_per_em;                                                                              \
    S16 ascent;                                                                                    \
    S16 descent;                                                                                   \
    S16 line_gap;                                                                                  \
    U16 num_glyphs;                                                                                \
    U16 num_hmetrics;                                                                              \
    S16 index_to_loc_format

#endif /* LH_FONT_TTF_FIELDS_H */
