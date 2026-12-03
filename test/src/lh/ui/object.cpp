#include <lh/ui/object.h>

#include <gtest/gtest.h>

struct test_widget
{
    lh_ui_object_t object;
    lh_u8_t value;
};

TEST(lh_ui_object, init_sets_local_bounds_and_defaults)
{
    test_widget widget;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 4, 6, 20, 10);

    lh_ui_object_init(&widget.object, &bounds);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&widget.object)), 4);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&widget.object)), 6);
    EXPECT_TRUE(lh_ui_object_is_visible(&widget.object));
    EXPECT_TRUE(lh_ui_object_is_enabled(&widget.object));
    EXPECT_FALSE(lh_ui_object_is_focusable(&widget.object));
    EXPECT_EQ(lh_ui_object_get_parent(&widget.object), nullptr);
    EXPECT_EQ(lh_ui_object_get_baseline(&widget.object), LH_UI_OBJECT_NO_BASELINE);
}

TEST(lh_ui_object, baseline_is_an_optional_layout_property)
{
    lh_math_rect_t bounds;
    lh_ui_object_t object;
    lh_math_rect_init(&bounds, 0, 0, 20, 10);
    lh_ui_object_init(&object, &bounds);
    lh_ui_object_clear_layout_dirty(&object);

    lh_ui_object_change_baseline(&object, 7);

    EXPECT_EQ(lh_ui_object_get_baseline(&object), 7);
    EXPECT_TRUE(lh_ui_object_is_layout_dirty(&object));
    lh_ui_object_change_baseline(&object, LH_UI_OBJECT_NO_BASELINE);
    EXPECT_EQ(lh_ui_object_get_baseline(&object), LH_UI_OBJECT_NO_BASELINE);
}

TEST(lh_ui_object, resolves_visual_state_with_disabled_then_pressed_precedence)
{
    lh_math_rect_t bounds;
    lh_ui_object_t object;
    lh_math_rect_init(&bounds, 0, 0, 8, 8);
    lh_ui_object_init(&object, &bounds);

    EXPECT_EQ(lh_ui_object_get_style_state(&object, lh_bool_false), LH_UI_STYLE_STATE_NORMAL);
    lh_ui_object_set_hovered(&object, lh_bool_true);
    EXPECT_EQ(lh_ui_object_get_style_state(&object, lh_bool_false), LH_UI_STYLE_STATE_HOVERED);
    EXPECT_EQ(lh_ui_object_get_style_state(&object, lh_bool_true), LH_UI_STYLE_STATE_FOCUSED);
    lh_ui_object_set_pressed(&object, lh_bool_true);
    EXPECT_EQ(lh_ui_object_get_style_state(&object, lh_bool_true), LH_UI_STYLE_STATE_PRESSED);
    lh_ui_object_set_enabled(&object, lh_bool_false);
    EXPECT_EQ(lh_ui_object_get_style_state(&object, lh_bool_true), LH_UI_STYLE_STATE_DISABLED);
}

TEST(lh_ui_object, appends_children_in_order_and_detaches_them)
{
    lh_ui_object_t root, first, second;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 100, 80);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&second, &bounds);

    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second));
    EXPECT_EQ(lh_ui_object_get_first_child(&root), &first);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&first), &second);
    EXPECT_EQ(lh_ui_object_get_parent(&second), &root);
    EXPECT_FALSE(lh_ui_object_try_add_child(&root, &first));

    EXPECT_TRUE(lh_ui_object_try_remove_child(&root, &first));
    EXPECT_EQ(lh_ui_object_get_first_child(&root), &second);
    EXPECT_EQ(lh_ui_object_get_parent(&first), nullptr);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&first), nullptr);
}

TEST(lh_ui_object, rejects_cycles)
{
    lh_ui_object_t root, child, grandchild;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&child, &bounds);
    lh_ui_object_init(&grandchild, &bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &child));
    ASSERT_TRUE(lh_ui_object_try_add_child(&child, &grandchild));

    EXPECT_FALSE(lh_ui_object_try_add_child(&grandchild, &root));
    EXPECT_EQ(lh_ui_object_get_parent(&root), nullptr);
}

TEST(lh_ui_object, changes_sibling_draw_order_without_detaching)
{
    lh_ui_object_t root, first, second, third;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&second, &bounds);
    lh_ui_object_init(&third, &bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &third));

    EXPECT_TRUE(lh_ui_object_try_bring_to_front(&first));
    EXPECT_EQ(lh_ui_object_get_first_child(&root), &second);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&second), &third);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&third), &first);
    EXPECT_EQ(lh_ui_object_get_parent(&first), &root);

    EXPECT_TRUE(lh_ui_object_try_send_to_back(&first));
    EXPECT_EQ(lh_ui_object_get_first_child(&root), &first);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&first), &second);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&second), &third);
    EXPECT_TRUE(lh_ui_object_try_send_to_back(&first));
    EXPECT_TRUE(lh_ui_object_try_bring_to_front(&second));
    EXPECT_EQ(lh_ui_object_get_first_child(&root), &first);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&first), &third);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&third), &second);

    EXPECT_FALSE(lh_ui_object_try_bring_to_front(&root));
}

