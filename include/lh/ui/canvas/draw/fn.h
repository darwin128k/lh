/** @file fn.h @brief Function type used to draw a UI canvas. */
#ifndef LH_UI_CANVAS_DRAW_FN_H
#define LH_UI_CANVAS_DRAW_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>

struct lh_ui_painter;

struct lh_math_rect;

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_canvas_draw_fn)(void *context, struct lh_ui_painter *painter,
                                   const struct lh_math_rect *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
