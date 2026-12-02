/** @file fn.h @brief Value-change callback for a checkbox. */
#ifndef LH_UI_CHECKBOX_CHANGED_FN_H
#define LH_UI_CHECKBOX_CHANGED_FN_H
#include <lh/core/bool.h>
struct lh_ui_checkbox;
typedef void lh_ui_checkbox_changed_fn(void *context, struct lh_ui_checkbox *checkbox,
                                       lh_bool_t checked);
#endif
