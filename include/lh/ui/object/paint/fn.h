/**
 * @file fn.h
 * @brief Paint function type for a UI object class.
 */
#ifndef LH_UI_OBJECT_PAINT_FN_H
#define LH_UI_OBJECT_PAINT_FN_H
#include <lh/core/bool.h>
struct lh_ui_object;
struct lh_ui_painter;
struct lh_ui_rect;
typedef void lh_ui_object_paint_fn(const struct lh_ui_object *self, struct lh_ui_painter *painter,
                                   const struct lh_ui_rect *bounds, lh_bool_t focused);
#endif
