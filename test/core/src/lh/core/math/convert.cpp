#include <lh/test/cpp.h>

#include <lh/core/math/fpoint.h>
#include <lh/core/math/vec2.h>
#include <lh/core/util/addr.h>
#include <lh/test/out.h>

namespace
{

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
    return x_of(lh::test::out(lh_math_fpoint_round_to_point, fpoint(x, 0.0f)));
}

/* -- integer line ↔ fractional line ----------------------------------------- */

TEST(convert_point_fpoint, point_to_fpoint_is_exact)
{
    lh_math_point_t p;
    lh_math_point_init(lh_addr_of(p), 3, -7);

    const lh_math_fpoint_t f = lh::test::out(lh_math_point_to_fpoint, p);
    EXPECT_FLOAT_EQ(lh_math_fpoint_get_x(lh_addr_of(f)), 3.0f);
    EXPECT_FLOAT_EQ(lh_math_fpoint_get_y(lh_addr_of(f)), -7.0f);
}

TEST(convert_point_fpoint, fpoint_to_point_truncates_toward_zero)
{
    const lh_math_point_t p = lh::test::out(lh_math_fpoint_to_point, fpoint(3.9f, -3.9f));
    EXPECT_EQ(x_of(p), 3);
    EXPECT_EQ(y_of(p), -3);
}

TEST(convert_point_fpoint, round_to_point_rounds_to_nearest)
{
    EXPECT_EQ(rounded_x(3.4f), 3);
    EXPECT_EQ(rounded_x(3.6f), 4);
    /* A tie goes to the lower integer: ceil(x - 0.5f). */
    EXPECT_EQ(rounded_x(3.5f), 3);
    EXPECT_EQ(rounded_x(-3.5f), -4);
    EXPECT_EQ(rounded_x(-3.4f), -3);
    /* Already integral: unchanged. */
    EXPECT_EQ(rounded_x(5.0f), 5);
}

TEST(convert_point_fpoint, round_to_point_rounds_both_components)
{
    const lh_math_point_t p = lh::test::out(lh_math_fpoint_round_to_point, fpoint(9.9f, 10.6f));
    EXPECT_EQ(x_of(p), 10);
    EXPECT_EQ(y_of(p), 11);
}

TEST(convert_point_fpoint, point_round_trip_is_lossless)
{
    lh_math_point_t p;
    lh_math_point_init(lh_addr_of(p), 12, -34);

    const lh_math_fpoint_t f = lh::test::out(lh_math_point_to_fpoint, p);
    const lh_math_point_t truncated = lh::test::out(lh_math_fpoint_to_point, f);
    const lh_math_point_t rounded = lh::test::out(lh_math_fpoint_round_to_point, f);
    EXPECT_EQ(x_of(truncated), 12);
    EXPECT_EQ(y_of(truncated), -34);
    EXPECT_EQ(x_of(rounded), 12);
    EXPECT_EQ(y_of(rounded), -34);
}

/* -- vec2 is the fractional point ------------------------------------------- */

TEST(convert_vec2, is_the_fpoint_under_vector_names)
{
    lh_math_vec2_t v;
    lh_math_vec2_init(lh_addr_of(v), 1.5f, -2.0f);

    EXPECT_FLOAT_EQ(lh_math_fpoint_get_x(lh_addr_of(v)), 1.5f);
    EXPECT_FLOAT_EQ(lh_math_fpoint_get_y(lh_addr_of(v)), -2.0f);

    const lh_math_point_t p = lh::test::out(lh_math_fpoint_round_to_point, v);
    EXPECT_EQ(x_of(p), 1);
    EXPECT_EQ(y_of(p), -2);
}

} // namespace
