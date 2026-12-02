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
#define LH_UI_NINE_SLICE_NO_IMAGE 65535u

/** @brief Allocation-free image frame with fixed edge insets. */
typedef struct lh_ui_nine_slice
{
    lh_ui_nine_slice_fields(lh_ui_object_t, lh_u16_t, lh_u8_t);
} lh_ui_nine_slice_t;

/** @brief The embedded scene object. */
lh_ui_object_t *lh_ui_nine_slice_get_object(lh_ui_nine_slice_t *self);
/** @brief Resource ID for a slot, or ::LH_UI_NINE_SLICE_NO_IMAGE for invalid slots. */
lh_u16_t lh_ui_nine_slice_get_image(const lh_ui_nine_slice_t *self,
                                    lh_ui_nine_slice_part_t part);
/** @brief Get all fixed edge insets in top, right, bottom, left order. */
void lh_ui_nine_slice_get_insets(const lh_ui_nine_slice_t *self, lh_u8_t *top,
                                 lh_u8_t *right, lh_u8_t *bottom, lh_u8_t *left);
/** @brief Initialize with copied image IDs; a null array makes every slot empty. */
void lh_ui_nine_slice_init(lh_ui_nine_slice_t *self, const lh_ui_rect_t *bounds,
                           const lh_u16_t *images, lh_u8_t top, lh_u8_t right,
                           lh_u8_t bottom, lh_u8_t left);
/** @brief Replace one slot; invalid slot indices are ignored. */
void lh_ui_nine_slice_set_image(lh_ui_nine_slice_t *self,
                                lh_ui_nine_slice_part_t part, lh_u16_t image);
/** @brief Set fixed-size edge insets; the center and edges stretch to fit. */
void lh_ui_nine_slice_set_insets(lh_ui_nine_slice_t *self, lh_u8_t top, lh_u8_t right,
                                 lh_u8_t bottom, lh_u8_t left);
/** @brief Paint non-empty slots in row-major order, clamping insets to the bounds. */
void lh_ui_nine_slice_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                            const lh_ui_rect_t *bounds, lh_bool_t focused);

#endif
