#include <gtest/gtest.h>

#include <lh/core/str/ptr.h>
#include <lh/ui/button.h>
#include <lh/ui/group.h>
#include <lh/ui/list.h>

namespace
{
struct custom_box
{
    lh_math_rect_t rect;
    lh_u32_t color;
    mutable int paints = 0;
};

const lh_math_rect_t *
custom_get_rect(const lh_ptr instance)
{
    return &static_cast<const custom_box *>(instance)->rect;
}

void
custom_paint(const lh_ptr instance, lh_draw_canvas_t *canvas)
{
    const auto *box = static_cast<const custom_box *>(instance);
    box->paints += 1;
    lh_draw_canvas_fill_rect(canvas, &box->rect, box->color);
}

lh_str_view_t
view_of(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

lh_input_event_t
navigate_ev(int dx, int dy)
{
    lh_input_event_t event;
    lh_input_event_init(&event, lh_input_kind_navigate, lh_input_device_kind_keyboard, 0U);
    lh_input_event_set_delta(&event, dx, dy);
    return event;
}

lh_input_event_t
click_ev(int x, int y)
{
    lh_input_event_t event;
    lh_input_event_init_pointer(&event, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(x),
                                lh_input_coord_from_int(y), 0U);
    lh_input_event_set_count(&event, 1U);
    return event;
}
} // namespace

TEST(ui_widget, custom_widget_plugs_in_without_core_edits)
{
    lh_ui_widget_api_t api;
    lh_ui_widget_api_init(&api);
    api.get_rect = custom_get_rect;
    api.paint = custom_paint;
    EXPECT_TRUE(lh_ui_widget_api_is_valid(&api));

    custom_box box;
    lh_math_rect_init(&box.rect, 5, 6, 30, 12);
    box.color = 0x112233FFU;

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, &api, &box);
    EXPECT_FALSE(lh_ui_widget_is_focusable(&w));

    lh_math_size_t avail;
    lh_math_size_init(&avail, 100, 100);
    lh_math_size_t desired;
    lh_ui_widget_measure(&w, &avail, &desired);
    EXPECT_EQ(lh_math_size_get_width(&desired), 30);
    EXPECT_EQ(lh_math_size_get_height(&desired), 12);

    lh_array_t commands;
    lh_draw_canvas_t canvas;
    lh_array_init(&commands, 1U);
    lh_draw_canvas_init(&canvas, &commands);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_widget_paint(&w, &canvas);
    lh_draw_canvas_end_chunk(&canvas);
    EXPECT_EQ(box.paints, 1);
    EXPECT_GT(lh_array_get_size(&commands), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);
    lh_array_deinit(&commands);
}

TEST(ui_widget, group_skips_non_focusable_and_routes_heterogeneous_widgets)
{
    lh_math_rect_t label_rect;
    lh_math_rect_init(&label_rect, 0, 0, 100, 16);
    lh_ui_label_t title;
    lh_ui_label_init(&title, &label_rect, lh_null, view_of("Title"), 0xFFFFFFFFU);

    lh_math_rect_t btn_rect;
    lh_math_rect_init(&btn_rect, 0, 20, 80, 30);
    lh_ui_button_t btn;
    lh_ui_button_init(&btn, &btn_rect, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    const lh_str_view_t items[2] = {view_of("A"), view_of("B")};
    lh_math_rect_t list_rect;
    lh_math_rect_init(&list_rect, 0, 60, 100, 40);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &list_rect, items, 2U, 20);

    lh_ui_widget_t widgets[3];
    lh_ui_widget_init(&widgets[0], lh_ui_label_get_widget_api(), &title);
    lh_ui_widget_init(&widgets[1], lh_ui_button_get_widget_api(), &btn);
    lh_ui_widget_init(&widgets[2], lh_ui_list_get_widget_api(), &list);

    lh_ui_group_t group;
    lh_ui_group_init(&group, widgets, 3U);

    /* Navigate skips non-focusable label at 0 -> lands on button at 1. */
    lh_math_rect_t damage;
    lh_input_event_t nav = navigate_ev(1, 0);
    ASSERT_TRUE(lh_ui_group_try_handle(&group, &nav, &damage));
    EXPECT_EQ(lh_ui_group_get_active(&group), 1);
    EXPECT_TRUE(lh_ui_button_is_active(&btn));

    /* Next navigate lands on list at 2. */
    ASSERT_TRUE(lh_ui_group_try_handle(&group, &nav, &damage));
    EXPECT_EQ(lh_ui_group_get_active(&group), 2);
    EXPECT_FALSE(lh_ui_button_is_active(&btn));
    EXPECT_TRUE(lh_ui_list_is_active(&list));

    /* Click on row 1 of list (y = 60 + 25 = 85). */
    lh_input_event_t clk = click_ev(10, 85);
    ASSERT_TRUE(lh_ui_group_try_handle(&group, &clk, &damage));
    EXPECT_EQ(lh_ui_list_get_selected(&list), 1);

    /* Paint all 3 widgets in one chunk. */
    lh_array_t commands;
    lh_draw_canvas_t canvas;
    lh_array_init(&commands, 1U);
    lh_draw_canvas_init(&canvas, &commands);
    lh_ui_group_paint(&group, &canvas);
    EXPECT_GT(lh_array_get_size(&commands), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);
    lh_array_deinit(&commands);
}

