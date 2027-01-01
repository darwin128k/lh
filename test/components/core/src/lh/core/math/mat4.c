#include <float.h>
#include <math.h>

#include <lh/core/math/mat4.h>
#include <lh/core/math/mat4/initializer.h>
#include <lh/core/math/vec4/initializer.h>
#include <lh/core/util/addr.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

#include <float.h>

static const lh_float_t k_pi = 3.14159265f;
static const lh_float_t k_eps = 1e-5f;

lh_void
mat4_expect_vec3_near(lh_test_t *test, lh_math_vec3_t v, lh_float_t x, lh_float_t y, lh_float_t z)
{
    lh_test_check_near(test, lh_math_vec3_get_x(&v), x, k_eps);
    lh_test_check_near(test, lh_math_vec3_get_y(&v), y, k_eps);
    lh_test_check_near(test, lh_math_vec3_get_z(&v), z, k_eps);
}

lh_void
mat4_layout_is_sixteen_floats_column_major(lh_test_t *test)
{
    lh_test_check_eq(test, sizeof(lh_math_mat4_t), 16 * sizeof(float));
    lh_math_vec3_t vec3;

    lh_math_vec3_init(&vec3, 7, 8, 9);
    lh_math_mat4_t m;

    lh_math_mat4_from_translation(vec3, &m);
    // OpenGL's layout: the translation sits in elements 12, 13, 14.
    const float *f = (const float *)&m;
    lh_test_check_float_eq(test, f[12], 7.0f);
    lh_test_check_float_eq(test, f[13], 8.0f);
    lh_test_check_float_eq(test, f[14], 9.0f);
    lh_test_check_float_eq(test, f[15], 1.0f);
}

lh_void
mat4_translation_moves_points_not_directions(lh_test_t *test)
{
    lh_math_vec3_t vec3_1;

    lh_math_vec3_init(&vec3_1, 1, 2, 3);
    lh_math_mat4_t t;

    lh_math_mat4_from_translation(vec3_1, &t);
    lh_math_vec3_t vec3_2;

    lh_math_vec3_init(&vec3_2, 10, 20, 30);
    lh_math_vec3_t transform_point_17;

    lh_math_mat4_transform_point(t, vec3_2, &transform_point_17);
    mat4_expect_vec3_near(test, transform_point_17, 11, 22, 33);
    lh_math_vec3_t vec3_3;

    lh_math_vec3_init(&vec3_3, 10, 20, 30);
    lh_math_vec3_t transform_dir_16;

    lh_math_mat4_transform_dir(t, vec3_3, &transform_dir_16);
    mat4_expect_vec3_near(test, transform_dir_16, 10, 20, 30);
}

lh_void
mat4_scale(lh_test_t *test)
{
    lh_math_vec3_t vec3_4;

    lh_math_vec3_init(&vec3_4, 2, 3, -1);
    lh_math_mat4_t from_scale_15;

    lh_math_mat4_from_scale(vec3_4, &from_scale_15);
    const lh_math_mat4_t s = from_scale_15;
    lh_math_vec3_t vec3_5;

    lh_math_vec3_init(&vec3_5, 1, 1, 1);
    lh_math_vec3_t transform_point_14;

    lh_math_mat4_transform_point(s, vec3_5, &transform_point_14);
    mat4_expect_vec3_near(test, transform_point_14, 2, 3, -1);
}

lh_void
mat4_from_quat_matches_quat_rotate(lh_test_t *test)
{
    lh_math_vec3_t vec3_6;

    lh_math_vec3_init(&vec3_6, -1, 2, 0.5f);
    lh_math_vec3_t vec3_normalize;

    lh_math_vec3_normalize(vec3_6, &vec3_normalize);
    lh_math_quat_t q;

    lh_math_quat_from_axis_angle(vec3_normalize, 1.3f, &q);
    lh_math_mat4_t m;

    lh_math_mat4_from_quat(q, &m);
    lh_math_vec3_t v;

    lh_math_vec3_init(&v, 0.4f, -2, 5);
    lh_math_vec3_t expected;

    lh_math_quat_rotate(q, v, &expected);
    lh_math_vec3_t transform_dir;

    lh_math_mat4_transform_dir(m, v, &transform_dir);
    mat4_expect_vec3_near(test, transform_dir, lh_math_vec3_get_x(&expected),
                          lh_math_vec3_get_y(&expected), lh_math_vec3_get_z(&expected));
}

