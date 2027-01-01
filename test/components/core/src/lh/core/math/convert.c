#include <lh/core/math/fpoint.h>
#include <lh/core/math/vec2.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_math_scalar_t
x_of(lh_math_point_t p)
{
    return lh_math_point_get_x(lh_addr_of(p));
}

lh_math_scalar_t
y_of(lh_math_point_t p)
{
    return lh_math_point_get_y(lh_addr_of(p));
}

lh_math_fpoint_t
fpoint(lh_math_fscalar_t x, lh_math_fscalar_t y)
{
    lh_math_fpoint_t p;
    lh_math_fpoint_init(lh_addr_of(p), x, y);
    return p;
}

lh_math_scalar_t
rounded_x(lh_math_fscalar_t x)
{
    lh_math_point_t to_point;

    lh_math_fpoint_round_to_point(fpoint(x, 0.0f), &to_point);
    return x_of(to_point);
}

/* -- integer line ↔ fractional line ----------------------------------------- */

lh_void
convert_point_fpoint_point_to_fpoint_is_exact(lh_test_t *test)
{
    lh_math_point_t p;
    lh_math_point_init(lh_addr_of(p), 3, -7);

    lh_math_fpoint_t f;

    lh_math_point_to_fpoint(p, &f);
    lh_test_check_float_eq(test, lh_math_fpoint_get_x(lh_addr_of(f)), 3.0f);
    lh_test_check_float_eq(test, lh_math_fpoint_get_y(lh_addr_of(f)), -7.0f);
}

lh_void
convert_point_fpoint_fpoint_to_point_truncates_toward_zero(lh_test_t *test)
{
    lh_math_point_t p;

    lh_math_fpoint_to_point(fpoint(3.9f, -3.9f), &p);
    lh_test_check_eq(test, x_of(p), 3);
    lh_test_check_eq(test, y_of(p), -3);
}

lh_void
convert_point_fpoint_round_to_point_rounds_to_nearest(lh_test_t *test)
{
    lh_test_check_eq(test, rounded_x(3.4f), 3);
    lh_test_check_eq(test, rounded_x(3.6f), 4);
    /* A tie goes to the lower integer: ceil(x - 0.5f). */
    lh_test_check_eq(test, rounded_x(3.5f), 3);
    lh_test_check_eq(test, rounded_x(-3.5f), -4);
    lh_test_check_eq(test, rounded_x(-3.4f), -3);
    /* Already integral: unchanged. */
    lh_test_check_eq(test, rounded_x(5.0f), 5);
}

lh_void
convert_point_fpoint_round_to_point_rounds_both_components(lh_test_t *test)
{
    lh_math_point_t p;

    lh_math_fpoint_round_to_point(fpoint(9.9f, 10.6f), &p);
    lh_test_check_eq(test, x_of(p), 10);
    lh_test_check_eq(test, y_of(p), 11);
}

lh_void
convert_point_fpoint_point_round_trip_is_lossless(lh_test_t *test)
{
    lh_math_point_t p;
    lh_math_point_init(lh_addr_of(p), 12, -34);

    lh_math_fpoint_t f;

    lh_math_point_to_fpoint(p, &f);
    lh_math_point_t truncated;

    lh_math_fpoint_to_point(f, &truncated);
    lh_math_point_t rounded;

    lh_math_fpoint_round_to_point(f, &rounded);
    lh_test_check_eq(test, x_of(truncated), 12);
    lh_test_check_eq(test, y_of(truncated), -34);
    lh_test_check_eq(test, x_of(rounded), 12);
    lh_test_check_eq(test, y_of(rounded), -34);
}

/* -- vec2 is the fractional point ------------------------------------------- */

lh_void
convert_vec2_is_the_fpoint_under_vector_names(lh_test_t *test)
{
    lh_math_vec2_t v;
    lh_math_vec2_init(lh_addr_of(v), 1.5f, -2.0f);

    lh_test_check_float_eq(test, lh_math_fpoint_get_x(lh_addr_of(v)), 1.5f);
    lh_test_check_float_eq(test, lh_math_fpoint_get_y(lh_addr_of(v)), -2.0f);

    lh_math_point_t p;

    lh_math_fpoint_round_to_point(v, &p);
    lh_test_check_eq(test, x_of(p), 1);
    lh_test_check_eq(test, y_of(p), -2);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(convert_point_fpoint, point_to_fpoint_is_exact),
    lh_test_entry_of(convert_point_fpoint, fpoint_to_point_truncates_toward_zero),
    lh_test_entry_of(convert_point_fpoint, round_to_point_rounds_to_nearest),
    lh_test_entry_of(convert_point_fpoint, round_to_point_rounds_both_components),
    lh_test_entry_of(convert_point_fpoint, point_round_trip_is_lossless),
    lh_test_entry_of(convert_vec2, is_the_fpoint_under_vector_names),
};

const lh_test_list_t lh_core_math_convert_tests = lh_test_list_initializer(entries);
