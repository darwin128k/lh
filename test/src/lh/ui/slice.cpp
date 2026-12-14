/**
 * @file slice.cpp
 * @brief A minimal host slice: one screen from rects/alpha/clip/translate,
 *        played by the core draw machine into a memory target.
 *
 * This is a harness, not an engine: no text/font, no components, no input.
 * It proves the current core can compose a screen and that replay is stable,
 * before any component/layout work is added.
 */

#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/test/alloc_counter.h>

#include <cstddef>
#include <cstring>
#include <vector>

namespace
{

constexpr lh_math_scalar_t screen_width = 320;
constexpr lh_math_scalar_t screen_height = 240;

constexpr lh_u32_t background = 0x101820FF;
constexpr lh_u32_t panel = 0x203040FF;
constexpr lh_u32_t shadow = 0x00000060;
constexpr lh_u32_t button_a = 0x3A6EA5FF;
constexpr lh_u32_t button_b = 0x2E5F8AFF;
constexpr lh_u32_t button_c = 0x4A6B3AFF;
constexpr lh_u32_t row = 0x2A3A4AFF;
constexpr lh_u32_t row_selected = 0x3A5A7AFF;
constexpr lh_u32_t red = 0xFF0000FF;
constexpr lh_u32_t green = 0x00A000FF;
constexpr lh_u32_t overlay = 0xFF00FF80;

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

std::vector<lh_byte_t>
record_screen(lh_u32_t button_b_color = button_b)
{
    lh_array_t list;
    lh_array_init(&list, 1U);

    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);

    const lh_math_rect_t screen = rect(0, 0, screen_width, screen_height);
    const lh_math_rect_t panel_rect = rect(16, 16, 288, 208);
    const lh_math_rect_t shadow_rect = rect(18, 19, 288, 208);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_draw_canvas_fill_rect(&canvas, &screen, background);
    lh_draw_canvas_fill_rect(&canvas, &shadow_rect, shadow);
    lh_draw_canvas_fill_rect(&canvas, &panel_rect, panel);

    const lh_math_rect_t button_a_rect = rect(32, 48, 72, 40);
    const lh_math_rect_t button_b_rect = rect(124, 48, 72, 40);
    lh_draw_canvas_fill_rect(&canvas, &button_a_rect, button_a);
    lh_draw_canvas_fill_rect(&canvas, &button_b_rect, button_b_color);
    const lh_math_rect_t button_c_rect = rect(216, 48, 72, 40);
    lh_draw_canvas_fill_rect(&canvas, &button_c_rect, button_c);

    for (int i = 0; i < 5; ++i)
    {
        const lh_math_rect_t list_row = rect(32, 120 + i * 22, 224, 18);
        const lh_u32_t color = (i == 2) ? row_selected : row;
        lh_draw_canvas_fill_rect(&canvas, &list_row, color);
    }

    /* A clipped red box: only the clipped part may appear. */
    const lh_math_rect_t clip_area = rect(240, 180, 60, 40);
    const lh_math_rect_t clipped_box = rect(230, 170, 100, 100);
    lh_draw_canvas_clip(&canvas, &clip_area);
    lh_draw_canvas_fill_rect(&canvas, &clipped_box, red);
    lh_draw_canvas_unclip(&canvas);

    /* A translated chip: it must appear at (+10,+10), not at the recorded place. */
    const lh_math_rect_t chip = rect(250, 30, 20, 20);
    lh_draw_canvas_translate(&canvas, 10, 10);
    lh_draw_canvas_fill_rect(&canvas, &chip, green);
    lh_draw_canvas_translate(&canvas, -10, -10);

    /* Translucent overlay over the panel; the target blends it. */
    const lh_math_rect_t overlay_rect = rect(40, 90, 100, 20);
    lh_draw_canvas_fill_rect(&canvas, &overlay_rect, overlay);
    lh_draw_canvas_end_chunk(&canvas);