lh_void
mat4_mul_applies_right_operand_first(lh_test_t *test)
{
    // Scale, then rotate a quarter turn about z, then move.
    lh_math_vec3_t vec3_7;

    lh_math_vec3_init(&vec3_7, 2, 2, 2);
    lh_math_mat4_t from_scale_13;

    lh_math_mat4_from_scale(vec3_7, &from_scale_13);
    const lh_math_mat4_t s = from_scale_13;
    lh_math_vec3_t vec3_8;

    lh_math_vec3_init(&vec3_8, 0, 0, 1);
    lh_math_quat_t axis_angle_12;

    lh_math_quat_from_axis_angle(vec3_8, k_pi / 2, &axis_angle_12);
    lh_math_mat4_t r;

    lh_math_mat4_from_quat(axis_angle_12, &r);
    lh_math_vec3_t vec3_9;

    lh_math_vec3_init(&vec3_9, 10, 0, 0);
    lh_math_mat4_t t;

    lh_math_mat4_from_translation(vec3_9, &t);
    lh_math_mat4_t mat4_mul_10;

    lh_math_mat4_mul(r, s, &mat4_mul_10);
    lh_math_mat4_t mat4_mul_11;

    lh_math_mat4_mul(t, mat4_mul_10, &mat4_mul_11);
    const lh_math_mat4_t trs = mat4_mul_11;
    // (1,0,0) -> (2,0,0) -> (0,2,0) -> (10,2,0)
    lh_math_vec3_t vec3_10;

    lh_math_vec3_init(&vec3_10, 1, 0, 0);
    lh_math_vec3_t transform_point_9;

    lh_math_mat4_transform_point(trs, vec3_10, &transform_point_9);
    mat4_expect_vec3_near(test, transform_point_9, 10, 2, 0);
}

lh_void
mat4_identity_is_neutral(lh_test_t *test)
{
    lh_math_vec3_t vec3_11;

    lh_math_vec3_init(&vec3_11, 1, 2, 3);
    lh_math_mat4_t m;

    lh_math_mat4_from_translation(vec3_11, &m);
    lh_math_mat4_t mat4_identity_7;

    lh_math_mat4_identity(&mat4_identity_7);
    lh_math_mat4_t mat4_mul_8;

    lh_math_mat4_mul(m, mat4_identity_7, &mat4_mul_8);
    lh_test_check(test, lh_math_mat4_near(mat4_mul_8, m, 0.0f));
    lh_math_mat4_t mat4_identity_5;

    lh_math_mat4_identity(&mat4_identity_5);
    lh_math_mat4_t mat4_mul_6;

    lh_math_mat4_mul(mat4_identity_5, m, &mat4_mul_6);
    lh_test_check(test, lh_math_mat4_near(mat4_mul_6, m, 0.0f));
}

lh_void
mat4_transpose(lh_test_t *test)
{
    lh_math_vec4_t vec4;

    lh_math_vec4_init(&vec4, 1, 2, 3, 4);
    lh_math_vec4_t vec4_12;

    lh_math_vec4_init(&vec4_12, 5, 6, 7, 8);
    lh_math_vec4_t vec4_13;

    lh_math_vec4_init(&vec4_13, 9, 10, 11, 12);
    lh_math_vec4_t vec4_14;

    lh_math_vec4_init(&vec4_14, 13, 14, 15, 16);
    lh_math_mat4_t m;

    lh_math_mat4_from_columns(vec4, vec4_12, vec4_13, vec4_14, &m);
    lh_math_mat4_t t;

    lh_math_mat4_transpose(m, &t);
    lh_math_vec4_t c0;

    lh_math_mat4_get_column(&t, 0U, &c0);
    lh_math_vec4_t c2;

    lh_math_mat4_get_column(&t, 2U, &c2);
    lh_math_vec4_t c3;

    lh_math_mat4_get_column(&t, 3U, &c3);
    lh_test_check_float_eq(test, lh_math_vec4_get_y(&c0), 5.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_x(&c3), 4.0f);
    lh_test_check_float_eq(test, lh_math_vec4_get_w(&c2), 15.0f);
    lh_math_mat4_t mat4_transpose;

    lh_math_mat4_transpose(t, &mat4_transpose);
    lh_test_check(test, lh_math_mat4_near(mat4_transpose, m, 0.0f));
}

