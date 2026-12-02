/** @file fn.h @brief Handle a semantic cancel action in an object scope. */
#ifndef LH_UI_OBJECT_CANCEL_FN_H
#define LH_UI_OBJECT_CANCEL_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>

struct lh_ui_object;

struct lh_ui_scene;

LH_COMPILER_EXTERN_C_BEGIN

typedef lh_bool_t(lh_ui_object_cancel_fn)(struct lh_ui_scene *scene, struct lh_ui_object *scope);

LH_COMPILER_EXTERN_C_END

#endif
