#include <lh/core/math/rect.h>
#include <lh/core/math/rect/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
rect_text(const lh_math_rect_t *r)
{
    lh_test_string_t joined = {0};

    lh_test_string_append_number(&joined, lh_math_rect_get_x(r));
    lh_test_string_append(&joined, ",");
    lh_test_string_append_number(&joined, lh_math_rect_get_y(r));
    lh_test_string_append(&joined, ",");
    lh_test_string_append_number(&joined, lh_math_rect_get_width(r));
    lh_test_string_append(&joined, ",");
    lh_test_string_append_number(&joined, lh_math_rect_get_height(r));
    return joined;
}

lh_math_scalar_t
area(const lh_math_rect_t *r)
{
    return lh_math_rect_get_width(r) * lh_math_rect_get_height(r);
}

lh_void
math_rect_contains_is_half_open(lh_test_t *test)
{
    lh_math_rect_t r;

    lh_math_rect_init(&r, 10, 20, 5, 3);
    lh_math_point_t point;

    lh_math_point_init(&point, 10, 20);
    lh_test_check(test, lh_math_rect_contains_point(&r, point));
    lh_math_point_t point_1;

    lh_math_point_init(&point_1, 14, 22);
    lh_test_check(test, lh_math_rect_contains_point(&r, point_1));
    lh_math_point_t point_2;

    lh_math_point_init(&point_2, 15, 20);
    lh_test_check(test, !lh_math_rect_contains_point(&r, point_2));
    lh_math_point_t point_3;

    lh_math_point_init(&point_3, 10, 23);
    lh_test_check(test, !lh_math_rect_contains_point(&r, point_3));
}

lh_void
math_rect_make_origin_size_matches_make_fields(lh_test_t *test)
{
    lh_math_point_t origin;

    lh_math_point_init(&origin, 10, 20);
    lh_math_size_t size;

    lh_math_size_init(&size, 5, 3);
    lh_math_rect_t from_parts;

    lh_math_rect_init_origin_size(&from_parts, origin, size);
    lh_math_rect_t from_fields;

    lh_math_rect_init(&from_fields, 10, 20, 5, 3);
    lh_test_check(test, lh_math_rect_eq(&from_parts, &from_fields));
}

lh_void
math_rect_far_and_from_extent(lh_test_t *test)
{
    lh_math_rect_t r;

    lh_math_rect_init(&r, 10, 20, 5, 3);
    lh_math_point_t far;

    lh_math_rect_far(&r, &far);
    lh_test_check_eq(test, lh_math_point_get_x(&far), 15);
    lh_test_check_eq(test, lh_math_point_get_y(&far), 23);

    lh_math_point_t min;

    lh_math_point_init(&min, 10, 20);
    lh_math_rect_t from_extent;

    lh_math_rect_from_extent(&min, &far, &from_extent);
    lh_test_check(test, lh_math_rect_eq(&from_extent, &r));

    lh_math_point_t inverted;

    lh_math_point_init(&inverted, 0, 0);
    lh_math_rect_t empty;

    lh_math_rect_from_extent(&far, &inverted, &empty);
    lh_test_check(test, lh_math_rect_is_empty(&empty));
}

lh_void
math_rect_init_origin_size_fills_self(lh_test_t *test)
{
    lh_math_rect_t r;
    lh_math_point_t point_4;

    lh_math_point_init(&point_4, 1, 2);
    lh_math_size_t size_5;

    lh_math_size_init(&size_5, 3, 4);
    lh_math_rect_init_origin_size(&r, point_4, size_5);
    lh_test_check_eq(test, lh_math_point_get_x(lh_math_rect_get_origin(&r)), 1);
    lh_test_check_eq(test, lh_math_point_get_y(lh_math_rect_get_origin(&r)), 2);
    lh_test_check_eq(test, lh_math_size_get_width(lh_math_rect_get_size(&r)), 3);
    lh_test_check_eq(test, lh_math_size_get_height(lh_math_rect_get_size(&r)), 4);
}

