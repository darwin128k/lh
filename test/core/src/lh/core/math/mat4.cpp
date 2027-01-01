#include <lh/test/cpp.h>

#include <lh/core/math/mat4.h>
#include <lh/core/util/addr.h>
#include <lh/test/out.h>
#include <lh/core/math/mat4/initializer.h>
#include <lh/core/math/vec4/initializer.h>

#include <cfloat>
#include <cmath>
#include <cstddef>
#include <float.h>

namespace
{

const lh_float_t k_pi = 3.14159265f;
const lh_float_t k_eps = 1e-5f;

void
expect_vec3_near(lh_math_vec3_t v, lh_float_t x, lh_float_t y, lh_float_t z)
{
    EXPECT_NEAR(lh_math_vec3_get_x(&v), x, k_eps);
    EXPECT_NEAR(lh_math_vec3_get_y(&v), y, k_eps);
    EXPECT_NEAR(lh_math_vec3_get_z(&v), z, k_eps);
}

TEST(mat4, layout_is_sixteen_floats_column_major)
{
    EXPECT_EQ(sizeof(lh_math_mat4_t), 16 * sizeof(float));
    const lh_math_mat4_t m = lh::test::out(lh_math_mat4_from_translation,
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec3_t _v;
                                                  lh_math_vec3_init(lh_addr_of(_v), 7, 8, 9);
                                                  return _v;
                                              })());
    // OpenGL's layout: the translation sits in elements 12, 13, 14.
    const float *f = reinterpret_cast<const float *>(&m);
    EXPECT_FLOAT_EQ(f[12], 7.0f);
    EXPECT_FLOAT_EQ(f[13], 8.0f);
    EXPECT_FLOAT_EQ(f[14], 9.0f);
    EXPECT_FLOAT_EQ(f[15], 1.0f);
}

TEST(mat4, translation_moves_points_not_directions)
{
    const lh_math_mat4_t t = lh::test::out(lh_math_mat4_from_translation,
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec3_t _v;
                                                  lh_math_vec3_init(lh_addr_of(_v), 1, 2, 3);
                                                  return _v;
                                              })());
    expect_vec3_near(lh::test::out(lh_math_mat4_transform_point, t,
                                  (
                                      [&]()
                                      {
                                          lh_math_vec3_t _v;
                                          lh_math_vec3_init(lh_addr_of(_v), 10, 20, 30);
                                          return _v;
                                      })()),
                     11, 22, 33);
    expect_vec3_near(lh::test::out(lh_math_mat4_transform_dir, t,
                                  (
                                      [&]()
                                      {
                                          lh_math_vec3_t _v;
                                          lh_math_vec3_init(lh_addr_of(_v), 10, 20, 30);
                                          return _v;
                                      })()),
                     10, 20, 30);
}

TEST(mat4, scale)
{
    const lh_math_mat4_t s =
        lh::test::out(lh_math_mat4_from_scale, (
                                                  [&]()
                                                  {
                                                      lh_math_vec3_t _v;
                                                      lh_math_vec3_init(lh_addr_of(_v), 2, 3, -1);
                                                      return _v;
                                                  })());
    expect_vec3_near(lh::test::out(lh_math_mat4_transform_point, s,
                                  (
                                      [&]()
                                      {
                                          lh_math_vec3_t _v;
                                          lh_math_vec3_init(lh_addr_of(_v), 1, 1, 1);
                                          return _v;
                                      })()),
                     2, 3, -1);
}

TEST(mat4, from_quat_matches_quat_rotate)
{
    const lh_math_quat_t q = lh::test::out(
        lh_math_quat_from_axis_angle,
        lh::test::out(lh_math_vec3_normalize, (
                                                 [&]()
                                                 {
                                                     lh_math_vec3_t _v;
                                                     lh_math_vec3_init(lh_addr_of(_v), -1, 2, 0.5f);
                                                     return _v;
                                                 })()),
        1.3f);
    const lh_math_mat4_t m = lh::test::out(lh_math_mat4_from_quat, q);
    lh_math_vec3_t v;

    lh_math_vec3_init(lh_addr_of(v), 0.4f, -2, 5);
    const lh_math_vec3_t expected = lh::test::out(lh_math_quat_rotate, q, v);
    expect_vec3_near(lh::test::out(lh_math_mat4_transform_dir, m, v), lh_math_vec3_get_x(&expected),
                     lh_math_vec3_get_y(&expected), lh_math_vec3_get_z(&expected));
}

