/**
 * @file fn.h
 * @brief Function type ::lh_draw_backend_blit_mask_fn.
 */

#ifndef LH_DRAW_BACKEND_BLIT_MASK_FN_H
#define LH_DRAW_BACKEND_BLIT_MASK_FN_H

#include <lh/core/draw/mask.h>
#include <lh/core/math/rect.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_backend_blit_mask_fn
 * @brief Composite an 8-bit coverage mask sub-rectangle with a colour.
 *
 * The machine has already placed and cut the destination. @p src is the
 * matching sub-rectangle of @p mask and @p dst is the non-empty destination
 * rectangle on screen. Both pointers are valid only during the call.
 *
 * @param context The backend's context.
 * @param mask    The non-owned coverage mask selected by the command.
 * @param src     The mask sub-rectangle matching @p dst.
 * @param dst     The placed destination rectangle, cut by damage and clips.
 * @param color   The tint colour `0xRRGGBBAA` modulated by mask coverage.
 */
typedef lh_void(lh_draw_backend_blit_mask_fn)(lh_ptr context, const lh_draw_mask_t *mask,
                                              const lh_math_rect_t *src, const lh_math_rect_t *dst,
                                              lh_u32_t color);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_BLIT_MASK_FN_H */