    const auto *data = static_cast<const lh_byte_t *>(lh_array_get_begin(&list));
    std::vector<lh_byte_t> out(data, data + lh_array_get_size(&list));
    lh_array_deinit(&list);
    return out;
}

struct scene
{
    std::vector<lh_byte_t> list;
    std::vector<lh_byte_t> pixels;
    lh_draw_target_t target;
    lh_draw_backend_t backend;
    lh_draw_machine_t machine;

    explicit scene()
        : pixels(static_cast<std::size_t>(screen_width) * screen_height * LH_DRAW_COLOR_PACKED_SIZE)
    {
        lh_draw_target_init(&target, pixels.data(), screen_width, screen_height,
                            static_cast<lh_usize_t>(screen_width) * LH_DRAW_COLOR_PACKED_SIZE);
        lh_draw_target_backend_init(&backend);
        lh_draw_machine_init(&machine, &backend, &target);
    }

    void
    play()
    {
        play(rect(0, 0, screen_width, screen_height));
    }

    void
    play(const lh_math_rect_t &damage)
    {
        ASSERT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &damage));
    }
};

lh_u32_t
pixel(const scene &s, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_draw_target_get_color(&s.target, x, y);
}

} // namespace

TEST(ui_slice, composes_rects_alpha_clip_and_translate)
{
    scene s;
    s.list = record_screen();
    s.play();

    EXPECT_EQ(pixel(s, 2, 2), background);
    EXPECT_EQ(pixel(s, 20, 20), panel);
    EXPECT_EQ(pixel(s, 60, 60), button_a);
    EXPECT_EQ(pixel(s, 150, 60), button_b);
    EXPECT_EQ(pixel(s, 240, 60), button_c);
    EXPECT_EQ(pixel(s, 40, 125), row);
    EXPECT_EQ(pixel(s, 40, 169), row_selected);

    /* Shadow is drawn under the panel; it shows outside the panel's bottom edge. */
    EXPECT_EQ(pixel(s, 300, 226), lh_draw_color_blend_over(background, shadow));

    /* Clipped red box: inside the clip is red, outside it the panel remains. */
    EXPECT_EQ(pixel(s, 245, 190), red);
    EXPECT_EQ(pixel(s, 235, 185), panel);

    /* Translated chip appears at +10,+10. */
    EXPECT_EQ(pixel(s, 270, 50), green);
    EXPECT_NE(pixel(s, 255, 45), green);

    /* Translucent overlay blends with the panel underneath. */
    EXPECT_EQ(pixel(s, 90, 100), lh_draw_color_blend_over(panel, overlay));
}

TEST(ui_slice, replay_is_deterministic)
{
    const std::vector<lh_byte_t> list = record_screen();

    scene a;
    a.list = list;
    a.play();

    scene b;
    b.list = list;
    b.play();

    EXPECT_EQ(a.pixels, b.pixels);
}

bool
same_except_damage(const std::vector<lh_byte_t> &actual, const std::vector<lh_byte_t> &expected,
                   const lh_math_rect_t &damage)
{
    for (lh_math_scalar_t y = 0; y < screen_height; ++y)
    {
        for (lh_math_scalar_t x = 0; x < screen_width; ++x)
        {
            const bool inside = x >= lh_math_rect_get_x(&damage) &&
                                x < lh_math_rect_get_x(&damage) + lh_math_rect_get_width(&damage) &&
                                y >= lh_math_rect_get_y(&damage) &&
                                y < lh_math_rect_get_y(&damage) + lh_math_rect_get_height(&damage);
            if (inside)
            {
                continue;
            }
            const std::size_t i =
                (static_cast<std::size_t>(y) * screen_width + x) * LH_DRAW_COLOR_PACKED_SIZE;
            if (std::memcmp(&actual[i], &expected[i], LH_DRAW_COLOR_PACKED_SIZE) != 0)
            {
                return false;
            }
        }
    }
    return true;
}

