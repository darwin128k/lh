/**
 * @file canvas.cpp
 * @brief Recording commands into a display list.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/expect/death.h>

#include <vector>

namespace
{

using bytes = std::vector<lh_byte_t>;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* A canvas over its own byte array. */
struct recording
{
    lh_array_t target{};
    lh_draw_canvas_t canvas{};

    recording()
    {
        lh_array_init(&target, 1U);
        lh_draw_canvas_init(&canvas, &target);
    }

    ~recording()
    {
        lh_array_deinit(&target);
    }

    recording(const recording &) = delete;
    recording &
    operator=(const recording &) = delete;

    bytes
    stored() const
    {
        const auto *begin = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
        return bytes(begin, begin + lh_array_get_size(&target));
    }

    /* The ink written into the header of the chunk that starts at @p at. */
    lh_math_rect_t
    ink_at(lh_usize_t at) const
    {
        lh_draw_chunk_header_t header;
        const auto *begin = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
        EXPECT_TRUE(lh_draw_chunk_header_try_unpack(&header, begin + at));
        return *lh_draw_chunk_header_get_ink(&header);
    }
};

} // namespace

TEST(draw_canvas, one_fill_is_a_header_and_a_command_byte_for_byte)
{
    recording r;
    const lh_math_rect_t box = rect(1, 2, 3, 4);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&r.canvas, &box, 0x11223344U);
    lh_draw_canvas_end_chunk(&r.canvas);

    EXPECT_EQ(r.stored(), (bytes{
                              0x0D, 0x00,                                     /* 13 bytes */
                              0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x04, 0x00, /* ink */
                              0x01, 0x00,                                     /* opaque */
                              0x01,                                           /* fill_rect */
                              0x01, 0x00, 0x02, 0x00, 0x03, 0x00, 0x04, 0x00, /* rect */
                              0x44, 0x33, 0x22, 0x11                          /* color */
                          }));
    EXPECT_FALSE(lh_draw_canvas_is_open(&r.canvas));
}

TEST(draw_canvas, the_ink_is_every_fill_moved_by_the_translate_and_cut_by_the_clip)
{
    recording r;
    const lh_math_rect_t area = rect(0, 0, 10, 10);
    const lh_math_rect_t wide = rect(-5, 5, 100, 2);
    const lh_math_rect_t dot = rect(2, 2, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_translate(&r.canvas, 100, 200);
    lh_draw_canvas_clip(&r.canvas, &area);
    lh_draw_canvas_fill_rect(&r.canvas, &wide, 0U);
    lh_draw_canvas_end_chunk(&r.canvas);

    const lh_math_rect_t clipped = rect(100, 205, 10, 2);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_canvas_get_ink(&r.canvas), &clipped));
    const lh_math_rect_t first_ink = r.ink_at(0);
    EXPECT_TRUE(lh_math_rect_eq(&first_ink, &clipped));

    /* The translate and the clip outlive the chunk: the next one draws moved and cut. */
    const lh_usize_t second = lh_array_get_size(&r.target);
    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&r.canvas, &dot, 0U);
    lh_draw_canvas_unclip(&r.canvas);
    lh_draw_canvas_translate(&r.canvas, -100, -200);
    lh_draw_canvas_fill_rect(&r.canvas, &dot, 0U);
    lh_draw_canvas_end_chunk(&r.canvas);

    const lh_math_rect_t both = rect(2, 2, 101, 201);
    const lh_math_rect_t second_ink = r.ink_at(second);
    EXPECT_TRUE(lh_math_rect_eq(&second_ink, &both));
    EXPECT_EQ(lh_draw_state_get_clip_depth(lh_draw_canvas_get_state(&r.canvas)), 0u);
}

