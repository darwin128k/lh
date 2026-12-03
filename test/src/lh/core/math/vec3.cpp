#include <gtest/gtest.h>

#include <limits>

#include <lh/core/math/vec3.h>
#include <lh/core/util/addr.h>
#include <lh/test/out.h>
#include <lh/core/math/vec3/initializer.h>

#include <cstddef>

namespace
{

const lh_float_t k_eps = 1e-6f;

void
expect_vec3(lh_math_vec3_t v, lh_float_t x, lh_float_t y, lh_float_t z)
{
    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(&v), x);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_y(&v), y);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_z(&v), z);
}

TEST(vec3, layout_is_three_consecutive_floats)
{
    // Same layout as float[3] (GoldSrc's vec3_t), so game data can be read in place.
    EXPECT_EQ(sizeof(lh_math_vec3_t), 3 * sizeof(float));
    EXPECT_EQ(offsetof(lh_math_vec3_t, xy), 0 * sizeof(float));
    EXPECT_EQ(offsetof(lh_math_vec3_t, z), 2 * sizeof(float));

    lh_math_vec3_t v;
    lh_math_vec3_init(lh_addr_of(v), 1.0f, 2.0f, 3.0f);
    const float *f = reinterpret_cast<const float *>(&v);
    EXPECT_FLOAT_EQ(f[0], 1.0f);
    EXPECT_FLOAT_EQ(f[1], 2.0f);
    EXPECT_FLOAT_EQ(f[2], 3.0f);
}

TEST(vec3, is_a_vec2_and_a_z)
{
    lh_math_vec3_t v;
    lh_math_vec3_init(lh_addr_of(v), 1.0f, 2.0f, 3.0f);

    const lh_math_vec2_t *xy = lh_math_vec3_get_xy(lh_addr_of(v));
    EXPECT_FLOAT_EQ(lh_math_vec2_get_x(xy), 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec2_get_y(xy), 2.0f);

    lh_math_vec2_set_x(lh_math_vec3_get_xy_mut(lh_addr_of(v)), 5.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(lh_addr_of(v)), 5.0f);

    lh_math_vec2_t other;
    lh_math_vec2_init(lh_addr_of(other), -1.0f, -2.0f);
    lh_math_vec3_set_xy(lh_addr_of(v), other);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(lh_addr_of(v)), -1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_y(lh_addr_of(v)), -2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_z(lh_addr_of(v)), 3.0f);
}

TEST(vec3, make_add_sub_scale_neg)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(lh_addr_of(b), 4.0f, -5.0f, 0.5f);
    expect_vec3(a, 1.0f, 2.0f, 3.0f);
    expect_vec3(lh_test::out(lh_math_vec3_add, a, b), 5.0f, -3.0f, 3.5f);
    expect_vec3(lh_test::out(lh_math_vec3_sub, a, b), -3.0f, 7.0f, 2.5f);
    expect_vec3(lh_test::out(lh_math_vec3_scale, a, 2.0f), 2.0f, 4.0f, 6.0f);
    expect_vec3(lh_test::out(lh_math_vec3_neg, a), -1.0f, -2.0f, -3.0f);
}

TEST(vec3, dot)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(lh_addr_of(b), 4.0f, -5.0f, 6.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_dot(a, b), 4.0f - 10.0f + 18.0f);
    // Perpendicular axes.
    EXPECT_FLOAT_EQ(lh_math_vec3_dot(([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 1, 0, 0); return _v; })(), ([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 0, 1, 0); return _v; })()), 0.0f);
}

TEST(vec3, length)
{
    lh_math_vec3_t v;

    lh_math_vec3_init(lh_addr_of(v), 2.0f, 3.0f, 6.0f); // 4 + 9 + 36 = 49
    EXPECT_FLOAT_EQ(lh_math_vec3_length_sq(v), 49.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_length(v), 7.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_length(([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 0, 0, 0); return _v; })()), 0.0f);
}

TEST(vec3, normalize)
{
    const lh_math_vec3_t n = lh_test::out(lh_math_vec3_normalize, ([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 2.0f, 3.0f, 6.0f); return _v; })());
    expect_vec3(n, 2.0f / 7.0f, 3.0f / 7.0f, 6.0f / 7.0f);
    EXPECT_NEAR(lh_math_vec3_length(n), 1.0f, k_eps);
}

TEST(vec3, normalize_zero_stays_zero)
{
    expect_vec3(lh_test::out(lh_math_vec3_normalize, ([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 0, 0, 0); return _v; })()), 0.0f, 0.0f, 0.0f);
}

