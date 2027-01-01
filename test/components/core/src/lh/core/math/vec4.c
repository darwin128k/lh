#include <stddef.h>

#include <lh/core/math/vec4.h>
#include <lh/core/math/vec4/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
vec4_layout_is_four_consecutive_floats(lh_test_t *test)
{
    lh_test_check_eq(test, sizeof(lh_math_vec4_t), 4 * sizeof(float));
    lh_test_check_eq(test, offsetof(lh_math_vec4_t, w), 3 * sizeof(float));
}

lh_void
vec4_arithmetic(lh_test_t *test)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(&a, 1.0f, 2.0f, 3.0f, 4.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(&b, 0.5f, -1.0f, 2.0f, 0.0f);
    lh_math_vec4_t r;

    lh_math_vec4_add(a, b, &r);
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&r), 1.5f);
    lh_test_check_float_eq(test, lh_math_vec4_get_y(&r), 1.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_z(&r), 5.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&r), 4.0f);
    lh_math_vec4_t vec4_sub;

    lh_math_vec4_sub(a, b, &vec4_sub);
    r = vec4_sub;
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&r), 4.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_y(&r), 3.0f);
    lh_math_vec4_t vec4_scale;

    lh_math_vec4_scale(a, 0.5f, &vec4_scale);
    r = vec4_scale;
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&r), 0.5f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&r), 2.0f);
    lh_math_vec4_t vec4_neg;

    lh_math_vec4_neg(a, &vec4_neg);
    r = vec4_neg;
    lh_test_check_float_eq(test, lh_math_vec4_get_z(&r), -3.0f);
}

lh_void
vec4_dot_length_normalize(lh_test_t *test)
{
    lh_math_vec4_t v;

    lh_math_vec4_init(&v, 1.0f, 1.0f, 1.0f, 1.0f);
    lh_math_vec4_t vec4_1;

    lh_math_vec4_init(&vec4_1, 1.0f, 2.0f, 3.0f, 4.0f);
    lh_test_check_float_eq(test, lh_math_vec4_dot(v, vec4_1), 10.0f);
    lh_test_check_float_eq(test, lh_math_vec4_length_sq(v), 4.0f);
    lh_test_check_float_eq(test, lh_math_vec4_length(v), 2.0f);
    lh_math_vec4_t n;

    lh_math_vec4_normalize(v, &n);
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&n), 0.5f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&n), 0.5f);
    lh_math_vec4_t vec4_2;

    lh_math_vec4_init(&vec4_2, 0, 0, 0, 0);
    lh_math_vec4_t zero;

    lh_math_vec4_normalize(vec4_2, &zero);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&zero), 0.0f);
}

lh_void
vec4_madd_adds_b_scaled_by_s(lh_test_t *test)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(&a, 1.0f, 2.0f, 3.0f, 4.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(&b, 0.5f, -1.0f, 2.0f, 0.0f);
    lh_math_vec4_t r;

    lh_math_vec4_madd(a, b, 2.0f, &r);
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&r), 2.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_y(&r), 0.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_z(&r), 7.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&r), 4.0f);
    // s = 0 leaves a as it is.
    lh_math_vec4_t vec4_madd;

    lh_math_vec4_madd(a, b, 0.0f, &vec4_madd);
    r = vec4_madd;
    lh_test_check(test, lh_math_vec4_near(r, a, 0.0f));
}

lh_void
vec4_madd_may_write_over_its_own_input(lh_test_t *test)
{
    lh_math_vec4_t acc;

    lh_math_vec4_init(&acc, 1.0f, 1.0f, 1.0f, 1.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(&b, 1.0f, 2.0f, 3.0f, 4.0f);
    // a is copied from acc before acc is written.
    lh_math_vec4_madd(acc, b, 0.5f, &acc);
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&acc), 1.5f);
    lh_test_check_float_eq(test, lh_math_vec4_get_y(&acc), 2.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_z(&acc), 2.5f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&acc), 3.0f);
}