TEST(ui_widget, nested_group_works_as_child_widget)
{
    lh_math_rect_t b1_rect;
    lh_math_rect_init(&b1_rect, 10, 10, 40, 20);
    lh_ui_button_t b1;
    lh_ui_button_init(&b1, &b1_rect, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_math_rect_t b2_rect;
    lh_math_rect_init(&b2_rect, 60, 10, 40, 20);
    lh_ui_button_t b2;
    lh_ui_button_init(&b2, &b2_rect, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_ui_widget_t row_widgets[2];
    lh_ui_widget_init(&row_widgets[0], lh_ui_button_get_widget_api(), &b1);
    lh_ui_widget_init(&row_widgets[1], lh_ui_button_get_widget_api(), &b2);

    lh_ui_group_t row;
    lh_ui_group_init(&row, row_widgets, 2U);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_group_get_rect(&row)), 10);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_group_get_rect(&row)), 90);

    lh_ui_widget_t root_widgets[1];
    lh_ui_widget_init(&root_widgets[0], lh_ui_group_get_widget_api(), &row);

    lh_ui_group_t root;
    lh_ui_group_init(&root, root_widgets, 1U);

    /* Click hits b2 inside nested row at (70, 15). */
    lh_math_rect_t damage;
    lh_input_event_t down;
    lh_input_event_init_pointer(&down, lh_input_kind_pointer_down, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(70),
                                lh_input_coord_from_int(15), 0U);
    ASSERT_TRUE(lh_ui_group_try_handle(&root, &down, &damage));
    EXPECT_EQ(lh_ui_button_get_state(&b2), lh_ui_button_state_pressed);

    lh_array_t commands;
    lh_draw_canvas_t canvas;
    lh_array_init(&commands, 1U);
    lh_draw_canvas_init(&canvas, &commands);
    lh_ui_group_paint(&root, &canvas);
    EXPECT_GT(lh_array_get_size(&commands), LH_DRAW_CHUNK_HEADER_PACKED_SIZE);
    lh_array_deinit(&commands);
}

TEST(ui_widget, disabled_widget_ignores_input_and_focus)
{
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 40, 20);
    lh_ui_button_t btn;
    lh_ui_button_init(&btn, &rect, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_button_get_widget_api(), &btn);
    EXPECT_TRUE(lh_ui_widget_is_enabled(&w));
    EXPECT_TRUE(lh_ui_widget_is_focusable(&w));

    lh_ui_widget_set_enabled(&w, lh_bool_false);
    EXPECT_FALSE(lh_ui_widget_is_enabled(&w));
    EXPECT_FALSE(lh_ui_widget_is_focusable(&w));

    lh_input_event_t down;
    lh_input_event_init_pointer(&down, lh_input_kind_pointer_down, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(10), 0U);
    EXPECT_FALSE(lh_ui_widget_try_handle(&w, &down));
    EXPECT_EQ(lh_ui_button_get_state(&btn), lh_ui_button_state_idle);

    lh_ui_widget_set_enabled(&w, lh_bool_true);
    EXPECT_TRUE(lh_ui_widget_is_focusable(&w));
    EXPECT_TRUE(lh_ui_widget_try_handle(&w, &down));
    EXPECT_EQ(lh_ui_button_get_state(&btn), lh_ui_button_state_pressed);
}