TEST(draw_canvas, a_fill_cut_away_by_the_clip_adds_no_ink)
{
    recording r;
    const lh_math_rect_t area = rect(0, 0, 10, 10);
    const lh_math_rect_t outside = rect(50, 50, 5, 5);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_clip(&r.canvas, &area);
    lh_draw_canvas_fill_rect(&r.canvas, &outside, 0U);
    EXPECT_TRUE(lh_math_rect_is_empty(lh_draw_canvas_get_ink(&r.canvas)));
    lh_draw_canvas_end_chunk(&r.canvas);
}

TEST(draw_canvas, nested_clips_cut_each_other)
{
    recording r;
    const lh_math_rect_t outer = rect(0, 0, 10, 10);
    const lh_math_rect_t inner = rect(5, 5, 10, 10);
    const lh_math_rect_t all = rect(-100, -100, 1000, 1000);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_clip(&r.canvas, &outer);
    lh_draw_canvas_clip(&r.canvas, &inner);
    lh_draw_canvas_fill_rect(&r.canvas, &all, 0U);

    const lh_math_rect_t both = rect(5, 5, 5, 5);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_canvas_get_ink(&r.canvas), &both));
    EXPECT_TRUE(
        lh_math_rect_eq(lh_draw_state_get_clip_top(lh_draw_canvas_get_state(&r.canvas)), &both));
    lh_draw_canvas_unclip(&r.canvas);
    EXPECT_TRUE(
        lh_math_rect_eq(lh_draw_state_get_clip_top(lh_draw_canvas_get_state(&r.canvas)), &outer));
    lh_draw_canvas_unclip(&r.canvas);
    EXPECT_EQ(lh_draw_state_get_clip_top(lh_draw_canvas_get_state(&r.canvas)), nullptr);
}

TEST(draw_canvas, out_of_order_calls_are_refused_and_store_nothing)
{
    recording r;
    const lh_math_rect_t box = rect(0, 0, 1, 1);

    EXPECT_FALSE(lh_draw_canvas_try_fill_rect(&r.canvas, &box, 0U));
    EXPECT_FALSE(lh_draw_canvas_try_translate(&r.canvas, 1, 1));
    EXPECT_FALSE(lh_draw_canvas_try_clip(&r.canvas, &box));
    EXPECT_FALSE(lh_draw_canvas_try_end_chunk(&r.canvas));
    EXPECT_TRUE(lh_array_is_empty(&r.target));

    ASSERT_TRUE(lh_draw_canvas_try_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE));
    EXPECT_FALSE(lh_draw_canvas_try_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE));
    EXPECT_FALSE(lh_draw_canvas_try_unclip(&r.canvas));
    EXPECT_EQ(lh_array_get_size(&r.target), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);
    EXPECT_EQ(lh_draw_canvas_get_chunk_size(&r.canvas), 0u);
}

TEST(draw_canvas, what_does_not_fit_s16_is_refused_and_changes_nothing)
{
    recording r;
    const lh_math_rect_t wide = rect(0, 0, 40000, 1);
    const lh_math_rect_t near_edge = rect(32000, 0, 1, 1);
    const lh_math_rect_t far_left = rect(-32768, 0, 1, 1);
    const lh_math_rect_t far_right = rect(32766, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    EXPECT_FALSE(lh_draw_canvas_try_fill_rect(&r.canvas, &wide, 0U));
    EXPECT_FALSE(lh_draw_canvas_try_translate(&r.canvas, 40000, 0));

    lh_draw_canvas_translate(&r.canvas, 1000, 0);
    EXPECT_FALSE(lh_draw_canvas_try_fill_rect(&r.canvas, &near_edge, 0U)); /* lands at 33000 */
    EXPECT_FALSE(lh_draw_canvas_try_clip(&r.canvas, &near_edge));
    EXPECT_FALSE(lh_draw_canvas_try_translate(&r.canvas, 32000, 0)); /* origin 33000 */
    lh_draw_canvas_translate(&r.canvas, -1000, 0);

    /* Each fill fits, but the ink that holds both would be 65535 wide. */
    lh_draw_canvas_fill_rect(&r.canvas, &far_left, 0U);
    const lh_usize_t size = lh_array_get_size(&r.target);
    EXPECT_FALSE(lh_draw_canvas_try_fill_rect(&r.canvas, &far_right, 0U));
    EXPECT_EQ(lh_array_get_size(&r.target), size);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_canvas_get_ink(&r.canvas), &far_left));
    EXPECT_EQ(lh_math_point_get_x(lh_draw_state_get_origin(lh_draw_canvas_get_state(&r.canvas))),
              0);
}

