/**
 * @file fn.h
 * @brief Function type ::lh_draw_backend_fill_round_fn.
 */

#ifndef LH_DRAW_BACKEND_FILL_ROUND_FN_H
#define LH_DRAW_BACKEND_FILL_ROUND_FN_H

#include <lh/core/math/rect.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_backend_fill_round_fn
 * @brief Fill a rounded rectangle @p rect with corner @p radius and @p color,
 *        clipped to @p clip.
 *
 * @p rect is the placed rounded rectangle in list coordinates (so corners stay
 * anchored to @p rect even when @p clip is smaller); @p clip is the non-empty
 * intersection of @p rect with damage and open clips. When this slot is
 * ::lh_null, the machine falls back to `fill_rect(clip, color)`.
 *
 * @param context The backend's context.
 * @param rect    Placed rounded rectangle in list coordinates.
 * @param clip    Visible region cut by damage and clips.
 * @param radius  Corner radius in pixels.
 * @param color   `0xRRGGBBAA`.
 */
typedef lh_void(lh_draw_backend_fill_round_fn)(lh_ptr context, const lh_math_rect_t *rect,
                                               const lh_math_rect_t *clip, lh_u16_t radius,
                                               lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_FILL_ROUND_FN_H */
