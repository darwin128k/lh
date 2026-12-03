#include <lh/ui/damage.h>

#include <gtest/gtest.h>

TEST(lh_ui_damage, clips_and_coalesces_touching_regions)
{
    lh_math_rect_t storage[4], bounds, a, b;
    lh_ui_damage_t damage;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_damage_init(&damage, storage, 4, &bounds);
    lh_math_rect_init(&a, -4, 2, 12, 8);
    lh_math_rect_init(&b, 8, 2, 4, 8);

    lh_ui_damage_mark(&damage, &a);
    lh_ui_damage_mark(&damage, &b);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    const lh_math_rect_t *merged = lh_ui_damage_get_rectangle(&damage, 0);
    ASSERT_NE(merged, nullptr);
    EXPECT_EQ(lh_math_rect_get_x(merged), 0);
    EXPECT_EQ(lh_math_rect_get_width(merged), 12);
    EXPECT_EQ(lh_math_rect_get_height(merged), 8);
}

TEST(lh_ui_damage, collapses_when_capacity_is_exhausted)
{
    lh_math_rect_t storage[2], bounds, a, b, c;
    lh_ui_damage_t damage;
    lh_math_rect_init(&bounds, 0, 0, 100, 100);
    lh_ui_damage_init(&damage, storage, 2, &bounds);
    lh_math_rect_init(&a, 0, 0, 2, 2);
    lh_math_rect_init(&b, 10, 10, 2, 2);
    lh_math_rect_init(&c, 30, 20, 3, 4);

    lh_ui_damage_mark(&damage, &a);
    lh_ui_damage_mark(&damage, &b);
    lh_ui_damage_mark(&damage, &c);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    const lh_math_rect_t *all = lh_ui_damage_get_rectangle(&damage, 0);
    ASSERT_NE(all, nullptr);
    EXPECT_EQ(lh_math_rect_get_x(all), 0);
    EXPECT_EQ(lh_math_rect_get_y(all), 0);
    EXPECT_EQ(lh_math_rect_get_width(all), 33);
    EXPECT_EQ(lh_math_rect_get_height(all), 24);
}

TEST(lh_ui_damage, ignores_empty_and_outside_regions)
{
    lh_math_rect_t storage[2], bounds, outside, empty;
    lh_ui_damage_t damage;
    lh_math_rect_init(&bounds, 0, 0, 16, 16);
    lh_ui_damage_init(&damage, storage, 2, &bounds);
    lh_math_rect_init(&outside, 20, 20, 2, 2);
    lh_math_rect_init(&empty, 1, 1, 0, 5);

    lh_ui_damage_mark(&damage, &outside);
    lh_ui_damage_mark(&damage, &empty);
    EXPECT_TRUE(lh_ui_damage_is_empty(&damage));
    EXPECT_EQ(lh_ui_damage_get_rectangle(&damage, 0), nullptr);
}

TEST(lh_ui_damage, empty_rectangle_touches_nothing)
{
    lh_math_rect_t empty, region;
    lh_math_rect_init(&empty, 4, 4, 0, 8);
    lh_math_rect_init(&region, 4, 4, 8, 8);

    EXPECT_FALSE(lh_ui_damage_touches(&empty, &region));
    EXPECT_FALSE(lh_ui_damage_touches(&region, &empty));
}

TEST(lh_ui_damage, zero_capacity_retains_no_regions)
{
    lh_math_rect_t bounds, region;
    lh_ui_damage_t damage;
    lh_math_rect_init(&bounds, 0, 0, 16, 16);
    lh_math_rect_init(&region, 1, 1, 2, 2);
    lh_ui_damage_init(&damage, nullptr, 0, &bounds);

    lh_ui_damage_mark(&damage, &region);
    EXPECT_TRUE(lh_ui_damage_is_empty(&damage));
}

TEST(lh_ui_damage, clears_a_processed_region)
{
    lh_math_rect_t storage[2], bounds, a, b;
    lh_ui_damage_t damage;
    lh_math_rect_init(&bounds, 0, 0, 32, 32);
    lh_math_rect_init(&a, 0, 0, 2, 2);
    lh_math_rect_init(&b, 10, 10, 2, 2);
    lh_ui_damage_init(&damage, storage, 2, &bounds);
    lh_ui_damage_mark(&damage, &a);
    lh_ui_damage_mark(&damage, &b);

    lh_ui_damage_clear_rectangle(&damage, 0);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 10);
    lh_ui_damage_clear_rectangle(&damage, 0);
    lh_ui_damage_clear_rectangle(&damage, 0);
    EXPECT_TRUE(lh_ui_damage_is_empty(&damage));
}

TEST(lh_ui_damage, level_one_accessors_round_trip_journal_storage)
{
    lh_math_rect_t storage[2], bounds, replacement_bounds, value;
    lh_ui_damage_t damage;
    lh_math_rect_init(&bounds, 0, 0, 32, 24);
    lh_math_rect_init(&replacement_bounds, 1, 2, 20, 10);
    lh_math_rect_init(&value, 4, 5, 6, 7);
    lh_ui_damage_init(&damage, storage, 2, &bounds);

    lh_ui_damage_set_bounds(&damage, &replacement_bounds);
    lh_ui_damage_set_rectangles(&damage, storage);
    lh_ui_damage_set_capacity(&damage, 2);
    *lh_ui_damage_get_storage_rectangle_mut(&damage, 0) = value;
    lh_ui_damage_set_size(&damage, 1);

    EXPECT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_bounds(&damage)), 1);
    EXPECT_EQ(lh_ui_damage_get_rectangles(&damage), storage);
    EXPECT_EQ(lh_ui_damage_get_rectangles_mut(&damage), storage);
    EXPECT_EQ(lh_ui_damage_get_capacity(&damage), 2);
    EXPECT_EQ(lh_ui_damage_get_rectangle(&damage, 0), storage);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 0)), 5);
    EXPECT_EQ(lh_ui_damage_get_storage_rectangle_mut(&damage, 2), nullptr);
}