lh_void
vec4_lerp_and_near(lh_test_t *test)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(&a, 0.0f, 0.0f, 0.0f, 1.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(&b, 4.0f, 8.0f, -4.0f, 1.0f);
    lh_math_vec4_t m;

    lh_math_vec4_lerp(a, b, 0.5f, &m);
    lh_math_vec4_t vec4_3;

    lh_math_vec4_init(&vec4_3, 2.0f, 4.0f, -2.0f, 1.0f);
    lh_test_check(test, lh_math_vec4_near(m, vec4_3, 0.0f));
    lh_math_vec4_t vec4_4;

    lh_math_vec4_init(&vec4_4, 2.0f, 4.0f, -2.0f, 1.1f);
    lh_test_check(test, !lh_math_vec4_near(m, vec4_4, 0.01f));
}

/* -- conversions ----------------------------------------------------------- */

lh_void
vec4_vec3_to_vec4_sets_w(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 1.0f, 2.0f, 3.0f);
    lh_math_vec4_t r;

    lh_math_vec3_to_vec4(a, 1.0f, &r);
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&r), 1.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_y(&r), 2.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_z(&r), 3.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&r), 1.0f);
    // w = 0 is the direction form used by mat4_transform_dir.
    lh_math_vec4_t to_vec4_1;

    lh_math_vec3_to_vec4(a, 0.0f, &to_vec4_1);
    r = to_vec4_1;
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&r), 0.0f);
}

lh_void
vec4_vec4_to_vec3_drops_w(lh_test_t *test)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(&a, 1.0f, 2.0f, 3.0f, 99.0f);
    lh_math_vec3_t b;

    lh_math_vec4_to_vec3(a, &b);
    lh_test_check_float_eq(test, lh_math_vec3_get_x(&b), 1.0f);
    lh_test_check_float_eq(test, lh_math_vec3_get_y(&b), 2.0f);
    lh_test_check_float_eq(test, lh_math_vec3_get_z(&b), 3.0f);
}

lh_void
vec4_vec3_round_trip_keeps_xyz(lh_test_t *test)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(&a, 1.5f, -2.25f, 3.125f);
    lh_math_vec4_t to_vec4;

    lh_math_vec3_to_vec4(a, 7.0f, &to_vec4);
    lh_math_vec3_t b;

    lh_math_vec4_to_vec3(to_vec4, &b);
    lh_test_check_float_eq(test, lh_math_vec3_get_x(&b), lh_math_vec3_get_x(&a));
    lh_test_check_float_eq(test, lh_math_vec3_get_y(&b), lh_math_vec3_get_y(&a));
    lh_test_check_float_eq(test, lh_math_vec3_get_z(&b), lh_math_vec3_get_z(&a));
}

lh_void
vec4_view_of_reads_the_components_in_order(lh_test_t *test)
{
    lh_math_vec4_t v;

    lh_math_vec4_init(&v, 3.0f, -5.0f, 7.0f, 11.0f);
    lh_math_view_t view;

    lh_math_vec4_view_of(&v, &view);

    lh_test_check_real_eq(test, lh_math_view_get_size(&view), 4U);
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 0U), lh_math_vec4_get_x(&v));
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 1U), lh_math_vec4_get_y(&v));
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 2U), lh_math_vec4_get_z(&v));
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 3U), lh_math_vec4_get_w(&v));
}

lh_void
math_vec4_initializer_fills_components_in_order(lh_test_t *test)
{
    const lh_math_vec4_t value = lh_math_vec4_initializer(1.0f, 2.0f, 3.0f, 4.0f);

    lh_test_check_float_eq(test, lh_math_vec4_get_x(&value), 1.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_y(&value), 2.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_z(&value), 3.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&value), 4.0f);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(vec4, layout_is_four_consecutive_floats),
    lh_test_entry_of(vec4, arithmetic),
    lh_test_entry_of(vec4, dot_length_normalize),
    lh_test_entry_of(vec4, madd_adds_b_scaled_by_s),
    lh_test_entry_of(vec4, madd_may_write_over_its_own_input),
    lh_test_entry_of(vec4, lerp_and_near),
    lh_test_entry_of(vec4, vec3_to_vec4_sets_w),
    lh_test_entry_of(vec4, vec4_to_vec3_drops_w),
    lh_test_entry_of(vec4, vec3_round_trip_keeps_xyz),
    lh_test_entry_of(vec4, view_of_reads_the_components_in_order),
    lh_test_entry_of(math_vec4_initializer, fills_components_in_order),
};

const lh_test_list_t lh_core_math_vec4_tests = lh_test_list_initializer(entries);
