#include <lh/core/math/point/initializer.h>
#include <lh/core/math/size.h>
#include <lh/core/util/addr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
math_point_min_max_are_element_wise(lh_test_t *test)
{
    lh_math_point_t a;

    lh_math_point_init(lh_addr_of(a), 1, 8);
    lh_math_point_t b;

    lh_math_point_init(lh_addr_of(b), 4, 2);
    lh_math_point_t lo;

    lh_math_point_min(lh_addr_of(a), lh_addr_of(b), &lo);
    lh_math_point_t hi;

    lh_math_point_max(lh_addr_of(a), lh_addr_of(b), &hi);
    lh_test_check_eq(test, lh_math_point_get_x(lh_addr_of(lo)), 1);
    lh_test_check_eq(test, lh_math_point_get_y(lh_addr_of(lo)), 2);
    lh_test_check_eq(test, lh_math_point_get_x(lh_addr_of(hi)), 4);
    lh_test_check_eq(test, lh_math_point_get_y(lh_addr_of(hi)), 8);
}

lh_void
math_point_offset_size_is_far_corner(lh_test_t *test)
{
    lh_math_point_t origin;

    lh_math_point_init(lh_addr_of(origin), 10, 20);
    lh_math_size_t size;

    lh_math_size_init(lh_addr_of(size), 5, 3);
    lh_math_point_t far;

    lh_math_point_offset_size(lh_addr_of(origin), lh_addr_of(size), &far);
    lh_test_check_eq(test, lh_math_point_get_x(lh_addr_of(far)), 15);
    lh_test_check_eq(test, lh_math_point_get_y(lh_addr_of(far)), 23);
}

lh_void
math_point_compare_suite_is_lexicographic(lh_test_t *test)
{
    lh_math_point_t a;

    lh_math_point_init(lh_addr_of(a), 1, 8);
    lh_math_point_t b;
    lh_math_point_init(lh_addr_of(b), 1, 9);
    lh_math_point_t c;
    lh_math_point_init(lh_addr_of(c), 2, 0);

    lh_test_check_eq(test, lh_math_point_equals(lh_addr_of(a), lh_addr_of(a)), lh_bool_true);
    lh_test_check_eq(test, lh_math_point_equals(lh_addr_of(a), lh_addr_of(b)), lh_bool_false);
    lh_test_check_eq(test, lh_math_point_is_less(lh_addr_of(a), lh_addr_of(b)), lh_bool_true);
    lh_test_check_eq(test, lh_math_point_is_less(lh_addr_of(a), lh_addr_of(c)), lh_bool_true);
    lh_test_check_eq(test, lh_math_point_is_greater(lh_addr_of(c), lh_addr_of(a)), lh_bool_true);
    lh_test_check_eq(test, lh_math_point_is_at_least(lh_addr_of(b), lh_addr_of(a)), lh_bool_true);
    lh_test_check_eq(test, lh_math_point_is_at_least(lh_addr_of(a), lh_addr_of(b)), lh_bool_false);
}

lh_void
math_point_in_extent_is_half_open(lh_test_t *test)
{
    lh_math_point_t min;

    lh_math_point_init(lh_addr_of(min), 10, 20);
    lh_math_point_t max;

    lh_math_point_init(lh_addr_of(max), 15, 23);
    lh_math_point_t inside;

    lh_math_point_init(lh_addr_of(inside), 14, 22);
    lh_math_point_t on_bottom;

    lh_math_point_init(lh_addr_of(on_bottom), 10, 23);
    lh_test_check(test, lh_math_point_in_extent(lh_addr_of(min), lh_addr_of(min), lh_addr_of(max)));
    lh_test_check(test,
                  lh_math_point_in_extent(lh_addr_of(inside), lh_addr_of(min), lh_addr_of(max)));
    lh_test_check(test,
                  !lh_math_point_in_extent(lh_addr_of(max), lh_addr_of(min), lh_addr_of(max)));
    lh_test_check(
        test, !lh_math_point_in_extent(lh_addr_of(on_bottom), lh_addr_of(min), lh_addr_of(max)));
}

lh_void
math_point_initializer_fills_x_then_y(lh_test_t *test)
{
    const lh_math_point_t value = lh_math_point_initializer(3, 4);

    lh_test_check_eq(test, value.x, 3);
    lh_test_check_eq(test, value.y, 4);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_point, min_max_are_element_wise),
    lh_test_entry_of(math_point, offset_size_is_far_corner),
    lh_test_entry_of(math_point, compare_suite_is_lexicographic),
    lh_test_entry_of(math_point, in_extent_is_half_open),
    lh_test_entry_of(math_point_initializer, fills_x_then_y),
};

const lh_test_list_t lh_core_math_point_tests = lh_test_list_initializer(entries);