lh_void
math_rect_intersection_and_union(lh_test_t *test)
{
    lh_math_rect_t a;

    lh_math_rect_init(&a, 0, 0, 10, 10);
    lh_math_rect_t b;

    lh_math_rect_init(&b, 5, 5, 10, 10);
    lh_math_rect_t i;

    lh_math_rect_intersection(&a, &b, &i);
    lh_math_rect_t expected_i;

    lh_math_rect_init(&expected_i, 5, 5, 5, 5);
    lh_test_check(test, lh_math_rect_eq(&i, &expected_i));
    lh_test_check(test, lh_math_rect_intersects(&a, &b));

    lh_math_rect_t u;

    lh_math_rect_union(&a, &b, &u);
    lh_math_rect_t expected_u;

    lh_math_rect_init(&expected_u, 0, 0, 15, 15);
    lh_test_check(test, lh_math_rect_eq(&u, &expected_u));

    lh_math_rect_t far;

    lh_math_rect_init(&far, 100, 100, 1, 1);
    lh_test_check(test, !lh_math_rect_intersects(&a, &far));
    lh_math_rect_t none;

    lh_math_rect_intersection(&a, &far, &none);
    lh_test_check(test, lh_math_rect_is_empty(&none));
}

lh_void
math_rect_offset_and_inset(lh_test_t *test)
{
    lh_math_rect_t r;

    lh_math_rect_init(&r, 0, 0, 10, 8);
    lh_math_rect_t moved;

    lh_math_rect_offset(&r, 3, -2, &moved);
    lh_test_check_eq(test, lh_math_point_get_x(lh_math_rect_get_origin(&moved)), 3);
    lh_test_check_eq(test, lh_math_point_get_y(lh_math_rect_get_origin(&moved)), -2);
    lh_test_check_eq(test, lh_math_size_get_width(lh_math_rect_get_size(&moved)), 10);

    lh_math_rect_t inner;

    lh_math_rect_inset(&r, 1, 2, &inner);
    lh_math_rect_t expected;

    lh_math_rect_init(&expected, 1, 2, 8, 4);
    lh_test_check(test, lh_math_rect_eq(&inner, &expected));
}

lh_void
math_rect_compare_suite_origin_then_size(lh_test_t *test)
{
    lh_math_rect_t a;

    lh_math_rect_init(&a, 0, 0, 10, 10);
    lh_math_rect_t b;
    lh_math_rect_init(&b, 0, 0, 10, 11);
    lh_math_rect_t c;
    lh_math_rect_init(&c, 1, 0, 1, 1);

    lh_test_check_eq(test, lh_math_rect_equals(&a, &a), lh_bool_true);
    lh_test_check_eq(test, lh_math_rect_is_less(&a, &b), lh_bool_true);
    lh_test_check_eq(test, lh_math_rect_is_less(&a, &c), lh_bool_true);
    lh_test_check_eq(test, lh_math_rect_is_greater(&c, &a), lh_bool_true);
    lh_test_check_eq(test, lh_math_rect_is_at_least(&b, &a), lh_bool_true);
}

lh_void
math_rect_initializer_fills_origin_then_size(lh_test_t *test)
{
    const lh_math_rect_t rect =
        lh_math_rect_initializer(lh_initializer(10, 20), lh_initializer(640, 480));

    lh_test_check_eq(test, lh_math_point_get_x(lh_math_rect_get_origin(&rect)), 10);
    lh_test_check_eq(test, lh_math_point_get_y(lh_math_rect_get_origin(&rect)), 20);
    lh_test_check_eq(test, lh_math_size_get_width(lh_math_rect_get_size(&rect)), 640);
    lh_test_check_eq(test, lh_math_size_get_height(lh_math_rect_get_size(&rect)), 480);
}

lh_void
math_rect_the_edges_and_the_extent_read_and_write_through_origin_and_size(lh_test_t *test)
{
    lh_math_rect_t rect;

    lh_math_rect_init(&rect, 1, 2, 3, 4);
    lh_test_check_eq(test, lh_math_rect_get_x(&rect), 1);
    lh_test_check_eq(test, lh_math_rect_get_y(&rect), 2);
    lh_test_check_eq(test, lh_math_rect_get_width(&rect), 3);
    lh_test_check_eq(test, lh_math_rect_get_height(&rect), 4);
    lh_math_rect_set_x(&rect, -5);
    lh_math_rect_set_y(&rect, 6);
    lh_math_rect_set_width(&rect, 70000);
    lh_math_rect_set_height(&rect, 8);
    lh_test_check_eq(test, lh_math_point_get_x(lh_math_rect_get_origin(&rect)), -5);
    lh_test_check_eq(test, lh_math_point_get_y(lh_math_rect_get_origin(&rect)), 6);
    lh_test_check_eq(test, lh_math_size_get_width(lh_math_rect_get_size(&rect)), 70000);
    lh_test_check_eq(test, lh_math_size_get_height(lh_math_rect_get_size(&rect)), 8);
}

