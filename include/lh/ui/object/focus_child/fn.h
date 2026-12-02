/** @file fn.h @brief Called when an object inside a class scope receives focus. */
#ifndef LH_UI_OBJECT_FOCUS_CHILD_FN_H
#define LH_UI_OBJECT_FOCUS_CHILD_FN_H

#include <lh/core/compiler/extern/c.h>

struct lh_ui_object;

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_object_focus_child_fn)(struct lh_ui_object *scope, struct lh_ui_object *focused);

LH_COMPILER_EXTERN_C_END

#endif
