/**
 * @file scroll.cpp
 * @brief Tests for the OS-free scrollable viewport container.
 */

#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/ui/button.h>
#include <lh/ui/group.h>
#include <lh/ui/scroll.h>

#include <vector>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

struct activation_record
{
    int calls;
    lh_u32_t count;
};

lh_void
record_activation(lh_ui_button_t *, lh_u32_t count, lh_ptr context)
{
    auto *record = static_cast<activation_record *>(context);
    ++record->calls;
    record->count = count;
}

} // namespace

TEST(ui_scroll, clips_and_translates_child_paint)
{
    const lh_math_rect_t top_rect = rect(2, 2, 6, 6);
    const lh_math_rect_t bot_rect = rect(2, 8, 6, 6);
    lh_ui_button_t top_btn;
    lh_ui_button_t bot_btn;
    lh_ui_button_init(&top_btn, &top_rect, 0xFF0000FFU, 0xFF0000FFU, 0xFF0000FFU);
    lh_ui_button_init(&bot_btn, &bot_rect, 0x00FF00FFU, 0x00FF00FFU, 0x00FF00FFU);

    lh_ui_widget_t items[2];
    lh_ui_widget_init(&items[0], lh_ui_button_get_widget_api(), &top_btn);
    lh_ui_widget_init(&items[1], lh_ui_button_get_widget_api(), &bot_btn);

    lh_ui_group_t group;
    lh_ui_group_init(&group, items, 2U);

    lh_ui_widget_t group_widget;
    lh_ui_widget_init(&group_widget, lh_ui_group_get_widget_api(), &group);

    const lh_math_rect_t viewport = rect(2, 2, 6, 6);
    lh_ui_scroll_t scroll;
    lh_ui_scroll_init(&scroll, &viewport, &group_widget);
    lh_ui_scroll_arrange(&scroll, &viewport);

    EXPECT_EQ(lh_ui_scroll_get_max_scroll_y(&scroll), 6);
    lh_ui_scroll_set_scroll_y(&scroll, 6);

    std::vector<lh_byte_t> pixels(10U * 10U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 10U, 10U, 10U * LH_DRAW_COLOR_PACKED_SIZE);
    const lh_math_rect_t full = rect(0, 0, 10, 10);
    lh_draw_target_fill_rect(&target, &full, 0x000000FFU);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_scroll_paint(&scroll, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_data(&list)),
                                         lh_array_get_size(&list), &full));

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 10U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    /* Outside viewport stays black; inside shows second (green) button. */
    EXPECT_EQ(pixel_at(1U, 1U), 0x000000FFU);
    EXPECT_EQ(pixel_at(8U, 8U), 0x000000FFU);
    EXPECT_EQ(pixel_at(4U, 4U), 0x00FF00FFU);

    lh_array_deinit(&list);
}

TEST(ui_scroll, wheel_scrolls_and_clamps_within_bounds)
{
    const lh_math_rect_t b_rect = rect(0, 0, 10, 20);
    lh_ui_button_t big_btn;
    lh_ui_button_init(&big_btn, &b_rect, 1U, 2U, 3U);

    lh_ui_widget_t child;
    lh_ui_widget_init(&child, lh_ui_button_get_widget_api(), &big_btn);

    const lh_math_rect_t viewport = rect(0, 0, 10, 10);
    lh_ui_scroll_t scroll;
    lh_ui_scroll_init(&scroll, &viewport, &child);
    lh_ui_scroll_set_wheel_step(&scroll, 4);
    lh_ui_scroll_arrange(&scroll, &viewport);

    lh_input_event_t wheel_down;
    lh_input_event_init_wheel(&wheel_down, lh_input_coord_from_int(5), lh_input_coord_from_int(5),
                              0, -LH_INPUT_WHEEL_NOTCH, 0U);
    EXPECT_TRUE(lh_ui_scroll_try_handle(&scroll, &wheel_down));
    EXPECT_EQ(lh_ui_scroll_get_scroll_y(&scroll), 4);

    EXPECT_TRUE(lh_ui_scroll_try_handle(&scroll, &wheel_down));
    EXPECT_EQ(lh_ui_scroll_get_scroll_y(&scroll), 8);

    EXPECT_TRUE(lh_ui_scroll_try_handle(&scroll, &wheel_down));
    EXPECT_EQ(lh_ui_scroll_get_scroll_y(&scroll), 10);

    /* At bottom clamp, further wheel down returns false. */
    EXPECT_FALSE(lh_ui_scroll_try_handle(&scroll, &wheel_down));

    /* Wheel outside viewport is ignored. */
    lh_input_event_t wheel_out;
    lh_input_event_init_wheel(&wheel_out, lh_input_coord_from_int(20), lh_input_coord_from_int(5),
                              0, LH_INPUT_WHEEL_NOTCH, 0U);
    EXPECT_FALSE(lh_ui_scroll_try_handle(&scroll, &wheel_out));
    EXPECT_EQ(lh_ui_scroll_get_scroll_y(&scroll), 10);
}

