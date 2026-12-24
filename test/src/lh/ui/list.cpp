#include <gtest/gtest.h>

#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/str/ptr.h>
#include <lh/ui/list.h>

#include <vector>

namespace
{
struct select_log
{
    lh_usize_t calls = 0U;
    lh_usize_t last_index = 0U;
};

void
on_select(lh_ui_list_t *list, lh_usize_t index, lh_ptr context)
{
    (void)list;
    auto *log = static_cast<select_log *>(context);
    log->calls += 1U;
    log->last_index = index;
}

lh_str_view_t
view_of(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

lh_input_event_t
pointer_ev(lh_input_kind_t kind, int x, int y)
{
    lh_input_event_t event;
    lh_input_event_init_pointer(&event, kind, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(x),
                                lh_input_coord_from_int(y), 0U);
    return event;
}

lh_input_event_t
click_ev(int x, int y)
{
    lh_input_event_t event = pointer_ev(lh_input_kind_click, x, y);
    lh_input_event_set_count(&event, 1U);
    return event;
}

lh_input_event_t
navigate_ev(int dx, int dy)
{
    lh_input_event_t event;
    lh_input_event_init(&event, lh_input_kind_navigate, lh_input_device_kind_keyboard, 0U);
    lh_input_event_set_delta(&event, dx, dy);
    return event;
}
} // namespace

TEST(ui_list, hover_click_and_navigate_update_selection_and_fire_callback)
{
    const lh_str_view_t items[5] = {view_of("One"), view_of("Two"), view_of("Three"),
                                    view_of("Four"), view_of("Five")};
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 10, 20, 100, 100);

    lh_ui_list_t list;
    lh_ui_list_init(&list, &rect, items, 5U, 20);

    select_log log;
    lh_ui_list_set_on_select(&list, on_select, &log);

    /* Hover row 2 (y = 20 + 2*20 + 5 = 65). */
    lh_input_event_t ev = pointer_ev(lh_input_kind_pointer_move, 20, 65);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &ev));
    EXPECT_EQ(lh_ui_list_get_hovered(&list), 2);
    EXPECT_FALSE(lh_ui_list_try_handle(&list, &ev));

    /* Leave clears hover. */
    ev = pointer_ev(lh_input_kind_pointer_leave, 0, 0);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &ev));
    EXPECT_EQ(lh_ui_list_get_hovered(&list), -1);

    /* Click row 1 (y = 20 + 25 = 45). */
    ev = click_ev(20, 45);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &ev));
    EXPECT_EQ(lh_ui_list_get_selected(&list), 1);
    EXPECT_EQ(log.calls, 1U);
    EXPECT_EQ(log.last_index, 1U);

    /* Navigate ignored when inactive. */
    ev = navigate_ev(0, 1);
    EXPECT_FALSE(lh_ui_list_try_handle(&list, &ev));

    /* Activate list and navigate down -> row 2, up -> row 1. */
    lh_ui_list_set_active(&list, lh_bool_true);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &ev));
    EXPECT_EQ(lh_ui_list_get_selected(&list), 2);
    EXPECT_EQ(log.calls, 2U);

    ev = navigate_ev(0, -1);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &ev));
    EXPECT_EQ(lh_ui_list_get_selected(&list), 1);
}

TEST(ui_list, paints_rows_selection_and_active_focus_into_target)
{
    const lh_str_view_t items[3] = {view_of("A"), view_of("B"), view_of("C")};
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 20, 30);

    lh_ui_list_t list;
    lh_ui_list_init(&list, &rect, items, 3U, 10);
    lh_ui_list_set_colors(&list, 0x101010FFU, 0x202020FFU, 0x303030FFU, 0x404040FFU, 0xFFFFFFFFU);
    lh_ui_list_set_selected(&list, 1);
    lh_ui_list_set_hovered(&list, 2);
    lh_ui_list_set_active(&list, lh_bool_true);
    lh_ui_list_set_focus_color(&list, 0xFF0000FFU);

    lh_array_t commands;
    lh_draw_canvas_t canvas;
    lh_array_init(&commands, 1U);
    lh_draw_canvas_init(&canvas, &commands);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_list_paint(&list, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    std::vector<lh_byte_t> pixels(20U * 30U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 20U, 30U, 20U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);

    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    ASSERT_TRUE(lh_draw_machine_try_play(
        &machine, static_cast<const lh_byte_t *>(lh_array_get_data(&commands)),
        lh_array_get_size(&commands), &rect));

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 20U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    /* Top focus strip at y=0..1, idle row 0 interior at y=5, selected row 1 at y=15, hovered row 2
     * at y=25. */
    EXPECT_EQ(pixel_at(5U, 0U), 0xFF0000FFU);
    EXPECT_EQ(pixel_at(5U, 5U), 0x202020FFU);
    EXPECT_EQ(pixel_at(5U, 15U), 0x404040FFU);
    EXPECT_EQ(pixel_at(5U, 25U), 0x303030FFU);
    EXPECT_EQ(pixel_at(5U, 29U), 0xFF0000FFU);

    lh_array_deinit(&commands);
}

TEST(ui_list, scrolls_with_wheel_and_navigate_and_hits_scrolled_row)
{
    const lh_str_view_t items[5] = {view_of("0"), view_of("1"), view_of("2"), view_of("3"),
                                    view_of("4")};
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 100, 40); /* shows 2 rows of height 20; max scroll = 60 */

    lh_ui_list_t list;
    lh_ui_list_init(&list, &rect, items, 5U, 20);
    EXPECT_EQ(lh_ui_list_get_max_scroll_y(&list), 60);

    /* Wheel down 1 notch (dy = -120) scrolls +20 px -> row 1 is now at y=0..19. */
    lh_input_event_t wheel;
    lh_input_event_init_wheel(&wheel, lh_input_coord_from_int(10), lh_input_coord_from_int(10), 0,
                              -LH_INPUT_WHEEL_NOTCH, 0U);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &wheel));
    EXPECT_EQ(lh_ui_list_get_scroll_y(&list), 20);

    /* Click at y = 5 hits row 1. */
    lh_input_event_t clk = click_ev(10, 5);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &clk));
    EXPECT_EQ(lh_ui_list_get_selected(&list), 1);

    /* Navigate down past visible window auto-scrolls to keep selected row visible. */
    lh_ui_list_set_active(&list, lh_bool_true);
    lh_input_event_t nav = navigate_ev(0, 1);
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &nav)); /* selected = 2 (y=40..60) -> scroll = 20 */
    EXPECT_TRUE(lh_ui_list_try_handle(&list, &nav)); /* selected = 3 (y=60..80) -> scroll = 40 */
    EXPECT_EQ(lh_ui_list_get_selected(&list), 3);
    EXPECT_EQ(lh_ui_list_get_scroll_y(&list), 40);
}
