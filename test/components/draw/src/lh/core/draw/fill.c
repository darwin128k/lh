/**
 * @file fill.c
 * @brief One fill as the machine hands it to a backend.
 */

#include <lh/core/draw/fill.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
draw_fill_keeps_a_rectangle_and_a_colour(lh_test_t *test)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, 1, 2, 3, 4);
    lh_draw_fill_t fill;
    lh_draw_fill_init(&fill, &r, 0x11223344U);

    lh_test_check(test, lh_math_rect_eq(lh_draw_fill_get_rect(&fill), &r));
    lh_test_check_eq(test, lh_draw_fill_get_color(&fill), 0x11223344u);

    lh_math_rect_set_x(lh_draw_fill_get_rect_mut(&fill), 9);
    lh_draw_fill_set_color(&fill, 7U);
    lh_test_check_eq(test, lh_math_rect_get_x(lh_draw_fill_get_rect(&fill)), 9);
    lh_test_check_eq(test, lh_draw_fill_get_color(&fill), 7u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_fill, keeps_a_rectangle_and_a_colour),
};

const lh_test_list_t lh_core_draw_fill_tests = lh_test_list_initializer(entries);
