extern "C"
{
#include <lh/ui/rect.h>
}

#include <gtest/gtest.h>

TEST(lh_ui_rect, intersection_clips_negative_origin)
{
    lh_ui_rect_t a, bounds, result;
    lh_ui_rect_set(&a, -4, 3, 10, 8);
    lh_ui_rect_set(&bounds, 0, 0, 20, 20);

    ASSERT_TRUE(lh_ui_rect_intersect(&result, &a, &bounds));
    EXPECT_EQ(lh_ui_rect_get_x(&result), 0);
    EXPECT_EQ(lh_ui_rect_get_y(&result), 3);
    EXPECT_EQ(lh_ui_rect_get_width(&result), 6);
    EXPECT_EQ(lh_ui_rect_get_height(&result), 8);
}

TEST(lh_ui_rect, intersection_reports_empty)
{
    lh_ui_rect_t a, b, result;
    lh_ui_rect_set(&a, 0, 0, 4, 4);
    lh_ui_rect_set(&b, 4, 0, 2, 2);

    EXPECT_FALSE(lh_ui_rect_intersect(&result, &a, &b));
    EXPECT_TRUE(lh_ui_rect_is_empty(&result));
}

TEST(lh_ui_rect, intersection_handles_full_unsigned_origin_distances_in_place)
{
    lh_ui_rect_t a, b;
    lh_ui_rect_set(&a, -32768, -30000, 65535, 65535);
    lh_ui_rect_set(&b, 32766, 32767, 100, 100);

    ASSERT_TRUE(lh_ui_rect_intersect(&a, &a, &b));
    EXPECT_EQ(lh_ui_rect_get_x(&a), 32766);
    EXPECT_EQ(lh_ui_rect_get_y(&a), 32767);
    EXPECT_EQ(lh_ui_rect_get_width(&a), 1);
    EXPECT_EQ(lh_ui_rect_get_height(&a), 100);

    lh_ui_rect_set(&a, -32768, -30000, 65535, 65535);
    lh_ui_rect_set(&b, 32767, 32767, 100, 100);
    EXPECT_FALSE(lh_ui_rect_intersect(&b, &a, &b));
    EXPECT_TRUE(lh_ui_rect_is_empty(&b));
}
