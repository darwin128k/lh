#include <lh/ui/layout/constraints.h>
#include <lh/ui/linear/layout.h>
#include <lh/ui/box.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

TEST(lh_ui_linear_layout, field_accessors_round_trip)
{
    lh_math_rect_t bounds;

    lh_math_rect_init(&bounds, 0, 0, 20, 10);
    lh_ui_linear_layout_t layout;
    lh_ui_linear_layout_init(&layout, &bounds, LH_UI_LAYOUT_ROW, 2);
    lh_ui_linear_layout_set_direction(&layout, LH_UI_LAYOUT_COLUMN);
    lh_ui_linear_layout_set_gap(&layout, 5);
    lh_ui_linear_layout_set_alignment(&layout, LH_UI_LAYOUT_ALIGN_END);
    lh_ui_linear_layout_set_main_alignment(&layout, LH_UI_LAYOUT_ALIGN_CENTER);

    EXPECT_EQ(lh_ui_linear_layout_get_direction(&layout), LH_UI_LAYOUT_COLUMN);
    EXPECT_EQ(lh_ui_linear_layout_get_gap(&layout), 5);
    EXPECT_EQ(lh_ui_linear_layout_get_alignment(&layout), LH_UI_LAYOUT_ALIGN_END);
    EXPECT_EQ(lh_ui_linear_layout_get_main_alignment(&layout), LH_UI_LAYOUT_ALIGN_CENTER);
}

TEST(lh_ui_linear_layout, arranges_and_reflows_children)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 30);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 10, 4);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 20, 6);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 3);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 2, 4, 3, 5);
    lh_ui_object_change_style(lh_ui_linear_layout_get_object_mut(&root), &padding_style);
    lh_ui_linear_layout_change_alignment(&root, LH_UI_LAYOUT_ALIGN_CENTER);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 5);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 12);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 11);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 18);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 20);

    lh_ui_linear_layout_change_alignment(&root, LH_UI_LAYOUT_ALIGN_END);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 23);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&first)), 4);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 21);

    lh_ui_linear_layout_change_direction(&root, LH_UI_LAYOUT_COLUMN);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 9);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 86);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 10);
}

TEST(lh_ui_linear_layout, scene_pass_lays_out_nested_containers_parent_first)
{
    lh_math_rect_t root_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 100, 30);
    lh_math_rect_t inner_bounds;
    lh_math_rect_init(&inner_bounds, 0, 0, 40, 20);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 8, 5);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 8, 3);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 4);
    lh_ui_linear_layout_t inner;
    lh_ui_linear_layout_init(&inner, &inner_bounds, LH_UI_LAYOUT_COLUMN, 2);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&inner), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&inner), &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root),
                                           lh_ui_linear_layout_get_object_mut(&inner)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(lh_ui_linear_layout_get_object_mut(&inner))),
              0);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 7);
}

TEST(lh_ui_linear_layout, distributes_free_space_by_grow_weight_and_is_repeatable)
{
    lh_math_rect_t root_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 100, 30);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 20, 4);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 20, 6);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 4);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 2, 5, 3, 5);
    lh_ui_object_change_style(lh_ui_linear_layout_get_object_mut(&root), &padding_style);
    lh_ui_linear_layout_change_alignment(&root, LH_UI_LAYOUT_ALIGN_STRETCH);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_change_layout_grow(&first, 1);
    lh_ui_object_change_layout_grow(&second, 2);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 35);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 51);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 44);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&first)), 25);
    EXPECT_EQ(lh_ui_object_get_preferred_width(&first), 20);
    EXPECT_EQ(lh_ui_object_get_preferred_height(&first), 4);

    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 35);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 51);
}

TEST(lh_ui_linear_layout, aligns_children_along_horizontal_and_vertical_main_axes)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 40);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 10, 6);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 20, 8);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 4);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 4, 5, 4, 5);
    lh_ui_object_change_style(lh_ui_linear_layout_get_object_mut(&root), &padding_style);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_linear_layout_change_main_alignment(&root, LH_UI_LAYOUT_ALIGN_CENTER);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 33);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 47);

    lh_ui_linear_layout_change_main_alignment(&root, LH_UI_LAYOUT_ALIGN_END);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&first)), 61);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 75);

    lh_ui_linear_layout_change_direction(&root, LH_UI_LAYOUT_COLUMN);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 18);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 28);
}

