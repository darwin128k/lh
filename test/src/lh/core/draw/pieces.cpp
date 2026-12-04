/**
 * @file pieces.cpp
 * @brief Playing a display list piece by piece: lines and squares, from the
 *        list and from its fills.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/pieces.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/fill/backend.h>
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

/* Every call as text: "b<piece>", "f<rect>", "e". */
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

/* A bar across the top row of cells, a square in the third row only. */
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
size(lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_size_t s;
    lh_math_size_init(&s, w, h);
    return s;
}

} // namespace

TEST(draw_pieces, lines_play_the_full_screen_once_per_row)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = size(8, 8);
    const lh_math_size_t line = size(32, 8);

    ASSERT_TRUE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &screen, &cell,
                                        &line));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b0,0,32,8", "f0,2,32,4", "e", "b0,8,32,8", "e",
                                                 "b0,16,32,8", "f10,17,4,4", "e"}));
}

TEST(draw_pieces, squares_go_row_by_row_and_are_cut_at_the_screen_edge)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = size(8, 8);
    const lh_math_size_t square = size(16, 16);

    ASSERT_TRUE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &screen, &cell,
                                        &square));
    EXPECT_EQ(r.calls,
              (std::vector<std::string>{"b0,0,16,16", "f0,2,16,4", "e", "b16,0,16,16", "f16,2,16,4",
                                        "e", "b0,16,16,8", "f10,17,4,4", "e", "b16,16,16,8", "e"}));
}

TEST(draw_pieces, a_damage_grows_to_the_cells_and_a_line_is_cut_to_it)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = size(8, 8);
    const lh_math_size_t line = size(32, 8);
    const lh_math_rect_t damage = rect(11, 18, 30, 1); /* runs off the right edge */

    ASSERT_TRUE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &damage, &cell,
                                        &line));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b8,16,24,8", "f10,17,4,4", "e"}));
}

TEST(draw_pieces, a_small_damage_takes_only_the_squares_it_meets)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = size(8, 8);
    const lh_math_size_t square = size(16, 16);
    const lh_math_rect_t damage = rect(12, 4, 6, 2); /* cells (8..24, 0..8) */

    ASSERT_TRUE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &damage, &cell,
                                        &square));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b8,0,8,8", "f8,2,8,4", "e", "b16,0,8,8",
                                                 "f16,2,8,4", "e"}));
}

TEST(draw_pieces, one_piece_the_size_of_the_screen_is_the_whole_frame)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t pixel = size(1, 1);
    const lh_math_size_t whole = size(32, 24);

    ASSERT_TRUE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &screen,
                                        &pixel, &whole));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b0,0,32,24", "f0,2,32,4", "f10,17,4,4", "e"}));
}

TEST(draw_pieces, a_damage_off_the_screen_plays_nothing)
{
    const bytes list = record_scene();
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = size(8, 8);
    const lh_math_rect_t damage = rect(40, 0, 8, 8);

    ASSERT_TRUE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &damage, &cell,
                                        &cell));
    EXPECT_TRUE(r.calls.empty());
}

TEST(draw_pieces, a_broken_list_stops_at_the_first_piece)
{
    bytes list = record_scene();
    list.push_back(0xAB); /* a byte after the last chunk */
    recorder r;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &r.backend, &r);
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_size_t cell = size(8, 8);
    const lh_math_size_t line = size(32, 8);

    EXPECT_FALSE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &screen,
                                         &cell, &line));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b0,0,32,8", "f0,2,32,4", "e"}));
    LH_EXPECT_CHECK_DEATH(
        lh_draw_pieces_play(&machine, list.data(), list.size(), &screen, &screen, &cell, &line));
}

