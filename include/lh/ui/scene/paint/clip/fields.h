/**
 * @file fields.h
 * @brief Members of ::lh_ui_scene_paint_clip_t.
 */

#ifndef LH_UI_SCENE_PAINT_CLIP_FIELDS_H
#define LH_UI_SCENE_PAINT_CLIP_FIELDS_H

/**
 * @def lh_ui_scene_paint_clip_fields()
 * @brief Expands to one cached ancestor of a paint walk: the part of the scene it lets
 *        through, its absolute origin, its composite opacity and whether the entry
 *        holds anything.
 */
#define lh_ui_scene_paint_clip_fields()                                                            \
    lh_math_rect_t clip;                                                                             \
    lh_s16_t origin_x;                                                                             \
    lh_s16_t origin_y;                                                                             \
    lh_u8_t opacity;                                                                               \
    lh_bool_t valid

#endif /* LH_UI_SCENE_PAINT_CLIP_FIELDS_H */
