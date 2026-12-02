/**
 * @file ease.h
 * @brief Map normalized animation progress through an easing curve.
 */

#ifndef LH_UI_ANIMATION_EASE_H
#define LH_UI_ANIMATION_EASE_H

#include <lh/core/numeric/fixed/types.h>
#include <lh/ui/animation/easing.h>
#include <lh/core/compiler/extern/c.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Apply an easing curve to progress in the inclusive 0..255 range.
 *
 * Linear and quadratic in, out, and in-out curves preserve both endpoints.
 * Invalid curve values return the input unchanged.
 */
lh_u8_t
lh_ui_animation_ease(lh_u8_t progress, lh_ui_animation_easing_t easing);

LH_COMPILER_EXTERN_C_END

#endif
