#include <lh/core/math/fsize.h>
#include <lh/core/math/fsize/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_fsize_is_empty_and_from_extent(lh_test_t *test)
{
    lh_math_fsize_t zero;

    lh_math_fsize_init_empty(lh_addr_of(zero));
    lh_math_fsize_t neg;

    lh_math_fsize_init(lh_addr_of(neg), -1.f, 4.f);
    lh_test_check(test, lh_math_fsize_is_empty(lh_addr_of(zero)));
    lh_test_check(test, lh_math_fsize_is_empty(lh_addr_of(neg)));

    lh_math_fpoint_t min;

    lh_math_fpoint_init(lh_addr_of(min), 1.f, 2.f);
    lh_math_fpoint_t max;

    lh_math_fpoint_init(lh_addr_of(max), 6.f, 5.f);
    lh_math_fsize_t size;

    lh_math_fsize_from_extent(lh_addr_of(min), lh_addr_of(max), &size);
    lh_test_check_real_eq(test, lh_math_fsize_get_width(lh_addr_of(size)), 5.f);
    lh_test_check_real_eq(test, lh_math_fsize_get_height(lh_addr_of(size)), 3.f);
}

lh_void
math_fsize_inset_shrinks_both_sides(lh_test_t *test)
{
    lh_math_fsize_t size;

    lh_math_fsize_init(lh_addr_of(size), 10.f, 8.f);
    lh_math_fsize_t inner;

    lh_math_fsize_inset(lh_addr_of(size), 1.f, 2.f, &inner);
    lh_test_check_real_eq(test, lh_math_fsize_get_width(lh_addr_of(inner)), 8.f);
    lh_test_check_real_eq(test, lh_math_fsize_get_height(lh_addr_of(inner)), 4.f);
}

lh_void
math_fsize_initializer_fills_width_then_height(lh_test_t *test)
{
    const lh_math_fsize_t value = lh_math_fsize_initializer(0.5f, 2.0f);

    lh_test_check_float_eq(test, lh_math_fsize_get_width(lh_addr_of(value)), 0.5f);
    lh_test_check_float_eq(test, lh_math_fsize_get_height(lh_addr_of(value)), 2.0f);
}

lh_void
math_fsize_is_the_fpoint_with_width_as_x_and_height_as_y(lh_test_t *test)
{
    lh_math_fsize_t size;
    lh_math_fsize_init(lh_addr_of(size), 0.5f, 2.0f);

    lh_test_check_float_eq(test, lh_math_fpoint_get_x(lh_addr_of(size)), 0.5f);
    lh_test_check_float_eq(test, lh_math_fpoint_get_y(lh_addr_of(size)), 2.0f);

    lh_math_size_t narrow;
    lh_math_fsize_to_size(size, lh_addr_of(narrow));
    lh_test_check_eq(test, lh_math_size_get_width(lh_addr_of(narrow)), 0);
    lh_test_check_eq(test, lh_math_size_get_height(lh_addr_of(narrow)), 2);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_fsize, is_empty_and_from_extent),
    lh_test_entry_of(math_fsize, inset_shrinks_both_sides),
    lh_test_entry_of(math_fsize_initializer, fills_width_then_height),
    lh_test_entry_of(math_fsize, is_the_fpoint_with_width_as_x_and_height_as_y),
};

const lh_test_list_t lh_core_math_fsize_tests = lh_test_list_initializer(entries);
