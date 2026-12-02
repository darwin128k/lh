#include <lh/ui/layout/constraints.h>

#include <lh/core/null.h>

#include <gtest/gtest.h>

TEST(lh_ui_layout_constraints, raises_maximum_when_it_is_below_minimum)
{
    lh_ui_layout_constraints_t constraints;
    lh_ui_layout_constraints_init(&constraints, 12, 6, 4, 2, 1);

    EXPECT_EQ(lh_ui_layout_constraints_get_minimum_width(&constraints), 12);
    EXPECT_EQ(lh_ui_layout_constraints_get_maximum_width(&constraints), 12);
    EXPECT_EQ(lh_ui_layout_constraints_get_minimum_height(&constraints), 6);
    EXPECT_EQ(lh_ui_layout_constraints_get_maximum_height(&constraints), 6);
    EXPECT_EQ(lh_ui_layout_constraints_get_shrink(&constraints), 1);
}

TEST(lh_ui_layout_constraints, get_limits_reads_the_axis)
{
    lh_ui_layout_constraints_t constraints;
    lh_ui_layout_constraints_init(&constraints, 10, 20, 30, 40, 1);
    lh_u16_t minimum = 0;
    lh_u16_t maximum = 0;

    lh_ui_layout_constraints_get_limits(&constraints, lh_bool_true, &minimum, &maximum);
    EXPECT_EQ(minimum, 10);
    EXPECT_EQ(maximum, 30);

    lh_ui_layout_constraints_get_limits(&constraints, lh_bool_false, &minimum, &maximum);
    EXPECT_EQ(minimum, 20);
    EXPECT_EQ(maximum, 40);
}

TEST(lh_ui_layout_constraints, get_limits_of_none_is_the_whole_range)
{
    lh_u16_t minimum = 1;
    lh_u16_t maximum = 1;

    lh_ui_layout_constraints_get_limits(lh_null, lh_bool_true, &minimum, &maximum);
    EXPECT_EQ(minimum, 0);
    EXPECT_EQ(maximum, 65535);
}
