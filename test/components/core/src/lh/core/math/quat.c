#include <math.h>
#include <stddef.h>

#include <lh/core/math/quat.h>
#include <lh/core/math/quat/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

static const lh_float_t k_pi = 3.14159265f;
static const lh_float_t k_eps = 1e-5f;

lh_void
quat_expect_vec3_near(lh_test_t *test, lh_math_vec3_t v, lh_float_t x, lh_float_t y, lh_float_t z)
{
    lh_test_check_near(test, lh_math_vec3_get_x(&v), x, k_eps);
    lh_test_check_near(test, lh_math_vec3_get_y(&v), y, k_eps);
    lh_test_check_near(test, lh_math_vec3_get_z(&v), z, k_eps);
}

lh_void
quat_layout_is_xyzw(lh_test_t *test)
{
    lh_test_check_eq(test, sizeof(lh_math_quat_t), 4 * sizeof(float));
    lh_test_check_eq(test, offsetof(lh_math_quat_t, w), 3 * sizeof(float));
}

lh_void
quat_to_and_from_vec4_keep_the_numbers(lh_test_t *test)
{
    lh_math_quat_t quat_1;

    lh_math_quat_init(&quat_1, 1, 2, 3, 4);
    lh_math_vec4_t v;

    lh_math_quat_to_vec4(quat_1, &v);
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&v), 1.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&v), 4.0f);
    lh_math_quat_t q;

    lh_math_quat_from_vec4(v, &q);
    lh_test_check_float_eq(test, lh_math_quat_get_y(&q), 2.0f);
    lh_test_check_float_eq(test, lh_math_quat_get_z(&q), 3.0f);
}

lh_void
quat_identity_rotates_nothing(lh_test_t *test)
{
    lh_math_vec3_t vec3;

    lh_math_vec3_init(&vec3, 1, 2, 3);
    lh_math_quat_t quat_identity;

    lh_math_quat_identity(&quat_identity);
    lh_math_vec3_t quat_rotate_15;

    lh_math_quat_rotate(quat_identity, vec3, &quat_rotate_15);
    quat_expect_vec3_near(test, quat_rotate_15, 1, 2, 3);
}

lh_void
quat_quarter_turns_about_each_axis(lh_test_t *test)
{
    lh_math_vec3_t vec3_2;

    lh_math_vec3_init(&vec3_2, 0, 0, 1);
    lh_math_quat_t about_z;

    lh_math_quat_from_axis_angle(vec3_2, k_pi / 2, &about_z);
    lh_math_vec3_t vec3_3;

    lh_math_vec3_init(&vec3_3, 1, 0, 0);
    lh_math_vec3_t quat_rotate_14;

    lh_math_quat_rotate(about_z, vec3_3, &quat_rotate_14);
    quat_expect_vec3_near(test, quat_rotate_14, 0, 1, 0);
    lh_math_vec3_t vec3_4;

    lh_math_vec3_init(&vec3_4, 0, 1, 0);
    lh_math_vec3_t quat_rotate_13;

    lh_math_quat_rotate(about_z, vec3_4, &quat_rotate_13);
    quat_expect_vec3_near(test, quat_rotate_13, -1, 0, 0);
    lh_math_vec3_t vec3_5;

    lh_math_vec3_init(&vec3_5, 0, 0, 1);
    lh_math_vec3_t quat_rotate_12;

    lh_math_quat_rotate(about_z, vec3_5, &quat_rotate_12);
    quat_expect_vec3_near(test, quat_rotate_12, 0, 0, 1);

    lh_math_vec3_t vec3_6;

    lh_math_vec3_init(&vec3_6, 1, 0, 0);
    lh_math_quat_t about_x;

    lh_math_quat_from_axis_angle(vec3_6, k_pi / 2, &about_x);
    lh_math_vec3_t vec3_7;

    lh_math_vec3_init(&vec3_7, 0, 1, 0);
    lh_math_vec3_t quat_rotate_11;

    lh_math_quat_rotate(about_x, vec3_7, &quat_rotate_11);
    quat_expect_vec3_near(test, quat_rotate_11, 0, 0, 1);

    lh_math_vec3_t vec3_8;

    lh_math_vec3_init(&vec3_8, 0, 1, 0);
    lh_math_quat_t about_y;

    lh_math_quat_from_axis_angle(vec3_8, k_pi / 2, &about_y);
    lh_math_vec3_t vec3_9;

    lh_math_vec3_init(&vec3_9, 0, 0, 1);
    lh_math_vec3_t quat_rotate_10;

    lh_math_quat_rotate(about_y, vec3_9, &quat_rotate_10);
    quat_expect_vec3_near(test, quat_rotate_10, 1, 0, 0);
}

