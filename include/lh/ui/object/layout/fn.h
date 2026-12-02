/** @file fn.h @brief Function type for an object class layout operation. */
#ifndef LH_UI_OBJECT_LAYOUT_FN_H
#define LH_UI_OBJECT_LAYOUT_FN_H

#include <lh/core/compiler/extern/c.h>

struct lh_ui_object;

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_object_layout_fn)(struct lh_ui_object *object);

LH_COMPILER_EXTERN_C_END

#endif
