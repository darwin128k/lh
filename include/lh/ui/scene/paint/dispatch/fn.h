/** @file fn.h @brief Scene-level object-paint dispatch function type. */
#ifndef LH_UI_SCENE_PAINT_DISPATCH_FN_H
#define LH_UI_SCENE_PAINT_DISPATCH_FN_H

#include <lh/ui/object/paint/cb.h>

struct lh_ui_object;
struct lh_ui_painter;

struct lh_math_rect;

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_scene_paint_dispatch_fn)(void *context, lh_ui_object_paint_cb paint,
                                            const struct lh_ui_object *object,
                                            struct lh_ui_painter *painter,
                                            const struct lh_math_rect *bounds, lh_bool_t focused);

LH_COMPILER_EXTERN_C_END

#endif
