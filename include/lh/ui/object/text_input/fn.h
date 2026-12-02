/** @file fn.h @brief Handle one Unicode scalar sent to a focused UI object.
 * Return ::lh_bool_true when the object consumed the scalar.
 */

#ifndef LH_UI_OBJECT_TEXT_INPUT_FN_H
#define LH_UI_OBJECT_TEXT_INPUT_FN_H

#include <lh/core/bool.h>
#include <lh/core/compiler/extern/c.h>

struct lh_ui_object;

LH_COMPILER_EXTERN_C_BEGIN

typedef lh_bool_t(lh_ui_object_text_input_fn)(struct lh_ui_object *object, lh_u32_t codepoint);

LH_COMPILER_EXTERN_C_END

#endif