TEST(vec3, cross_of_axes_is_the_third_axis)
{
    lh_math_vec3_t x;

    lh_math_vec3_init(lh_addr_of(x), 1, 0, 0);
    lh_math_vec3_t y;

    lh_math_vec3_init(lh_addr_of(y), 0, 1, 0);
    lh_math_vec3_t z;

    lh_math_vec3_init(lh_addr_of(z), 0, 0, 1);
    expect_vec3(lh_test::out(lh_math_vec3_cross, x, y), 0, 0, 1);
    expect_vec3(lh_test::out(lh_math_vec3_cross, y, z), 1, 0, 0);
    expect_vec3(lh_test::out(lh_math_vec3_cross, z, x), 0, 1, 0);
    expect_vec3(lh_test::out(lh_math_vec3_cross, y, x), 0, 0, -1); // anticommutative
}

TEST(vec3, cross_is_perpendicular_to_both)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 1.5f, -2.0f, 0.25f);
    lh_math_vec3_t b;

    lh_math_vec3_init(lh_addr_of(b), -3.0f, 0.5f, 4.0f);
    const lh_math_vec3_t c = lh_test::out(lh_math_vec3_cross, a, b);
    EXPECT_NEAR(lh_math_vec3_dot(c, a), 0.0f, 1e-5f);
    EXPECT_NEAR(lh_math_vec3_dot(c, b), 0.0f, 1e-5f);
    // Parallel vectors have no perpendicular: zero.
    expect_vec3(lh_test::out(lh_math_vec3_cross, a, lh_test::out(lh_math_vec3_scale, a, 3.0f)), 0, 0, 0);
}

TEST(vec3, madd_adds_b_scaled_by_s)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(lh_addr_of(b), 4.0f, -5.0f, 0.5f);
    expect_vec3(lh_test::out(lh_math_vec3_madd, a, b, 2.0f), 9.0f, -8.0f, 4.0f);
    // s = 0 leaves a as it is.
    expect_vec3(lh_test::out(lh_math_vec3_madd, a, b, 0.0f), 1.0f, 2.0f, 3.0f);
}

TEST(vec3, madd_may_write_over_its_own_input)
{
    lh_math_vec3_t acc;

    lh_math_vec3_init(lh_addr_of(acc), 1.0f, 1.0f, 1.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(lh_addr_of(b), 2.0f, 4.0f, -2.0f);
    // a is copied from acc before acc is written.
    lh_math_vec3_madd(acc, b, 0.5f, lh_addr_of(acc));
    expect_vec3(acc, 2.0f, 3.0f, 0.0f);
}

TEST(vec3, lerp)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 0.0f, 10.0f, -4.0f);
    lh_math_vec3_t b;

    lh_math_vec3_init(lh_addr_of(b), 10.0f, 20.0f, 4.0f);
    expect_vec3(lh_test::out(lh_math_vec3_lerp, a, b, 0.0f), 0.0f, 10.0f, -4.0f);
    expect_vec3(lh_test::out(lh_math_vec3_lerp, a, b, 1.0f), 10.0f, 20.0f, 4.0f);
    expect_vec3(lh_test::out(lh_math_vec3_lerp, a, b, 0.5f), 5.0f, 15.0f, 0.0f);
    expect_vec3(lh_test::out(lh_math_vec3_lerp, a, b, 2.0f), 20.0f, 30.0f, 12.0f); // not clamped
}

TEST(vec3, near)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 1.0f, 2.0f, 3.0f);
    EXPECT_TRUE(lh_math_vec3_near(a, ([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 1.0f, 2.0f, 3.0f); return _v; })(), 0.0f));
    EXPECT_TRUE(lh_math_vec3_near(a, ([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 1.0005f, 1.9995f, 3.0f); return _v; })(), 0.001f));
    EXPECT_FALSE(lh_math_vec3_near(a, ([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 1.0f, 2.0f, 3.01f); return _v; })(), 0.001f));
    EXPECT_FALSE(lh_math_vec3_near(a, ([&]() { lh_math_vec3_t _v; lh_math_vec3_init(lh_addr_of(_v), 0.99f, 2.0f, 3.0f); return _v; })(), 0.001f));
}

/* -- conversions ----------------------------------------------------------- */

TEST(vec3, vec2_to_vec3_adds_z)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(lh_addr_of(a), 3.5f, -7.25f);
    expect_vec3(lh_test::out(lh_math_vec2_to_vec3, a, 42.0f), 3.5f, -7.25f, 42.0f);
    expect_vec3(lh_test::out(lh_math_vec2_to_vec3, a, -1.0f), 3.5f, -7.25f, -1.0f);
}

