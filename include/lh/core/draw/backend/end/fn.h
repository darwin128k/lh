/**
 * @file fn.h
 * @brief Function type ::lh_draw_backend_end_fn.
 */

#ifndef LH_DRAW_BACKEND_END_FN_H
#define LH_DRAW_BACKEND_END_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/ptr.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @typedef lh_draw_backend_end_fn
 * @brief The frame begun by ::lh_draw_backend_begin_fn is over.
 *
 * Optional: without it a frame ends with no call. It is called also when the
 * list turned out broken and the machine stopped early: what was drawn stays.
 * Whether and how the frame is shown (regions or the whole target) is the
 * backend's choice.
 *
 * @param context The backend's context.
 */
typedef lh_void(lh_draw_backend_end_fn)(lh_ptr context);

LH_COMPILER_EXTERN_C_END

#endif /* LH_DRAW_BACKEND_END_FN_H */
