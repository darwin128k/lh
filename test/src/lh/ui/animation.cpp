extern "C"
{
#include <lh/ui/animation.h>
}

#include <gtest/gtest.h>

#include <utility>
#include <vector>

namespace
{
struct animation_log
{
    std::vector<std::pair<lh_u32_t, lh_u16_t>> values;
};

void
record_value(void *context, lh_ui_animation_t *animation, lh_u16_t value)
{
    auto *log = static_cast<animation_log *>(context);
    log->values.emplace_back(lh_ui_animation_get_started_at(animation), value);
}
} // namespace

TEST(lh_ui_animation, linearly_updates_only_changed_values_and_finishes_exactly)
{
    lh_ui_animation_t animation;
    animation_log log;
    lh_ui_animation_init(&animation);

    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 10, 110, 100, 500,
                                          LH_UI_ANIMATION_EASING_LINEAR, record_value, &log));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 10);
    EXPECT_TRUE(lh_ui_animation_is_running(&animation));
    EXPECT_TRUE(lh_ui_animation_update(&animation, 525));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 35);
    EXPECT_TRUE(lh_ui_animation_update(&animation, 525));
    EXPECT_EQ(log.values.size(), 2u);
    EXPECT_FALSE(lh_ui_animation_update(&animation, 600));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 110);
    EXPECT_FALSE(lh_ui_animation_is_running(&animation));
    ASSERT_EQ(log.values.size(), 3u);
    EXPECT_EQ(log.values[0].second, 10);
    EXPECT_EQ(log.values[1].second, 35);
    EXPECT_EQ(log.values[2].second, 110);
}

TEST(lh_ui_animation, supports_reverse_values_and_clock_wraparound)
{
    lh_ui_animation_t animation;
    lh_ui_animation_init(&animation);

    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 100, 0, 32, 0xFFFFFFF0u,
                                          LH_UI_ANIMATION_EASING_LINEAR, nullptr, nullptr));
    EXPECT_TRUE(lh_ui_animation_update(&animation, 0x00000000u));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 50);
    EXPECT_FALSE(lh_ui_animation_update(&animation, 0x00000010u));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 0);
}

TEST(lh_ui_animation, easing_curves_order_midpoint_progress)
{
    lh_ui_animation_t animation;
    lh_ui_animation_init(&animation);

    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 0, 100, 100, 0, LH_UI_ANIMATION_EASING_IN,
                                          nullptr, nullptr));
    EXPECT_TRUE(lh_ui_animation_update(&animation, 50));
    const lh_u16_t ease_in = lh_ui_animation_get_value(&animation);
    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 0, 100, 100, 0, LH_UI_ANIMATION_EASING_OUT,
                                          nullptr, nullptr));
    EXPECT_TRUE(lh_ui_animation_update(&animation, 50));
    const lh_u16_t ease_out = lh_ui_animation_get_value(&animation);
    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 0, 100, 100, 0, LH_UI_ANIMATION_EASING_IN_OUT,
                                          nullptr, nullptr));
    EXPECT_TRUE(lh_ui_animation_update(&animation, 50));
    const lh_u16_t ease_in_out = lh_ui_animation_get_value(&animation);

    EXPECT_LT(ease_in, 50);
    EXPECT_GT(ease_out, 50);
    EXPECT_NEAR(ease_in_out, 50, 1);
}

TEST(lh_ui_animation, zero_duration_finishes_immediately_and_stop_keeps_value)
{
    lh_ui_animation_t animation;
    animation_log log;
    lh_ui_animation_init(&animation);

    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 4, 9, 0, 100, LH_UI_ANIMATION_EASING_LINEAR,
                                          record_value, &log));
    EXPECT_FALSE(lh_ui_animation_is_running(&animation));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 9);
    ASSERT_EQ(log.values.size(), 1u);
    EXPECT_EQ(log.values[0].second, 9);

    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 0, 100, 10, 200,
                                          LH_UI_ANIMATION_EASING_LINEAR, nullptr, nullptr));
    EXPECT_TRUE(lh_ui_animation_update(&animation, 204));
    lh_ui_animation_stop(&animation);
    EXPECT_FALSE(lh_ui_animation_update(&animation, 210));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 40);
}

TEST(lh_ui_animation, rejects_unknown_easing_without_changing_current_track)
{
    lh_ui_animation_t animation;
    lh_ui_animation_init(&animation);
    ASSERT_TRUE(lh_ui_animation_try_start(&animation, 1, 5, 10, 30, LH_UI_ANIMATION_EASING_LINEAR,
                                          nullptr, nullptr));

    EXPECT_FALSE(lh_ui_animation_try_start(&animation, 8, 2, 1, 10, LH_UI_ANIMATION_EASING_END,
                                           nullptr, nullptr));
    EXPECT_TRUE(lh_ui_animation_is_running(&animation));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 1);
    EXPECT_TRUE(lh_ui_animation_update(&animation, 35));
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 3);
}

TEST(lh_ui_animation, level_one_accessors_round_trip_each_track_field)
{
    lh_ui_animation_t animation;
    animation_log log;
    lh_ui_animation_init(&animation);

    lh_ui_animation_set_value_changed(&animation, record_value);
    lh_ui_animation_set_context(&animation, &log);
    lh_ui_animation_set_started_at(&animation, 17);
    lh_ui_animation_set_from(&animation, 3);
    lh_ui_animation_set_to(&animation, 23);
    lh_ui_animation_set_value(&animation, 7);
    lh_ui_animation_set_duration(&animation, 31);
    lh_ui_animation_set_easing(&animation, LH_UI_ANIMATION_EASING_OUT);
    lh_ui_animation_set_running(&animation, lh_bool_true);

    EXPECT_EQ(lh_ui_animation_get_value_changed(&animation), record_value);
    EXPECT_EQ(lh_ui_animation_get_context(&animation), &log);
    EXPECT_EQ(lh_ui_animation_get_context_mut(&animation), &log);
    EXPECT_EQ(lh_ui_animation_get_started_at(&animation), 17u);
    EXPECT_EQ(lh_ui_animation_get_from(&animation), 3);
    EXPECT_EQ(lh_ui_animation_get_to(&animation), 23);
    EXPECT_EQ(lh_ui_animation_get_value(&animation), 7);
    EXPECT_EQ(lh_ui_animation_get_duration(&animation), 31);
    EXPECT_EQ(lh_ui_animation_get_easing(&animation), LH_UI_ANIMATION_EASING_OUT);
    EXPECT_TRUE(lh_ui_animation_is_running(&animation));
}
