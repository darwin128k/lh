/**
 * @file progress.h
 * @brief ::lh_ui_progress_t — a range-backed horizontal or vertical meter.
 *
 * The value and range belong to the UI model. A painter maps the filled
 * rectangle to the target's available pixels or cells.
 *
 * A bar is a box (`lh/ui/box.h`): its style's background, border and padding, and
 * inside them the filled part in its style's foreground
 * (::lh_ui_progress_try_get_fill).
 */

#ifndef LH_UI_PROGRESS_H
#define LH_UI_PROGRESS_H

#include <lh/ui/object.h>
#include <lh/ui/painter.h>
#include <lh/ui/progress/fields.h>

typedef struct lh_ui_progress
{
    lh_ui_progress_fields(lh_ui_object_t, lh_u16_t, lh_bool_t);
} lh_ui_progress_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_progress_get_object_mut(lh_ui_progress_t *self);

lh_u16_t
lh_ui_progress_get_minimum(const lh_ui_progress_t *self);

lh_u16_t
lh_ui_progress_get_maximum(const lh_ui_progress_t *self);

lh_u16_t
lh_ui_progress_get_value(const lh_ui_progress_t *self);

lh_bool_t
lh_ui_progress_is_vertical(const lh_ui_progress_t *self);

/** @brief Store @p minimum as the minimum of the progress. @param self Not ::lh_null. */
void
lh_ui_progress_set_minimum(lh_ui_progress_t *self, lh_u16_t minimum);

/** @brief Store @p maximum as the maximum of the progress. @param self Not ::lh_null. */
void
lh_ui_progress_set_maximum(lh_ui_progress_t *self, lh_u16_t maximum);

/** @brief Store @p value as the value of the progress. @param self Not ::lh_null. */
void
lh_ui_progress_set_value(lh_ui_progress_t *self, lh_u16_t value);

/** @brief Store @p vertical as the vertical of the progress. @param self Not ::lh_null. */
void
lh_ui_progress_set_vertical(lh_ui_progress_t *self, lh_bool_t vertical);

/** @brief Clamp the current value into the new inclusive range. */
void
lh_ui_progress_set_range(lh_ui_progress_t *self, lh_u16_t minimum, lh_u16_t maximum);

/** @brief Set and clamp the current value; unchanged values do not invalidate. */
void
lh_ui_progress_change_value(lh_ui_progress_t *self, lh_u16_t value);

/** @brief Select horizontal (false) or bottom-to-top vertical (true) fill. */
void
lh_ui_progress_change_vertical(lh_ui_progress_t *self, lh_bool_t vertical);

/** @brief Initialize an empty 0–100 horizontal progress bar. */
/**
 * @brief Where the filled part of the bar lies in @p content: from the left, or
 *        from the bottom of a vertical bar, as long as the value is far into the
 *        range (rounded down); the whole of @p content for an empty range.
 *
 * @param self    Not checked.
 * @param content The rectangle inside the bar's border and padding
 *                (::lh_ui_box_get_content); not checked.
 * @param fill    Receives the filled part; untouched on failure.
 * @return ::lh_bool_false when nothing is filled (the value at the minimum, or a
 *         vertical bar whose filled top leaves the 16-bit range);
 *         ::lh_bool_true otherwise.
 */
lh_bool_t
lh_ui_progress_try_get_fill(const lh_ui_progress_t *self, const lh_math_rect_t *content,
                            lh_math_rect_t *fill);

void
lh_ui_progress_init(lh_ui_progress_t *self, const lh_math_rect_t *bounds, const lh_ui_style_t *style);

/** @brief Paint background and the range-scaled filled area. */
void
lh_ui_progress_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                     const lh_math_rect_t *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
