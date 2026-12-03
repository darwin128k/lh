#include <lh/ui/grid/layout.h>
#include <lh/ui/layout/constraints.h>

#include <gtest/gtest.h>

TEST(lh_ui_grid_layout, distributes_remainder_and_arranges_row_major_cells)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 101, 40);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 7, 5);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 7, 5);
    lh_math_rect_t third_bounds;
    lh_math_rect_init(&third_bounds, 0, 0, 7, 5);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 3);
    lh_ui_grid_layout_set_gap(&grid, 2, 3);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 1, 1, 0, 2);
    lh_ui_object_change_style(lh_ui_grid_layout_get_object_mut(&grid), &padding_style);
    EXPECT_EQ(lh_ui_grid_layout_get_columns(&grid), 3);
    EXPECT_EQ(lh_ui_grid_layout_get_column_gap(&grid), 2);
    EXPECT_EQ(lh_ui_grid_layout_get_row_gap(&grid), 3);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_t third;
    lh_ui_object_init(&third, &third_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &third));

    lh_ui_grid_layout_apply(&grid);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 2);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 36);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&third)), 69);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 7);
}

TEST(lh_ui_grid_layout, aligns_and_stretches_children_with_constraints)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 40, 30);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 6, 4);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 2);
    lh_ui_grid_layout_set_gap(&grid, 4, 0);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 2, 0, 0, 0);
    lh_ui_object_change_style(lh_ui_grid_layout_get_object_mut(&grid), &padding_style);
    lh_ui_grid_layout_set_alignment(&grid, LH_UI_LAYOUT_ALIGN_STRETCH, LH_UI_LAYOUT_ALIGN_CENTER);
    lh_ui_object_t child;
    lh_ui_object_init(&child, &child_bounds);
    lh_ui_layout_constraints_t constraints;
    lh_ui_layout_constraints_init(&constraints, 12, 0, 15, 20, 0);
    lh_ui_object_change_layout_constraints(&child, &constraints);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &child));

    lh_ui_grid_layout_apply(&grid);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&child)), 0);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&child)), 2);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&child)), 15);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&child)), 4);
}

TEST(lh_ui_grid_layout, distributes_flexible_column_width_around_fixed_tracks)
{
    const lh_u16_t widths[] = {20, 0, 40};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 101, 20);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 1, 4);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 3);
    lh_ui_grid_layout_set_gap(&grid, 2, 0);
    lh_ui_grid_layout_set_alignment(&grid, LH_UI_LAYOUT_ALIGN_STRETCH, LH_UI_LAYOUT_ALIGN_START);
    ASSERT_TRUE(lh_ui_grid_layout_try_set_column_widths(&grid, widths, 3));
    EXPECT_EQ(lh_ui_grid_layout_get_column_widths(&grid), widths);
    EXPECT_EQ(lh_ui_grid_layout_get_column_width_count(&grid), 3);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &child_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &child_bounds);
    lh_ui_object_t third;
    lh_ui_object_init(&third, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &third));

    lh_ui_grid_layout_apply(&grid);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 0);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 20);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 22);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 37);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&third)), 61);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&third)), 40);
}

TEST(lh_ui_grid_layout, rejects_mismatched_column_widths_and_clears_on_column_change)
{
    const lh_u16_t widths[] = {10, 20};
    const lh_u8_t invalid_spans[] = {3};
    const lh_u8_t spans[] = {1, 2};
    const lh_u16_t row_heights[] = {9};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 40, 20);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 2);

    EXPECT_FALSE(lh_ui_grid_layout_try_set_column_widths(&grid, nullptr, 2));
    EXPECT_FALSE(lh_ui_grid_layout_try_set_column_widths(&grid, widths, 1));
    EXPECT_FALSE(lh_ui_grid_layout_try_set_column_spans(&grid, invalid_spans, 1));
    EXPECT_FALSE(lh_ui_grid_layout_try_set_row_heights(&grid, nullptr, 1));
    EXPECT_TRUE(lh_ui_grid_layout_try_set_row_heights(&grid, row_heights, 1));
    EXPECT_TRUE(lh_ui_grid_layout_try_set_column_widths(&grid, widths, 2));
    EXPECT_TRUE(lh_ui_grid_layout_try_set_column_spans(&grid, spans, 2));
    lh_ui_grid_layout_set_columns(&grid, 3);

    EXPECT_EQ(lh_ui_grid_layout_get_column_widths(&grid), nullptr);
    EXPECT_EQ(lh_ui_grid_layout_get_column_width_count(&grid), 0);
    EXPECT_EQ(lh_ui_grid_layout_get_column_spans(&grid), nullptr);
    EXPECT_EQ(lh_ui_grid_layout_get_column_span_count(&grid), 0);
    EXPECT_EQ(lh_ui_grid_layout_get_row_heights(&grid), nullptr);
    EXPECT_EQ(lh_ui_grid_layout_get_row_height_count(&grid), 0);
}

