/**
 * @file canvas.c
 * @brief Recording commands into a display list.
 */

#include <lh/core/draw/canvas.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_math_rect_t
canvas_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* A canvas over its own byte array. */
struct recording
{
    lh_array_t target;
    lh_draw_canvas_t canvas;
};

typedef struct recording recording_t;

lh_test_block_t
recording_stored(const recording_t *self)
{
    const lh_byte_t *begin = (const lh_byte_t *)lh_array_get_begin(&self->target);
    return lh_test_block_from(begin, lh_array_get_size(&self->target));
}

/* The ink written into the header of the chunk that starts at @p at. */

lh_math_rect_t
recording_ink_at(lh_test_t *test, const recording_t *self, lh_usize_t at)
{
    lh_draw_chunk_header_t header;
    const lh_byte_t *begin = (const lh_byte_t *)lh_array_get_begin(&self->target);
    lh_test_check(test, lh_draw_chunk_header_try_unpack(&header, begin + at));
    return *lh_draw_chunk_header_get_ink(&header);
}

lh_void
recording_init(recording_t *self)
{
    const recording_t zero = {0};

    *self = zero;

    lh_array_init(&self->target, 1U);
    lh_draw_canvas_init(&self->canvas, &self->target);
}

lh_void
recording_deinit(recording_t *self)
{
    lh_array_deinit(&self->target);
}

lh_void
draw_canvas_one_fill_is_a_header_and_a_command_byte_for_byte(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t box = canvas_rect(1, 2, 3, 4);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&r.canvas, &box, 0x11223344U);
    lh_draw_canvas_end_chunk(&r.canvas);

    lh_test_check_block_eq(
        test, recording_stored(&r),
        (lh_test_block_of(0x0D, 0x00,                                     /* 13 bytes */
                          0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x04, 0x00, /* ink */
                          0x01, 0x00,                                     /* opaque */
                          0x01,                                           /* fill_rect */
                          0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x04, 0x00, /* rect */
                          0x44, 0x33, 0x22, 0x11 /* color */)));
    lh_test_check(test, !lh_draw_canvas_is_open(&r.canvas));
    recording_deinit(&r);
}

lh_void
draw_canvas_the_ink_is_every_fill_moved_by_the_translate_and_cut_by_the_clip(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t area = canvas_rect(0, 0, 10, 10);
    const lh_math_rect_t wide = canvas_rect(-5, 5, 100, 2);
    const lh_math_rect_t dot = canvas_rect(2, 2, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_translate(&r.canvas, 100, 200);
    lh_draw_canvas_clip(&r.canvas, &area);
    lh_draw_canvas_fill_rect(&r.canvas, &wide, 0U);
    lh_draw_canvas_end_chunk(&r.canvas);

    const lh_math_rect_t clipped = canvas_rect(100, 205, 10, 2);
    lh_test_check(test, lh_math_rect_eq(lh_draw_canvas_get_ink(&r.canvas), &clipped));
    const lh_math_rect_t first_ink = recording_ink_at(test, &r, 0);
    lh_test_check(test, lh_math_rect_eq(&first_ink, &clipped));

    /* The translate and the clip outlive the chunk: the next one draws moved and cut. */
    const lh_usize_t second = lh_array_get_size(&r.target);
    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&r.canvas, &dot, 0U);
    lh_draw_canvas_unclip(&r.canvas);
    lh_draw_canvas_translate(&r.canvas, -100, -200);
    lh_draw_canvas_fill_rect(&r.canvas, &dot, 0U);
    lh_draw_canvas_end_chunk(&r.canvas);

    const lh_math_rect_t both = canvas_rect(2, 2, 101, 201);
    const lh_math_rect_t second_ink = recording_ink_at(test, &r, second);
    lh_test_check(test, lh_math_rect_eq(&second_ink, &both));
    lh_test_check_eq(test, lh_draw_state_get_clip_depth(lh_draw_canvas_get_state(&r.canvas)), 0u);
    recording_deinit(&r);
}

lh_void
draw_canvas_a_fill_cut_away_by_the_clip_adds_no_ink(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t area = canvas_rect(0, 0, 10, 10);
    const lh_math_rect_t outside = canvas_rect(50, 50, 5, 5);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_clip(&r.canvas, &area);
    lh_draw_canvas_fill_rect(&r.canvas, &outside, 0U);
    lh_test_check(test, lh_math_rect_is_empty(lh_draw_canvas_get_ink(&r.canvas)));
    lh_draw_canvas_end_chunk(&r.canvas);
    recording_deinit(&r);
}

