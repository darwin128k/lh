/**
 * @file clip.h
 * @brief ::lh_ui_scene_paint_clip_t: one ancestor a scene paint walk keeps at hand.
 *
 * ::lh_ui_scene_paint_region walks the tree and keeps the clips of the last few
 * ancestors it entered, so a child does not ask its whole ancestry again
 * (::lh_ui_scene_try_get_visual_clip does that for deeper branches). Each entry lives
 * on the walk's stack for one paint.
 */

#ifndef LH_UI_SCENE_PAINT_CLIP_H
#define LH_UI_SCENE_PAINT_CLIP_H

#include <lh/core/math/rect.h>
#include <lh/ui/scene/paint/clip/fields.h>

/**
 * @struct lh_ui_scene_paint_clip
 * @brief One cached ancestor of a scene paint walk.
 */
struct lh_ui_scene_paint_clip
{
    /** Members: ::lh_ui_scene_paint_clip_fields. */
    lh_ui_scene_paint_clip_fields();
};

/** @copybrief lh_ui_scene_paint_clip */
typedef struct lh_ui_scene_paint_clip lh_ui_scene_paint_clip_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The part of the scene the ancestor lets through. @param self Not ::lh_null. */
const lh_math_rect_t *
lh_ui_scene_paint_clip_get_clip(const lh_ui_scene_paint_clip_t *self);

/** @brief Store @p clip as the part of the scene the ancestor lets through. @param self Not
 * ::lh_null. */
void
lh_ui_scene_paint_clip_set_clip(lh_ui_scene_paint_clip_t *self, lh_math_rect_t clip);

/** @brief The absolute column of the ancestor's origin. @param self Not ::lh_null. */
lh_s16_t
lh_ui_scene_paint_clip_get_origin_x(const lh_ui_scene_paint_clip_t *self);

/** @brief Store @p origin_x as the absolute column of the ancestor's origin. @param self Not
 * ::lh_null. */
void
lh_ui_scene_paint_clip_set_origin_x(lh_ui_scene_paint_clip_t *self, lh_s16_t origin_x);

/** @brief The absolute row of the ancestor's origin. @param self Not ::lh_null. */
lh_s16_t
lh_ui_scene_paint_clip_get_origin_y(const lh_ui_scene_paint_clip_t *self);

/** @brief Store @p origin_y as the absolute row of the ancestor's origin. @param self Not
 * ::lh_null. */
void
lh_ui_scene_paint_clip_set_origin_y(lh_ui_scene_paint_clip_t *self, lh_s16_t origin_y);

/** @brief The composite opacity of the ancestor, 0..255. @param self Not ::lh_null. */
lh_u8_t
lh_ui_scene_paint_clip_get_opacity(const lh_ui_scene_paint_clip_t *self);

/** @brief Store @p opacity as the composite opacity of the ancestor. @param self Not ::lh_null. */
void
lh_ui_scene_paint_clip_set_opacity(lh_ui_scene_paint_clip_t *self, lh_u8_t opacity);

/** @brief Whether the entry holds an ancestor. @param self Not ::lh_null. */
lh_bool_t
lh_ui_scene_paint_clip_is_valid(const lh_ui_scene_paint_clip_t *self);

/** @brief Store whether the entry holds an ancestor. @param self Not ::lh_null. */
void
lh_ui_scene_paint_clip_set_valid(lh_ui_scene_paint_clip_t *self, lh_bool_t valid);

LH_COMPILER_EXTERN_C_END

#endif /* LH_UI_SCENE_PAINT_CLIP_H */
