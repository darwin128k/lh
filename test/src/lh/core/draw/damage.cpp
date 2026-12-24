#include <gtest/gtest.h>

#include <lh/core/draw/damage.h>

namespace
{
lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t width, lh_math_scalar_t height)
{
    lh_math_rect_t value;
    lh_math_rect_init(&value, x, y, width, height);
    return value;
}
} // namespace

TEST(draw_damage, clips_to_bounds_and_ignores_outside)
{
    lh_math_rect_t storage[4];
    const lh_math_rect_t bounds = rect(0, 0, 100, 100);
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, storage, 4U, &bounds);
    EXPECT_TRUE(lh_draw_damage_is_empty(&damage));

    const lh_math_rect_t outside = rect(120, 10, 20, 20);
    lh_draw_damage_add(&damage, &outside);
    EXPECT_TRUE(lh_draw_damage_is_empty(&damage));

    const lh_math_rect_t partial = rect(-5, 10, 15, 20);
    lh_draw_damage_add(&damage, &partial);
    ASSERT_EQ(lh_draw_damage_get_count(&damage), 1U);

    const lh_math_rect_t expected = rect(0, 10, 10, 20);
    EXPECT_TRUE(lh_math_rect_eq(lh_draw_damage_get_rects(&damage), &expected));
}

TEST(draw_damage, merges_intersecting_rectangles)
{
    lh_math_rect_t storage[4];
    const lh_math_rect_t bounds = rect(0, 0, 100, 100);
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, storage, 4U, &bounds);

    const lh_math_rect_t a = rect(10, 10, 20, 20);
    const lh_math_rect_t b = rect(25, 15, 15, 20);
    const lh_math_rect_t c = rect(70, 70, 10, 10);
    lh_draw_damage_add(&damage, &a);
    lh_draw_damage_add(&damage, &b);
    lh_draw_damage_add(&damage, &c);

    ASSERT_EQ(lh_draw_damage_get_count(&damage), 2U);
    const lh_math_rect_t merged = rect(10, 10, 30, 25);
    EXPECT_TRUE(lh_math_rect_eq(&lh_draw_damage_get_rects(&damage)[0], &merged));
    EXPECT_TRUE(lh_math_rect_eq(&lh_draw_damage_get_rects(&damage)[1], &c));
}

TEST(draw_damage, collapses_to_full_frame_on_capacity_or_half_area)
{
    lh_math_rect_t storage[2];
    const lh_math_rect_t bounds = rect(0, 0, 100, 100);
    lh_draw_damage_t damage;
    lh_draw_damage_init(&damage, storage, 2U, &bounds);

    const lh_math_rect_t a = rect(0, 0, 10, 10);
    const lh_math_rect_t b = rect(20, 0, 10, 10);
    const lh_math_rect_t c = rect(40, 0, 10, 10);
    lh_draw_damage_add(&damage, &a);
    lh_draw_damage_add(&damage, &b);
    EXPECT_EQ(lh_draw_damage_get_count(&damage), 2U);
    EXPECT_FALSE(lh_draw_damage_is_full_frame(&damage));

    /* Exceeding capacity collapses to full frame. */
    lh_draw_damage_add(&damage, &c);
    EXPECT_TRUE(lh_draw_damage_is_full_frame(&damage));

    lh_draw_damage_clear(&damage);
    EXPECT_TRUE(lh_draw_damage_is_empty(&damage));

    /* Area > 50% of bounds (5001 > 5000) collapses to full frame. */
    const lh_math_rect_t big = rect(0, 0, 100, 51);
    lh_draw_damage_add(&damage, &big);
    EXPECT_TRUE(lh_draw_damage_is_full_frame(&damage));
}