lh_void
draw_canvas_nested_clips_cut_each_other(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t outer = canvas_rect(0, 0, 10, 10);
    const lh_math_rect_t inner = canvas_rect(5, 5, 10, 10);
    const lh_math_rect_t all = canvas_rect(-100, -100, 1000, 1000);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_clip(&r.canvas, &outer);
    lh_draw_canvas_clip(&r.canvas, &inner);
    lh_draw_canvas_fill_rect(&r.canvas, &all, 0U);

    const lh_math_rect_t both = canvas_rect(5, 5, 5, 5);
    lh_test_check(test, lh_math_rect_eq(lh_draw_canvas_get_ink(&r.canvas), &both));
    lh_test_check(
        test,
        lh_math_rect_eq(lh_draw_state_get_clip_top(lh_draw_canvas_get_state(&r.canvas)), &both));
    lh_draw_canvas_unclip(&r.canvas);
    lh_test_check(
        test,
        lh_math_rect_eq(lh_draw_state_get_clip_top(lh_draw_canvas_get_state(&r.canvas)), &outer));
    lh_draw_canvas_unclip(&r.canvas);
    lh_test_check_eq(test, lh_draw_state_get_clip_top(lh_draw_canvas_get_state(&r.canvas)),
                     lh_null);
    recording_deinit(&r);
}

lh_void
draw_canvas_out_of_order_calls_are_refused_and_store_nothing(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t box = canvas_rect(0, 0, 1, 1);

    lh_test_check(test, !lh_draw_canvas_try_fill_rect(&r.canvas, &box, 0U));
    lh_test_check(test, !lh_draw_canvas_try_translate(&r.canvas, 1, 1));
    lh_test_check(test, !lh_draw_canvas_try_clip(&r.canvas, &box));
    lh_test_check(test, !lh_draw_canvas_try_end_chunk(&r.canvas));
    lh_test_check(test, lh_array_is_empty(&r.target));

    lh_test_require(test, lh_draw_canvas_try_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE));
    lh_test_check(test, !lh_draw_canvas_try_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE));
    lh_test_check(test, !lh_draw_canvas_try_unclip(&r.canvas));
    lh_test_check_eq(test, lh_array_get_size(&r.target), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);
    lh_test_check_eq(test, lh_draw_canvas_get_chunk_size(&r.canvas), 0u);
    recording_deinit(&r);
}