TEST(lh_ui_grid_layout, spans_columns_and_wraps_a_span_that_does_not_fit)
{
    const lh_u8_t spans[] = {2, 2, 1};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 34, 20);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 1, 5);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 3);
    lh_ui_grid_layout_set_gap(&grid, 2, 3);
    lh_ui_grid_layout_set_alignment(&grid, LH_UI_LAYOUT_ALIGN_STRETCH, LH_UI_LAYOUT_ALIGN_START);
    ASSERT_TRUE(lh_ui_grid_layout_try_set_column_spans(&grid, spans, 3));
    EXPECT_EQ(lh_ui_grid_layout_get_column_spans(&grid), spans);
    EXPECT_EQ(lh_ui_grid_layout_get_column_span_count(&grid), 3);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &child_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &child_bounds);
    lh_ui_object_t third;
    lh_ui_object_init(&third, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &third));

    lh_ui_grid_layout_apply(&grid);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 0);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 0);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 22);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 0);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 8);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 22);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&third)), 24);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&third)), 8);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&third)), 10);
}

TEST(lh_ui_grid_layout, uses_fixed_heights_for_individual_rows)
{
    const lh_u16_t row_heights[] = {8, 12};
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 40, 30);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 4, 4);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 2);
    lh_ui_grid_layout_set_gap(&grid, 0, 3);
    lh_ui_grid_layout_set_alignment(&grid, LH_UI_LAYOUT_ALIGN_STRETCH, LH_UI_LAYOUT_ALIGN_STRETCH);
    ASSERT_TRUE(lh_ui_grid_layout_try_set_row_heights(&grid, row_heights, 2));
    EXPECT_EQ(lh_ui_grid_layout_get_row_heights(&grid), row_heights);
    EXPECT_EQ(lh_ui_grid_layout_get_row_height_count(&grid), 2);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &child_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &child_bounds);
    lh_ui_object_t third;
    lh_ui_object_init(&third, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &third));

    lh_ui_grid_layout_apply(&grid);

    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 0);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&first)), 8);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 0);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&second)), 8);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&third)), 11);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&third)), 12);
}

TEST(lh_ui_grid_layout, collapsed_children_do_not_consume_cells)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 30, 20);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 5, 5);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 2);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &child_bounds);
    lh_ui_object_t collapsed;
    lh_ui_object_init(&collapsed, &child_bounds);
    lh_ui_object_t last;
    lh_ui_object_init(&last, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &collapsed));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_grid_layout_get_object_mut(&grid), &last));
    lh_ui_object_set_collapsed(&collapsed, lh_bool_true);

    lh_ui_grid_layout_apply(&grid);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 0);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&last)), 15);
}

TEST(lh_ui_grid_layout, level_one_accessors_round_trip_layout_storage)
{
    const lh_u16_t widths[] = {12, 20};
    const lh_u8_t spans[] = {2, 1};
    const lh_u16_t heights[] = {9, 11};

    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 64, 32);
    lh_ui_grid_layout_t grid;
    lh_ui_grid_layout_init(&grid, &bounds, 2);
    lh_ui_grid_layout_set_column_count(&grid, 3);
    lh_ui_grid_layout_set_column_widths(&grid, widths);
    lh_ui_grid_layout_set_column_width_count(&grid, 2);
    lh_ui_grid_layout_set_column_spans(&grid, spans);
    lh_ui_grid_layout_set_column_span_count(&grid, 2);
    lh_ui_grid_layout_set_row_heights(&grid, heights);
    lh_ui_grid_layout_set_row_height_count(&grid, 2);
    lh_ui_grid_layout_set_horizontal_alignment(&grid, LH_UI_LAYOUT_ALIGN_END);
    lh_ui_grid_layout_set_vertical_alignment(&grid, LH_UI_LAYOUT_ALIGN_CENTER);
    lh_ui_grid_layout_set_column_gap(&grid, 4);
    lh_ui_grid_layout_set_row_gap(&grid, 5);

    EXPECT_EQ(lh_ui_grid_layout_get_column_count(&grid), 3);
    EXPECT_EQ(lh_ui_grid_layout_get_columns(&grid), 3);
    EXPECT_EQ(lh_ui_grid_layout_get_column_widths(&grid), widths);
    EXPECT_EQ(lh_ui_grid_layout_get_column_width_count(&grid), 2);
    EXPECT_EQ(lh_ui_grid_layout_get_column_spans(&grid), spans);
    EXPECT_EQ(lh_ui_grid_layout_get_column_span_count(&grid), 2);
    EXPECT_EQ(lh_ui_grid_layout_get_row_heights(&grid), heights);
    EXPECT_EQ(lh_ui_grid_layout_get_row_height_count(&grid), 2);
    EXPECT_EQ(lh_ui_grid_layout_get_horizontal_alignment(&grid), LH_UI_LAYOUT_ALIGN_END);
    EXPECT_EQ(lh_ui_grid_layout_get_vertical_alignment(&grid), LH_UI_LAYOUT_ALIGN_CENTER);
    EXPECT_EQ(lh_ui_grid_layout_get_column_gap(&grid), 4);
    EXPECT_EQ(lh_ui_grid_layout_get_row_gap(&grid), 5);
}
