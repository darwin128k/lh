/**
 * @file bands.cpp
 * @brief Playing a display list band by band.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/bands.h>
#include <lh/core/draw/canvas.h>
#include <lh/expect/death.h>

#include <string>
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

std::string
text(char what, const lh_math_rect_t *r)
{
    return std::string(1, what) + std::to_string(lh_math_rect_get_x(r)) + "," +
           std::to_string(lh_math_rect_get_y(r)) + "," + std::to_string(lh_math_rect_get_width(r)) +
           "," + std::to_string(lh_math_rect_get_height(r));
}

/* Every call as text: "b<band>", "f<rect>", "e". */
struct recorder
{
    std::vector<std::string> calls;
    lh_draw_backend_t backend{};

    static lh_void
    begin(lh_ptr context, const lh_math_rect_t *damage)
    {
        static_cast<recorder *>(context)->calls.push_back(text('b', damage));
    }

    static lh_void
    fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t)
    {
        static_cast<recorder *>(context)->calls.push_back(text('f', r));
    }

    static lh_void
    end(lh_ptr context)
    {
        static_cast<recorder *>(context)->calls.push_back("e");
    }

    recorder()
    {
        lh_draw_backend_init(&backend);
        lh_draw_backend_set_begin(&backend, &recorder::begin);
        lh_draw_backend_set_fill_rect(&backend, &recorder::fill_rect);
        lh_draw_backend_set_end(&backend, &recorder::end);
    }
};

/* A bar across the top band, a square in the third band only. */
bytes
record_scene()
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t bar = rect(0, 2, 32, 4);
    const lh_math_rect_t square = rect(10, 17, 4, 4);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &bar, 0xFFFFFFFFU);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &square, 0xFF0000FFU);
    lh_draw_canvas_end_chunk(&canvas);

    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
    bytes out(data, data + lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

lh_math_size_t
cell8()
{
    lh_math_size_t cell;
    lh_math_size_init(&cell, 8, 8);
    return cell;
}

} // namespace

TEST(draw_bands, a_full_screen_plays_once_per_band)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = cell8();

    ASSERT_TRUE(
        lh_draw_bands_try_play(&machine, list.data(), list.size(), &screen, &screen, &cell));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b0,0,32,8", "f0,2,32,4", "e", "b0,8,32,8", "e",
                                                 "b0,16,32,8", "f10,17,4,4", "e"}));
}

TEST(draw_bands, a_damage_grows_to_whole_cells_and_stays_on_the_screen)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = cell8();
    const lh_math_rect_t damage = rect(11, 18, 30, 1); /* runs off the right edge */

    ASSERT_TRUE(
        lh_draw_bands_try_play(&machine, list.data(), list.size(), &screen, &damage, &cell));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b8,16,24,8", "f10,17,4,4", "e"}));
}

TEST(draw_bands, a_damage_off_the_screen_plays_nothing)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = cell8();
    const lh_math_rect_t damage = rect(40, 0, 8, 8);

    ASSERT_TRUE(
        lh_draw_bands_try_play(&machine, list.data(), list.size(), &screen, &damage, &cell));
    EXPECT_TRUE(r.calls.empty());
}

TEST(draw_bands, a_broken_list_stops_at_the_first_band)
{
    bytes list = record_scene();
    list.push_back(0xAB); /* a byte after the last chunk */
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = cell8();

    EXPECT_FALSE(
        lh_draw_bands_try_play(&machine, list.data(), list.size(), &screen, &screen, &cell));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b0,0,32,8", "f0,2,32,4", "e"}));
    LH_EXPECT_CHECK_DEATH(
        lh_draw_bands_play(&machine, list.data(), list.size(), &screen, &screen, &cell));
}
