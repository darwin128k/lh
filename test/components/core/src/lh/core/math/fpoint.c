#include <lh/core/math/fpoint/initializer.h>
#include <lh/core/math/fsize.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
math_fpoint_components_are_the_scalar(lh_test_t *test)
{
    lh_math_fpoint_t p;

    lh_math_fpoint_init(lh_addr_of(p), 1, 2);
    lh_test_check(test, _Generic(lh_math_fpoint_get_x(lh_addr_of(p)),
                      lh_math_fscalar_t: lh_bool_true,
                      default: lh_bool_false));
}

lh_void
math_fpoint_holds_x_y(lh_test_t *test)
{
    lh_math_fpoint_t p;

    lh_math_fpoint_init(lh_addr_of(p), 10, 20);
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_addr_of(p)), 10);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_addr_of(p)), 20);
}

lh_void
math_fpoint_zero_is_origin(lh_test_t *test)
{
    lh_math_fpoint_t p;

    lh_math_fpoint_init_empty(lh_addr_of(p));
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_addr_of(p)), 0);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_addr_of(p)), 0);
}

lh_void
math_fpoint_setters(lh_test_t *test)
{
    lh_math_fpoint_t p;

    lh_math_fpoint_init_empty(lh_addr_of(p));
    lh_math_fpoint_set_x(lh_addr_of(p), 1);
    lh_math_fpoint_set_y(lh_addr_of(p), 2);
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_addr_of(p)), 1);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_addr_of(p)), 2);
}

lh_void
math_fpoint_eq(lh_test_t *test)
{
    lh_math_fpoint_t a;

    lh_math_fpoint_init(lh_addr_of(a), 1, 2);
    lh_math_fpoint_t b;

    lh_math_fpoint_init(lh_addr_of(b), 1, 2);
    lh_math_fpoint_t c;

    lh_math_fpoint_init(lh_addr_of(c), 1, 3);
    lh_test_check(test, lh_math_fpoint_eq(lh_addr_of(a), lh_addr_of(b)));
    lh_test_check(test, !lh_math_fpoint_eq(lh_addr_of(a), lh_addr_of(c)));
}

lh_void
math_fpoint_roundtrip_through_point(lh_test_t *test)
{
    lh_math_point_t pixel;

    lh_math_point_init(lh_addr_of(pixel), -8, 15);
    lh_math_fpoint_t p;

    lh_math_point_to_fpoint(pixel, &p);
    lh_math_point_t back;

    lh_math_fpoint_to_point(p, &back);
    lh_test_check_eq(test, lh_math_point_get_x(lh_addr_of(back)), -8);
    lh_test_check_eq(test, lh_math_point_get_y(lh_addr_of(back)), 15);
}

lh_void
math_fpoint_to_point_truncates_toward_zero(lh_test_t *test)
{
    lh_math_fpoint_t p;

    lh_math_fpoint_init(lh_addr_of(p), 3.9f, -3.9f);
    lh_math_point_t pixel;

    lh_math_fpoint_to_point(p, &pixel);
    lh_test_check_eq(test, lh_math_point_get_x(lh_addr_of(pixel)), 3);
    lh_test_check_eq(test, lh_math_point_get_y(lh_addr_of(pixel)), -3);
}

lh_void
math_fpoint_min_max_and_offset_size(lh_test_t *test)
{
    lh_math_fpoint_t a;

    lh_math_fpoint_init(lh_addr_of(a), 1, 8);
    lh_math_fpoint_t b;

    lh_math_fpoint_init(lh_addr_of(b), 4, 2);
    lh_math_fpoint_t lo;

    lh_math_fpoint_min(lh_addr_of(a), lh_addr_of(b), &lo);
    lh_math_fpoint_t hi;

    lh_math_fpoint_max(lh_addr_of(a), lh_addr_of(b), &hi);
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_addr_of(lo)), 1);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_addr_of(lo)), 2);
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_addr_of(hi)), 4);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_addr_of(hi)), 8);

    lh_math_fsize_t size;

    lh_math_fsize_init(lh_addr_of(size), 5, 3);
    lh_math_fpoint_t far;

    lh_math_fpoint_offset_size(lh_addr_of(a), lh_addr_of(size), &far);
    lh_test_check_real_eq(test, lh_math_fpoint_get_x(lh_addr_of(far)), 6);
    lh_test_check_real_eq(test, lh_math_fpoint_get_y(lh_addr_of(far)), 11);
}

lh_void
math_fpoint_in_extent_is_half_open(lh_test_t *test)
{
    lh_math_fpoint_t min;

    lh_math_fpoint_init(lh_addr_of(min), 10, 20);
    lh_math_fpoint_t max;

    lh_math_fpoint_init(lh_addr_of(max), 15, 23);
    lh_math_fpoint_t inside;

    lh_math_fpoint_init(lh_addr_of(inside), 14, 22);
    lh_test_check(test,
                  lh_math_fpoint_in_extent(lh_addr_of(min), lh_addr_of(min), lh_addr_of(max)));
    lh_test_check(test,
                  lh_math_fpoint_in_extent(lh_addr_of(inside), lh_addr_of(min), lh_addr_of(max)));
    lh_test_check(test,
                  !lh_math_fpoint_in_extent(lh_addr_of(max), lh_addr_of(min), lh_addr_of(max)));
}

lh_void
math_fpoint_initializer_fills_x_then_y(lh_test_t *test)
{
    const lh_math_fpoint_t value = lh_math_fpoint_initializer(1.5f, 2.0f);

    lh_test_check_float_eq(test, value.x, 1.5f);
    lh_test_check_float_eq(test, value.y, 2.0f);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(math_fpoint, components_are_the_scalar),
    lh_test_entry_of(math_fpoint, holds_x_y),
    lh_test_entry_of(math_fpoint, zero_is_origin),
    lh_test_entry_of(math_fpoint, setters),
    lh_test_entry_of(math_fpoint, eq),
    lh_test_entry_of(math_fpoint, roundtrip_through_point),
    lh_test_entry_of(math_fpoint, to_point_truncates_toward_zero),
    lh_test_entry_of(math_fpoint, min_max_and_offset_size),
    lh_test_entry_of(math_fpoint, in_extent_is_half_open),
    lh_test_entry_of(math_fpoint_initializer, fills_x_then_y),
};

const lh_test_list_t lh_core_math_fpoint_tests = lh_test_list_initializer(entries);