lh_void
draw_canvas_what_does_not_fit_s16_is_refused_and_changes_nothing(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t wide = canvas_rect(0, 0, 40000, 1);
    const lh_math_rect_t near_edge = canvas_rect(32000, 0, 1, 1);
    const lh_math_rect_t far_left = canvas_rect(-32768, 0, 1, 1);
    const lh_math_rect_t far_right = canvas_rect(32766, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_test_check(test, !lh_draw_canvas_try_fill_rect(&r.canvas, &wide, 0U));
    lh_test_check(test, !lh_draw_canvas_try_translate(&r.canvas, 40000, 0));

    lh_draw_canvas_translate(&r.canvas, 1000, 0);
    lh_test_check(test,
                  !lh_draw_canvas_try_fill_rect(&r.canvas, &near_edge, 0U)); /* lands at 33000 */
    lh_test_check(test, !lh_draw_canvas_try_clip(&r.canvas, &near_edge));
    lh_test_check(test, !lh_draw_canvas_try_translate(&r.canvas, 32000, 0)); /* origin 33000 */
    lh_draw_canvas_translate(&r.canvas, -1000, 0);

    /* Each fill fits, but the ink that holds both would be 65535 wide. */
    lh_draw_canvas_fill_rect(&r.canvas, &far_left, 0U);
    const lh_usize_t size = lh_array_get_size(&r.target);
    lh_test_check(test, !lh_draw_canvas_try_fill_rect(&r.canvas, &far_right, 0U));
    lh_test_check_eq(test, lh_array_get_size(&r.target), size);
    lh_test_check(test, lh_math_rect_eq(lh_draw_canvas_get_ink(&r.canvas), &far_left));
    lh_test_check_eq(
        test, lh_math_point_get_x(lh_draw_state_get_origin(lh_draw_canvas_get_state(&r.canvas))),
        0);
    recording_deinit(&r);
}

lh_void
draw_canvas_a_chunk_holds_at_most_a_u16_of_bytes(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t box = canvas_rect(0, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    const lh_usize_t fills =
        LH_DRAW_CHUNK_HEADER_MAX_SIZE /
        lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_fill_rect);
    for (lh_usize_t i = 0; i < fills; ++i)
    {
        lh_test_require(test, lh_draw_canvas_try_fill_rect(&r.canvas, &box, 0U));
    }
    lh_test_check(test, !lh_draw_canvas_try_fill_rect(&r.canvas, &box, 0U));
    recording_deinit(&r);
}

lh_void
draw_canvas_too_many_clips_are_refused(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t box = canvas_rect(0, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    for (lh_usize_t i = 0; i < LH_DRAW_STATE_CLIP_DEPTH; ++i)
    {
        lh_test_require(test, lh_draw_canvas_try_clip(&r.canvas, &box));
    }
    lh_test_check(test, !lh_draw_canvas_try_clip(&r.canvas, &box));
    lh_test_check_eq(test, lh_draw_state_get_clip_depth(lh_draw_canvas_get_state(&r.canvas)),
                     LH_DRAW_STATE_CLIP_DEPTH);
    recording_deinit(&r);
}

lh_void
draw_canvas_checked_forms_fail_where_try_forms_refuse(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t box = canvas_rect(0, 0, 1, 1);

    lh_test_check_death(test, lh_draw_canvas_fill_rect(&r.canvas, &box, 0U));
    lh_test_check_death(test, lh_draw_canvas_translate(&r.canvas, 1, 1));
    lh_test_check_death(test, lh_draw_canvas_clip(&r.canvas, &box));
    lh_test_check_death(test, lh_draw_canvas_end_chunk(&r.canvas));
    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_test_check_death(test, lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE));
    lh_test_check_death(test, lh_draw_canvas_unclip(&r.canvas));
    recording_deinit(&r);
}

lh_void
draw_canvas_a_chunk_that_moves_or_clips_is_marked_by_itself(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t box = canvas_rect(0, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&r.canvas, &box, 0U);
    lh_test_check(test, !lh_draw_canvas_try_unclip(&r.canvas)); /* refused: marks nothing */
    lh_test_check_eq(test, lh_draw_canvas_get_flags(&r.canvas), LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_end_chunk(&r.canvas);

    for (int kind = 0; kind < 3; ++kind)
    {
        lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
        if (kind == 0)
        {
            lh_draw_canvas_translate(&r.canvas, 1, 1);
        }
        else if (kind == 1)
        {
            lh_draw_canvas_clip(&r.canvas, &box);
        }
        else
        {
            lh_draw_canvas_unclip(&r.canvas);
        }
        lh_test_check_eq(test, lh_draw_canvas_get_flags(&r.canvas), LH_DRAW_CHUNK_FLAG_STATE);
        lh_draw_canvas_end_chunk(&r.canvas);
    }
    recording_deinit(&r);
}

lh_void
draw_canvas_only_state_commands_go_through_write_state(lh_test_t *test)
{
    recording_t r;

    recording_init(&r);
    const lh_math_rect_t box = canvas_rect(0, 0, 1, 1);
    lh_draw_command_t fill;
    lh_draw_command_init_fill_rect(&fill, &box, 0U);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_test_check(test, !lh_draw_canvas_try_write_state(&r.canvas, &fill));
    lh_test_check_eq(test, lh_draw_canvas_get_chunk_size(&r.canvas), 0u);
    recording_deinit(&r);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_canvas, one_fill_is_a_header_and_a_command_byte_for_byte),
    lh_test_entry_of(draw_canvas, the_ink_is_every_fill_moved_by_the_translate_and_cut_by_the_clip),
    lh_test_entry_of(draw_canvas, a_fill_cut_away_by_the_clip_adds_no_ink),
    lh_test_entry_of(draw_canvas, nested_clips_cut_each_other),
    lh_test_entry_of(draw_canvas, out_of_order_calls_are_refused_and_store_nothing),
    lh_test_entry_of(draw_canvas, what_does_not_fit_s16_is_refused_and_changes_nothing),
    lh_test_entry_of(draw_canvas, a_chunk_holds_at_most_a_u16_of_bytes),
    lh_test_entry_of(draw_canvas, too_many_clips_are_refused),
    lh_test_entry_of(draw_canvas, checked_forms_fail_where_try_forms_refuse),
    lh_test_entry_of(draw_canvas, a_chunk_that_moves_or_clips_is_marked_by_itself),
    lh_test_entry_of(draw_canvas, only_state_commands_go_through_write_state),
};

const lh_test_list_t lh_core_draw_canvas_tests = lh_test_list_initializer(entries);
