#include <lh/core/math/frect.h>
#include <lh/core/math/frect/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_frect_components_are_the_scalar(lh_test_t *test)
{
    lh_math_frect_t r;

    lh_math_frect_init(lh_addr_of(r), 1, 2, 3, 4);
    lh_test_check(test, _Generic(lh_math_fpoint_get_x(lh_math_frect_get_origin(lh_addr_of(r))),
                      lh_math_fscalar_t: 1,
                      default: 0));
}

lh_void
math_frect_holds_origin_and_size(lh_test_t *test)
{
    lh_math_frect_t r;

    lh_math_frect_init(lh_addr_of(r), 10, 20, 30, 40);
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_math_frect_get_origin(lh_addr_of(r))), 10);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_math_frect_get_origin(lh_addr_of(r))), 20);
    lh_test_check_real_eq(test, lh_math_fsize_get_width(lh_math_frect_get_size(lh_addr_of(r))), 30);
    lh_test_check_real_eq(test, lh_math_fsize_get_height(lh_math_frect_get_size(lh_addr_of(r))),
                          40);
    lh_test_check(test, !lh_math_frect_is_empty(lh_addr_of(r)));
}

lh_void
math_frect_zero_size_is_empty(lh_test_t *test)
{
    lh_math_frect_t r;

    lh_math_frect_init_empty(lh_addr_of(r));
    lh_test_check(test, lh_math_frect_is_empty(lh_addr_of(r)));
    lh_test_check_real_eq(test, lh_math_fsize_get_width(lh_math_frect_get_size(lh_addr_of(r))), 0);
    lh_test_check_real_eq(test, lh_math_fsize_get_height(lh_math_frect_get_size(lh_addr_of(r))), 0);
}

lh_void
math_frect_far_and_from_extent(lh_test_t *test)
{
    lh_math_frect_t r;

    lh_math_frect_init(lh_addr_of(r), 10, 20, 5, 3);
    lh_math_fpoint_t far;

    lh_math_frect_far(lh_addr_of(r), &far);
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_addr_of(far)), 15);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_addr_of(far)), 23);

    lh_math_fpoint_t min;

    lh_math_fpoint_init(lh_addr_of(min), 10, 20);
    lh_math_frect_t from_extent_1;

    lh_math_frect_from_extent(lh_addr_of(min), lh_addr_of(far), &from_extent_1);
    const lh_math_frect_t from_extent = from_extent_1;
    lh_test_check(test, lh_math_frect_eq(lh_addr_of(from_extent), lh_addr_of(r)));
}

lh_void
math_frect_intersection_and_contains(lh_test_t *test)
{
    lh_math_frect_t a;

    lh_math_frect_init(lh_addr_of(a), 0, 0, 10, 10);
    lh_math_frect_t b;

    lh_math_frect_init(lh_addr_of(b), 5, 5, 10, 10);
    lh_math_frect_t frect_intersection;

    lh_math_frect_intersection(lh_addr_of(a), lh_addr_of(b), &frect_intersection);
    const lh_math_frect_t i = frect_intersection;
    lh_math_frect_t expected;

    lh_math_frect_init(lh_addr_of(expected), 5, 5, 5, 5);
    lh_test_check(test, lh_math_frect_eq(lh_addr_of(i), lh_addr_of(expected)));
    lh_test_check(test, lh_math_frect_intersects(lh_addr_of(a), lh_addr_of(b)));
    lh_math_fpoint_t inside;
    lh_math_fpoint_t outside;

    lh_math_fpoint_init(lh_addr_of(inside), 0, 0);
    lh_math_fpoint_init(lh_addr_of(outside), 10, 0);
    lh_test_check(test, lh_math_frect_contains_point(lh_addr_of(a), inside));
    lh_test_check(test, !lh_math_frect_contains_point(lh_addr_of(a), outside));
}

lh_void
math_frect_negative_extent_is_empty(lh_test_t *test)
{
    lh_math_frect_t r;

    lh_math_frect_init(lh_addr_of(r), 1, 1, -4, 8);
    lh_test_check(test, lh_math_frect_is_empty(lh_addr_of(r)));
}

