/** @file fn.h @brief Value-change notification for a slider. */
#ifndef LH_UI_SLIDER_CHANGED_FN_H
#define LH_UI_SLIDER_CHANGED_FN_H
#include <lh/core/numeric/fixed/types.h>
struct lh_ui_slider;
typedef void lh_ui_slider_changed_fn(void *context, struct lh_ui_slider *slider,
                                     lh_u16_t value);
#endif