lh_void
quat_from_axis_angle_matches_libm_over_many_turns(lh_test_t *test)
{
    // The half-angle sine and cosine come from lh's own range reduction and
    // polynomials; compare them against the C library across +-16 turns.
    for (int i = -2000; i <= 2000; ++i)
    {
        const lh_float_t angle = (lh_float_t)i * 0.05f;
        lh_math_vec3_t vec3_10;

        lh_math_vec3_init(&vec3_10, 0, 0, 1);
        lh_math_quat_t q;

        lh_math_quat_from_axis_angle(vec3_10, angle, &q);
        lh_test_at_real(test, angle);
        lh_test_require_near(test, lh_math_quat_get_z(&q), sin(angle * 0.5f), 2e-6f);
        lh_test_at_real(test, angle);
        lh_test_require_near(test, lh_math_quat_get_w(&q), cos(angle * 0.5f), 2e-6f);
    }
}

lh_void
quat_mul_composes_right_to_left(lh_test_t *test)
{
    lh_math_vec3_t vec3_11;

    lh_math_vec3_init(&vec3_11, 0, 0, 1);
    lh_math_quat_t a;

    lh_math_quat_from_axis_angle(vec3_11, k_pi / 2, &a);
    lh_math_vec3_t vec3_12;

    lh_math_vec3_init(&vec3_12, 1, 0, 0);
    lh_math_quat_t b;

    lh_math_quat_from_axis_angle(vec3_12, k_pi / 2, &b);
    lh_math_vec3_t v;

    lh_math_vec3_init(&v, 0.3f, -1.2f, 2.0f);
    lh_math_vec3_t quat_rotate_9;

    lh_math_quat_rotate(b, v, &quat_rotate_9);
    lh_math_vec3_t step;

    lh_math_quat_rotate(a, quat_rotate_9, &step);
    lh_math_quat_t quat_mul;

    lh_math_quat_mul(a, b, &quat_mul);
    lh_math_vec3_t both;

    lh_math_quat_rotate(quat_mul, v, &both);
    quat_expect_vec3_near(test, both, lh_math_vec3_get_x(&step), lh_math_vec3_get_y(&step),
                          lh_math_vec3_get_z(&step));
}

lh_void
quat_conjugate_undoes_rotation(lh_test_t *test)
{
    lh_math_vec3_t vec3_13;

    lh_math_vec3_init(&vec3_13, 1, 2, 3);
    lh_math_vec3_t vec3_normalize;

    lh_math_vec3_normalize(vec3_13, &vec3_normalize);
    lh_math_quat_t q;

    lh_math_quat_from_axis_angle(vec3_normalize, 0.7f, &q);
    lh_math_vec3_t v;

    lh_math_vec3_init(&v, 4, 5, 6);
    lh_math_vec3_t quat_rotate_7;

    lh_math_quat_rotate(q, v, &quat_rotate_7);
    lh_math_quat_t quat_conjugate;

    lh_math_quat_conjugate(q, &quat_conjugate);
    lh_math_vec3_t quat_rotate_8;

    lh_math_quat_rotate(quat_conjugate, quat_rotate_7, &quat_rotate_8);
    quat_expect_vec3_near(test, quat_rotate_8, 4, 5, 6);
}

lh_void
quat_normalize(lh_test_t *test)
{
    lh_math_quat_t quat_14;

    lh_math_quat_init(&quat_14, 0, 0, 3, 4);
    lh_math_quat_t q;

    lh_math_quat_normalize(quat_14, &q);
    lh_test_check_float_eq(test, lh_math_quat_get_z(&q), 0.6f);
    lh_test_check_float_eq(test, lh_math_quat_get_w(&q), 0.8f);
    lh_math_quat_t quat_15;

    lh_math_quat_init(&quat_15, 0, 0, 0, 0);
    lh_math_quat_t zero;

    lh_math_quat_normalize(quat_15, &zero);
    lh_test_check_float_eq(test, lh_math_quat_get_w(&zero), 0.0f);
}