lh_void
mat4_inverse_of_a_general_matrix(lh_test_t *test)
{
    // Full rank, no special structure, so every cofactor term matters.
    lh_math_vec4_t vec4_15;

    lh_math_vec4_init(&vec4_15, 2, 1, 0, 1);
    lh_math_vec4_t vec4_16;

    lh_math_vec4_init(&vec4_16, -1, 3, 2, 0);
    lh_math_vec4_t vec4_17;

    lh_math_vec4_init(&vec4_17, 0, 1, 4, -2);
    lh_math_vec4_t vec4_18;

    lh_math_vec4_init(&vec4_18, 1, 0, 1, 3);
    lh_math_mat4_t m;

    lh_math_mat4_from_columns(vec4_15, vec4_16, vec4_17, vec4_18, &m);
    lh_math_mat4_t inv;
    lh_test_require(test, lh_math_mat4_inverse(m, &inv));
    lh_math_mat4_t mat4_identity_3;

    lh_math_mat4_identity(&mat4_identity_3);
    lh_math_mat4_t mat4_mul_4;

    lh_math_mat4_mul(m, inv, &mat4_mul_4);
    lh_test_check(test, lh_math_mat4_near(mat4_mul_4, mat4_identity_3, k_eps));
    lh_math_mat4_t mat4_identity_2;

    lh_math_mat4_identity(&mat4_identity_2);
    lh_math_mat4_t mat4_mul;

    lh_math_mat4_mul(inv, m, &mat4_mul);
    lh_test_check(test, lh_math_mat4_near(mat4_mul, mat4_identity_2, k_eps));
}

lh_void
mat4_inverse_undoes_a_transform(lh_test_t *test)
{
    lh_math_vec3_t vec3_19;

    lh_math_vec3_init(&vec3_19, 5, -3, 2);
    lh_math_vec3_t vec3_20;

    lh_math_vec3_init(&vec3_20, 0, 1, 0);
    lh_math_quat_t axis_angle;

    lh_math_quat_from_axis_angle(vec3_20, 0.9f, &axis_angle);
    lh_math_mat4_t from_quat;

    lh_math_mat4_from_quat(axis_angle, &from_quat);
    lh_math_mat4_t from_translation;

    lh_math_mat4_from_translation(vec3_19, &from_translation);
    lh_math_mat4_t m;

    lh_math_mat4_mul(from_translation, from_quat, &m);
    lh_math_mat4_t inv;
    lh_test_require(test, lh_math_mat4_inverse(m, &inv));
    lh_math_vec3_t p;

    lh_math_vec3_init(&p, 1, 2, 3);
    lh_math_vec3_t transform_point;

    lh_math_mat4_transform_point(m, p, &transform_point);
    lh_math_vec3_t transform_point_1;

    lh_math_mat4_transform_point(inv, transform_point, &transform_point_1);
    mat4_expect_vec3_near(test, transform_point_1, 1, 2, 3);
}

lh_void
mat4_singular_matrix_has_no_inverse(lh_test_t *test)
{
    lh_math_vec3_t vec3_21;

    lh_math_vec3_init(&vec3_21, 1, 0, 1);
    lh_math_mat4_t from_scale;

    lh_math_mat4_from_scale(vec3_21, &from_scale);
    const lh_math_mat4_t flat = from_scale;
    lh_math_mat4_t out;

    lh_math_mat4_identity(&out);
    lh_test_check(test, !lh_math_mat4_inverse(flat, &out));
    lh_math_mat4_t mat4_identity;

    lh_math_mat4_identity(&mat4_identity);
    lh_test_check(test, lh_math_mat4_near(out, mat4_identity, 0.0f)); // untouched
}

lh_void
mat4_initializer_takes_one_column_per_argument(lh_test_t *test)
{
    const lh_math_mat4_t m =
        lh_math_mat4_initializer(lh_math_vec4_initializer(1.0f, 2.0f, 3.0f, 4.0f),
                                 lh_math_vec4_initializer(5.0f, 6.0f, 7.0f, 8.0f),
                                 lh_math_vec4_initializer(9.0f, 10.0f, 11.0f, 12.0f),
                                 lh_math_vec4_initializer(13.0f, 14.0f, 15.0f, 16.0f));
    const float *f = (const float *)&m;

    for (unsigned i = 0; i < 16; ++i)
    {
        lh_test_check_float_eq(test, f[i], (float)(i + 1));
    }
}

