/**
 * @file backend.cpp
 * @brief A display list recorded, played by the machine into a memory target.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target/backend.h>

#include <string>
#include <vector>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

constexpr lh_u32_t white = 0xFFFFFFFFU;
constexpr lh_u32_t black = 0x000000FFU;
constexpr lh_u32_t red = 0xFF0000FFU;

/* A card at (1, 1): white 4x3, clipped; a black dot inside it at (1, 1) that
   would spill out of the card, clipped away; a red pixel at (6, 4). */
std::vector<lh_byte_t>
record_card()
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    const lh_math_rect_t area = rect(0, 0, 4, 3);
    const lh_math_rect_t dot = rect(1, 1, 10, 1);
    const lh_math_rect_t pixel = rect(6, 4, 1, 1);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_CLIPS_CHILDREN);
    lh_draw_canvas_translate(&canvas, 1, 1);
    lh_draw_canvas_clip(&canvas, &area);
    lh_draw_canvas_fill_rect(&canvas, &area, white);
    lh_draw_canvas_fill_rect(&canvas, &dot, black);
    lh_draw_canvas_unclip(&canvas);
    lh_draw_canvas_translate(&canvas, -1, -1);
    lh_draw_canvas_end_chunk(&canvas);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_OPAQUE);
    lh_draw_canvas_fill_rect(&canvas, &pixel, red);
    lh_draw_canvas_end_chunk(&canvas);

    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&list));
    std::vector<lh_byte_t> out(data, data + lh_array_get_size(&list));
    lh_array_deinit(&list);
    return out;
}

/* The target as text: '.' empty, 'W' white, 'B' black, 'R' red, '?' other. */
std::string
picture(const lh_draw_target_t *target, lh_math_scalar_t w, lh_math_scalar_t h)
{
    std::string out;
    for (lh_math_scalar_t y = 0; y < h; ++y)
    {
        for (lh_math_scalar_t x = 0; x < w; ++x)
        {
            const lh_u32_t c = lh_draw_target_get_color(target, x, y);
            out += c == 0U ? '.' : c == white ? 'W' : c == black ? 'B' : c == red ? 'R' : '?';
        }
        out += '\n';
    }
    return out;
}

} // namespace

TEST(draw_target_backend, has_only_fill_rect)
{
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    EXPECT_TRUE(lh_draw_backend_is_complete(&backend));
    EXPECT_EQ(lh_draw_backend_get_begin(&backend), nullptr);
    EXPECT_EQ(lh_draw_backend_get_end(&backend), nullptr);
}

TEST(draw_target_backend, the_machine_draws_a_list_into_pixels)
{
    const std::vector<lh_byte_t> list = record_card();
    std::vector<lh_byte_t> pixels(8U * 6U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 8, 6, 8U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    lh_math_rect_t screen;
    lh_draw_target_get_bounds(&target, &screen);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(picture(&target, 8, 6), "........\n"
                                      ".WWWW...\n"
                                      ".WBBB...\n"
                                      ".WWWW...\n"
                                      "......R.\n"
                                      "........\n");
}

TEST(draw_target_backend, a_damaged_region_redraws_only_its_pixels)
{
    const std::vector<lh_byte_t> list = record_card();
    std::vector<lh_byte_t> pixels(8U * 6U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 8, 6, 8U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    const lh_math_rect_t damage = rect(3, 2, 4, 3);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &damage));
    EXPECT_EQ(picture(&target, 8, 6), "........\n"
                                      "........\n"
                                      "...BB...\n"
                                      "...WW...\n"
                                      "......R.\n"
                                      "........\n");
}
