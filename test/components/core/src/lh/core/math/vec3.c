#include <math.h>
#include <stddef.h>

#include <lh/core/math/vec3.h>
#include <lh/core/math/vec3/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

static const lh_float_t k_eps = 1e-6f;

lh_void
expect_vec3(lh_test_t *test, lh_math_vec3_t v, lh_float_t x, lh_float_t y, lh_float_t z)
{
    lh_test_check_float_eq(test, lh_math_vec3_get_x(&v), x);
    lh_test_check_float_eq(test, lh_math_vec3_get_y(&v), y);
    lh_test_check_float_eq(test, lh_math_vec3_get_z(&v), z);
}

lh_void
vec3_layout_is_three_consecutive_floats(lh_test_t *test)
{
    // Same layout as float[3] (GoldSrc's vec3_t), so game data can be read in place.
    lh_test_check_eq(test, sizeof(lh_math_vec3_t), 3 * sizeof(float));
    lh_test_check_eq(test, offsetof(lh_math_vec3_t, x), 0 * sizeof(float));
    lh_test_check_eq(test, offsetof(lh_math_vec3_t, y), 1 * sizeof(float));
    lh_test_check_eq(test, offsetof(lh_math_vec3_t, z), 2 * sizeof(float));

    lh_math_vec3_t v;
    lh_math_vec3_init(&v, 1.0f, 2.0f, 3.0f);
    const float *f = (const float *)&v;
    lh_test_check_float_eq(test, f[0], 1.0f);
    lh_test_check_float_eq(test, f[1], 2.0f);
    lh_test_check_float_eq(test, f[2], 3.0f);
}

