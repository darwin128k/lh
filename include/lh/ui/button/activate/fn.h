/** @file fn.h @brief User callback invoked when a button is activated. */
#ifndef LH_UI_BUTTON_ACTIVATE_FN_H
#define LH_UI_BUTTON_ACTIVATE_FN_H

#include <lh/core/compiler/extern/c.h>

struct lh_ui_button;

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_button_activate_fn)(void *context, struct lh_ui_button *button);

LH_COMPILER_EXTERN_C_END

#endif