TEST(vec3, vec2_to_vec3_z0_is_the_plane_of_a_2d_entity)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(lh_addr_of(a), 3.5f, -7.25f);
    expect_vec3(lh_test::out(lh_math_vec2_to_vec3_z0, a), 3.5f, -7.25f, 0.0f);
    // Equal to the explicit form it replaces.
    expect_vec3(lh_test::out(lh_math_vec2_to_vec3_z0, a),
                lh_math_vec2_get_x(lh_addr_of(a)), lh_math_vec2_get_y(lh_addr_of(a)), 0.0f);
}

TEST(vec3, vec3_to_vec2_drops_z)
{
    lh_math_vec3_t a;

    lh_math_vec3_init(lh_addr_of(a), 3.5f, -7.25f, 99.0f);
    const lh_math_vec2_t b = lh_test::out(lh_math_vec3_to_vec2, a);
    EXPECT_FLOAT_EQ(lh_math_vec2_get_x(&b), 3.5f);
    EXPECT_FLOAT_EQ(lh_math_vec2_get_y(&b), -7.25f);
}

TEST(vec3, vec2_round_trip_through_vec3_keeps_xy)
{
    lh_math_vec2_t a;

    lh_math_vec2_init(lh_addr_of(a), 3.5f, -7.25f);
    const lh_math_vec2_t b = lh_test::out(lh_math_vec3_to_vec2, lh_test::out(lh_math_vec2_to_vec3_z0, a));
    EXPECT_FLOAT_EQ(lh_math_vec2_get_x(&b), lh_math_vec2_get_x(&a));
    EXPECT_FLOAT_EQ(lh_math_vec2_get_y(&b), lh_math_vec2_get_y(&a));
}

TEST(vec3, view_of_reads_the_components_in_order)
{
    lh_math_vec3_t v;

    lh_math_vec3_init(lh_addr_of(v), 3.0f, -5.0f, 7.0f);
    const lh_math_view_t view = lh_test::out(lh_math_vec3_view_of, lh_addr_of(v));

    EXPECT_EQ(lh_math_view_get_size(lh_addr_of(view)), 3U);
    EXPECT_EQ(lh_math_view_get_at(lh_addr_of(view), 0U), lh_math_vec3_get_x(lh_addr_of(v)));
    EXPECT_EQ(lh_math_view_get_at(lh_addr_of(view), 1U), lh_math_vec3_get_y(lh_addr_of(v)));
    EXPECT_EQ(lh_math_view_get_at(lh_addr_of(view), 2U), lh_math_vec3_get_z(lh_addr_of(v)));
}

TEST(math_vec3_initializer, fills_components_in_order)
{
    const lh_math_vec3_t value = lh_math_vec3_initializer(1.0f, 2.0f, 3.0f);

    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(&value), 1.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_y(&value), 2.0f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_z(&value), 3.0f);
}

TEST(math_vec3_is_finite, any_nan_or_infinity_makes_it_false)
{
    EXPECT_TRUE(lh_math_vec3_is_finite(lh_math_vec3_initializer(1.0f, -2.0f, 0.0f)));
    const float bad[] = {std::numeric_limits<float>::quiet_NaN(),
                         std::numeric_limits<float>::infinity(),
                         -std::numeric_limits<float>::infinity()};
    for (float b : bad)
    {
        EXPECT_FALSE(lh_math_vec3_is_finite(lh_math_vec3_initializer(b, 0.0f, 0.0f)));
        EXPECT_FALSE(lh_math_vec3_is_finite(lh_math_vec3_initializer(0.0f, b, 0.0f)));
        EXPECT_FALSE(lh_math_vec3_is_finite(lh_math_vec3_initializer(0.0f, 0.0f, b)));
    }
}

TEST(math_vec3_try_normalize, refuses_short_and_non_finite)
{
    lh_math_vec3_t out = lh_math_vec3_initializer(7.0f, 7.0f, 7.0f);
    EXPECT_FALSE(lh_math_vec3_try_normalize(lh_math_vec3_initializer(0.0f, 0.0f, 0.0f), 1e-6f, &out));
    EXPECT_FALSE(lh_math_vec3_try_normalize(
        lh_math_vec3_initializer(std::numeric_limits<float>::infinity(), 0.0f, 0.0f), 1e-6f, &out));
    EXPECT_FLOAT_EQ(lh_math_vec3_get_x(&out), 7.0f); /* untouched on failure */
    ASSERT_TRUE(lh_math_vec3_try_normalize(lh_math_vec3_initializer(0.0f, 3.0f, 4.0f), 1e-6f, &out));
    EXPECT_FLOAT_EQ(lh_math_vec3_get_y(&out), 0.6f);
    EXPECT_FLOAT_EQ(lh_math_vec3_get_z(&out), 0.8f);
}

} // namespace
