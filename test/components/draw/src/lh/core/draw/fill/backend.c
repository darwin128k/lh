/**
 * @file backend.c
 * @brief A backend that keeps the fills of a frame in an array.
 */

#include <lh/core/draw/fill/backend.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
fill_backend_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

lh_void
draw_fill_backend_begin_empties_and_fill_rect_appends_in_order(lh_test_t *test)
{
    lh_array_t fills;
    lh_array_init(&fills, sizeof(lh_draw_fill_t));
    lh_draw_backend_t backend;
    lh_draw_fill_backend_init(&backend);

    lh_test_check(test, lh_draw_backend_is_complete(&backend));
    lh_test_check_eq(test, lh_draw_backend_get_end(&backend), lh_null);

    const lh_math_rect_t screen = fill_backend_rect(0, 0, 32, 24);
    const lh_math_rect_t a = fill_backend_rect(1, 2, 3, 4);
    const lh_math_rect_t b = fill_backend_rect(5, 6, 7, 8);
    lh_draw_backend_begin(&backend, &fills, &screen);
    lh_draw_backend_fill_rect(&backend, &fills, &a, 0xAU);
    lh_draw_backend_fill_rect(&backend, &fills, &b, 0xBU);
    lh_test_require_eq(test, lh_array_get_size(&fills), 2u);
    const lh_draw_fill_t *kept = (const lh_draw_fill_t *)lh_array_get_begin(&fills);
    lh_test_check(test, lh_math_rect_eq(lh_draw_fill_get_rect(&kept[0]), &a));
    lh_test_check_eq(test, lh_draw_fill_get_color(&kept[0]), 0xAu);
    lh_test_check(test, lh_math_rect_eq(lh_draw_fill_get_rect(&kept[1]), &b));
    lh_test_check_eq(test, lh_draw_fill_get_color(&kept[1]), 0xBu);

    lh_draw_backend_begin(&backend, &fills, &screen); /* the next frame */
    lh_test_check_eq(test, lh_array_get_size(&fills), 0u);
    lh_array_deinit(&fills);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_fill_backend, begin_empties_and_fill_rect_appends_in_order),
};

const lh_test_list_t lh_core_draw_fill_backend_tests = lh_test_list_initializer(entries);
