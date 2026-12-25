/**
 * @file fn.h
 * @brief Function type ::lh_draw_backend_border_fn.
 */

#ifndef LH_DRAW_BACKEND_BORDER_FN_H
#define LH_DRAW_BACKEND_BORDER_FN_H

#include <lh/core/math/rect.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_backend_border_fn
 * @brief Draw an inner rectangular border of @p thickness pixels around @p rect
 *        with @p color, clipped to @p clip.
 *
 * @p rect is the placed rectangle in list coordinates; @p clip is the non-empty
 * intersection of @p rect with damage and open clips. When this slot is
 * ::lh_null, the machine decomposes the border into up to four `fill_rect`
 * calls clipped to @p clip.
 *
 * @param context   The backend's context.
 * @param rect      Placed rectangle in list coordinates.
 * @param clip      Visible region cut by damage and clips.
 * @param thickness Border width in pixels.
 * @param color     `0xRRGGBBAA`.
 */
typedef lh_void(lh_draw_backend_border_fn)(lh_ptr context, const lh_math_rect_t *rect,
                                           const lh_math_rect_t *clip, lh_u16_t thickness,
                                           lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_BORDER_FN_H */