TEST(draw_canvas, a_chunk_holds_at_most_a_u16_of_bytes)
{
    recording r;
    const lh_math_rect_t box = rect(0, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    const lh_usize_t fills = LH_DRAW_CHUNK_HEADER_MAX_SIZE /
                             lh_draw_command_get_packed_size_by_kind(lh_draw_command_kind_fill_rect);
    for (lh_usize_t i = 0; i < fills; ++i)
    {
        ASSERT_TRUE(lh_draw_canvas_try_fill_rect(&r.canvas, &box, 0U));
    }
    EXPECT_FALSE(lh_draw_canvas_try_fill_rect(&r.canvas, &box, 0U));
}

TEST(draw_canvas, too_many_clips_are_refused)
{
    recording r;
    const lh_math_rect_t box = rect(0, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    for (lh_usize_t i = 0; i < LH_DRAW_STATE_CLIP_DEPTH; ++i)
    {
        ASSERT_TRUE(lh_draw_canvas_try_clip(&r.canvas, &box));
    }
    EXPECT_FALSE(lh_draw_canvas_try_clip(&r.canvas, &box));
    EXPECT_EQ(lh_draw_state_get_clip_depth(lh_draw_canvas_get_state(&r.canvas)),
              LH_DRAW_STATE_CLIP_DEPTH);
}

TEST(draw_canvas, checked_forms_fail_where_try_forms_refuse)
{
    recording r;
    const lh_math_rect_t box = rect(0, 0, 1, 1);

    LH_EXPECT_CHECK_DEATH(lh_draw_canvas_fill_rect(&r.canvas, &box, 0U));
    LH_EXPECT_CHECK_DEATH(lh_draw_canvas_translate(&r.canvas, 1, 1));
    LH_EXPECT_CHECK_DEATH(lh_draw_canvas_clip(&r.canvas, &box));
    LH_EXPECT_CHECK_DEATH(lh_draw_canvas_end_chunk(&r.canvas));
    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    LH_EXPECT_CHECK_DEATH(lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE));
    LH_EXPECT_CHECK_DEATH(lh_draw_canvas_unclip(&r.canvas));
}

TEST(draw_canvas, a_chunk_that_moves_or_clips_is_marked_by_itself)
{
    recording r;
    const lh_math_rect_t box = rect(0, 0, 1, 1);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&r.canvas, &box, 0U);
    EXPECT_FALSE(lh_draw_canvas_try_unclip(&r.canvas)); /* refused: marks nothing */
    EXPECT_EQ(lh_draw_canvas_get_flags(&r.canvas), LH_DRAW_CHUNK_FLAG_OPAQUE);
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
        EXPECT_EQ(lh_draw_canvas_get_flags(&r.canvas), LH_DRAW_CHUNK_FLAG_STATE);
        lh_draw_canvas_end_chunk(&r.canvas);
    }
}

TEST(draw_canvas, only_state_commands_go_through_write_state)
{
    recording r;
    const lh_math_rect_t box = rect(0, 0, 1, 1);
    lh_draw_command_t fill;
    lh_draw_command_init_fill_rect(&fill, &box, 0U);

    lh_draw_canvas_begin_chunk(&r.canvas, LH_DRAW_CHUNK_FLAG_NONE);
    EXPECT_FALSE(lh_draw_canvas_try_write_state(&r.canvas, &fill));
    EXPECT_EQ(lh_draw_canvas_get_chunk_size(&r.canvas), 0u);
}