TEST(lh_ui_linear_layout, aligns_reported_text_baselines_and_bottom_aligns_other_objects)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 80, 24);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 10, 12);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 12, 18);
    lh_math_rect_t plain_bounds;
    lh_math_rect_init(&plain_bounds, 0, 0, 8, 7);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 2);
    lh_ui_style_t padding_style;
    lh_ui_style_init(&padding_style);
    lh_ui_style_set_padding(&padding_style, 2, 0, 0, 0);
    lh_ui_object_change_style(lh_ui_linear_layout_get_object_mut(&root), &padding_style);
    lh_ui_linear_layout_change_alignment(&root, LH_UI_LAYOUT_ALIGN_BASELINE);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_t plain;
    lh_ui_object_init(&plain, &plain_bounds);
    lh_ui_object_change_baseline(&first, 6);
    lh_ui_object_change_baseline(&second, 10);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &plain));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 6);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 2);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&plain)), 5);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)) + lh_ui_object_get_baseline(&first),
              lh_math_rect_get_y(lh_ui_object_get_bounds(&second)) +
                  lh_ui_object_get_baseline(&second));

    lh_ui_object_change_baseline(&first, 9);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&first)), 3);
}

TEST(lh_ui_linear_layout, collapsed_child_does_not_take_space_or_change_preferred_size)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 20);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 10, 4);
    lh_math_rect_t collapsed_bounds;
    lh_math_rect_init(&collapsed_bounds, 0, 0, 20, 4);
    lh_math_rect_t last_bounds;
    lh_math_rect_init(&last_bounds, 0, 0, 30, 4);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 2);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t collapsed;
    lh_ui_object_init(&collapsed, &collapsed_bounds);
    lh_ui_object_t last;
    lh_ui_object_init(&last, &last_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &collapsed));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &last));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_object_set_collapsed(&collapsed, lh_bool_true);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&last)), 12);
    EXPECT_EQ(lh_ui_object_get_preferred_width(&collapsed), 20);

    lh_ui_object_set_collapsed(&collapsed, lh_bool_false);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&last)), 34);
}

TEST(lh_ui_linear_layout, clamps_sizes_and_shrinks_children_to_their_minimums)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 50, 30);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 30, 4);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 30, 4);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 0);
    lh_ui_layout_constraints_t first_constraints;
    lh_ui_layout_constraints_init(&first_constraints, 10, 0, 30, 65535, 1);
    lh_ui_layout_constraints_t second_constraints;
    lh_ui_layout_constraints_init(&second_constraints, 10, 0, 30, 65535, 1);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_change_layout_constraints(&first, &first_constraints);
    lh_ui_object_change_layout_constraints(&second, &second_constraints);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 25);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 25);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 25);
    EXPECT_EQ(lh_ui_object_get_preferred_width(&first), 30);

    lh_math_rect_init(&root_bounds, 0, 0, 15, 30);
    lh_ui_object_set_bounds(lh_ui_linear_layout_get_object_mut(&root), &root_bounds);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 10);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 10);
}

TEST(lh_ui_linear_layout, clamps_cross_axis_stretch_and_grow_to_maximums)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 30);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 20, 4);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 0);
    lh_ui_linear_layout_change_alignment(&root, LH_UI_LAYOUT_ALIGN_STRETCH);
    lh_ui_layout_constraints_t constraints;
    lh_ui_layout_constraints_init(&constraints, 0, 0, 50, 8, 1);
    lh_ui_object_t child;
    lh_ui_object_init(&child, &child_bounds);
    lh_ui_object_change_layout_grow(&child, 1);
    lh_ui_object_change_layout_constraints(&child, &constraints);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &child));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&child)), 50);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&child)), 8);
}

