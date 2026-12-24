#include <gtest/gtest.h>

#include <lh/core/str/ptr.h>
#include <lh/ui/button.h>
#include <lh/ui/layout.h>
#include <lh/ui/list.h>

namespace
{
lh_str_view_t
view_of(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}
} // namespace

TEST(ui_layout, vertical_stack_measures_and_arranges_with_padding_and_stretch)
{
    lh_math_rect_t r1;
    lh_math_rect_init(&r1, 0, 0, 80, 30);
    lh_ui_button_t b1;
    lh_ui_button_init(&b1, &r1, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    const lh_str_view_t items[3] = {view_of("A"), view_of("B"), view_of("C")};
    lh_math_rect_t r2;
    lh_math_rect_init(&r2, 0, 0, 120, 10);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &r2, items, 3U, 20);

    lh_ui_widget_t widgets[2];
    lh_ui_widget_init(&widgets[0], lh_ui_button_get_widget_ops(), &b1);
    lh_ui_widget_init(&widgets[1], lh_ui_list_get_widget_ops(), &list);

    lh_ui_layout_t layout;
    lh_ui_layout_init(&layout, lh_ui_layout_axis_vertical, 10, 8, lh_bool_true);

    lh_math_size_t avail;
    lh_math_size_init(&avail, 300, 300);
    lh_math_size_t desired;
    lh_ui_layout_measure(&layout, widgets, 2U, &avail, &desired);
    /* width = 120 + 2*10 = 140; height = (30 + 60) + 8 + 2*10 = 118 */
    EXPECT_EQ(lh_math_size_get_width(&desired), 140);
    EXPECT_EQ(lh_math_size_get_height(&desired), 118);

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 20, 30, 200, 200);
    lh_ui_layout_arrange(&layout, widgets, 2U, &bounds);

    /* b1 at (30, 40), stretched width 180, height 30 */
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_button_get_rect(&b1)), 30);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_button_get_rect(&b1)), 40);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_button_get_rect(&b1)), 180);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_button_get_rect(&b1)), 30);

    /* list at (30, 40 + 30 + 8 = 78), stretched width 180, height 60 */
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_list_get_rect(&list)), 30);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_list_get_rect(&list)), 78);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_list_get_rect(&list)), 180);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_list_get_rect(&list)), 60);
}

TEST(ui_layout, horizontal_stack_places_items_side_by_side)
{
    lh_math_rect_t r1;
    lh_math_rect_init(&r1, 0, 0, 50, 24);
    lh_ui_button_t b1;
    lh_ui_button_init(&b1, &r1, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_math_rect_t r2;
    lh_math_rect_init(&r2, 0, 0, 70, 32);
    lh_ui_button_t b2;
    lh_ui_button_init(&b2, &r2, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_ui_widget_t widgets[2];
    lh_ui_widget_init(&widgets[0], lh_ui_button_get_widget_ops(), &b1);
    lh_ui_widget_init(&widgets[1], lh_ui_button_get_widget_ops(), &b2);

    lh_ui_layout_t layout;
    lh_ui_layout_init(&layout, lh_ui_layout_axis_horizontal, 4, 6, lh_bool_false);

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 10, 200, 80);
    lh_ui_layout_arrange(&layout, widgets, 2U, &bounds);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_button_get_rect(&b1)), 14);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_button_get_rect(&b1)), 14);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_button_get_rect(&b2)), 70);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_button_get_rect(&b2)), 14);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_button_get_rect(&b1)), 24);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_button_get_rect(&b2)), 32);
}
