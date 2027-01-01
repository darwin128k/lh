#include <lh/core/math/size.h>
#include <lh/core/math/size/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
math_size_is_empty_for_zero_or_negative(lh_test_t *test)
{
    lh_math_size_t zero;

    lh_math_size_init_empty(lh_addr_of(zero));
    lh_math_size_t neg;

    lh_math_size_init(lh_addr_of(neg), -1, 4);
    lh_math_size_t ok;

    lh_math_size_init(lh_addr_of(ok), 2, 3);
    lh_test_check(test, lh_math_size_is_empty(lh_addr_of(zero)));
    lh_test_check(test, lh_math_size_is_empty(lh_addr_of(neg)));
    lh_test_check(test, !lh_math_size_is_empty(lh_addr_of(ok)));
}

lh_void
math_size_from_extent_is_delta(lh_test_t *test)
{
    lh_math_point_t min;

    lh_math_point_init(lh_addr_of(min), 1, 2);
    lh_math_point_t max;

    lh_math_point_init(lh_addr_of(max), 6, 5);
    lh_math_size_t size;

    lh_math_size_from_extent(lh_addr_of(min), lh_addr_of(max), &size);
    lh_test_check_eq(test, lh_math_size_get_width(lh_addr_of(size)), 5);
    lh_test_check_eq(test, lh_math_size_get_height(lh_addr_of(size)), 3);
}

lh_void
math_size_inset_shrinks_both_sides(lh_test_t *test)
{
    lh_math_size_t size;

    lh_math_size_init(lh_addr_of(size), 10, 8);
    lh_math_size_t inner;

    lh_math_size_inset(lh_addr_of(size), 1, 2, &inner);
    lh_test_check_eq(test, lh_math_size_get_width(lh_addr_of(inner)), 8);
    lh_test_check_eq(test, lh_math_size_get_height(lh_addr_of(inner)), 4);
}

lh_void
math_size_compare_suite_is_lexicographic(lh_test_t *test)
{
    lh_math_size_t a;

    lh_math_size_init(lh_addr_of(a), 2, 9);
    lh_math_size_t b;
    lh_math_size_init(lh_addr_of(b), 2, 10);
    lh_math_size_t c;
    lh_math_size_init(lh_addr_of(c), 3, 1);

    lh_test_check_eq(test, lh_math_size_equals(lh_addr_of(a), lh_addr_of(a)), lh_bool_true);
    lh_test_check_eq(test, lh_math_size_is_less(lh_addr_of(a), lh_addr_of(b)), lh_bool_true);
    lh_test_check_eq(test, lh_math_size_is_less(lh_addr_of(a), lh_addr_of(c)), lh_bool_true);
    lh_test_check_eq(test, lh_math_size_is_greater(lh_addr_of(c), lh_addr_of(a)), lh_bool_true);
    lh_test_check_eq(test, lh_math_size_is_at_least(lh_addr_of(b), lh_addr_of(a)), lh_bool_true);
}

lh_void
math_size_initializer_fills_width_then_height(lh_test_t *test)
{
    const lh_math_size_t value = lh_math_size_initializer(640, 480);

    lh_test_check_eq(test, lh_math_size_get_width(lh_addr_of(value)), 640);
    lh_test_check_eq(test, lh_math_size_get_height(lh_addr_of(value)), 480);
}

lh_void
math_size_is_the_point_with_width_as_x_and_height_as_y(lh_test_t *test)
{
    lh_math_size_t size;
    lh_math_size_init(lh_addr_of(size), 640, 480);

    lh_test_check_eq(test, lh_math_point_get_x(lh_addr_of(size)), 640);
    lh_test_check_eq(test, lh_math_point_get_y(lh_addr_of(size)), 480);

    lh_math_point_t corner;
    lh_math_point_init(lh_addr_of(corner), 10, 20);
    lh_math_point_t offset_size;

    lh_math_point_offset_size(lh_addr_of(corner), lh_addr_of(size), &offset_size);
    const lh_math_point_t far = offset_size;
    lh_test_check_eq(test, lh_math_point_get_x(lh_addr_of(far)), 650);
    lh_test_check_eq(test, lh_math_point_get_y(lh_addr_of(far)), 500);
}

lh_void
math_size_min_max_are_component_wise(lh_test_t *test)
{
    lh_math_size_t a;

    lh_math_size_init(lh_addr_of(a), 3, 8);
    lh_math_size_t b;
    lh_math_size_init(lh_addr_of(b), 5, 2);
    lh_math_size_t lo;

    lh_math_size_min(lh_addr_of(a), lh_addr_of(b), &lo);
    lh_math_size_t hi;

    lh_math_size_max(lh_addr_of(a), lh_addr_of(b), &hi);
    lh_test_check_eq(test, lh_math_size_get_width(lh_addr_of(lo)), 3);
    lh_test_check_eq(test, lh_math_size_get_height(lh_addr_of(lo)), 2);
    lh_test_check_eq(test, lh_math_size_get_width(lh_addr_of(hi)), 5);
    lh_test_check_eq(test, lh_math_size_get_height(lh_addr_of(hi)), 8);
}

lh_void
math_size_min_side_is_the_shorter_extent(lh_test_t *test)
{
    lh_math_size_t wide;

    lh_math_size_init(lh_addr_of(wide), 10, 4);
    lh_math_size_t tall;
    lh_math_size_init(lh_addr_of(tall), 3, 9);
    lh_test_check_eq(test, lh_math_size_min_side(lh_addr_of(wide)), 4);
    lh_test_check_eq(test, lh_math_size_min_side(lh_addr_of(tall)), 3);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_size, is_empty_for_zero_or_negative),
    lh_test_entry_of(math_size, from_extent_is_delta),
    lh_test_entry_of(math_size, inset_shrinks_both_sides),
    lh_test_entry_of(math_size, compare_suite_is_lexicographic),
    lh_test_entry_of(math_size_initializer, fills_width_then_height),
    lh_test_entry_of(math_size, is_the_point_with_width_as_x_and_height_as_y),
    lh_test_entry_of(math_size, min_max_are_component_wise),
    lh_test_entry_of(math_size, min_side_is_the_shorter_extent),
};

const lh_test_list_t lh_core_math_size_tests = lh_test_list_initializer(entries);
