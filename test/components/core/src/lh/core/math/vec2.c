#include <stddef.h>

#include <lh/core/math/vec2.h>
#include <lh/core/math/vec2/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

lh_void
vec2_layout_is_two_consecutive_floats(lh_test_t *test)
{
    lh_test_check_eq(test, sizeof(lh_math_vec2_t), 2 * sizeof(float));
    lh_test_check_eq(test, offsetof(lh_math_vec2_t, y), sizeof(float));
}

lh_void
vec2_arithmetic(lh_test_t *test)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(&a, 1.0f, 2.0f);
    lh_math_vec2_t b;

    lh_math_vec2_init(&b, 3.0f, -4.0f);
    lh_math_vec2_t r;

    lh_math_vec2_add(a, b, &r);
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&r), 4.0f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&r), -2.0f);
    lh_math_vec2_t vec2_sub;

    lh_math_vec2_sub(a, b, &vec2_sub);
    r = vec2_sub;
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&r), -2.0f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&r), 6.0f);
    lh_math_vec2_t vec2_scale;

    lh_math_vec2_scale(a, -3.0f, &vec2_scale);
    r = vec2_scale;
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&r), -3.0f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&r), -6.0f);
    lh_math_vec2_t vec2_neg;

    lh_math_vec2_neg(b, &vec2_neg);
    r = vec2_neg;
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&r), -3.0f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&r), 4.0f);
}

lh_void
vec2_dot_length_normalize(lh_test_t *test)
{
    lh_math_vec2_t v;

    lh_math_vec2_init(&v, 3.0f, 4.0f);
    lh_math_vec2_t vec2_1;

    lh_math_vec2_init(&vec2_1, 2.0f, -1.0f);
    lh_test_check_float_eq(test, lh_math_vec2_dot(v, vec2_1), 2.0f);
    lh_test_check_float_eq(test, lh_math_vec2_length_sq(v), 25.0f);
    lh_test_check_float_eq(test, lh_math_vec2_length(v), 5.0f);
    lh_math_vec2_t n;

    lh_math_vec2_normalize(v, &n);
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&n), 0.6f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&n), 0.8f);
    lh_math_vec2_t vec2_2;

    lh_math_vec2_init(&vec2_2, 0.0f, 0.0f);
    lh_math_vec2_t zero;

    lh_math_vec2_normalize(vec2_2, &zero);
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&zero), 0.0f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&zero), 0.0f);
}

lh_void
vec2_lerp_and_near(lh_test_t *test)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(&a, 0.0f, 0.0f);
    lh_math_vec2_t b;

    lh_math_vec2_init(&b, 10.0f, -10.0f);
    lh_math_vec2_t m;

    lh_math_vec2_lerp(a, b, 0.25f, &m);
    lh_test_check_float_eq(test, lh_math_vec2_get_x(&m), 2.5f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&m), -2.5f);
    lh_math_vec2_t vec2_3;

    lh_math_vec2_init(&vec2_3, 2.5001f, -2.4999f);
    lh_test_check(test, lh_math_vec2_near(m, vec2_3, 0.001f));
    lh_math_vec2_t vec2_4;

    lh_math_vec2_init(&vec2_4, 2.6f, -2.5f);
    lh_test_check(test, !lh_math_vec2_near(m, vec2_4, 0.001f));
}

lh_void
vec2_view_of_reads_the_components_in_order(lh_test_t *test)
{
    lh_math_vec2_t v;

    lh_math_vec2_init(&v, 3.0f, -5.0f);
    lh_math_view_t view;

    lh_math_vec2_view_of(&v, &view);

    lh_test_check_real_eq(test, lh_math_view_get_size(&view), 2U);
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 0U), lh_math_vec2_get_x(&v));
    lh_test_check_real_eq(test, lh_math_view_get_at(&view, 1U), lh_math_vec2_get_y(&v));
}

lh_void
math_vec2_initializer_fills_components_in_order(lh_test_t *test)
{
    const lh_math_vec2_t value = lh_math_vec2_initializer(1.0f, 2.0f);

    lh_test_check_float_eq(test, lh_math_vec2_get_x(&value), 1.0f);
    lh_test_check_float_eq(test, lh_math_vec2_get_y(&value), 2.0f);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(vec2, layout_is_two_consecutive_floats),
    lh_test_entry_of(vec2, arithmetic),
    lh_test_entry_of(vec2, dot_length_normalize),
    lh_test_entry_of(vec2, lerp_and_near),
    lh_test_entry_of(vec2, view_of_reads_the_components_in_order),
    lh_test_entry_of(math_vec2_initializer, fills_components_in_order),
};

const lh_test_list_t lh_core_math_vec2_tests = lh_test_list_initializer(entries);