lh_void
math_frect_roundtrip_through_rect(lh_test_t *test)
{
    lh_math_rect_t screen;

    lh_math_rect_init(lh_addr_of(screen), -8, 15, 4, 9);
    lh_math_frect_t r;

    lh_math_rect_to_frect(screen, &r);
    lh_math_rect_t back;

    lh_math_frect_to_rect(r, &back);
    lh_test_check_eq(test, lh_math_point_get_x(lh_math_rect_get_origin(lh_addr_of(back))), -8);
    lh_test_check_eq(test, lh_math_point_get_y(lh_math_rect_get_origin(lh_addr_of(back))), 15);
    lh_test_check_eq(test, lh_math_size_get_width(lh_math_rect_get_size(lh_addr_of(back))), 4);
    lh_test_check_eq(test, lh_math_size_get_height(lh_math_rect_get_size(lh_addr_of(back))), 9);
}

lh_void
math_frect_has_the_whole_rect_api_from_the_same_body(lh_test_t *test)
{
    lh_math_frect_t r;
    lh_math_frect_init(lh_addr_of(r), 1.5f, 2.5f, 4.0f, 3.0f);

    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(r)), 1.5f);
    lh_test_check_float_eq(test, lh_math_frect_get_y(lh_addr_of(r)), 2.5f);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(r)), 4.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(r)), 3.0f);

    lh_math_frect_set_x(lh_addr_of(r), 0.5f);
    lh_math_frect_set_y(lh_addr_of(r), 0.25f);
    lh_math_frect_set_width(lh_addr_of(r), 2.0f);
    lh_math_frect_set_height(lh_addr_of(r), 1.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(r)), 0.5f);
    lh_test_check_float_eq(test, lh_math_frect_get_y(lh_addr_of(r)), 0.25f);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(r)), 2.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(r)), 1.0f);

    lh_math_frect_t span;

    lh_math_frect_from_min_max(1.0f, 0.0f, 4.5f, 3.0f, &span);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(span)), 3.5f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(span)), 3.0f);

    lh_math_frect_t overlap;
    lh_test_check(test, lh_math_frect_try_get_intersection(lh_addr_of(r), lh_addr_of(span),
                                                           lh_addr_of(overlap)));
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(overlap)), 1.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(overlap)), 1.5f);

    lh_math_frect_t apart;
    lh_math_frect_init(lh_addr_of(apart), 10.0f, 10.0f, 1.0f, 1.0f);
    lh_test_check(test, !lh_math_frect_try_get_intersection(lh_addr_of(r), lh_addr_of(apart),
                                                            lh_addr_of(overlap)));
}

lh_void
math_frect_the_difference_is_the_strips_around_the_covered_part(lh_test_t *test)
{
    lh_math_frect_t a;

    lh_math_frect_init(lh_addr_of(a), 0.0f, 0.0f, 10.0f, 10.0f);
    lh_math_frect_t b;

    lh_math_frect_init(lh_addr_of(b), 4.0f, 3.0f, 2.0f, 5.0f);
    lh_math_frect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];

    lh_test_require_eq(test, lh_math_frect_get_difference(lh_addr_of(a), lh_addr_of(b), out), 4U);
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(out[0])), 0.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_y(lh_addr_of(out[0])), 0.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(out[0])), 4.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(out[0])), 10.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(out[1])), 6.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(out[1])), 4.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(out[1])), 10.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(out[2])), 4.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_y(lh_addr_of(out[2])), 0.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(out[2])), 3.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(out[3])), 4.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_y(lh_addr_of(out[3])), 8.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(out[3])), 2.0f);

    lh_math_frect_t whole;

    lh_math_frect_init(lh_addr_of(whole), 0.0f, 0.0f, 20.0f, 20.0f);
    lh_test_check_eq(test, lh_math_frect_get_difference(lh_addr_of(a), lh_addr_of(whole), out), 0U);
}

lh_void
math_frect_to_rect_truncates_toward_zero(lh_test_t *test)
{
    lh_math_frect_t r;

    lh_math_frect_init(lh_addr_of(r), 3.9f, -3.9f, 8.2f, 1.1f);
    lh_math_rect_t screen;

    lh_math_frect_to_rect(r, &screen);
    lh_test_check_eq(test, lh_math_point_get_x(lh_math_rect_get_origin(lh_addr_of(screen))), 3);
    lh_test_check_eq(test, lh_math_point_get_y(lh_math_rect_get_origin(lh_addr_of(screen))), -3);
    lh_test_check_eq(test, lh_math_size_get_width(lh_math_rect_get_size(lh_addr_of(screen))), 8);
    lh_test_check_eq(test, lh_math_size_get_height(lh_math_rect_get_size(lh_addr_of(screen))), 1);
}

