/**
 * @file image_view.h
 * @brief ::lh_ui_image_view_t — a scene object that paints a backend image resource.
 *
 * The image identifier is resolved by the active painter. The view owns no
 * resource and does not assume a pixel format or a platform.
 *
 * An image view is a box (`lh/ui/box.h`), as CSS styles an `img`: its style's
 * shadow, background and border, and the image inside the border and the
 * padding. A view with no style has no box: the image takes the whole bounds.
 * The fit says how the image lies in that content: stretched over it, or whole
 * and centred in its own proportions (::lh_ui_image_view_get_contain_bounds).
 */

#ifndef LH_UI_IMAGE_VIEW_H
#define LH_UI_IMAGE_VIEW_H

#include <lh/ui/image_view/fields.h>
#include <lh/ui/object.h>
#include <lh/ui/image_view/fit.h>
#include <lh/ui/painter.h>

typedef struct lh_ui_image_view
{
    lh_ui_image_view_fields(lh_ui_object_t, lh_u16_t, lh_ui_image_fit_t);
} lh_ui_image_view_t;

LH_COMPILER_EXTERN_C_BEGIN

lh_ui_object_t *
lh_ui_image_view_get_object_mut(lh_ui_image_view_t *self);

lh_u16_t
lh_ui_image_view_get_image(const lh_ui_image_view_t *self);

/** @brief Scaling mode; defaults to ::LH_UI_IMAGE_FIT_STRETCH. */
lh_ui_image_fit_t
lh_ui_image_view_get_fit(const lh_ui_image_view_t *self);

/** @brief Store @p image as the image of the image view. @param self Not ::lh_null. */
void
lh_ui_image_view_set_image(lh_ui_image_view_t *self, lh_u16_t image);

/** @brief Store @p fit as the fit of the image view. @param self Not ::lh_null. */
void
lh_ui_image_view_set_fit(lh_ui_image_view_t *self, lh_ui_image_fit_t fit);

/** @brief Set the scaling mode; invalid values are ignored. */
void
lh_ui_image_view_change_fit(lh_ui_image_view_t *self, lh_ui_image_fit_t fit);

/**
 * @brief Where a containing view draws its image in @p content: the largest
 *        rectangle of the image's proportions that fits in it, centred
 *        (::lh_math_fit_try_rect), or @p content itself when the painter does not
 *        know the image's size or either rectangle is empty.
 * @param self    Not checked.
 * @param painter Asked for the image's size; not checked.
 * @param content Where the image may lie, in scene pixels; not checked.
 * @param out     Receives the rectangle; not checked.
 */
void
lh_ui_image_view_get_contain_bounds(const lh_ui_image_view_t *self, lh_ui_painter_t *painter,
                                    const lh_math_rect_t *content, lh_math_rect_t *out);

/** @brief Ask the active painter for the image's intrinsic size in pixels. */
lh_bool_t
lh_ui_image_view_try_measure(const lh_ui_image_view_t *self, lh_ui_painter_t *painter,
                             lh_u16_t *width, lh_u16_t *height);

void
lh_ui_image_view_init(lh_ui_image_view_t *self, const lh_math_rect_t *bounds, lh_u16_t image);

void
lh_ui_image_view_change_image(lh_ui_image_view_t *self, lh_u16_t image);

/**
 * @brief Class slot `paint` of a stretching image view: its box, then the image
 *        over the whole content (::lh_ui_box_get_object_content), whatever its
 *        proportions.
 * @param object  The image view's object.
 * @param painter The painter.
 * @param bounds  Where the object is, in scene pixels.
 * @param focused Whether it has the focus: the state of its box.
 */
void
lh_ui_image_view_paint_stretch(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                               const lh_math_rect_t *bounds, lh_bool_t focused);

/**
 * @brief Class slot `paint` of a containing image view: its box, then the image
 *        whole in the content, in its own proportions and centred
 *        (::lh_ui_image_view_get_contain_bounds).
 * @param object  The image view's object.
 * @param painter The painter.
 * @param bounds  Where the object is, in scene pixels.
 * @param focused Whether it has the focus: the state of its box.
 */
void
lh_ui_image_view_paint_contain(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                               const lh_math_rect_t *bounds, lh_bool_t focused);

/**
 * @brief Measure the resource and set the preferred size used by layout: the
 *        image's size and the box around it (::lh_ui_box_get_object_insets).
 *
 * Call after binding a painter and again after changing the image resource.
 * Run scene layout after a successful measurement.
 *
 * @return ::lh_bool_false, the preferred size untouched, when the painter does not
 *         know the image or the size with the box passes 65535 on an axis.
 */
lh_bool_t
lh_ui_image_view_measure(lh_ui_image_view_t *self, lh_ui_painter_t *painter);

/**
 * @brief Paint the image view by its fit: ::lh_ui_image_view_paint_contain or
 *        ::lh_ui_image_view_paint_stretch.
 *
 * The painter and the bounds are borrowed; the callback draws into the given
 * bounds and does not own anything.
 *
 * @param object  The image view object; not ::lh_null.
 * @param painter The painter to draw with; not ::lh_null.
 * @param bounds  The bounds of the view in scene pixels; not ::lh_null.
 * @param focused Whether the view holds the focus: the state of its box.
 */
void
lh_ui_image_view_paint(const lh_ui_object_t *object, lh_ui_painter_t *painter,
                       const lh_math_rect_t *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
