/**
 * @file fn.h
 * @brief Function type ::lh_draw_backend_blit_fn.
 */

#ifndef LH_DRAW_BACKEND_BLIT_FN_H
#define LH_DRAW_BACKEND_BLIT_FN_H

#include <lh/core/draw/image.h>
#include <lh/core/math/rect.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_backend_blit_fn
 * @brief Draw an image sub-rectangle into a destination rectangle.
 *
 * The machine has already placed and cut the destination. @p src is the
 * matching sub-rectangle of @p image and @p dst is the non-empty destination
 * rectangle on screen. Both pointers are valid only during the call.
 *
 * @param context The backend's context.
 * @param image   The non-owned image selected by the display-list command.
 * @param src     The image sub-rectangle matching @p dst.
 * @param dst     The placed destination rectangle, cut by damage and clips.
 */
typedef lh_void(lh_draw_backend_blit_fn)(lh_ptr context, const lh_draw_image_t *image,
                                         const lh_math_rect_t *src, const lh_math_rect_t *dst);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_BLIT_FN_H */
