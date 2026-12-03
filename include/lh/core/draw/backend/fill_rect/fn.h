/**
 * @file fn.h
 * @brief Function type ::lh_draw_backend_fill_rect_fn.
 */

#ifndef LH_DRAW_BACKEND_FILL_RECT_FN_H
#define LH_DRAW_BACKEND_FILL_RECT_FN_H

#include <lh/core/math/rect.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_backend_fill_rect_fn
 * @brief Fill @p rect with @p color.
 *
 * Required. The machine has already done the placing: @p rect is in list
 * coordinates (the translate applied), cut by the open clip and by the
 * damage, and never empty. The backend only covers it.
 *
 * @param context The backend's context.
 * @param rect    The pixels to cover; valid only during the call.
 * @param color   `0xRRGGBBAA`. What alpha means (blend, ignore, a palette
 *                index lookup) is the backend's.
 */
typedef lh_void(lh_draw_backend_fill_rect_fn)(lh_ptr context, const lh_math_rect_t *rect,
                                              lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_FILL_RECT_FN_H */
