/**
 * @file fn.h
 * @brief ::lh_ui_animation_value_changed_fn - receives an interpolated value.
 */
#ifndef LH_UI_ANIMATION_VALUE_CHANGED_FN_H
#define LH_UI_ANIMATION_VALUE_CHANGED_FN_H

#include <lh/core/numeric/fixed/types.h>

struct lh_ui_animation;
typedef void lh_ui_animation_value_changed_fn(void *context,
                                              struct lh_ui_animation *animation,
                                              lh_u16_t value);

#endif