lh_void
math_rect_trying_an_intersection_says_whether_it_holds_anything(lh_test_t *test)
{
    lh_math_rect_t a;
    lh_math_rect_init(&a, 0, 0, 10, 10);
    lh_math_rect_t b;
    lh_math_rect_init(&b, 5, 5, 10, 10);
    lh_math_rect_t apart;
    lh_math_rect_init(&apart, 20, 0, 5, 5);
    lh_math_rect_t out;

    lh_test_check(test, lh_math_rect_try_get_intersection(&a, &b, &out));
    lh_test_check_eq(test, lh_math_rect_get_x(&out), 5);
    lh_test_check_eq(test, lh_math_rect_get_width(&out), 5);
    lh_test_check(test, !lh_math_rect_try_get_intersection(&a, &apart, &out));
    lh_test_check(test, lh_math_rect_is_empty(&out));
}

lh_void
math_rect_the_difference_of_a_rectangle_and_one_that_misses_it_is_the_rectangle(lh_test_t *test)
{
    lh_math_rect_t a;

    lh_math_rect_init(&a, 0, 0, 10, 10);
    lh_math_rect_t b;

    lh_math_rect_init(&b, 20, 20, 5, 5);
    lh_math_rect_t nothing;

    lh_math_rect_init_empty(&nothing);
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    lh_test_check_eq(test, lh_math_rect_get_difference(&a, &b, out), 1U);
    lh_test_check(test, lh_math_rect_eq(lh_addr_of(out[0]), &a));
    lh_test_check_eq(test, lh_math_rect_get_difference(&a, &nothing, out), 1U);
    lh_test_check(test, lh_math_rect_eq(lh_addr_of(out[0]), &a));
    /* An empty rectangle leaves nothing, whatever is taken out of it. */
    lh_test_check_eq(test, lh_math_rect_get_difference(&nothing, &b, out), 0U);
}

lh_void
math_rect_a_rectangle_under_one_that_covers_it_leaves_nothing(lh_test_t *test)
{
    lh_math_rect_t a;

    lh_math_rect_init(&a, 4, 4, 2, 2);
    lh_math_rect_t bigger;

    lh_math_rect_init(&bigger, 0, 0, 10, 10);
    lh_math_rect_t same;

    lh_math_rect_init(&same, 4, 4, 2, 2);
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    lh_test_check_eq(test, lh_math_rect_get_difference(&a, &bigger, out), 0U);
    lh_test_check_eq(test, lh_math_rect_get_difference(&a, &same, out), 0U);
}

lh_void
math_rect_the_difference_is_the_strips_around_the_covered_part_left_right_above_below(
    lh_test_t *test)
{
    lh_math_rect_t a;

    lh_math_rect_init(&a, 0, 0, 10, 10);
    lh_math_rect_t b;

    lh_math_rect_init(&b, 4, 3, 2, 5);
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    lh_test_require_eq(test, lh_math_rect_get_difference(&a, &b, out), 4U);
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[0])), "0,0,4,10");
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[1])), "6,0,4,10");
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[2])), "4,0,2,3");
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[3])), "4,8,2,2");
}

lh_void
math_rect_a_cover_across_the_rectangle_leaves_two_strips_and_one_in_a_corner_leaves_two(
    lh_test_t *test)
{
    lh_math_rect_t a;

    lh_math_rect_init(&a, 0, 0, 10, 10);
    lh_math_rect_t band;

    lh_math_rect_init(&band, 0, 4, 10, 3);
    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    /* As wide as the rectangle: only the strips above and below it are left. */
    lh_test_require_eq(test, lh_math_rect_get_difference(&a, &band, out), 2U);
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[0])), "0,0,10,4");
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[1])), "0,7,10,3");

    lh_math_rect_t column;

    lh_math_rect_init(&column, 4, 0, 3, 10);
    lh_test_require_eq(test, lh_math_rect_get_difference(&a, &column, out), 2U);
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[0])), "0,0,4,10");
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[1])), "7,0,3,10");

    lh_math_rect_t corner;

    lh_math_rect_init(&corner, 0, 0, 4, 3);
    lh_test_require_eq(test, lh_math_rect_get_difference(&a, &corner, out), 2U);
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[0])), "4,0,6,10");
    lh_test_check_string_eq(test, rect_text(lh_addr_of(out[1])), "0,3,4,7");
}