lh_void
math_frect_initializer_fills_origin_then_size(lh_test_t *test)
{
    const lh_math_frect_t rect =
        lh_math_frect_initializer(lh_initializer(1.0f, 2.0f), lh_initializer(3.0f, 4.0f));

    lh_test_check_float_eq(test, lh_math_fpoint_get_x(lh_math_frect_get_origin(lh_addr_of(rect))),
                           1.0f);
    lh_test_check_float_eq(test, lh_math_fpoint_get_y(lh_math_frect_get_origin(lh_addr_of(rect))),
                           2.0f);
    lh_test_check_float_eq(test, lh_math_fsize_get_width(lh_math_frect_get_size(lh_addr_of(rect))),
                           3.0f);
    lh_test_check_float_eq(test, lh_math_fsize_get_height(lh_math_frect_get_size(lh_addr_of(rect))),
                           4.0f);
}

lh_void
math_frect_a_copy_carries_the_origin_and_the_size(lh_test_t *test)
{
    lh_math_frect_t from;

    lh_math_frect_init(lh_addr_of(from), -7.5f, 13.25f, 40.0f, 24.5f);
    lh_math_frect_t to;

    lh_math_frect_init(lh_addr_of(to), 1.0f, 2.0f, 3.0f, 4.0f);
    lh_math_frect_copy(lh_addr_of(from), lh_addr_of(to));
    lh_test_check(test, lh_math_frect_eq(lh_addr_of(from), lh_addr_of(to)));
    /* Onto itself: the same rectangle, unchanged. */
    lh_math_frect_copy(lh_addr_of(to), lh_addr_of(to));
    lh_test_check(test, lh_math_frect_eq(lh_addr_of(from), lh_addr_of(to)));
}

lh_void
math_frect_get_difference_allows_out_aliasing_a(lh_test_t *test)
{
    lh_math_frect_t b;
    lh_math_frect_init(lh_addr_of(b), 4.0f, 3.0f, 2.0f, 5.0f);

    lh_math_frect_t out[LH_MATH_RECT_DIFFERENCE_CAPACITY];
    lh_math_frect_init(lh_addr_of(out[0]), 0.0f, 0.0f, 10.0f, 10.0f);

    const lh_usize_t count = lh_math_frect_get_difference(lh_addr_of(out[0]), lh_addr_of(b), out);
    lh_test_require_eq(test, count, 4U);
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(out[0])), 0.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(out[0])), 4.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_x(lh_addr_of(out[1])), 6.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_width(lh_addr_of(out[1])), 4.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_y(lh_addr_of(out[2])), 0.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(out[2])), 3.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_y(lh_addr_of(out[3])), 8.0f);
    lh_test_check_float_eq(test, lh_math_frect_get_height(lh_addr_of(out[3])), 2.0f);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_frect, components_are_the_scalar),
    lh_test_entry_of(math_frect, holds_origin_and_size),
    lh_test_entry_of(math_frect, zero_size_is_empty),
    lh_test_entry_of(math_frect, far_and_from_extent),
    lh_test_entry_of(math_frect, intersection_and_contains),
    lh_test_entry_of(math_frect, negative_extent_is_empty),
    lh_test_entry_of(math_frect, roundtrip_through_rect),
    lh_test_entry_of(math_frect, has_the_whole_rect_api_from_the_same_body),
    lh_test_entry_of(math_frect, the_difference_is_the_strips_around_the_covered_part),
    lh_test_entry_of(math_frect, to_rect_truncates_toward_zero),
    lh_test_entry_of(math_frect_initializer, fills_origin_then_size),
    lh_test_entry_of(math_frect, a_copy_carries_the_origin_and_the_size),
    lh_test_entry_of(math_frect, get_difference_allows_out_aliasing_a),
};

const lh_test_list_t lh_core_math_frect_tests = lh_test_list_initializer(entries);