TEST(ui_slice, damage_only_redraws_its_region)
{
    scene s;
    s.list = record_screen();
    s.play();

    const auto before = s.pixels;
    const lh_math_rect_t damage = rect(124, 48, 72, 40);

    s.list = record_screen(0xFF00FFFF); /* button B becomes magenta */
    s.play(damage);

    EXPECT_EQ(pixel(s, 150, 60), 0xFF00FFFFU);
    EXPECT_TRUE(same_except_damage(s.pixels, before, damage));
    EXPECT_NE(s.pixels, before);
}

TEST(ui_slice, alpha_blends_over_a_transparent_target)
{
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    const lh_math_rect_t small = rect(0, 0, 8, 8);
    lh_draw_canvas_fill_rect(&canvas, &small, 0xFF000080);
    lh_draw_canvas_end_chunk(&canvas);

    std::vector<lh_byte_t> pixels(8 * 8 * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 8, 8, 8 * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    const lh_math_rect_t screen = rect(0, 0, 8, 8);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
                                         lh_array_get_size(&list), &screen));

    EXPECT_EQ(lh_draw_target_get_color(&target, 4, 4), lh_draw_color_blend_over(0U, 0xFF000080U));
    lh_array_deinit(&list);
}

/*
 * Stage 0 metrics of the slice (docs/ui-engine-plan.md, section 1.3): what one
 * frame of this screen costs in list bytes, backend calls and allocations. The
 * numbers are exact for this screen and this format; a change to the format or
 * to the machine that moves them is a decision, not noise.
 */

struct counting_target
{
    lh_draw_target_t *target;
    int fills;
};

extern "C" lh_void
counting_fill_rect(lh_ptr context, const lh_math_rect_t *r, lh_u32_t color)
{
    auto *self = static_cast<counting_target *>(context);
    ++self->fills;
    lh_draw_target_backend_fill_rect(self->target, r, color);
}

int
count_fills(const std::vector<lh_byte_t> &list, const lh_math_rect_t &damage)
{
    std::vector<lh_byte_t> pixels(static_cast<std::size_t>(screen_width) * screen_height *
                                  LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), screen_width, screen_height,
                        static_cast<lh_usize_t>(screen_width) * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_backend_init(&backend);
    lh_draw_backend_set_fill_rect(&backend, counting_fill_rect);
    counting_target counter{&target, 0};
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &counter);
    EXPECT_TRUE(lh_draw_machine_try_play(&machine, list.data(), list.size(), &damage));
    return counter.fills;
}

TEST(ui_slice, metrics_list_bytes_of_the_screen)
{
    /* 18 commands: 14 fills, one clip/unclip pair, two translates, in one chunk. */
    const std::vector<lh_byte_t> list = record_screen();
    RecordProperty("list_bytes", static_cast<int>(list.size()));
    EXPECT_EQ(list.size(), 214U);
}

TEST(ui_slice, metrics_backend_calls_per_frame)
{
    const std::vector<lh_byte_t> list = record_screen();

    /* The whole screen: every fill reaches the backend once. */
    EXPECT_EQ(count_fills(list, rect(0, 0, screen_width, screen_height)), 14);

    /* Damage over button B only: background, shadow, panel and the button. */
    EXPECT_EQ(count_fills(list, rect(124, 48, 72, 40)), 4);
}

TEST(ui_slice, metrics_play_does_not_allocate)
{
    const std::vector<lh_byte_t> list = record_screen();
    scene s;
    s.list = list;

    lh_test::alloc_counter counter;
    s.play();
    s.play(rect(124, 48, 72, 40));
    EXPECT_EQ(counter.count(), 0);
}

TEST(ui_slice, metrics_record_allocations)
{
    /* The list grows from a capacity of one byte, so recording allocates; the
     * count is pinned so that a change to the growth policy is seen. */
    lh_test::alloc_counter counter;
    const std::vector<lh_byte_t> list = record_screen();
    RecordProperty("record_allocations", counter.count());
    EXPECT_EQ(counter.count(), 6);
}
