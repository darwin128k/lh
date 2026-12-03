#include <gtest/gtest.h>

#include <lh/core/math/vec4.h>
#include <lh/core/util/addr.h>
#include <lh/test/out.h>
#include <lh/core/math/vec4/initializer.h>

#include <cstddef>

namespace
{

TEST(vec4, is_a_vec3_and_a_w)
{
    lh_math_vec4_t v;
    lh_math_vec4_init(lh_addr_of(v), 1.0f, 2.0f, 3.0f, 4.0f);

    const lh_math_vec3_t *xyz = lh_math_vec4_get_xyz(lh_addr_of(v));
    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(xyz), 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_y(xyz), 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_z(xyz), 3.0f);

    lh_math_vec3_set_z(lh_math_vec4_get_xyz_mut(lh_addr_of(v)), 9.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(lh_addr_of(v)), 9.0f);

    lh_math_vec3_t other;
    lh_math_vec3_init(lh_addr_of(other), -1.0f, -2.0f, -3.0f);
    lh_math_vec4_set_xyz(lh_addr_of(v), other);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(lh_addr_of(v)), -1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(lh_addr_of(v)), -3.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(lh_addr_of(v)), 4.0f);

    const float *f = reinterpret_cast<const float *>(&v);
    EXPECT_EQ(sizeof(lh_math_vec4_t), 4 * sizeof(float));
    EXPECT_FLOAT_EQ(f[0], -1.0f);
    EXPECT_FLOAT_EQ(f[3], 4.0f);
}

TEST(vec4, layout_is_four_consecutive_floats)
{
    EXPECT_EQ(sizeof(lh_math_vec4_t), 4 * sizeof(float));
    EXPECT_EQ(offsetof(lh_math_vec4_t, w), 3 * sizeof(float));
}

TEST(vec4, arithmetic)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f, 4.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(lh_addr_of(b), 0.5f, -1.0f, 2.0f, 0.0f);
    lh_math_vec4_t r = lh_test::out(lh_math_vec4_add, a, b);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&r), 1.5f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_y(&r), 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(&r), 5.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&r), 4.0f);
    r = lh_test::out(lh_math_vec4_sub, a, b);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&r), 4.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_y(&r), 3.0f);
    r = lh_test::out(lh_math_vec4_scale, a, 0.5f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&r), 0.5f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&r), 2.0f);
    r = lh_test::out(lh_math_vec4_neg, a);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(&r), -3.0f);
}

TEST(vec4, dot_length_normalize)
{
    lh_math_vec4_t v;

    lh_math_vec4_init(lh_addr_of(v), 1.0f, 1.0f, 1.0f, 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_dot(v, ([&]() { lh_math_vec4_t _v; lh_math_vec4_init(lh_addr_of(_v), 1.0f, 2.0f, 3.0f, 4.0f); return _v; })()), 10.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_length_sq(v), 4.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_length(v), 2.0f);
    const lh_math_vec4_t n = lh_test::out(lh_math_vec4_normalize, v);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&n), 0.5f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&n), 0.5f);
    const lh_math_vec4_t zero = lh_test::out(lh_math_vec4_normalize, ([&]() { lh_math_vec4_t _v; lh_math_vec4_init(lh_addr_of(_v), 0, 0, 0, 0); return _v; })());
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&zero), 0.0f);
}

TEST(vec4, madd_adds_b_scaled_by_s)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f, 4.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(lh_addr_of(b), 0.5f, -1.0f, 2.0f, 0.0f);
    lh_math_vec4_t r = lh_test::out(lh_math_vec4_madd, a, b, 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&r), 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_y(&r), 0.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(&r), 7.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&r), 4.0f);
    // s = 0 leaves a as it is.
    r = lh_test::out(lh_math_vec4_madd, a, b, 0.0f);
    EXPECT_TRUE(lh_math_vec4_near(r, a, 0.0f));
}

