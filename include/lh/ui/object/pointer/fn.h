/** @file fn.h @brief Pointer-event handler type for an interactive widget. */
#ifndef LH_UI_OBJECT_POINTER_FN_H
#define LH_UI_OBJECT_POINTER_FN_H

#include <lh/core/bool.h>
#include <lh/ui/input/pointer.h>

struct lh_ui_object;
struct lh_ui_scene;
typedef lh_bool_t lh_ui_object_pointer_fn(struct lh_ui_scene *scene,
                                          struct lh_ui_object *handler,
                                          struct lh_ui_object *target,
                                          lh_u8_t pointer_id,
                                          lh_ui_pointer_action_t action,
                                          lh_s16_t x, lh_s16_t y);

#endif
