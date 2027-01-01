/**
 * @file state.c
 * @brief The translate and the clips of a display list.
 */

#include <lh/core/draw/state.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_math_rect_t
state_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_void
draw_state_starts_with_no_translate_and_no_clip(lh_test_t *test)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t box = state_rect(-3, 4, 5, 6);

    lh_test_check_eq(test, lh_draw_state_get_clip_top(&state), lh_null);
    lh_math_rect_t out;
    lh_test_require(test, lh_draw_state_try_measure(&state, &box, &out));
    lh_test_check(test, lh_math_rect_eq(&out, &box));
}

lh_void
draw_state_measure_moves_then_cuts(lh_test_t *test)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t area = state_rect(0, 0, 10, 10);
    const lh_math_rect_t wide = state_rect(-5, 5, 100, 2);

    lh_draw_state_translate(&state, 100, 200);
    lh_draw_state_clip(&state, &area);
    lh_math_rect_t out;
    lh_test_require(test, lh_draw_state_try_measure(&state, &wide, &out));
    const lh_math_rect_t expected = state_rect(100, 205, 10, 2);
    lh_test_check(test, lh_math_rect_eq(&out, &expected));
}

lh_void
draw_state_a_clip_is_cut_by_the_one_before_and_unclip_restores_it(lh_test_t *test)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t outer = state_rect(0, 0, 10, 10);
    const lh_math_rect_t inner = state_rect(5, 5, 10, 10);

    lh_draw_state_clip(&state, &outer);
    lh_draw_state_clip(&state, &inner);
    const lh_math_rect_t both = state_rect(5, 5, 5, 5);
    lh_test_check(test, lh_math_rect_eq(lh_draw_state_get_clip_top(&state), &both));
    lh_draw_state_unclip(&state);
    lh_test_check(test, lh_math_rect_eq(lh_draw_state_get_clip_top(&state), &outer));
    lh_draw_state_unclip(&state);
    lh_test_check(test, !lh_draw_state_can_unclip(&state));
    lh_test_check(test, !lh_draw_state_try_unclip(&state));
}

lh_void
draw_state_what_leaves_s16_is_refused_and_changes_nothing(lh_test_t *test)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t near_edge = state_rect(32000, 0, 1, 1);
    lh_math_rect_t out = state_rect(1, 2, 3, 4);
    const lh_math_rect_t untouched = out;

    lh_test_check(test, !lh_draw_state_can_translate(&state, 40000, 0));
    lh_draw_state_translate(&state, 1000, 0);
    lh_test_check(test, !lh_draw_state_try_translate(&state, 32000, 0));
    lh_test_check_eq(test, lh_math_point_get_x(lh_draw_state_get_origin(&state)), 1000);
    lh_test_check(test, !lh_draw_state_try_measure(&state, &near_edge, &out));
    lh_test_check(test, lh_math_rect_eq(&out, &untouched));
    lh_test_check(test, !lh_draw_state_try_clip(&state, &near_edge));
    lh_test_check_eq(test, lh_draw_state_get_clip_depth(&state), 0u);
}

lh_void
draw_state_holds_at_most_its_depth_of_clips(lh_test_t *test)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t box = state_rect(0, 0, 1, 1);

    for (lh_usize_t i = 0; i < LH_DRAW_STATE_CLIP_DEPTH; ++i)
    {
        lh_test_require(test, lh_draw_state_try_clip(&state, &box));
    }
    lh_test_check(test, !lh_draw_state_can_clip(&state, &box));
    lh_test_check(test, !lh_draw_state_try_clip(&state, &box));
}

lh_void
draw_state_apply_runs_state_commands_and_leaves_the_rest(lh_test_t *test)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t box = state_rect(0, 0, 4, 4);
    lh_draw_command_t command;

    lh_draw_command_init_translate(&command, 2, 3);
    lh_test_require(test, lh_draw_state_can_apply(&state, &command));
    lh_test_require(test, lh_draw_state_try_apply(&state, &command));
    lh_test_check_eq(test, lh_math_point_get_y(lh_draw_state_get_origin(&state)), 3);

    lh_draw_command_init_clip(&command, &box);
    lh_test_require(test, lh_draw_state_try_apply(&state, &command));
    const lh_math_rect_t moved = state_rect(2, 3, 4, 4);
    lh_test_check(test, lh_math_rect_eq(lh_draw_state_get_clip_top(&state), &moved));

    lh_draw_command_init_fill_rect(&command, &box, 0U);
    lh_test_check(test, lh_draw_state_try_apply(&state, &command));
    lh_test_check_eq(test, lh_draw_state_get_clip_depth(&state), 1u);

    lh_draw_command_init_unclip(&command);
    lh_test_require(test, lh_draw_state_try_apply(&state, &command));
    lh_test_check(test, !lh_draw_state_can_apply(&state, &command));
    lh_test_check(test, !lh_draw_state_try_apply(&state, &command));
}

lh_void
draw_state_checked_forms_fail_where_try_forms_refuse(lh_test_t *test)
{
    lh_draw_state_t state;
    lh_draw_state_init(&state);
    const lh_math_rect_t wide = state_rect(0, 0, 40000, 1);

    lh_test_check_death(test, lh_draw_state_translate(&state, 40000, 0));
    lh_test_check_death(test, lh_draw_state_clip(&state, &wide));
    lh_test_check_death(test, lh_draw_state_unclip(&state));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_state, starts_with_no_translate_and_no_clip),
    lh_test_entry_of(draw_state, measure_moves_then_cuts),
    lh_test_entry_of(draw_state, a_clip_is_cut_by_the_one_before_and_unclip_restores_it),
    lh_test_entry_of(draw_state, what_leaves_s16_is_refused_and_changes_nothing),
    lh_test_entry_of(draw_state, holds_at_most_its_depth_of_clips),
    lh_test_entry_of(draw_state, apply_runs_state_commands_and_leaves_the_rest),
    lh_test_entry_of(draw_state, checked_forms_fail_where_try_forms_refuse),
};

const lh_test_list_t lh_core_draw_state_tests = lh_test_list_initializer(entries);
