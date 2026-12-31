/**
 * @file machine.cpp
 * @brief Playing a display list on a backend that records its calls.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/machine.h>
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

/* One call the backend got: 'b' begin, 'f' fill_rect, 'e' end. */
struct call
{
    char what;
    lh_math_scalar_t x, y, w, h;
    lh_u32_t color;

    bool
    operator==(const call &other) const
    {
        return what == other.what && x == other.x && y == other.y && w == other.w && h == other.h &&
               color == other.color;
    }
};

std::ostream &
operator<<(std::ostream &out, const call &c)
{
    return out << c.what << '(' << c.x << ',' << c.y << ',' << c.w << ',' << c.h << ",0x"
               << std::hex << c.color << std::dec << ')';
}

call
as_call(char what, const lh_math_rect_t *r, lh_u32_t color)
{
    return call{what,
                lh_math_rect_get_x(r),
                lh_math_rect_get_y(r),
                lh_math_rect_get_width(r),
                lh_math_rect_get_height(r),
                color};
}

/* The test backend: every call, in order. */
struct recorder
{
    std::vector<call> calls;
    lh_draw_backend_t backend{};

    static lh_void
    begin(lh_ptr context, const lh_math_rect_t *damage)
    {
        static_cast<recorder *>(context)->calls.push_back(as_call('b', damage, 0U));
    }

    static lh_void
    fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
    {
        static_cast<recorder *>(context)->calls.push_back(as_call('f', r, color));
    }

    static lh_void
    end(lh_ptr context)
    {
        static_cast<recorder *>(context)->calls.push_back(call{'e', 0, 0, 0, 0, 0U});
    }

    recorder()
    {
        lh_draw_backend_init(&backend);
        lh_draw_backend_set_begin(&backend, &recorder::begin);
        lh_draw_backend_set_fill_rect(&backend, &recorder::fill_rect);
        lh_draw_backend_set_end(&backend, &recorder::end);
    }
};

call
fill(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h, lh_u32_t color)
{
    return call{'f', x, y, w, h, color};
}

call
begin(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    return call{'b', x, y, w, h, 0U};
}

const call end_call{'e', 0, 0, 0, 0, 0U};

/*
 * A card at (10, 20): a chunk that only moves and clips to 8x8, a chunk of
 * its own background, a chunk of a child dot, a chunk that undoes the move
 * and the clip; then a separate square at (50, 50).
 */
bytes
record_scene()
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = rect(0, 0, 8, 8);
    const lh_math_rect_t dot = rect(1, 1, 2, 2);
    const lh_math_rect_t square = rect(50, 50, 4, 4);
    const lh_math_rect_t spill = rect(6, 6, 10, 10); /* runs out of the card */

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN);
    lh_draw_canvas_translate(&canvas, 10, 20);
    lh_draw_canvas_clip(&canvas, &area);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &area, 0xFFFFFFFFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &dot, 0x000000FFU);
    lh_draw_canvas_fill_rect(&canvas, &spill, 0x00FF00FFU);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_unclip(&canvas);
    lh_draw_canvas_translate(&canvas, -10, -20);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &square, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
    bytes out(data, data + lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

} // namespace

TEST(draw_machine, a_full_frame_hands_every_primitive_placed_and_clipped)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 100, 100);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(r.calls,
              (std::vector<call>{begin(0, 0, 100, 100), fill(10, 20, 8, 8, 0xFFFFFFFFU),
                                 fill(11, 21, 2, 2, 0x000000FFU), fill(16, 26, 2, 2, 0x00FF00FFU),
                                 fill(50, 50, 4, 4, 0xFF0000FFU), end_call}));
}

TEST(draw_machine, a_damaged_square_redraws_only_what_meets_it)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t damage = rect(51, 51, 10, 10);

    /* The card's chunks are skipped; its move and clip are still undone. */
    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &damage));
    EXPECT_EQ(r.calls, (std::vector<call>{begin(51, 51, 10, 10), fill(51, 51, 3, 3, 0xFF0000FFU),
                                          end_call}));
}

TEST(draw_machine, a_skipped_parent_still_moves_its_children)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t damage = rect(11, 21, 1, 1); /* inside the dot only */

    /* The first chunk draws nothing, so its ink misses: it is skipped, but its
       translate and clip are applied, and the dot lands at (11, 21). */
    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &damage));
    EXPECT_EQ(r.calls, (std::vector<call>{begin(11, 21, 1, 1), fill(11, 21, 1, 1, 0xFFFFFFFFU),
                                          fill(11, 21, 1, 1, 0x000000FFU), end_call}));
}

TEST(draw_machine, a_broken_list_stops_but_still_ends_the_frame)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 100, 100);

    EXPECT_FALSE(lh_draw_machine_try_play(&machine, list.data(), list.size() - 1U, &screen));
    ASSERT_FALSE(r.calls.empty());
    EXPECT_EQ(r.calls.front(), begin(0, 0, 100, 100));
    EXPECT_EQ(r.calls.back(), end_call);
    EXPECT_EQ(r.calls.size(), 5u); /* begin, the three card fills, end: no square */

    bytes bad_kind = list;
    bad_kind[LH_DRAW_CHUNK_HEADER_PACKED_SIZE] = 0U;
    r.calls.clear();
    EXPECT_FALSE(lh_draw_machine_try_play(&machine, bad_kind.data(), bad_kind.size(), &screen));
    EXPECT_EQ(r.calls, (std::vector<call>{begin(0, 0, 100, 100), end_call}));
}

TEST(draw_machine, an_empty_list_is_an_empty_frame)
{
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 10, 10);

    EXPECT_TRUE(lh_draw_machine_try_play(&machine, nullptr, 0U, &screen));
    EXPECT_EQ(r.calls, (std::vector<call>{begin(0, 0, 10, 10), end_call}));
}

TEST(draw_machine, begin_and_end_are_optional_fill_rect_is_not)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_backend_set_begin(&r.backend, lh_null);
    lh_draw_backend_set_end(&r.backend, lh_null);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 100, 100);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(r.calls.size(), 4u);

    lh_draw_backend_set_fill_rect(&r.backend, lh_null);
    r.calls.clear();
    EXPECT_FALSE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_TRUE(r.calls.empty());
    LH_EXPECT_CHECK_DEATH(lh_draw_machine_play(&machine, list.data(), list.size(), &screen));
}

TEST(draw_machine, every_frame_starts_with_no_translate_and_no_clip)
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t area = rect(0, 0, 2, 2);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_translate(&canvas, 5, 5);
    lh_draw_canvas_clip(&canvas, &area); /* left open on purpose */
    lh_draw_canvas_fill_rect(&canvas, &area, 1U);
    lh_draw_canvas_end_chunk(&canvas);
    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
    const bytes list(data, data + lh_array_get_size(&target));
    lh_array_deinit(&target);

    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 100, 100);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    r.calls.clear();
    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(r.calls, (std::vector<call>{begin(0, 0, 100, 100), fill(5, 5, 2, 2, 1U), end_call}));
}

TEST(draw_machine, setting_damage_updates_the_stored_rectangle)
{
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t damage = rect(4, 8, 32, 16);

    lh_draw_machine_set_damage(&machine, &damage);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_machine_get_damage(&machine), &damage));
}
