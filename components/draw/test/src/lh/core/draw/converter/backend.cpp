/**
 * @file backend.cpp
 * @brief The converter as a backend: machine -> palette -> recorder.
 */

#include <gtest/gtest.h>

#include <lh/core/draw/canvas.h>
#include <lh/core/draw/converter/backend.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/palette.h>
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

/* The last backend: every call as text, "b", "f<x>,<y>:<colour>", "e". */
struct recorder
{
    std::vector<std::string> calls;

    static lh_void
    begin(lh_ptr context, const lh_math_rect_t *)
    {
        static_cast<recorder *>(context)->calls.push_back("b");
    }

    static lh_void
    fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
    {
        static_cast<recorder *>(context)->calls.push_back(
            "f" + std::to_string(lh_math_rect_get_x(r)) + "," +
            std::to_string(lh_math_rect_get_y(r)) + ":" + std::to_string(color));
    }

    static lh_void
    end(lh_ptr context)
    {
        static_cast<recorder *>(context)->calls.push_back("e");
    }
};

/* Three squares: white, red, and red at a quarter alpha. */
bytes
record_scene()
{
    lh_array_t target;
    lh_array_init(&target, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &target);
    const lh_math_rect_t a = rect(0, 0, 2, 2);
    const lh_math_rect_t b = rect(4, 0, 2, 2);
    const lh_math_rect_t c = rect(8, 0, 2, 2);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &a, 0xFFFFFFFFU);
    lh_draw_canvas_fill_rect(&canvas, &b, 0xF01010FFU);
    lh_draw_canvas_fill_rect(&canvas, &c, 0xFF000040U);
    lh_draw_canvas_end_chunk(&canvas);

    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&target));
    bytes out(data, data + lh_array_get_size(&target));
    lh_array_deinit(&target);
    return out;
}

const lh_u32_t colors[] = {0x000000FFU, 0xFFFFFFFFU, 0xFF0000FFU};

} // namespace

TEST(draw_converter_backend, passes_primitives_on_with_converted_colours)
{
    const bytes list = record_scene();
    lh_draw_backend_t last;
    lh_draw_backend_init(&last);
    lh_draw_backend_set_begin(&last, &recorder::begin);
    lh_draw_backend_set_fill_rect(&last, &recorder::fill_rect);
    lh_draw_backend_set_end(&last, &recorder::end);

    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 3U);
    recorder r;
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &lh_draw_palette_try_convert, &palette, &last, &r);
    lh_draw_backend_t link;
    lh_draw_converter_backend_init(&link);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &link, &converter);
    const lh_math_rect_t screen = rect(0, 0, 16, 16);

    /* White is index 1, the near red index 2; the quarter-alpha red is dropped. */
    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"b", "f0,0:1", "f4,0:2", "e"}));
}

TEST(draw_converter_backend, works_over_a_backend_with_no_begin_or_end)
{
    const bytes list = record_scene();
    lh_draw_backend_t last;
    lh_draw_backend_init(&last);
    lh_draw_backend_set_fill_rect(&last, &recorder::fill_rect);

    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 3U);
    recorder r;
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &lh_draw_palette_try_convert, &palette, &last, &r);
    lh_draw_backend_t link;
    lh_draw_converter_backend_init(&link);
    EXPECT_NE(lh_draw_backend_get_begin(&link), nullptr);
    EXPECT_NE(lh_draw_backend_get_end(&link), nullptr);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &link, &converter);
    const lh_math_rect_t screen = rect(0, 0, 16, 16);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &screen));
    EXPECT_EQ(r.calls, (std::vector<std::string>{"f0,0:1", "f4,0:2"}));
}

TEST(draw_converter_backend, a_next_backend_with_no_fill_rect_is_a_checked_failure)
{
    lh_draw_backend_t empty;
    lh_draw_backend_init(&empty);
    lh_draw_palette_t palette;
    lh_draw_palette_init(&palette, colors, 3U);
    lh_draw_converter_t converter;
    lh_draw_converter_init(&converter, &lh_draw_palette_try_convert, &palette, &empty, nullptr);
    const lh_math_rect_t screen = rect(0, 0, 16, 16);

    LH_EXPECT_CHECK_DEATH(lh_draw_converter_backend_begin(&converter, &screen));
}
