extern "C"
{
#include <lh/ui/animation/ease.h>
}

#include <gtest/gtest.h>

TEST(lh_ui_animation_ease, preserves_endpoints_for_every_curve)
{
    for (lh_ui_animation_easing_t easing = LH_UI_ANIMATION_EASING_LINEAR;
         easing < LH_UI_ANIMATION_EASING_END;
         easing = static_cast<lh_ui_animation_easing_t>(easing + 1))
    {
        EXPECT_EQ(lh_ui_animation_ease(0, easing), 0);
        EXPECT_EQ(lh_ui_animation_ease(255, easing), 255);
    }
}

TEST(lh_ui_animation_ease, curves_are_ordered_and_invalid_values_are_identity)
{
    const lh_u8_t progress = 64;
    const lh_u8_t ease_in = lh_ui_animation_ease(progress, LH_UI_ANIMATION_EASING_IN);
    const lh_u8_t linear = lh_ui_animation_ease(progress, LH_UI_ANIMATION_EASING_LINEAR);
    const lh_u8_t ease_out = lh_ui_animation_ease(progress, LH_UI_ANIMATION_EASING_OUT);

    EXPECT_LT(ease_in, linear);
    EXPECT_LT(linear, ease_out);
    EXPECT_EQ(lh_ui_animation_ease(progress, LH_UI_ANIMATION_EASING_END), progress);
}
