#include <lh/core/str/ptr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/ui/button.h>
#include <lh/ui/group.h>
#include <lh/ui/layout.h>
#include <lh/ui/list.h>

lh_str_view_t
layout_view_of(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

lh_void
ui_layout_vertical_stack_measures_and_arranges_with_padding_and_stretch(lh_test_t *test)
{
    lh_math_rect_t r1;
    lh_math_rect_init(&r1, 0, 0, 80, 30);
    lh_ui_button_t b1;
    lh_ui_button_init(&b1, &r1, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    const lh_str_view_t items[3] = {layout_view_of("A"), layout_view_of("B"), layout_view_of("C")};
    lh_math_rect_t r2;
    lh_math_rect_init(&r2, 0, 0, 120, 10);
    lh_ui_list_t list;
    lh_ui_list_init(&list, &r2, items, 3U, 20);

    lh_ui_widget_t widgets[2];
    lh_ui_widget_init(&widgets[0], lh_ui_button_get_widget_api(), &b1);
    lh_ui_widget_init(&widgets[1], lh_ui_list_get_widget_api(), &list);

    lh_ui_layout_t layout;
    lh_ui_layout_init(&layout, lh_ui_layout_axis_vertical, 10, 8, lh_bool_true);

    lh_math_size_t avail;
    lh_math_size_init(&avail, 300, 300);
    lh_math_size_t desired;
    lh_ui_layout_measure(&layout, widgets, 2U, &avail, &desired);
    /* width = 120 + 2*10 = 140; height = (30 + 60) + 8 + 2*10 = 118 */
    lh_test_check_eq(test, lh_math_size_get_width(&desired), 140);
    lh_test_check_eq(test, lh_math_size_get_height(&desired), 118);

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 20, 30, 200, 200);
    lh_ui_layout_arrange(&layout, widgets, 2U, &bounds);

    /* b1 at (30, 40), stretched width 180, height 30 */
    lh_test_check_eq(test, lh_math_rect_get_x(lh_ui_button_get_rect(&b1)), 30);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_ui_button_get_rect(&b1)), 40);
    lh_test_check_eq(test, lh_math_rect_get_width(lh_ui_button_get_rect(&b1)), 180);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_ui_button_get_rect(&b1)), 30);

    /* list at (30, 40 + 30 + 8 = 78), stretched width 180, height 60 */
    lh_test_check_eq(test, lh_math_rect_get_x(lh_ui_list_get_rect(&list)), 30);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_ui_list_get_rect(&list)), 78);
    lh_test_check_eq(test, lh_math_rect_get_width(lh_ui_list_get_rect(&list)), 180);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_ui_list_get_rect(&list)), 60);
}

lh_void
ui_layout_horizontal_stack_places_items_side_by_side(lh_test_t *test)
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
    lh_ui_widget_init(&widgets[0], lh_ui_button_get_widget_api(), &b1);
    lh_ui_widget_init(&widgets[1], lh_ui_button_get_widget_api(), &b2);

    lh_ui_layout_t layout;
    lh_ui_layout_init(&layout, lh_ui_layout_axis_horizontal, 4, 6, lh_bool_false);

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 10, 200, 80);
    lh_ui_layout_arrange(&layout, widgets, 2U, &bounds);

    lh_test_check_eq(test, lh_math_rect_get_x(lh_ui_button_get_rect(&b1)), 14);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_ui_button_get_rect(&b1)), 14);
    lh_test_check_eq(test, lh_math_rect_get_x(lh_ui_button_get_rect(&b2)), 70);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_ui_button_get_rect(&b2)), 14);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_ui_button_get_rect(&b1)), 24);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_ui_button_get_rect(&b2)), 32);
}