lh_void
vec3_make_add_sub_scale_neg(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(&b, 4.0f, -5.0f, 0.5f);
    expect_vec3(test, a, 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t vec3_add;

    lh_math_vec3_add(a, b, &vec3_add);
    expect_vec3(test, vec3_add, 5.0f, -3.0f, 3.5f);
    lh_math_vec3_t vec3_sub;

    lh_math_vec3_sub(a, b, &vec3_sub);
    expect_vec3(test, vec3_sub, -3.0f, 7.0f, 2.5f);
    lh_math_vec3_t vec3_scale_12;

    lh_math_vec3_scale(a, 2.0f, &vec3_scale_12);
    expect_vec3(test, vec3_scale_12, 2.0f, 4.0f, 6.0f);
    lh_math_vec3_t vec3_neg;

    lh_math_vec3_neg(a, &vec3_neg);
    expect_vec3(test, vec3_neg, -1.0f, -2.0f, -3.0f);
}

lh_void
vec3_dot(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(&b, 4.0f, -5.0f, 6.0f);
    lh_test_check_float_eq(test, lh_math_vec3_dot(a, b), 4.0f - 10.0f + 18.0f);
    // Perpendicular axes.
    lh_math_vec3_t vec3_1;

    lh_math_vec3_init(&vec3_1, 1, 0, 0);
    lh_math_vec3_t vec3_2;

    lh_math_vec3_init(&vec3_2, 0, 1, 0);
    lh_test_check_float_eq(test, lh_math_vec3_dot(vec3_1, vec3_2), 0.0f);
}

lh_void
vec3_length(lh_test_t *test)
{
    lh_math_vec3_t v;

    lh_math_vec3_init(&v, 2.0f, 3.0f, 6.0f); // 4 + 9 + 36 = 49
    lh_test_check_float_eq(test, lh_math_vec3_length_sq(v), 49.0f);
    lh_test_check_float_eq(test, lh_math_vec3_length(v), 7.0f);
    lh_math_vec3_t vec3_3;

    lh_math_vec3_init(&vec3_3, 0, 0, 0);
    lh_test_check_float_eq(test, lh_math_vec3_length(vec3_3), 0.0f);
}

lh_void
vec3_normalize(lh_test_t *test)
{
    lh_math_vec3_t vec3_4;

    lh_math_vec3_init(&vec3_4, 2.0f, 3.0f, 6.0f);
    lh_math_vec3_t n;

    lh_math_vec3_normalize(vec3_4, &n);
    expect_vec3(test, n, 2.0f / 7.0f, 3.0f / 7.0f, 6.0f / 7.0f);
    lh_test_check_near(test, lh_math_vec3_length(n), 1.0f, k_eps);
}

lh_void
vec3_normalize_zero_stays_zero(lh_test_t *test)
{
    lh_math_vec3_t vec3_5;

    lh_math_vec3_init(&vec3_5, 0, 0, 0);
    lh_math_vec3_t vec3_normalize;

    lh_math_vec3_normalize(vec3_5, &vec3_normalize);
    expect_vec3(test, vec3_normalize, 0.0f, 0.0f, 0.0f);
}

lh_void
vec3_cross_of_axes_is_the_third_axis(lh_test_t *test)
{
    lh_math_vec3_t x;

    lh_math_vec3_init(&x, 1, 0, 0);
    lh_math_vec3_t y;

    lh_math_vec3_init(&y, 0, 1, 0);
    lh_math_vec3_t z;

    lh_math_vec3_init(&z, 0, 0, 1);
    lh_math_vec3_t vec3_cross_11;

    lh_math_vec3_cross(x, y, &vec3_cross_11);
    expect_vec3(test, vec3_cross_11, 0, 0, 1);
    lh_math_vec3_t vec3_cross_10;

    lh_math_vec3_cross(y, z, &vec3_cross_10);
    expect_vec3(test, vec3_cross_10, 1, 0, 0);
    lh_math_vec3_t vec3_cross_9;

    lh_math_vec3_cross(z, x, &vec3_cross_9);
    expect_vec3(test, vec3_cross_9, 0, 1, 0);
    lh_math_vec3_t vec3_cross_8;

    lh_math_vec3_cross(y, x, &vec3_cross_8);
    expect_vec3(test, vec3_cross_8, 0, 0, -1); // anticommutative
}

lh_void
vec3_cross_is_perpendicular_to_both(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 1.5f, -2.0f, 0.25f);
    lh_math_vec3_t b;

    lh_math_vec3_init(&b, -3.0f, 0.5f, 4.0f);
    lh_math_vec3_t c;

    lh_math_vec3_cross(a, b, &c);
    lh_test_check_near(test, lh_math_vec3_dot(c, a), 0.0f, 1e-5f);
    lh_test_check_near(test, lh_math_vec3_dot(c, b), 0.0f, 1e-5f);
    // Parallel vectors have no perpendicular: zero.
    lh_math_vec3_t vec3_scale;

    lh_math_vec3_scale(a, 3.0f, &vec3_scale);
    lh_math_vec3_t vec3_cross;

    lh_math_vec3_cross(a, vec3_scale, &vec3_cross);
    expect_vec3(test, vec3_cross, 0, 0, 0);
}

lh_void
vec3_madd_adds_b_scaled_by_s(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(&b, 4.0f, -5.0f, 0.5f);
    lh_math_vec3_t vec3_madd_7;

    lh_math_vec3_madd(a, b, 2.0f, &vec3_madd_7);
    expect_vec3(test, vec3_madd_7, 9.0f, -8.0f, 4.0f);
    // s = 0 leaves a as it is.
    lh_math_vec3_t vec3_madd;

    lh_math_vec3_madd(a, b, 0.0f, &vec3_madd);
    expect_vec3(test, vec3_madd, 1.0f, 2.0f, 3.0f);
}

