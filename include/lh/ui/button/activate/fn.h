/** @file fn.h @brief User callback invoked when a button is activated. */
#ifndef LH_UI_BUTTON_ACTIVATE_FN_H
#define LH_UI_BUTTON_ACTIVATE_FN_H
struct lh_ui_button;
typedef void lh_ui_button_activate_fn(void *context, struct lh_ui_button *button);
#endif
