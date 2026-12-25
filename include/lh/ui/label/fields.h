/**
 * @file fields.h
 * @brief Member fields of ::lh_ui_label_t.
 */

#ifndef LH_UI_LABEL_FIELDS_H
#define LH_UI_LABEL_FIELDS_H

/**
 * @def lh_ui_label_fields
 * @brief Members of an OS-free UI label:
 *
 * - `rect`  — placement rectangle in list coordinates;
 * - `font`  — non-owned ::lh_font_t used for lookup and metrics;
 * - `text`  — non-owned UTF-8 ::lh_str_view_t;
 * - `color` — text colour `0xRRGGBBAA`.
 *
 * @param rect_type  ::lh_math_rect_t.
 * @param font_type  ::lh_font_t.
 * @param text_type  ::lh_str_view_t.
 * @param color_type ::lh_u32_t.
 */
#define lh_ui_label_fields(rect_type, font_type, text_type, color_type, align_type)                \
    rect_type rect;                                                                                \
    const font_type *font;                                                                         \
    text_type text;                                                                                \
    color_type color;                                                                              \
    align_type h_align;                                                                            \
    align_type v_align

#endif /* LH_UI_LABEL_FIELDS_H */
