extern "C"
{
#include <lh/ui/layout/constraints.h>
}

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
