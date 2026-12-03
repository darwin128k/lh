/**
 * @file nine_slice.h
 * @brief ::lh_ui_nine_slice_t — a scalable frame made from nine image resources.
 */

#ifndef LH_UI_NINE_SLICE_H
#define LH_UI_NINE_SLICE_H

#include <lh/ui/object.h>
#include <lh/ui/nine_slice/fields.h>
#include <lh/ui/painter.h>

/** @brief Image slots in row-major order. */
typedef enum lh_ui_nine_slice_part
{
    LH_UI_NINE_SLICE_TOP_LEFT = 0,
    LH_UI_NINE_SLICE_TOP,
    LH_UI_NINE_SLICE_TOP_RIGHT,
    LH_UI_NINE_SLICE_LEFT,
    LH_UI_NINE_SLICE_CENTER,
    LH_UI_NINE_SLICE_RIGHT,
    LH_UI_NINE_SLICE_BOTTOM_LEFT,
    LH_UI_NINE_SLICE_BOTTOM,
    LH_UI_NINE_SLICE_BOTTOM_RIGHT,
    LH_UI_NINE_SLICE_PART_COUNT
} lh_ui_nine_slice_part_t;

/** @brief Skip an image slot when painting a partial frame. */
#define LH_UI_NINE_SLICE_NO_IMAGE LH_U16_T_MAX

/** @brief Allocation-free image frame with fixed edge insets. */
typedef struct lh_ui_nine_slice
{
    lh_ui_nine_slice_fields(lh_ui_object_t, lh_u16_t, lh_u8_t);
} lh_ui_nine_slice_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief The embedded scene object. */
lh_ui_object_t *
lh_ui_nine_slice_get_object_mut(lh_ui_nine_slice_t *self);

/** @brief The images of the nine slice. @param self Not ::lh_null. */
const lh_u16_t *
lh_ui_nine_slice_get_images(const lh_ui_nine_slice_t *self);

/** @brief The images of the nine slice, to change in place. @param self Not ::lh_null. */
lh_u16_t *
lh_ui_nine_slice_get_images_mut(lh_ui_nine_slice_t *self);

/** @brief The inset top of the nine slice. @param self Not ::lh_null. */
lh_u8_t
lh_ui_nine_slice_get_inset_top(const lh_ui_nine_slice_t *self);

/** @brief Store @p inset_top as the inset top of the nine slice. @param self Not ::lh_null. */
void
lh_ui_nine_slice_set_inset_top(lh_ui_nine_slice_t *self, lh_u8_t inset_top);

/** @brief The inset right of the nine slice. @param self Not ::lh_null. */
lh_u8_t
lh_ui_nine_slice_get_inset_right(const lh_ui_nine_slice_t *self);

/** @brief Store @p inset_right as the inset right of the nine slice. @param self Not ::lh_null. */
void
lh_ui_nine_slice_set_inset_right(lh_ui_nine_slice_t *self, lh_u8_t inset_right);

/** @brief The inset bottom of the nine slice. @param self Not ::lh_null. */
lh_u8_t
lh_ui_nine_slice_get_inset_bottom(const lh_ui_nine_slice_t *self);

/** @brief Store @p inset_bottom as the inset bottom of the nine slice. @param self Not ::lh_null.
 */
void
lh_ui_nine_slice_set_inset_bottom(lh_ui_nine_slice_t *self, lh_u8_t inset_bottom);

/** @brief The inset left of the nine slice. @param self Not ::lh_null. */
lh_u8_t
lh_ui_nine_slice_get_inset_left(const lh_ui_nine_slice_t *self);

/** @brief Store @p inset_left as the inset left of the nine slice. @param self Not ::lh_null. */
void
lh_ui_nine_slice_set_inset_left(lh_ui_nine_slice_t *self, lh_u8_t inset_left);

/** @brief Resource ID for a slot, or ::LH_UI_NINE_SLICE_NO_IMAGE for invalid slots. */
lh_u16_t
lh_ui_nine_slice_get_image(const lh_ui_nine_slice_t *self, lh_ui_nine_slice_part_t part);

/** @brief Get all fixed edge insets in top, right, bottom, left order. */
void
lh_ui_nine_slice_get_insets(const lh_ui_nine_slice_t *self, lh_u8_t *top, lh_u8_t *right,
                            lh_u8_t *bottom, lh_u8_t *left);

/** @brief Initialize with copied image IDs; a null array makes every slot empty. */
void
lh_ui_nine_slice_init(lh_ui_nine_slice_t *self, const lh_math_rect_t *bounds, const lh_u16_t *images,
                      lh_u8_t top, lh_u8_t right, lh_u8_t bottom, lh_u8_t left);

/** @brief Replace one slot; invalid slot indices are ignored. */
void
lh_ui_nine_slice_set_image(lh_ui_nine_slice_t *self, lh_ui_nine_slice_part_t part, lh_u16_t image);

/** @brief Set fixed-size edge insets; the center and edges stretch to fit. */
void
lh_ui_nine_slice_set_insets(lh_ui_nine_slice_t *self, lh_u8_t top, lh_u8_t right, lh_u8_t bottom,
                            lh_u8_t left);

/** @brief Paint non-empty slots in row-major order, clamping insets to the bounds. */
void
lh_ui_nine_slice_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
