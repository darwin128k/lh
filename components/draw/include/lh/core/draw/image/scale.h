/**
 * @file scale.h
 * @brief Resampling an ::lh_draw_image_t to another size by area.
 *
 * Every pixel of the result is the average of the part of the source it covers,
 * each source pixel weighted by the area of the overlap. Made smaller, a picture
 * keeps its thin lines and small text instead of losing or rippling them; made
 * larger, its pixels stay sharp squares, and one that falls on a border is mixed
 * from its neighbours. At the size it has, the pixels are copied.
 *
 * Colours are weighted by their alpha as well, so a transparent pixel does not
 * bleed its invisible colour into its neighbours. Integers only: the same bytes
 * on every CPU.
 *
 * A part of a picture is resampled by describing it as an image of its own: the
 * first pixel of the part, its size, and the stride of the whole.
 */

#ifndef LH_DRAW_IMAGE_SCALE_H
#define LH_DRAW_IMAGE_SCALE_H

#include <lh/core/draw/image.h>
#include <lh/core/draw/target.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief How much of source pixel @p from result pixel @p to covers on one axis.
 *
 * The axis is measured in units of which a source pixel is @p to_size long and a
 * result pixel @p from_size: that way every border is an integer.
 *
 * @param from      Source pixel, below @p from_size.
 * @param from_size Source pixels on the axis; not zero.
 * @param to        Result pixel, below @p to_size.
 * @param to_size   Result pixels on the axis; not zero.
 * @return The length of the overlap, `0` when the two do not touch.
 */
lh_u64_t
lh_draw_image_get_scale_overlap(lh_u32_t from, lh_u32_t from_size, lh_u32_t to, lh_u32_t to_size);

/**
 * @brief The colour of one pixel of @p self resampled to @p width by @p height.
 *
 * The fast form: nothing is checked. The image and the result must not be empty,
 * and (@p x, @p y) must lie inside the result.
 *
 * @return The averaged colour `0xRRGGBBAA`, `0` where all of the source is
 *         transparent.
 */
lh_u32_t
lh_draw_image_get_scaled_color(const lh_draw_image_t *self, lh_u32_t x, lh_u32_t y, lh_u32_t width,
                               lh_u32_t height);

/**
 * @brief Resample the whole of @p self into the whole of @p out.
 *
 * The pixels of @p out are replaced, not blended over. The two must not share
 * memory.
 *
 * @param self Image to read; not null.
 * @param out  Target whose size is the size asked for; not null.
 * @return ::lh_bool_true when drawn; ::lh_bool_false, with @p out untouched, when
 *         either is empty or has no pixels.
 */
lh_bool_t
lh_draw_image_try_scale(const lh_draw_image_t *self, lh_draw_target_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_IMAGE_SCALE_H */
