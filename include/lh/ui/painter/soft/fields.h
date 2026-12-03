/**
 * @file fields.h
 * @brief Members of ::lh_ui_painter_soft_t, the software painter of `lh/ui`.
 */

#ifndef LH_UI_PAINTER_SOFT_FIELDS_H
#define LH_UI_PAINTER_SOFT_FIELDS_H

/**
 * @def lh_ui_painter_soft_fields(pixel_ptr_type, length_type, rect_type, opacity_type,
 *                                font_list_type, image_list_type, count_type)
 * @brief Expands to the target buffer, the state a frame changes (clip, opacity)
 *        and the resource tables of a software painter.
 *
 * - `pixels`, `width`, `height`, `stride` — the target: `height` rows of `width`
 *   `0xAARRGGBB` words, `stride` words from the start of one row to the next. The
 *   caller owns the buffer.
 * - `clip` — where drawing may land, always inside the target.
 * - `opacity` — 0..255, multiplies the alpha of everything drawn.
 * - `fonts`, `font_count` — the fonts a `font` index names; borrowed.
 * - `images`, `image_count` — the images an `image` index names; borrowed.
 *
 * @param pixel_ptr_type  Type of `pixels` (`lh_u32_t *`).
 * @param length_type     Type of `width`, `height` and `stride` (`lh_u16_t`).
 * @param rect_type       Type of `clip` (::lh_math_rect_t).
 * @param opacity_type    Type of `opacity` (`lh_u8_t`).
 * @param font_list_type  Type of `fonts` (`const lh_font_t *const *`).
 * @param image_list_type Type of `images` (`const lh_ui_image_t *`).
 * @param count_type      Type of `font_count` and `image_count` (`lh_u16_t`).
 */
#define lh_ui_painter_soft_fields(pixel_ptr_type, length_type, rect_type, opacity_type,            \
                                  font_list_type, image_list_type, count_type)                     \
    pixel_ptr_type pixels;                                                                         \
    length_type width;                                                                             \
    length_type height;                                                                            \
    length_type stride;                                                                            \
    rect_type clip;                                                                                \
    opacity_type opacity;                                                                          \
    font_list_type fonts;                                                                          \
    count_type font_count;                                                                         \
    image_list_type images;                                                                        \
    count_type image_count

#endif /* LH_UI_PAINTER_SOFT_FIELDS_H */
