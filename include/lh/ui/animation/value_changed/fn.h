/**
 * @file fn.h
 * @brief ::lh_ui_animation_value_changed_fn - receives an interpolated value.
 */

#ifndef LH_UI_ANIMATION_VALUE_CHANGED_FN_H
#define LH_UI_ANIMATION_VALUE_CHANGED_FN_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/core/compiler/extern/c.h>

struct lh_ui_animation;

LH_COMPILER_EXTERN_C_BEGIN

typedef void(lh_ui_animation_value_changed_fn)(void *context, struct lh_ui_animation *animation,
                                               lh_u16_t value);

LH_COMPILER_EXTERN_C_END

#endif