TEST(ui_scroll, remaps_pointer_and_click_into_scrolled_child)
{
    const lh_math_rect_t top_rect = rect(0, 0, 20, 10);
    const lh_math_rect_t bot_rect = rect(0, 10, 20, 10);
    lh_ui_button_t top_btn;
    lh_ui_button_t bot_btn;
    lh_ui_button_init(&top_btn, &top_rect, 1U, 2U, 3U);
    lh_ui_button_init(&bot_btn, &bot_rect, 1U, 2U, 3U);

    activation_record top_rec = {0, 0U};
    activation_record bot_rec = {0, 0U};
    lh_ui_button_set_activate(&top_btn, record_activation, &top_rec);
    lh_ui_button_set_activate(&bot_btn, record_activation, &bot_rec);

    lh_ui_widget_t items[2];
    lh_ui_widget_init(&items[0], lh_ui_button_get_widget_api(), &top_btn);
    lh_ui_widget_init(&items[1], lh_ui_button_get_widget_api(), &bot_btn);

    lh_ui_group_t group;
    lh_ui_group_init(&group, items, 2U);

    lh_ui_widget_t group_widget;
    lh_ui_widget_init(&group_widget, lh_ui_group_get_widget_api(), &group);

    const lh_math_rect_t viewport = rect(0, 0, 20, 10);
    lh_ui_scroll_t scroll;
    lh_ui_scroll_init(&scroll, &viewport, &group_widget);
    lh_ui_scroll_arrange(&scroll, &viewport);
    lh_ui_scroll_set_scroll_y(&scroll, 10);

    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(5),
                                lh_input_coord_from_int(5), 0U);
    lh_input_event_set_count(&click, 1U);
    lh_ui_scroll_try_handle(&scroll, &click);

    EXPECT_EQ(top_rec.calls, 0);
    EXPECT_EQ(bot_rec.calls, 1);
    EXPECT_EQ(bot_rec.count, 1U);
}

TEST(ui_scroll, visible_range_and_clip_culling_skip_offscreen_children)
{
    lh_usize_t begin = 99U;
    lh_usize_t end = 99U;
    lh_ui_visible_range(100U, 20, 45, 50, &begin, &end);
    EXPECT_EQ(begin, 2U);
    EXPECT_EQ(end, 5U);

    lh_ui_visible_range(0U, 20, 0, 50, &begin, &end);
    EXPECT_EQ(begin, 0U);
    EXPECT_EQ(end, 0U);

    lh_ui_button_t vis_btn;
    lh_ui_button_t off_btn;
    const lh_math_rect_t vis_rect = rect(0, 0, 20, 10);
    const lh_math_rect_t off_rect = rect(0, 100, 20, 10);
    lh_ui_button_init(&vis_btn, &vis_rect, 0x112233FFU, 0x445566FFU, 0x778899FFU);
    lh_ui_button_init(&off_btn, &off_rect, 0xAABBCCDDU, 0x445566FFU, 0x778899FFU);

    lh_ui_widget_t both[2];
    lh_ui_widget_init(&both[0], lh_ui_button_get_widget_api(), &vis_btn);
    lh_ui_widget_init(&both[1], lh_ui_button_get_widget_api(), &off_btn);
    lh_ui_group_t g_both;
    lh_ui_group_init(&g_both, both, 2U);
    lh_ui_widget_t w_both;
    lh_ui_widget_init(&w_both, lh_ui_group_get_widget_api(), &g_both);

    lh_ui_widget_t only_vis[1];
    lh_ui_widget_init(&only_vis[0], lh_ui_button_get_widget_api(), &vis_btn);
    lh_ui_group_t g_vis;
    lh_ui_group_init(&g_vis, only_vis, 1U);
    lh_ui_widget_t w_vis;
    lh_ui_widget_init(&w_vis, lh_ui_group_get_widget_api(), &g_vis);

    const lh_math_rect_t viewport = rect(0, 0, 20, 20);
    lh_ui_scroll_t s_both;
    lh_ui_scroll_init(&s_both, &viewport, &w_both);
    lh_ui_scroll_t s_vis;
    lh_ui_scroll_init(&s_vis, &viewport, &w_vis);

    lh_array_t list_both;
    lh_array_t list_vis;
    lh_array_init(&list_both, 1U);
    lh_array_init(&list_vis, 1U);
    lh_draw_canvas_t c_both;
    lh_draw_canvas_t c_vis;
    lh_draw_canvas_init(&c_both, &list_both);
    lh_draw_canvas_init(&c_vis, &list_vis);

    lh_draw_canvas_begin_chunk(&c_both, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_scroll_paint(&s_both, &c_both);
    lh_draw_canvas_end_chunk(&c_both);

    lh_draw_canvas_begin_chunk(&c_vis, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_scroll_paint(&s_vis, &c_vis);
    lh_draw_canvas_end_chunk(&c_vis);

    EXPECT_EQ(lh_array_get_size(&list_both), lh_array_get_size(&list_vis));

    lh_array_deinit(&list_both);
    lh_array_deinit(&list_vis);
}