lh_void
math_mat4_bricks_set_column_vec3_writes_xyz_and_w(lh_test_t *test)
{
    lh_math_mat4_t m;

    lh_math_mat4_identity(&m);
    lh_math_vec3_t v;
    lh_math_vec3_init(&v, 1.0f, 2.0f, 3.0f);
    lh_math_mat4_set_column_vec3(&m, 2, v, 4.0f);
    lh_math_vec4_t c;

    lh_math_mat4_get_column(&m, 2u, &c);
    lh_test_check_real_eq(test, lh_math_vec4_get_x(&c), 1.0f);
    lh_test_check_real_eq(test, lh_math_vec4_get_y(&c), 2.0f);
    lh_test_check_real_eq(test, lh_math_vec4_get_z(&c), 3.0f);
    lh_test_check_real_eq(test, lh_math_vec4_get_w(&c), 4.0f);
}

lh_void
math_mat4_bricks_from_quat_matches_the_textbook_matrix(lh_test_t *test)
{
    const lh_float_t x = 0.1f, y = -0.7f, z = 0.3f, w = 0.62f;
    lh_math_quat_t q;

    lh_math_quat_init(&q, x, y, z, w);
    lh_math_mat4_t m;
    lh_math_mat4_from_quat(q, &m);
    const lh_float_t xx = x * x, yy = y * y, zz = z * z, xy = x * y, xz = x * z, yz = y * z;
    const lh_float_t wx = w * x, wy = w * y, wz = w * z;
    const lh_float_t want[3][3] = {{1.0f - 2.0f * (yy + zz), 2.0f * (xy + wz), 2.0f * (xz - wy)},
                                   {2.0f * (xy - wz), 1.0f - 2.0f * (xx + zz), 2.0f * (yz + wx)},
                                   {2.0f * (xz + wy), 2.0f * (yz - wx), 1.0f - 2.0f * (xx + yy)}};
    for (unsigned i = 0; i < 3; ++i)
    {
        lh_math_vec4_t c;

        lh_math_mat4_get_column(&m, i, &c);
#if defined(FLT_EVAL_METHOD) && FLT_EVAL_METHOD != 0
        /* On x87/68881 the reference expression can be evaluated in extended
           precision, while the core stores each intermediate as float. Check
           accuracy, not bit identity: a few ULP is expected on such targets. */
        lh_test_check_near(test, lh_math_vec4_get_x(&c), want[i][0],
                           1e-5f * (1.0f + fabs(want[i][0])));
        lh_test_check_near(test, lh_math_vec4_get_y(&c), want[i][1],
                           1e-5f * (1.0f + fabs(want[i][1])));
        lh_test_check_near(test, lh_math_vec4_get_z(&c), want[i][2],
                           1e-5f * (1.0f + fabs(want[i][2])));
#else
        lh_test_check_near(test, lh_math_vec4_get_x(&c), want[i][0],
                           1e-5f * (1.0f + fabs(want[i][0])));
        lh_test_check_near(test, lh_math_vec4_get_y(&c), want[i][1],
                           1e-5f * (1.0f + fabs(want[i][1])));
        lh_test_check_near(test, lh_math_vec4_get_z(&c), want[i][2],
                           1e-5f * (1.0f + fabs(want[i][2])));
#endif
        lh_test_check_real_eq(test, lh_math_vec4_get_w(&c), 0.0f);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(mat4, layout_is_sixteen_floats_column_major),
    lh_test_entry_of(mat4, translation_moves_points_not_directions),
    lh_test_entry_of(mat4, scale),
    lh_test_entry_of(mat4, from_quat_matches_quat_rotate),
    lh_test_entry_of(mat4, mul_applies_right_operand_first),
    lh_test_entry_of(mat4, identity_is_neutral),
    lh_test_entry_of(mat4, transpose),
    lh_test_entry_of(mat4, inverse_of_a_general_matrix),
    lh_test_entry_of(mat4, inverse_undoes_a_transform),
    lh_test_entry_of(mat4, singular_matrix_has_no_inverse),
    lh_test_entry_of(mat4_initializer, takes_one_column_per_argument),
    lh_test_entry_of(math_mat4_bricks, set_column_vec3_writes_xyz_and_w),
    lh_test_entry_of(math_mat4_bricks, from_quat_matches_the_textbook_matrix),
};

const lh_test_list_t lh_core_math_mat4_tests = lh_test_list_initializer(entries);
