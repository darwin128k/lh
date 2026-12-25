/**
 * @file tabs.cpp
 * @brief Tests for the OS-free tabbed container widget.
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
#include <lh/core/str/ptr.h>
#include <lh/ui/panel.h>
#include <lh/ui/tabs.h>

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

lh_str_view_t
view(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

struct tab_record
{
    int calls;
    lh_usize_t last;
};

lh_void
record_tab(lh_ui_tabs_t *, lh_usize_t index, lh_ptr context)
{
    auto *rec = static_cast<tab_record *>(context);
    ++rec->calls;
    rec->last = index;
}

} // namespace

TEST(ui_tabs, switches_pages_on_click_and_navigate_and_paints_active_page)
{
    const lh_math_rect_t bounds = rect(0, 0, 20, 12);
    lh_ui_panel_t p0;
    lh_ui_panel_t p1;
    lh_ui_panel_init(&p0, &bounds, 0xFF0000FFU);
    lh_ui_panel_init(&p1, &bounds, 0x00FF00FFU);

    lh_ui_widget_t w0;
    lh_ui_widget_t w1;
    lh_ui_widget_init(&w0, lh_ui_panel_get_widget_api(), &p0);
    lh_ui_widget_init(&w1, lh_ui_panel_get_widget_api(), &p1);
    lh_ui_widget_t *pages[2] = {&w0, &w1};
    const lh_str_view_t titles[2] = {view("ONE"), view("TWO")};

    lh_ui_tabs_t tabs;
    lh_ui_tabs_init(&tabs, &bounds, titles, pages, 2U, 4);

    tab_record rec = {0, 0U};
    lh_ui_tabs_set_on_change(&tabs, record_tab, &rec);

    lh_ui_widget_t tabs_w;
    lh_ui_widget_init(&tabs_w, lh_ui_tabs_get_widget_api(), &tabs);
    lh_ui_widget_arrange(&tabs_w, &bounds);

    EXPECT_EQ(lh_math_rect_get_y(lh_ui_panel_get_rect(&p0)), 4);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_panel_get_rect(&p0)), 8);

    /* Click second tab (x=15, y=2). */
    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(15),
                                lh_input_coord_from_int(2), 0U);
    EXPECT_TRUE(lh_ui_widget_try_handle(&tabs_w, &click));
    EXPECT_EQ(lh_ui_tabs_get_active_tab(&tabs), 1);
    EXPECT_EQ(rec.calls, 1);
    EXPECT_EQ(rec.last, 1U);

    /* Paint and verify active page 1 (green) is drawn below header. */
    std::vector<lh_byte_t> pixels(20U * 12U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 20U, 12U, 20U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_widget_paint(&tabs_w, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_data(&list)),
                                         lh_array_get_size(&list), &bounds));
    lh_array_deinit(&list);

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 20U + x) * LH_DRAW_COLOR_PACKED_SIZE); };
    EXPECT_EQ(pixel_at(10U, 8U), 0x00FF00FFU);

    /* Keyboard navigate left switches back to tab 0 when active. */
    lh_ui_widget_set_active(&tabs_w, lh_bool_true);
    lh_input_event_t nav_left;
    lh_input_event_init(&nav_left, lh_input_kind_navigate, lh_input_device_kind_keyboard, 0U);
    lh_input_event_set_delta(&nav_left, -1, 0);
    EXPECT_TRUE(lh_ui_widget_try_handle(&tabs_w, &nav_left));
    EXPECT_EQ(lh_ui_tabs_get_active_tab(&tabs), 0);
    EXPECT_EQ(rec.calls, 2);
}
