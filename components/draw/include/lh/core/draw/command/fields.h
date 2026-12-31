/**
 * @file fields.h
 * @brief Member fields of ::lh_draw_command_t.
 */

#ifndef LH_DRAW_COMMAND_FIELDS_H
#define LH_DRAW_COMMAND_FIELDS_H

/**
 * @def lh_draw_command_fields
 * @brief One command, read back or about to be stored:
 *
 * - `kind` — what the command does;
 * - `rect` — the rectangle of a fill or a clip;
 * - `offset` — the move of a translate;
 * - `color` — the colour of a fill, `0xRRGGBBAA`;
 * - `image_index` — the caller-table index of a blit image;
 * - `radius`      — corner radius in pixels of a `fill_round`.
 *
 * A field the kind does not use holds whatever was there before.
 *
 * @param kind_type  ::lh_draw_command_kind_t.
 * @param rect_type  ::lh_math_rect_t.
 * @param point_type ::lh_math_point_t.
 * @param color_type ::lh_u32_t.
 */
#define lh_draw_command_fields(kind_type, rect_type, point_type, color_type)                       \
    kind_type kind;                                                                                \
    rect_type rect;                                                                                \
    point_type offset;                                                                             \
    color_type color;                                                                              \
    lh_u16_t image_index;                                                                          \
    lh_u16_t radius

#endif /* LH_DRAW_COMMAND_FIELDS_H */
