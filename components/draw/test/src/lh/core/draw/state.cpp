/**
 * @file state.cpp
 * @brief The translate and the clips of a display list.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/state.h>
#include <lh/expect/death.h>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

} // namespace

TEST(draw_state, starts_with_no_translate_and_no_clip)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t box = rect(-3, 4, 5, 6);

    EXPECT_EQ(lh_draw_state_get_clip_top(&state), nullptr);
    lh_math_rect_t out;
    ASSERT_TRUE(lh_draw_state_try_measure(&state, &box, &out));
    EXPECT_TRUE(lh_math_rect_eq(&out, &box));
}

TEST(draw_state, measure_moves_then_cuts)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t area = rect(0, 0, 10, 10);
    const lh_math_rect_t wide = rect(-5, 5, 100, 2);

    lh_draw_state_translate(&state, 100, 200);
    lh_draw_state_clip(&state, &area);
    lh_math_rect_t out;
    ASSERT_TRUE(lh_draw_state_try_measure(&state, &wide, &out));
    const lh_math_rect_t expected = rect(100, 205, 10, 2);
    EXPECT_TRUE(lh_math_rect_eq(&out, &expected));
}

TEST(draw_state, a_clip_is_cut_by_the_one_before_and_unclip_restores_it)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t outer = rect(0, 0, 10, 10);
    const lh_math_rect_t inner = rect(5, 5, 10, 10);

    lh_draw_state_clip(&state, &outer);
    lh_draw_state_clip(&state, &inner);
    const lh_math_rect_t both = rect(5, 5, 5, 5);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_state_get_clip_top(&state), &both));
    lh_draw_state_unclip(&state);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_state_get_clip_top(&state), &outer));
    lh_draw_state_unclip(&state);
    EXPECT_FALSE(lh_draw_state_can_unclip(&state));
    EXPECT_FALSE(lh_draw_state_try_unclip(&state));
}

TEST(draw_state, what_leaves_s16_is_refused_and_changes_nothing)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t near_edge = rect(32000, 0, 1, 1);
    lh_math_rect_t out = rect(1, 2, 3, 4);
    const lh_math_rect_t untouched = out;

    EXPECT_FALSE(lh_draw_state_can_translate(&state, 40000, 0));
    lh_draw_state_translate(&state, 1000, 0);
    EXPECT_FALSE(lh_draw_state_try_translate(&state, 32000, 0));
    EXPECT_EQ(lh_math_point_get_x(lh_draw_state_get_origin(&state)), 1000);
    EXPECT_FALSE(lh_draw_state_try_measure(&state, &near_edge, &out));
    EXPECT_TRUE(lh_math_rect_eq(&out, &untouched));
    EXPECT_FALSE(lh_draw_state_try_clip(&state, &near_edge));
    EXPECT_EQ(lh_draw_state_get_clip_depth(&state), 0u);
}

TEST(draw_state, holds_at_most_its_depth_of_clips)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t box = rect(0, 0, 1, 1);

    for (lh_usize_t i = 0; i < LH_DRAW_STATE_CLIP_DEPTH; ++i)
    {
        ASSERT_TRUE(lh_draw_state_try_clip(&state, &box));
    }
    EXPECT_FALSE(lh_draw_state_can_clip(&state, &box));
    EXPECT_FALSE(lh_draw_state_try_clip(&state, &box));
}

TEST(draw_state, apply_runs_state_commands_and_leaves_the_rest)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t box = rect(0, 0, 4, 4);
    lh_draw_command_t command;

    lh_draw_command_init_translate(&command, 2, 3);
    ASSERT_TRUE(lh_draw_state_can_apply(&state, &command));
    ASSERT_TRUE(lh_draw_state_try_apply(&state, &command));
    EXPECT_EQ(lh_math_point_get_y(lh_draw_state_get_origin(&state)), 3);

    lh_draw_command_init_clip(&command, &box);
    ASSERT_TRUE(lh_draw_state_try_apply(&state, &command));
    const lh_math_rect_t moved = rect(2, 3, 4, 4);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_state_get_clip_top(&state), &moved));

    lh_draw_command_init_fill_rect(&command, &box, 0U);
    EXPECT_TRUE(lh_draw_state_try_apply(&state, &command));
    EXPECT_EQ(lh_draw_state_get_clip_depth(&state), 1u);

    lh_draw_command_init_unclip(&command);
    ASSERT_TRUE(lh_draw_state_try_apply(&state, &command));
    EXPECT_FALSE(lh_draw_state_can_apply(&state, &command));
    EXPECT_FALSE(lh_draw_state_try_apply(&state, &command));
}

TEST(draw_state, checked_forms_fail_where_try_forms_refuse)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t wide = rect(0, 0, 40000, 1);

    LH_EXPECT_CHECK_DEATH(lh_draw_state_translate(&state, 40000, 0));
    LH_EXPECT_CHECK_DEATH(lh_draw_state_clip(&state, &wide));
    LH_EXPECT_CHECK_DEATH(lh_draw_state_unclip(&state));
}