lh_void
quat_nlerp_ends_and_short_way(lh_test_t *test)
{
    lh_math_vec3_t z;

    lh_math_vec3_init(&z, 0, 0, 1);
    lh_math_quat_t a;

    lh_math_quat_from_axis_angle(z, 0.0f, &a);
    lh_math_quat_t b;

    lh_math_quat_from_axis_angle(z, k_pi / 2, &b);
    lh_math_vec3_t vec3_16;

    lh_math_vec3_init(&vec3_16, 1, 0, 0);
    lh_math_quat_t quat_nlerp_5;

    lh_math_quat_nlerp(a, b, 0.0f, &quat_nlerp_5);
    lh_math_vec3_t quat_rotate_6;

    lh_math_quat_rotate(quat_nlerp_5, vec3_16, &quat_rotate_6);
    quat_expect_vec3_near(test, quat_rotate_6, 1, 0, 0);
    lh_math_vec3_t vec3_17;

    lh_math_vec3_init(&vec3_17, 1, 0, 0);
    lh_math_quat_t quat_nlerp_3;

    lh_math_quat_nlerp(a, b, 1.0f, &quat_nlerp_3);
    lh_math_vec3_t quat_rotate_4;

    lh_math_quat_rotate(quat_nlerp_3, vec3_17, &quat_rotate_4);
    quat_expect_vec3_near(test, quat_rotate_4, 0, 1, 0);

    // Halfway is 45 degrees, also when b is given as its negation (-b is the
    // same rotation and must not send the path the long way round).
    lh_math_quat_t neg_b;

    lh_math_quat_init(&neg_b, -lh_math_quat_get_x(&b), -lh_math_quat_get_y(&b),
                      -lh_math_quat_get_z(&b), -lh_math_quat_get_w(&b));
    const lh_float_t h = sqrt(0.5f);
    lh_math_vec3_t vec3_18;

    lh_math_vec3_init(&vec3_18, 1, 0, 0);
    lh_math_quat_t quat_nlerp_1;

    lh_math_quat_nlerp(a, b, 0.5f, &quat_nlerp_1);
    lh_math_vec3_t quat_rotate_2;

    lh_math_quat_rotate(quat_nlerp_1, vec3_18, &quat_rotate_2);
    quat_expect_vec3_near(test, quat_rotate_2, h, h, 0);
    lh_math_vec3_t vec3_19;

    lh_math_vec3_init(&vec3_19, 1, 0, 0);
    lh_math_quat_t quat_nlerp;

    lh_math_quat_nlerp(a, neg_b, 0.5f, &quat_nlerp);
    lh_math_vec3_t quat_rotate;

    lh_math_quat_rotate(quat_nlerp, vec3_19, &quat_rotate);
    quat_expect_vec3_near(test, quat_rotate, h, h, 0);
}

lh_void
math_quat_initializer_fills_components_in_order(lh_test_t *test)
{
    const lh_math_quat_t value = lh_math_quat_initializer(1.0f, 2.0f, 3.0f, 4.0f);

    lh_test_check_float_eq(test, lh_math_quat_get_x(&value), 1.0f);
    lh_test_check_float_eq(test, lh_math_quat_get_y(&value), 2.0f);
    lh_test_check_float_eq(test, lh_math_quat_get_z(&value), 3.0f);
    lh_test_check_float_eq(test, lh_math_quat_get_w(&value), 4.0f);
}

lh_void
math_quat_bricks_axes_are_where_the_rotation_takes_them(lh_test_t *test)
{
    lh_math_vec3_t z;

    /* 90 degrees about z takes x to y, y to -x and leaves z. */
    lh_math_vec3_init(&z, 0.0f, 0.0f, 1.0f);
    lh_math_quat_t q;
    lh_math_quat_from_axis_angle(z, k_pi / 2.0f, &q);
    lh_math_vec3_t axis_x;

    lh_math_quat_axis_x(q, &axis_x);
    quat_expect_vec3_near(test, axis_x, 0.0f, 1.0f, 0.0f);
    lh_math_vec3_t axis_y;

    lh_math_quat_axis_y(q, &axis_y);
    quat_expect_vec3_near(test, axis_y, -1.0f, 0.0f, 0.0f);
    lh_math_vec3_t axis_z;

    lh_math_quat_axis_z(q, &axis_z);
    quat_expect_vec3_near(test, axis_z, 0.0f, 0.0f, 1.0f);
    lh_math_vec3_t axis_cyclic;

    lh_math_quat_axis_cyclic(0.0f, 0.0f, 0.0f, 1.0f, &axis_cyclic);
    quat_expect_vec3_near(test, axis_cyclic, 1.0f, 0.0f, 0.0f);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(quat, layout_is_xyzw),
    lh_test_entry_of(quat, to_and_from_vec4_keep_the_numbers),
    lh_test_entry_of(quat, identity_rotates_nothing),
    lh_test_entry_of(quat, quarter_turns_about_each_axis),
    lh_test_entry_of(quat, from_axis_angle_matches_libm_over_many_turns),
    lh_test_entry_of(quat, mul_composes_right_to_left),
    lh_test_entry_of(quat, conjugate_undoes_rotation),
    lh_test_entry_of(quat, normalize),
    lh_test_entry_of(quat, nlerp_ends_and_short_way),
    lh_test_entry_of(math_quat_initializer, fills_components_in_order),
    lh_test_entry_of(math_quat_bricks, axes_are_where_the_rotation_takes_them),
};

const lh_test_list_t lh_core_math_quat_tests = lh_test_list_initializer(entries);