TEST(mat4, mul_applies_right_operand_first)
{
    // Scale, then rotate a quarter turn about z, then move.
    const lh_math_mat4_t s =
        lh::test::out(lh_math_mat4_from_scale, (
                                                  [&]()
                                                  {
                                                      lh_math_vec3_t _v;
                                                      lh_math_vec3_init(lh_addr_of(_v), 2, 2, 2);
                                                      return _v;
                                                  })());
    const lh_math_mat4_t r = lh::test::out(
        lh_math_mat4_from_quat, lh::test::out(lh_math_quat_from_axis_angle,
                                             (
                                                 [&]()
                                                 {
                                                     lh_math_vec3_t _v;
                                                     lh_math_vec3_init(lh_addr_of(_v), 0, 0, 1);
                                                     return _v;
                                                 })(),
                                             k_pi / 2));
    const lh_math_mat4_t t = lh::test::out(lh_math_mat4_from_translation,
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec3_t _v;
                                                  lh_math_vec3_init(lh_addr_of(_v), 10, 0, 0);
                                                  return _v;
                                              })());
    const lh_math_mat4_t trs =
        lh::test::out(lh_math_mat4_mul, t, lh::test::out(lh_math_mat4_mul, r, s));
    // (1,0,0) -> (2,0,0) -> (0,2,0) -> (10,2,0)
    expect_vec3_near(lh::test::out(lh_math_mat4_transform_point, trs,
                                  (
                                      [&]()
                                      {
                                          lh_math_vec3_t _v;
                                          lh_math_vec3_init(lh_addr_of(_v), 1, 0, 0);
                                          return _v;
                                      })()),
                     10, 2, 0);
}

TEST(mat4, identity_is_neutral)
{
    const lh_math_mat4_t m = lh::test::out(lh_math_mat4_from_translation,
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec3_t _v;
                                                  lh_math_vec3_init(lh_addr_of(_v), 1, 2, 3);
                                                  return _v;
                                              })());
    EXPECT_TRUE(lh_math_mat4_near(
        lh::test::out(lh_math_mat4_mul, m, lh::test::out(lh_math_mat4_identity)), m, 0.0f));
    EXPECT_TRUE(lh_math_mat4_near(
        lh::test::out(lh_math_mat4_mul, lh::test::out(lh_math_mat4_identity), m), m, 0.0f));
}

TEST(mat4, transpose)
{
    const lh_math_mat4_t m = lh::test::out(lh_math_mat4_from_columns,
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), 1, 2, 3, 4);
                                                  return _v;
                                              })(),
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), 5, 6, 7, 8);
                                                  return _v;
                                              })(),
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), 9, 10, 11, 12);
                                                  return _v;
                                              })(),
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), 13, 14, 15, 16);
                                                  return _v;
                                              })());
    const lh_math_mat4_t t = lh::test::out(lh_math_mat4_transpose, m);
    const lh_math_vec4_t c0 = lh::test::out(lh_math_mat4_get_column, &t, 0U);
    const lh_math_vec4_t c2 = lh::test::out(lh_math_mat4_get_column, &t, 2U);
    const lh_math_vec4_t c3 = lh::test::out(lh_math_mat4_get_column, &t, 3U);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_y(&c0), 5.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&c3), 4.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&c2), 15.0f);
    EXPECT_TRUE(lh_math_mat4_near(lh::test::out(lh_math_mat4_transpose, t), m, 0.0f));
}

TEST(mat4, inverse_of_a_general_matrix)
{
    // Full rank, no special structure, so every cofactor term matters.
    const lh_math_mat4_t m = lh::test::out(lh_math_mat4_from_columns,
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), 2, 1, 0, 1);
                                                  return _v;
                                              })(),
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), -1, 3, 2, 0);
                                                  return _v;
                                              })(),
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), 0, 1, 4, -2);
                                                  return _v;
                                              })(),
                                          (
                                              [&]()
                                              {
                                                  lh_math_vec4_t _v;
                                                  lh_math_vec4_init(lh_addr_of(_v), 1, 0, 1, 3);
                                                  return _v;
                                              })());
    lh_math_mat4_t inv;
    ASSERT_TRUE(lh_math_mat4_inverse(m, &inv));
    EXPECT_TRUE(lh_math_mat4_near(lh::test::out(lh_math_mat4_mul, m, inv),
                                  lh::test::out(lh_math_mat4_identity), k_eps));
    EXPECT_TRUE(lh_math_mat4_near(lh::test::out(lh_math_mat4_mul, inv, m),
                                  lh::test::out(lh_math_mat4_identity), k_eps));
}

