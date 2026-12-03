/**
 * @file fn.h
 * @brief Function type ::lh_draw_backend_begin_fn.
 */

#ifndef LH_DRAW_BACKEND_BEGIN_FN_H
#define LH_DRAW_BACKEND_BEGIN_FN_H

#include <lh/core/math/rect.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_backend_begin_fn
 * @brief A frame starts: the machine is about to play a list over @p damage.
 *
 * Optional: without it a frame starts with no call. ::lh_draw_backend_end_fn
 * follows every call of it.
 *
 * @param context The backend's context.
 * @param damage  The region this frame redraws, in list coordinates; nothing
 *                outside it is drawn. Valid only during the call.
 */
typedef lh_void(lh_draw_backend_begin_fn)(lh_ptr context, const lh_math_rect_t *damage);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_BEGIN_FN_H */
