#include <lh/core/draw/damage.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
damage_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_rect_t value;
    lh_math_rect_init(&value, x, y, width, height);
    return value;
}

lh_void
draw_damage_clips_to_bounds_and_ignores_outside(lh_test_t *test)
{
    lh_math_rect_t storage[4];
    const lh_math_rect_t bounds = damage_rect(0, 0, 100, 100);
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, storage, 4U, &bounds);
    lh_test_check(test, lh_draw_damage_is_empty(&damage));

    const lh_math_rect_t outside = damage_rect(120, 10, 20, 20);
    lh_draw_damage_add(&damage, &outside);
    lh_test_check(test, lh_draw_damage_is_empty(&damage));

    const lh_math_rect_t partial = damage_rect(-5, 10, 15, 20);
    lh_draw_damage_add(&damage, &partial);
    lh_test_require_eq(test, lh_draw_damage_get_count(&damage), 1U);

    const lh_math_rect_t expected = damage_rect(0, 10, 10, 20);
    lh_test_check(test, lh_math_rect_eq(lh_draw_damage_get_rects(&damage), &expected));
}

lh_void
draw_damage_merges_intersecting_rectangles(lh_test_t *test)
{
    lh_math_rect_t storage[4];
    const lh_math_rect_t bounds = damage_rect(0, 0, 100, 100);
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, storage, 4U, &bounds);

    const lh_math_rect_t a = damage_rect(10, 10, 20, 20);
    const lh_math_rect_t b = damage_rect(25, 15, 15, 20);
    const lh_math_rect_t c = damage_rect(70, 70, 10, 10);
    lh_draw_damage_add(&damage, &a);
    lh_draw_damage_add(&damage, &b);
    lh_draw_damage_add(&damage, &c);

    lh_test_require_eq(test, lh_draw_damage_get_count(&damage), 2U);
    const lh_math_rect_t merged = damage_rect(10, 10, 30, 25);
    lh_test_check(test, lh_math_rect_eq(&lh_draw_damage_get_rects(&damage)[0], &merged));
    lh_test_check(test, lh_math_rect_eq(&lh_draw_damage_get_rects(&damage)[1], &c));
}

lh_void
draw_damage_collapses_to_full_frame_on_capacity_or_half_area(lh_test_t *test)
{
    lh_math_rect_t storage[2];
    const lh_math_rect_t bounds = damage_rect(0, 0, 100, 100);
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, storage, 2U, &bounds);

    const lh_math_rect_t a = damage_rect(0, 0, 10, 10);
    const lh_math_rect_t b = damage_rect(20, 0, 10, 10);
    const lh_math_rect_t c = damage_rect(40, 0, 10, 10);
    lh_draw_damage_add(&damage, &a);
    lh_draw_damage_add(&damage, &b);
    lh_test_check_eq(test, lh_draw_damage_get_count(&damage), 2U);
    lh_test_check(test, !lh_draw_damage_is_full_frame(&damage));

    /* Exceeding capacity collapses to full frame. */
    lh_draw_damage_add(&damage, &c);
    lh_test_check(test, lh_draw_damage_is_full_frame(&damage));

    lh_draw_damage_clear(&damage);
    lh_test_check(test, lh_draw_damage_is_empty(&damage));

    /* Area > 50% of bounds (5001 > 5000) collapses to full frame. */
    const lh_math_rect_t big = damage_rect(0, 0, 100, 51);
    lh_draw_damage_add(&damage, &big);
    lh_test_check(test, lh_draw_damage_is_full_frame(&damage));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_damage, clips_to_bounds_and_ignores_outside),
    lh_test_entry_of(draw_damage, merges_intersecting_rectangles),
    lh_test_entry_of(draw_damage, collapses_to_full_frame_on_capacity_or_half_area),
};

const lh_test_list_t lh_core_draw_damage_tests = lh_test_list_initializer(entries);
