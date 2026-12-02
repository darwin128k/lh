/** @file ease.c @brief Normalized scalar easing curves. */

#include <lh/ui/animation/ease.h>

lh_u8_t
lh_ui_animation_ease(lh_u8_t progress, lh_ui_animation_easing_t easing)
{
    lh_u32_t square;

    if (easing == LH_UI_ANIMATION_EASING_LINEAR)
    {
        return progress;
    }
    if (easing == LH_UI_ANIMATION_EASING_IN)
    {
        return (lh_u8_t)(((lh_u16_t)progress * progress + 127u) / 255u);
    }
    if (easing == LH_UI_ANIMATION_EASING_OUT)
    {
        lh_u16_t inverse = (lh_u16_t)(255u - progress);
        square = ((lh_u32_t)inverse * inverse + 127u) / 255u;
        return (lh_u8_t)(255u - square);
    }
    if (easing != LH_UI_ANIMATION_EASING_IN_OUT)
    {
        return progress;
    }

    if (progress < 128u)
    {
        return (lh_u8_t)(((lh_u32_t)2u * progress * progress + 127u) / 255u);
    }
    {
        lh_u16_t inverse = (lh_u16_t)(255u - progress);
        square = ((lh_u32_t)2u * inverse * inverse + 127u) / 255u;
        return (lh_u8_t)(255u - square);
    }
}