TEST(lh_ui_linear_layout, redistributes_shrink_from_a_child_that_hits_its_minimum)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 22, 10);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 30, 4);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 2, 4);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 0);
    lh_ui_layout_constraints_t first_constraints;
    lh_ui_layout_constraints_init(&first_constraints, 0, 0, 30, 65535, 1);
    lh_ui_layout_constraints_t second_constraints;
    lh_ui_layout_constraints_init(&second_constraints, 1, 0, 2, 65535, 1);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_change_layout_constraints(&first, &first_constraints);
    lh_ui_object_change_layout_constraints(&second, &second_constraints);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 21);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 21);
}

TEST(lh_ui_linear_layout, redistributes_growth_from_a_child_that_hits_its_maximum)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 10);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 20, 4);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 20, 4);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 0);
    lh_ui_layout_constraints_t first_constraints;
    lh_ui_layout_constraints_init(&first_constraints, 0, 0, 25, 65535, 0);
    lh_ui_layout_constraints_t second_constraints;
    lh_ui_layout_constraints_init(&second_constraints, 0, 0, 100, 65535, 0);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_change_layout_grow(&first, 1);
    lh_ui_object_change_layout_grow(&second, 1);
    lh_ui_object_change_layout_constraints(&first, &first_constraints);
    lh_ui_object_change_layout_constraints(&second, &second_constraints);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&first)), 25);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_object_get_bounds(&second)), 75);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 25);
}

TEST(lh_ui_linear_layout, applies_minimums_and_shrink_on_a_vertical_main_axis)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 20, 20);
    lh_math_rect_t first_bounds;
    lh_math_rect_init(&first_bounds, 0, 0, 4, 15);
    lh_math_rect_t second_bounds;
    lh_math_rect_init(&second_bounds, 0, 0, 4, 15);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_layout_constraints_t constraints;
    lh_ui_layout_constraints_init(&constraints, 0, 5, 65535, 15, 1);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_change_layout_constraints(&first, &constraints);
    lh_ui_object_change_layout_constraints(&second, &constraints);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&first)), 10);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_object_get_bounds(&second)), 10);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&second)), 10);
}

TEST(lh_ui_linear_layout, wide_child_and_gap_do_not_wrap_the_main_axis_step)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 65535, 10);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 40000, 4);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_ROW, 40000);
    lh_ui_object_t first;
    lh_ui_object_init(&first, &child_bounds);
    lh_ui_object_t second;
    lh_ui_object_init(&second, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &second));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_linear_layout_get_object_mut(&root));

    lh_ui_scene_layout(&scene);

    // Scene coordinates are signed 16-bit, so the second position saturates
    // instead of wrapping when the child size and gap exceed that range.
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&second)), 32767);
}

/* A layout is a box: the scene paints its style's background, and its children lie
   inside the border and the padding of that style. */
TEST(lh_ui_linear_layout, is_a_box_and_places_its_children_inside_it)
{
    lh_math_rect_t root_bounds;

    lh_math_rect_init(&root_bounds, 0, 0, 40, 20);
    lh_math_rect_t child_bounds;
    lh_math_rect_init(&child_bounds, 0, 0, 10, 4);
    lh_ui_linear_layout_t root;
    lh_ui_linear_layout_init(&root, &root_bounds, LH_UI_LAYOUT_COLUMN, 0);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFU, 0x102030FFU);
    lh_ui_style_set_border(&style, 2U, 0xA0B0C0FFU);
    lh_ui_style_set_padding(&style, 1U, 0U, 0U, 3U);
    lh_ui_object_change_style(lh_ui_linear_layout_get_object_mut(&root), &style);
    lh_ui_object_t child;
    lh_ui_object_init(&child, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_linear_layout_get_object_mut(&root), &child));
    lh_ui_linear_layout_apply(&root);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&child)), 5);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&child)), 3);

    const lh_ui_object_class_t *klass =
        lh_ui_object_get_class(lh_ui_linear_layout_get_object_mut(&root));
    EXPECT_EQ(lh_ui_object_class_get_paint(klass), &lh_ui_box_paint_object);
}
