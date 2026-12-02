/** @file fn.h @brief Function type for activating a virtual-keyboard key. */
#ifndef LH_UI_KEYBOARD_ACTIVATE_FN_H
#define LH_UI_KEYBOARD_ACTIVATE_FN_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/core/compiler/extern/c.h>

struct lh_ui_keyboard;

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_keyboard_activate_fn)(void *context, struct lh_ui_keyboard *keyboard,
                                         lh_u32_t value);

LH_COMPILER_EXTERN_C_END

#endif