TEST(lh_ui_object, changes_interaction_flags_independently)
{
    lh_ui_object_t object;
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&object, &bounds);

    lh_ui_object_set_focusable(&object, lh_bool_true);
    lh_ui_object_set_enabled(&object, lh_bool_false);
    lh_ui_object_set_visible(&object, lh_bool_false);
    EXPECT_TRUE(lh_ui_object_is_focusable(&object));
    EXPECT_FALSE(lh_ui_object_is_enabled(&object));
    EXPECT_FALSE(lh_ui_object_is_visible(&object));
}

TEST(lh_ui_object, unchanged_layout_bounds_do_not_create_damage)
{
    lh_ui_object_t object;
    lh_math_rect_t bounds, viewport, rectangles[4], changed;
    lh_ui_damage_t damage;
    lh_math_rect_init(&bounds, 4, 6, 20, 10);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_object_init(&object, &bounds);
    lh_ui_damage_init(&damage, rectangles, 4, &viewport);
    lh_ui_object_change_damage(&object, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_object_set_layout_bounds(&object, &bounds);
    EXPECT_TRUE(lh_ui_damage_is_empty(&damage));

    lh_math_rect_init(&changed, 24, 6, 20, 10);
    lh_ui_object_set_layout_bounds(&object, &changed);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_damage_get_rectangle(&damage, 0)), 40);
}

TEST(lh_ui_object, paint_outsets_damage_old_and_new_visual_bounds)
{
    lh_ui_object_t root, object;
    lh_math_rect_t root_bounds, object_bounds, moved, viewport, rectangles[4];
    lh_ui_damage_t damage;
    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&object_bounds, 10, 10, 5, 5);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&object, &object_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &object));
    lh_ui_damage_init(&damage, rectangles, 4, &viewport);
    lh_ui_object_change_damage(&root, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_object_set_paint_outsets(&object, 2, 3, 4, 1);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 9);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 0)), 8);
    EXPECT_EQ(lh_math_rect_get_width(lh_ui_damage_get_rectangle(&damage, 0)), 9);
    EXPECT_EQ(lh_math_rect_get_height(lh_ui_damage_get_rectangle(&damage, 0)), 11);

    lh_ui_damage_clear(&damage);
    lh_math_rect_init(&moved, 30, 20, 5, 5);
    lh_ui_object_set_layout_bounds(&object, &moved);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 2);
    bool found_old = false, found_new = false;
    for (lh_u8_t i = 0; i < lh_ui_damage_get_size(&damage); ++i)
    {
        const lh_math_rect_t *region = lh_ui_damage_get_rectangle(&damage, i);
        if (lh_math_rect_get_x(region) == 9 && lh_math_rect_get_y(region) == 8)
        {
            found_old = true;
        }
        if (lh_math_rect_get_x(region) == 29 && lh_math_rect_get_y(region) == 18)
        {
            found_new = true;
        }
    }
    EXPECT_TRUE(found_old);
    EXPECT_TRUE(found_new);
}

TEST(lh_ui_object, finds_the_previous_and_the_last_child)
{
    lh_math_rect_t bounds;
    lh_ui_object_t parent;
    lh_ui_object_t first;
    lh_ui_object_t second;
    lh_ui_object_t stranger;
    lh_ui_object_t *previous = &stranger;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&parent, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&second, &bounds);
    lh_ui_object_init(&stranger, &bounds);

    EXPECT_EQ(lh_ui_object_get_last_child_mut(&parent), nullptr);
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &second));
    EXPECT_EQ(lh_ui_object_get_last_child_mut(&parent), &second);

    EXPECT_TRUE(lh_ui_object_try_find_previous_child(&parent, &first, &previous));
    EXPECT_EQ(previous, nullptr);
    EXPECT_TRUE(lh_ui_object_try_find_previous_child(&parent, &second, &previous));
    EXPECT_EQ(previous, &first);
    EXPECT_FALSE(lh_ui_object_try_find_previous_child(&parent, &stranger, &previous));
    EXPECT_EQ(previous, &first);
}

TEST(lh_ui_object, set_child_after_changes_one_link)
{
    lh_math_rect_t bounds;
    lh_ui_object_t parent;
    lh_ui_object_t first;
    lh_ui_object_t second;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&parent, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&second, &bounds);

    lh_ui_object_set_child_after(&parent, nullptr, &first);
    EXPECT_EQ(lh_ui_object_get_first_child(&parent), &first);
    lh_ui_object_set_child_after(&parent, &first, &second);
    EXPECT_EQ(lh_ui_object_get_next_sibling(&first), &second);
    EXPECT_EQ(lh_ui_object_get_parent(&second), nullptr);

    lh_ui_object_set_child_after(&parent, nullptr, &second);
    EXPECT_EQ(lh_ui_object_get_first_child_mut(&parent), &second);
}
