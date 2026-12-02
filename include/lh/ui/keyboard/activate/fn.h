/** @file fn.h @brief Function type for activating a virtual-keyboard key. */
#ifndef LH_UI_KEYBOARD_ACTIVATE_FN_H
#define LH_UI_KEYBOARD_ACTIVATE_FN_H
#include <lh/core/numeric/fixed/types.h>
struct lh_ui_keyboard;
typedef void lh_ui_keyboard_activate_fn(void *context, struct lh_ui_keyboard *keyboard,
                                       lh_u32_t value);
#endif