TEST(draw_pieces, the_walk_goes_row_by_row_over_whole_pieces)
{
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    const lh_math_rect_t damage = rect(11, 18, 30, 1);
    const lh_math_size_t cell = size(8, 8);
    const lh_math_size_t square = size(16, 16);
    lh_math_rect_t region;

    const lh_math_rect_t off = rect(40, 0, 8, 8);
    EXPECT_FALSE(lh_draw_pieces_try_get_region(&screen, &off, &cell, &region));
    ASSERT_TRUE(lh_draw_pieces_try_get_region(&screen, &damage, &cell, &region));
    EXPECT_EQ(text('r', &region), "r8,16,24,8");

    const lh_math_rect_t all = rect(8, 8, 24, 16);
    std::vector<std::string> walk;
    lh_math_rect_t first;
    lh_draw_pieces_get_first(&all, &square, &first);
    lh_math_rect_t whole = first;
    do
    {
        walk.push_back(text('p', &whole));
    } while (lh_draw_pieces_try_get_next(&all, &first, &whole));
    EXPECT_EQ(walk, (std::vector<std::string>{"p0,0,16,16", "p16,0,16,16", "p0,16,16,16",
                                              "p16,16,16,16"}));
}

namespace
{

/* The same frame both ways: the list played per piece, and its fills
   played once over the region and then drawn per piece. */
void
expect_fills_match_the_list(const lh_math_rect_t &damage, const lh_math_size_t &cell,
                            const lh_math_size_t &piece)
{
    const bytes list = record_scene();
    const lh_math_rect_t screen = rect(0, 0, 32, 24);

    recorder direct;
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &direct.backend, &direct);
    ASSERT_TRUE(lh_draw_pieces_try_play(&machine, list.data(), list.size(), &screen, &damage, &cell,
                                        &piece));

    lh_math_rect_t region;
    ASSERT_TRUE(lh_draw_pieces_try_get_region(&screen, &damage, &cell, &region));
    lh_array_t fills;
    lh_array_init(&fills, sizeof(lh_draw_fill_t));
    lh_draw_backend_t fill_backend;
    lh_draw_fill_backend_init(&fill_backend);
    lh_draw_machine_init(&machine, &fill_backend, &fills);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &region));

    recorder played;
    lh_array_t band;
    lh_array_init(&band, sizeof(lh_usize_t));
    ASSERT_TRUE(lh_draw_pieces_try_play_fills(
        &played.backend, &played, static_cast<const lh_draw_fill_t *>(lh_array_get_begin(&fills)),
        lh_array_get_size(&fills), &region, &piece, &band));
    EXPECT_EQ(played.calls, direct.calls);
    lh_array_deinit(&band);
    lh_array_deinit(&fills);
}

} // namespace

TEST(draw_pieces, fills_played_once_draw_what_the_list_does_piece_by_piece)
{
    const lh_math_rect_t screen = rect(0, 0, 32, 24);
    expect_fills_match_the_list(screen, size(8, 8), size(32, 8));
    expect_fills_match_the_list(screen, size(8, 8), size(16, 16));
    expect_fills_match_the_list(screen, size(8, 8), size(8, 8));
    expect_fills_match_the_list(screen, size(1, 1), size(32, 24));
    expect_fills_match_the_list(rect(11, 18, 30, 1), size(8, 8), size(32, 8));
    expect_fills_match_the_list(rect(12, 4, 6, 2), size(8, 8), size(16, 16));
}

TEST(draw_pieces, fills_need_a_complete_backend)
{
    lh_draw_backend_t empty;
    lh_draw_backend_init(&empty);
    lh_array_t band;
    lh_array_init(&band, sizeof(lh_usize_t));
    const lh_math_rect_t region = rect(0, 0, 8, 8);
    const lh_math_size_t piece = size(8, 8);

    EXPECT_FALSE(
        lh_draw_pieces_try_play_fills(&empty, nullptr, nullptr, 0U, &region, &piece, &band));
    LH_EXPECT_CHECK_DEATH(
        lh_draw_pieces_play_fills(&empty, nullptr, nullptr, 0U, &region, &piece, &band));
    lh_array_deinit(&band);
}