lh_void
ui_layout_vertical_flex_distributes_remaining_height_across_group(lh_test_t *test)
{
    lh_math_rect_t r1;
    lh_math_rect_init(&r1, 0, 0, 100, 30);
    lh_ui_button_t b1;
    lh_ui_button_init(&b1, &r1, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_math_rect_t r2;
    lh_math_rect_init(&r2, 0, 0, 100, 20);
    lh_ui_button_t b2;
    lh_ui_button_init(&b2, &r2, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_math_rect_t r3;
    lh_math_rect_init(&r3, 0, 0, 100, 20);
    lh_ui_button_t b3;
    lh_ui_button_init(&b3, &r3, 0x111111FFU, 0x222222FFU, 0x333333FFU);

    lh_ui_widget_t widgets[3];
    lh_ui_widget_init(&widgets[0], lh_ui_button_get_widget_api(), &b1);
    lh_ui_widget_init(&widgets[1], lh_ui_button_get_widget_api(), &b2);
    lh_ui_widget_set_flex(&widgets[1], 1U);
    lh_ui_widget_init(&widgets[2], lh_ui_button_get_widget_api(), &b3);
    lh_ui_widget_set_flex(&widgets[2], 2U);

    lh_ui_layout_t layout;
    lh_ui_layout_init(&layout, lh_ui_layout_axis_vertical, 10, 5, lh_bool_true);

    lh_ui_group_t group;
    lh_ui_group_init(&group, widgets, 3U);
    lh_ui_group_set_layout(&group, &layout);

    lh_ui_widget_t root;
    lh_ui_widget_init(&root, lh_ui_group_get_widget_api(), &group);

    /* inner_h = 200 - 20 = 180; fixed = 30; gaps = 10; rem = 140 => flex1=46, flex2=94 */
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 300, 200);
    lh_ui_widget_arrange(&root, &bounds);

    lh_test_check_eq(test, lh_math_rect_get_width(lh_ui_button_get_rect(&b1)), 280);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_ui_button_get_rect(&b1)), 30);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_ui_button_get_rect(&b2)), 45);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_ui_button_get_rect(&b2)), 46);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_ui_button_get_rect(&b3)), 96);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_ui_button_get_rect(&b3)), 94);
}

lh_void
ui_layout_group_switches_between_layout_grid_and_wrap(lh_test_t *test)
{
    lh_ui_group_t group;
    lh_ui_group_init(&group, lh_null, 0U);
    lh_ui_layout_t layout = {0};
    lh_ui_grid_t grid = {0};
    lh_ui_wrap_t wrap = {0};

    lh_ui_group_set_layout(&group, &layout);
    lh_test_check_eq(test, lh_ui_group_get_layout(&group), &layout);
    lh_test_check_eq(test, lh_ui_group_get_grid(&group), lh_null);
    lh_test_check_eq(test, lh_ui_group_get_wrap(&group), lh_null);

    lh_ui_group_set_grid(&group, &grid);
    lh_test_check_eq(test, lh_ui_group_get_layout(&group), lh_null);
    lh_test_check_eq(test, lh_ui_group_get_grid(&group), &grid);
    lh_test_check_eq(test, lh_ui_group_get_wrap(&group), lh_null);

    lh_ui_group_set_wrap(&group, &wrap);
    lh_test_check_eq(test, lh_ui_group_get_layout(&group), lh_null);
    lh_test_check_eq(test, lh_ui_group_get_grid(&group), lh_null);
    lh_test_check_eq(test, lh_ui_group_get_wrap(&group), &wrap);

    lh_ui_group_set_layout(&group, &layout);
    lh_test_check_eq(test, lh_ui_group_get_layout(&group), &layout);
    lh_test_check_eq(test, lh_ui_group_get_grid(&group), lh_null);
    lh_test_check_eq(test, lh_ui_group_get_wrap(&group), lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_layout, vertical_stack_measures_and_arranges_with_padding_and_stretch),
    lh_test_entry_of(ui_layout, horizontal_stack_places_items_side_by_side),
    lh_test_entry_of(ui_layout, vertical_flex_distributes_remaining_height_across_group),
    lh_test_entry_of(ui_layout, group_switches_between_layout_grid_and_wrap),
};

const lh_test_list_t lh_ui_layout_tests = lh_test_list_initializer(entries);
