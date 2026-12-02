/** @file fn.h @brief Local directional-input and focus traversal handler. */
#ifndef LH_UI_OBJECT_FOCUS_MOVE_FN_H
#define LH_UI_OBJECT_FOCUS_MOVE_FN_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/numeric/fixed/types.h>

struct lh_ui_object;

LH_COMPILER_EXTERN_C_BEGIN

typedef struct lh_ui_object *(lh_ui_object_focus_move_fn)(struct lh_ui_object * scope,
                                                          const struct lh_ui_object *focused,
                                                          lh_u8_t direction);

LH_COMPILER_EXTERN_C_END

#endif