lh_void
vec3_madd_may_write_over_its_own_input(lh_test_t *test)
{
    lh_math_vec3_t acc;

    lh_math_vec3_init(&acc, 1.0f, 1.0f, 1.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(&b, 2.0f, 4.0f, -2.0f);
    // a is copied from acc before acc is written.
    lh_math_vec3_madd(acc, b, 0.5f, &acc);
    expect_vec3(test, acc, 2.0f, 3.0f, 0.0f);
}

lh_void
vec3_lerp(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 0.0f, 10.0f, -4.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(&b, 10.0f, 20.0f, 4.0f);
    lh_math_vec3_t vec3_lerp_6;

    lh_math_vec3_lerp(a, b, 0.0f, &vec3_lerp_6);
    expect_vec3(test, vec3_lerp_6, 0.0f, 10.0f, -4.0f);
    lh_math_vec3_t vec3_lerp_5;

    lh_math_vec3_lerp(a, b, 1.0f, &vec3_lerp_5);
    expect_vec3(test, vec3_lerp_5, 10.0f, 20.0f, 4.0f);
    lh_math_vec3_t vec3_lerp_4;

    lh_math_vec3_lerp(a, b, 0.5f, &vec3_lerp_4);
    expect_vec3(test, vec3_lerp_4, 5.0f, 15.0f, 0.0f);
    lh_math_vec3_t vec3_lerp;

    lh_math_vec3_lerp(a, b, 2.0f, &vec3_lerp);
    expect_vec3(test, vec3_lerp, 20.0f, 30.0f, 12.0f); // not clamped
}

lh_void
vec3_near(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t vec3_6;

    lh_math_vec3_init(&vec3_6, 1.0f, 2.0f, 3.0f);
    lh_test_check(test, lh_math_vec3_near(a, vec3_6, 0.0f));
    lh_math_vec3_t vec3_7;

    lh_math_vec3_init(&vec3_7, 1.0005f, 1.9995f, 3.0f);
    lh_test_check(test, lh_math_vec3_near(a, vec3_7, 0.001f));
    lh_math_vec3_t vec3_8;

    lh_math_vec3_init(&vec3_8, 1.0f, 2.0f, 3.01f);
    lh_test_check(test, !lh_math_vec3_near(a, vec3_8, 0.001f));
    lh_math_vec3_t vec3_9;

    lh_math_vec3_init(&vec3_9, 0.99f, 2.0f, 3.0f);
    lh_test_check(test, !lh_math_vec3_near(a, vec3_9, 0.001f));
}

/* -- conversions ----------------------------------------------------------- */

lh_void
vec3_vec2_to_vec3_adds_z(lh_test_t *test)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(&a, 3.5f, -7.25f);
    lh_math_vec3_t to_vec3_3;

    lh_math_vec2_to_vec3(a, 42.0f, &to_vec3_3);
    expect_vec3(test, to_vec3_3, 3.5f, -7.25f, 42.0f);
    lh_math_vec3_t to_vec3;

    lh_math_vec2_to_vec3(a, -1.0f, &to_vec3);
    expect_vec3(test, to_vec3, 3.5f, -7.25f, -1.0f);
}

lh_void
vec3_vec2_to_vec3_z0_is_the_plane_of_a_2d_entity(lh_test_t *test)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(&a, 3.5f, -7.25f);
    lh_math_vec3_t vec3_z0_2;

    lh_math_vec2_to_vec3_z0(a, &vec3_z0_2);
    expect_vec3(test, vec3_z0_2, 3.5f, -7.25f, 0.0f);
    // Equal to the explicit form it replaces.
    lh_math_vec3_t vec3_z0_1;

    lh_math_vec2_to_vec3_z0(a, &vec3_z0_1);
    expect_vec3(test, vec3_z0_1, lh_math_vec2_get_x(&a), lh_math_vec2_get_y(&a), 0.0f);
}

lh_void
vec3_vec3_to_vec2_drops_z(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 3.5f, -7.25f, 99.0f);
    lh_math_vec2_t b;

    lh_math_vec3_to_vec2(a, &b);
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&b), 3.5f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&b), -7.25f);
}

lh_void
vec3_vec2_round_trip_through_vec3_keeps_xy(lh_test_t *test)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(&a, 3.5f, -7.25f);
    lh_math_vec3_t vec3_z0;

    lh_math_vec2_to_vec3_z0(a, &vec3_z0);
    lh_math_vec2_t b;

    lh_math_vec3_to_vec2(vec3_z0, &b);
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&b), lh_math_vec2_get_x(&a));
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&b), lh_math_vec2_get_y(&a));
}

lh_void
vec3_view_of_reads_the_components_in_order(lh_test_t *test)
{
    lh_math_vec3_t v;

    lh_math_vec3_init(&v, 3.0f, -5.0f, 7.0f);
    lh_math_view_t view;

    lh_math_vec3_view_of(&v, &view);

    lh_test_check_real_eq(test, lh_math_view_get_size(&view), 3U);
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 0U), lh_math_vec3_get_x(&v));
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 1U), lh_math_vec3_get_y(&v));
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 2U), lh_math_vec3_get_z(&v));
}

