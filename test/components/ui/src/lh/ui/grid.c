/**
 * @file grid.c
 * @brief Tests for the OS-free uniform-column grid layout.
 */

#include <lh/core/math/rect.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/ui/button.h>
#include <lh/ui/grid.h>
#include <lh/ui/widget.h>

lh_math_rect_t
grid_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_void
ui_grid_arranges_widgets_into_columns_and_rows_with_gaps(lh_test_t *test)
{
    const lh_math_rect_t initial = grid_rect(0, 0, 20, 15);
    lh_ui_button_t btns[3];
    lh_ui_widget_t items[3];
    for (int i = 0; i < 3; ++i)
    {
        lh_ui_button_init(&btns[i], &initial, 1U, 2U, 3U);
        lh_ui_widget_init(&items[i], lh_ui_button_get_widget_api(), &btns[i]);
    }

    lh_ui_grid_t grid;
    lh_ui_grid_init(&grid, 2U, 4, 6, 8, 0);

    lh_math_size_t avail;
    lh_math_size_init(&avail, 100, 100);
    lh_math_size_t desired;
    lh_ui_grid_measure(&grid, items, 3U, &avail, &desired);
    /* 2 rows of height 15 + gap_y 8 + padding 4*2 = 46. */
    lh_test_check_eq(test, lh_math_size_get_height(&desired), 46);

    const lh_math_rect_t bounds = grid_rect(10, 20, 100, 60);
    lh_ui_grid_arrange(&grid, items, 3U, &bounds);

    /* inner_w = 100 - 8 = 92; minus gap_x 6 = 86; col_w = 43. */
    const lh_math_rect_t *r0 = lh_ui_button_get_rect(&btns[0]);
    const lh_math_rect_t *r1 = lh_ui_button_get_rect(&btns[1]);
    const lh_math_rect_t *r2 = lh_ui_button_get_rect(&btns[2]);

    lh_test_check_eq(test, lh_math_rect_get_x(r0), 14);
    lh_test_check_eq(test, lh_math_rect_get_y(r0), 24);
    lh_test_check_eq(test, lh_math_rect_get_width(r0), 43);
    lh_test_check_eq(test, lh_math_rect_get_height(r0), 15);

    lh_test_check_eq(test, lh_math_rect_get_x(r1), 63);
    lh_test_check_eq(test, lh_math_rect_get_y(r1), 24);
    lh_test_check_eq(test, lh_math_rect_get_width(r1), 43);

    lh_test_check_eq(test, lh_math_rect_get_x(r2), 14);
    lh_test_check_eq(test, lh_math_rect_get_y(r2), 47);
    lh_test_check_eq(test, lh_math_rect_get_width(r2), 43);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_grid, arranges_widgets_into_columns_and_rows_with_gaps),
};

const lh_test_list_t lh_ui_grid_tests = lh_test_list_initializer(entries);