TEST(mat4, inverse_undoes_a_transform)
{
    const lh_math_mat4_t m = lh::test::out(
        lh_math_mat4_mul,
        lh::test::out(lh_math_mat4_from_translation, (
                                                        [&]()
                                                        {
                                                            lh_math_vec3_t _v;
                                                            lh_math_vec3_init(lh_addr_of(_v), 5, -3,
                                                                              2);
                                                            return _v;
                                                        })()),
        lh::test::out(lh_math_mat4_from_quat, lh::test::out(lh_math_quat_from_axis_angle,
                                                          (
                                                              [&]()
                                                              {
                                                                  lh_math_vec3_t _v;
                                                                  lh_math_vec3_init(lh_addr_of(_v),
                                                                                    0, 1, 0);
                                                                  return _v;
                                                              })(),
                                                          0.9f)));
    lh_math_mat4_t inv;
    ASSERT_TRUE(lh_math_mat4_inverse(m, &inv));
    lh_math_vec3_t p;

    lh_math_vec3_init(lh_addr_of(p), 1, 2, 3);
    expect_vec3_near(lh::test::out(lh_math_mat4_transform_point, inv,
                                  lh::test::out(lh_math_mat4_transform_point, m, p)),
                     1, 2, 3);
}

TEST(mat4, singular_matrix_has_no_inverse)
{
    const lh_math_mat4_t flat =
        lh::test::out(lh_math_mat4_from_scale, (
                                                  [&]()
                                                  {
                                                      lh_math_vec3_t _v;
                                                      lh_math_vec3_init(lh_addr_of(_v), 1, 0, 1);
                                                      return _v;
                                                  })());
    lh_math_mat4_t out = lh::test::out(lh_math_mat4_identity);
    EXPECT_FALSE(lh_math_mat4_inverse(flat, &out));
    EXPECT_TRUE(lh_math_mat4_near(out, lh::test::out(lh_math_mat4_identity), 0.0f)); // untouched
}

TEST(mat4_initializer, takes_one_column_per_argument)
{
    const lh_math_mat4_t m =
        lh_math_mat4_initializer(lh_math_vec4_initializer(1.0f, 2.0f, 3.0f, 4.0f),
                                 lh_math_vec4_initializer(5.0f, 6.0f, 7.0f, 8.0f),
                                 lh_math_vec4_initializer(9.0f, 10.0f, 11.0f, 12.0f),
                                 lh_math_vec4_initializer(13.0f, 14.0f, 15.0f, 16.0f));
    const float *f = reinterpret_cast<const float *>(&m);

    for (unsigned i = 0; i < 16; ++i)
    {
        EXPECT_FLOAT_EQ(f[i], static_cast<float>(i + 1));
    }
}

} // namespace

TEST(math_mat4_bricks, set_column_vec3_writes_xyz_and_w)
{
    lh_math_mat4_t m;

    lh_math_mat4_identity(&m);
    lh_math_vec3_t v;
    lh_math_vec3_init(&v, 1.0f, 2.0f, 3.0f);
    lh_math_mat4_set_column_vec3(&m, 2, v, 4.0f);
    const lh_math_vec4_t c = lh::test::out(lh_math_mat4_get_column, &m, 2u);
    EXPECT_EQ(lh_math_vec4_get_x(&c), 1.0f);
    EXPECT_EQ(lh_math_vec4_get_y(&c), 2.0f);
    EXPECT_EQ(lh_math_vec4_get_z(&c), 3.0f);
    EXPECT_EQ(lh_math_vec4_get_w(&c), 4.0f);
}

TEST(math_mat4_bricks, from_quat_matches_the_textbook_matrix)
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
        const lh_math_vec4_t c = lh::test::out(lh_math_mat4_get_column, &m, i);
#if defined(FLT_EVAL_METHOD) && FLT_EVAL_METHOD != 0
        /* On x87/68881 the reference expression can be evaluated in extended
           precision, while the core stores each intermediate as float. Check
           accuracy, not bit identity: a few ULP is expected on such targets. */
        EXPECT_NEAR(lh_math_vec4_get_x(&c), want[i][0], 1e-5f * (1.0f + std::fabs(want[i][0])));
        EXPECT_NEAR(lh_math_vec4_get_y(&c), want[i][1], 1e-5f * (1.0f + std::fabs(want[i][1])));
        EXPECT_NEAR(lh_math_vec4_get_z(&c), want[i][2], 1e-5f * (1.0f + std::fabs(want[i][2])));
#else
        EXPECT_NEAR(lh_math_vec4_get_x(&c), want[i][0], 1e-5f * (1.0f + std::fabs(want[i][0])));
        EXPECT_NEAR(lh_math_vec4_get_y(&c), want[i][1], 1e-5f * (1.0f + std::fabs(want[i][1])));
        EXPECT_NEAR(lh_math_vec4_get_z(&c), want[i][2], 1e-5f * (1.0f + std::fabs(want[i][2])));
#endif
        EXPECT_EQ(lh_math_vec4_get_w(&c), 0.0f);
    }
}