TEST(vec4, madd_may_write_over_its_own_input)
{
    lh_math_vec4_t acc;

    lh_math_vec4_init(lh_addr_of(acc), 1.0f, 1.0f, 1.0f, 1.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(lh_addr_of(b), 1.0f, 2.0f, 3.0f, 4.0f);
    // a is copied from acc before acc is written.
    lh_math_vec4_madd(acc, b, 0.5f, lh_addr_of(acc));
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&acc), 1.5f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_y(&acc), 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(&acc), 2.5f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&acc), 3.0f);
}

TEST(vec4, lerp_and_near)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(lh_addr_of(a), 0.0f, 0.0f, 0.0f, 1.0f);
    lh_math_vec4_t b;

    lh_math_vec4_init(lh_addr_of(b), 4.0f, 8.0f, -4.0f, 1.0f);
    const lh_math_vec4_t m = lh_test::out(lh_math_vec4_lerp, a, b, 0.5f);
    EXPECT_TRUE(lh_math_vec4_near(m, ([&]() { lh_math_vec4_t _v; lh_math_vec4_init(lh_addr_of(_v), 2.0f, 4.0f, -2.0f, 1.0f); return _v; })(), 0.0f));
    EXPECT_FALSE(lh_math_vec4_near(m, ([&]() { lh_math_vec4_t _v; lh_math_vec4_init(lh_addr_of(_v), 2.0f, 4.0f, -2.0f, 1.1f); return _v; })(), 0.01f));
}

/* -- conversions ----------------------------------------------------------- */

TEST(vec4, vec3_to_vec4_sets_w)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f);
    lh_math_vec4_t r = lh_test::out(lh_math_vec3_to_vec4, a, 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&r), 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_y(&r), 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(&r), 3.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&r), 1.0f);
    // w = 0 is the direction form used by mat4_transform_dir.
    r = lh_test::out(lh_math_vec3_to_vec4, a, 0.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&r), 0.0f);
}

TEST(vec4, vec4_to_vec3_drops_w)
{
    lh_math_vec4_t a;

    lh_math_vec4_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f, 99.0f);
    const lh_math_vec3_t b = lh_test::out(lh_math_vec4_to_vec3, a);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(&b), 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_y(&b), 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_z(&b), 3.0f);
}

TEST(vec4, vec3_round_trip_keeps_xyz)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 1.5f, -2.25f, 3.125f);
    const lh_math_vec3_t b = lh_test::out(lh_math_vec4_to_vec3, lh_test::out(lh_math_vec3_to_vec4, a, 7.0f));
    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(&b), lh_math_vec3_get_x(&a));
    EXPECT_FLOAT_EQ(lh_math_vec3_get_y(&b), lh_math_vec3_get_y(&a));
    EXPECT_FLOAT_EQ(lh_math_vec3_get_z(&b), lh_math_vec3_get_z(&a));
}

TEST(vec4, view_of_reads_the_components_in_order)
{
    lh_math_vec4_t v;

    lh_math_vec4_init(lh_addr_of(v), 3.0f, -5.0f, 7.0f, 11.0f);
    const lh_math_view_t view = lh_test::out(lh_math_vec4_view_of, lh_addr_of(v));

    EXPECT_EQ(lh_math_view_get_size(lh_addr_of(view)), 4U);
    EXPECT_EQ(lh_math_view_get_at(lh_addr_of(view), 0U), lh_math_vec4_get_x(lh_addr_of(v)));
    EXPECT_EQ(lh_math_view_get_at(lh_addr_of(view), 1U), lh_math_vec4_get_y(lh_addr_of(v)));
    EXPECT_EQ(lh_math_view_get_at(lh_addr_of(view), 2U), lh_math_vec4_get_z(lh_addr_of(v)));
    EXPECT_EQ(lh_math_view_get_at(lh_addr_of(view), 3U), lh_math_vec4_get_w(lh_addr_of(v)));
}

TEST(math_vec4_initializer, fills_components_in_order)
{
    const lh_math_vec4_t value = lh_math_vec4_initializer(1.0f, 2.0f, 3.0f, 4.0f);

    EXPECT_FLOAT_EQ(lh_math_vec4_get_x(&value), 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_y(&value), 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_z(&value), 3.0f);
    EXPECT_FLOAT_EQ(lh_math_vec4_get_w(&value), 4.0f);
}

} // namespace