lh_void
math_vec3_initializer_fills_components_in_order(lh_test_t *test)
{
    const lh_math_vec3_t value = lh_math_vec3_initializer(1.0f, 2.0f, 3.0f);

    lh_test_check_float_eq(test, lh_math_vec3_get_x(&value), 1.0f);
    lh_test_check_float_eq(test, lh_math_vec3_get_y(&value), 2.0f);
    lh_test_check_float_eq(test, lh_math_vec3_get_z(&value), 3.0f);
}

lh_void
math_vec3_is_finite_any_nan_or_infinity_makes_it_false(lh_test_t *test)
{
    lh_test_check(
        test, lh_math_vec3_is_finite((lh_math_vec3_t)lh_math_vec3_initializer(1.0f, -2.0f, 0.0f)));
    const float bad[] = {NAN, INFINITY, -INFINITY};
    for (lh_usize_t i_b = 0; i_b < sizeof(bad) / sizeof(bad[0]); ++i_b)
    {
        const float b = bad[i_b];

        lh_test_check(
            test, !lh_math_vec3_is_finite((lh_math_vec3_t)lh_math_vec3_initializer(b, 0.0f, 0.0f)));
        lh_test_check(
            test, !lh_math_vec3_is_finite((lh_math_vec3_t)lh_math_vec3_initializer(0.0f, b, 0.0f)));
        lh_test_check(
            test, !lh_math_vec3_is_finite((lh_math_vec3_t)lh_math_vec3_initializer(0.0f, 0.0f, b)));
    }
}

lh_void
math_vec3_try_normalize_refuses_short_and_non_finite(lh_test_t *test)
{
    lh_math_vec3_t out = lh_math_vec3_initializer(7.0f, 7.0f, 7.0f);
    lh_test_check(test,
                  !lh_math_vec3_try_normalize(
                      (lh_math_vec3_t)lh_math_vec3_initializer(0.0f, 0.0f, 0.0f), 1e-6f, &out));
    lh_test_check(test,
                  !lh_math_vec3_try_normalize(
                      (lh_math_vec3_t)lh_math_vec3_initializer(INFINITY, 0.0f, 0.0f), 1e-6f, &out));
    lh_test_check_float_eq(test, lh_math_vec3_get_x(&out), 7.0f); /* untouched on failure */
    lh_test_require(
        test, lh_math_vec3_try_normalize((lh_math_vec3_t)lh_math_vec3_initializer(0.0f, 3.0f, 4.0f),
                                         1e-6f, &out));
    lh_test_check_float_eq(test, lh_math_vec3_get_y(&out), 0.6f);
    lh_test_check_float_eq(test, lh_math_vec3_get_z(&out), 0.8f);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(vec3, layout_is_three_consecutive_floats),
    lh_test_entry_of(vec3, make_add_sub_scale_neg),
    lh_test_entry_of(vec3, dot),
    lh_test_entry_of(vec3, length),
    lh_test_entry_of(vec3, normalize),
    lh_test_entry_of(vec3, normalize_zero_stays_zero),
    lh_test_entry_of(vec3, cross_of_axes_is_the_third_axis),
    lh_test_entry_of(vec3, cross_is_perpendicular_to_both),
    lh_test_entry_of(vec3, madd_adds_b_scaled_by_s),
    lh_test_entry_of(vec3, madd_may_write_over_its_own_input),
    lh_test_entry_of(vec3, lerp),
    lh_test_entry_of(vec3, near),
    lh_test_entry_of(vec3, vec2_to_vec3_adds_z),
    lh_test_entry_of(vec3, vec2_to_vec3_z0_is_the_plane_of_a_2d_entity),
    lh_test_entry_of(vec3, vec3_to_vec2_drops_z),
    lh_test_entry_of(vec3, vec2_round_trip_through_vec3_keeps_xy),
    lh_test_entry_of(vec3, view_of_reads_the_components_in_order),
    lh_test_entry_of(math_vec3_initializer, fills_components_in_order),
    lh_test_entry_of(math_vec3_is_finite, any_nan_or_infinity_makes_it_false),
    lh_test_entry_of(math_vec3_try_normalize, refuses_short_and_non_finite),
};

const lh_test_list_t lh_core_math_vec3_tests = lh_test_list_initializer(entries);
