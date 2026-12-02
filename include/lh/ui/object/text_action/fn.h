/** @file fn.h @brief Handle a platform-neutral text editing command. */
#ifndef LH_UI_OBJECT_TEXT_ACTION_FN_H
#define LH_UI_OBJECT_TEXT_ACTION_FN_H

#include <lh/core/bool.h>
#include <lh/ui/input/text/action.h>
#include <lh/core/compiler/extern/c.h>

struct lh_ui_object;

LH_COMPILER_EXTERN_C_BEGIN

typedef lh_bool_t(lh_ui_object_text_action_fn)(struct lh_ui_object *object, lh_u8_t action);

LH_COMPILER_EXTERN_C_END

#endif