lh_void
math_rect_the_strips_hold_exactly_what_the_cover_leaves(lh_test_t *test)
{
    lh_math_rect_t a;

    lh_math_rect_init(&a, -7, -3, 40, 24);
    for (lh_math_scalar_t x = -12; x <= 30; x += 6)
    {
        for (lh_math_scalar_t y = -8; y <= 18; y += 5)
        {
            for (lh_math_scalar_t w = 1; w <= 20; w += 7)
            {
                lh_math_rect_t b;

                lh_math_rect_init(&b, x, y, w, 9);
                lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];
                const lh_usize_t count = lh_math_rect_get_difference(&a, &b, out);
                lh_math_rect_t covered;

                lh_math_rect_intersection(&a, &b, &covered);
                lh_math_scalar_t total = area(&covered);
                for (lh_usize_t i = 0U; i < count; ++i)
                {
                    lh_math_rect_t inside;

                    lh_test_check(test, !lh_math_rect_is_empty(lh_addr_of(out[i])));
                    /* Every strip lies in the rectangle, so the cut is itself. */
                    lh_math_rect_intersection(lh_addr_of(out[i]), &a, &inside);
                    lh_test_check(test, lh_math_rect_eq(&inside, lh_addr_of(out[i])));
                    total += area(lh_addr_of(out[i]));
                }
                /* The strips and the covered part make the rectangle, with nothing counted twice.
                 */
                lh_test_check_eq(test, total, area(&a));
            }
        }
    }
}

lh_void
math_rect_a_copy_carries_the_origin_and_the_size(lh_test_t *test)
{
    lh_math_rect_t from;

    lh_math_rect_init(&from, -7, 13, 40, 24);
    lh_math_rect_t to;

    lh_math_rect_init(&to, 1, 2, 3, 4);
    lh_math_rect_copy(&from, &to);
    lh_test_check(test, lh_math_rect_eq(&from, &to));
    /* Onto itself: the same rectangle, unchanged. */
    lh_math_rect_copy(&to, &to);
    lh_test_check(test, lh_math_rect_eq(&from, &to));
}

lh_void
math_rect_get_difference_allows_out_aliasing_a(lh_test_t *test)
{
    lh_math_rect_t b;
    lh_math_rect_init(&b, 4, 3, 2, 5);

    lh_math_rect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];
    lh_math_rect_init(lh_addr_of(out[0]), 0, 0, 10, 10);

    const lh_usize_t count = lh_math_rect_get_difference(lh_addr_of(out[0]), &b, out);
    lh_test_require_eq(test, count, 4U);
    lh_test_check_eq(test, lh_math_rect_get_x(lh_addr_of(out[0])), 0);
    lh_test_check_eq(test, lh_math_rect_get_width(lh_addr_of(out[0])), 4);
    lh_test_check_eq(test, lh_math_rect_get_x(lh_addr_of(out[1])), 6);
    lh_test_check_eq(test, lh_math_rect_get_width(lh_addr_of(out[1])), 4);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_addr_of(out[2])), 0);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_addr_of(out[2])), 3);
    lh_test_check_eq(test, lh_math_rect_get_y(lh_addr_of(out[3])), 8);
    lh_test_check_eq(test, lh_math_rect_get_height(lh_addr_of(out[3])), 2);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_rect, contains_is_half_open),
    lh_test_entry_of(math_rect, make_origin_size_matches_make_fields),
    lh_test_entry_of(math_rect, far_and_from_extent),
    lh_test_entry_of(math_rect, init_origin_size_fills_self),
    lh_test_entry_of(math_rect, intersection_and_union),
    lh_test_entry_of(math_rect, offset_and_inset),
    lh_test_entry_of(math_rect, compare_suite_origin_then_size),
    lh_test_entry_of(math_rect_initializer, fills_origin_then_size),
    lh_test_entry_of(math_rect, the_edges_and_the_extent_read_and_write_through_origin_and_size),
    lh_test_entry_of(math_rect, trying_an_intersection_says_whether_it_holds_anything),
    lh_test_entry_of(math_rect,
                     the_difference_of_a_rectangle_and_one_that_misses_it_is_the_rectangle),
    lh_test_entry_of(math_rect, a_rectangle_under_one_that_covers_it_leaves_nothing),
    lh_test_entry_of(math_rect,
                     the_difference_is_the_strips_around_the_covered_part_left_right_above_below),
    lh_test_entry_of(math_rect,
                     a_cover_across_the_rectangle_leaves_two_strips_and_one_in_a_corner_leaves_two),
    lh_test_entry_of(math_rect, the_strips_hold_exactly_what_the_cover_leaves),
    lh_test_entry_of(math_rect, a_copy_carries_the_origin_and_the_size),
    lh_test_entry_of(math_rect, get_difference_allows_out_aliasing_a),
};

const lh_test_list_t lh_core_math_rect_tests = lh_test_list_initializer(entries);
