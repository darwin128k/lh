#include <lh/ui/scroll/view.h>

#include <gtest/gtest.h>

static int pointer_child_down_count;
static int pointer_child_cancel_count;

static lh_bool_t
pointer_child_handler(lh_ui_scene_t *, lh_ui_object_t *, lh_ui_object_t *, lh_u8_t,
                      lh_ui_pointer_action_t action, lh_s16_t, lh_s16_t)
{
    if (action == LH_UI_POINTER_DOWN)
    {
        ++pointer_child_down_count;
    }
    if (action == LH_UI_POINTER_CANCEL)
    {
        ++pointer_child_cancel_count;
    }
    return action == LH_UI_POINTER_DOWN ? lh_bool_true : lh_bool_false;
}

static const lh_ui_object_class_t pointer_child_class = {
    nullptr, nullptr, nullptr, nullptr, pointer_child_handler,
    nullptr, nullptr, nullptr, nullptr, nullptr};

TEST(lh_ui_scroll_view, lays_out_content_and_clamps_pointer_drag_and_wheel)
{
    lh_math_rect_t bounds, child_bounds;
    lh_ui_scroll_view_t view;
    lh_ui_object_t children[5];
    lh_ui_scene_t scene;
    lh_math_rect_t absolute;
    lh_math_rect_init(&bounds, 0, 0, 40, 12);
    lh_math_rect_init(&child_bounds, 0, 0, 20, 6);
    lh_ui_scroll_view_init(&view, &bounds, 0);
    for (int i = 0; i < 5; ++i)
    {
        lh_ui_object_init(&children[i], &child_bounds);
        lh_ui_object_set_focusable(&children[i], lh_bool_true);
        ASSERT_TRUE(
            lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &children[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&children[1])), 6);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_WHEEL_DOWN, 1, 1));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 16);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 1, 1));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 1, -12));
    EXPECT_TRUE(lh_ui_scroll_view_is_dragging(&view, 0));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 1, -12));
    EXPECT_FALSE(lh_ui_scroll_view_is_dragging(&view, 0));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 18);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&children[3])), 18);
    ASSERT_TRUE(lh_ui_scene_try_get_absolute_bounds(&scene, &children[3], &absolute));
    EXPECT_EQ(lh_math_rect_get_y(&absolute), 0);
    EXPECT_EQ(lh_ui_scene_hit_test(&scene, 1, 1), &children[3]);
}

TEST(lh_ui_scroll_view, tracks_two_drags_in_the_same_view_by_pointer_id)
{
    lh_math_rect_t bounds, child_bounds;
    lh_ui_scroll_view_t view;
    lh_ui_object_t children[5];
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 40, 12);
    lh_math_rect_init(&child_bounds, 0, 0, 20, 6);
    lh_ui_scroll_view_init(&view, &bounds, 0);
    for (int i = 0; i < 5; ++i)
    {
        lh_ui_object_init(&children[i], &child_bounds);
        ASSERT_TRUE(
            lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &children[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_scene_layout(&scene);

    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 2, 8));
    ASSERT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_DOWN, 2, 4));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 2, 0));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 8);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_MOVE, 2, -2));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 14);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_UP, 2, 0));
    EXPECT_TRUE(lh_ui_scroll_view_is_dragging(&view, 2));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 2, LH_UI_POINTER_CANCEL, 2, -2));
    EXPECT_FALSE(lh_ui_scroll_view_is_dragging(&view, 2));
}

TEST(lh_ui_scroll_view, horizontal_axis_translates_and_keeps_children_visible)
{
    lh_math_rect_t bounds, child_bounds;
    lh_ui_scroll_view_t view;
    lh_ui_object_t children[5];
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 12, 8);
    lh_math_rect_init(&child_bounds, 0, 0, 6, 4);
    lh_ui_scroll_view_init(&view, &bounds, 0);
    lh_ui_scroll_view_set_direction(&view, LH_UI_LAYOUT_ROW);
    for (int i = 0; i < 5; ++i)
    {
        lh_ui_object_init(&children[i], &child_bounds);
        ASSERT_TRUE(
            lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &children[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&children[1])), 6);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_WHEEL_DOWN, 1, 1));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 16);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 1, 1));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, -4, 1));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, -4, 1));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 18);
    lh_ui_scroll_view_scroll_by(&view, -16);
    lh_ui_scroll_view_ensure_visible(&view, &children[4]);
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 18);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_object_get_bounds(&children[4])), 24);
    lh_math_rect_t absolute;
    ASSERT_TRUE(lh_ui_scene_try_get_absolute_bounds(&scene, &children[4], &absolute));
    EXPECT_EQ(lh_math_rect_get_x(&absolute), 6);
}

TEST(lh_ui_scroll_view, clamps_offset_after_children_are_removed_or_resized)
{
    lh_math_rect_t bounds, child_bounds, resized_bounds;
    lh_ui_scroll_view_t view;
    lh_ui_object_t children[5];
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 40, 12);
    lh_math_rect_init(&child_bounds, 0, 0, 20, 6);
    lh_math_rect_init(&resized_bounds, 0, 0, 20, 2);
    lh_ui_scroll_view_init(&view, &bounds, 0);
    for (int i = 0; i < 5; ++i)
    {
        lh_ui_object_init(&children[i], &child_bounds);
        ASSERT_TRUE(
            lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &children[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_scene_layout(&scene);
    lh_ui_scroll_view_scroll_by(&view, 18);
    ASSERT_EQ(lh_ui_scroll_view_get_offset(&view), 18);

    ASSERT_TRUE(
        lh_ui_object_try_remove_child(lh_ui_scroll_view_get_object_mut(&view), &children[4]));
    ASSERT_TRUE(
        lh_ui_object_try_remove_child(lh_ui_scroll_view_get_object_mut(&view), &children[3]));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 6);

    lh_ui_object_set_bounds(&children[0], &resized_bounds);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 2);
}

TEST(lh_ui_scroll_view, collapsed_children_stop_contributing_to_content_extent)
{
    lh_math_rect_t bounds, child_bounds;
    lh_ui_scroll_view_t view;
    lh_ui_object_t children[4];
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 40, 12);
    lh_math_rect_init(&child_bounds, 0, 0, 20, 6);
    lh_ui_scroll_view_init(&view, &bounds, 0);
    for (int i = 0; i < 4; ++i)
    {
        lh_ui_object_init(&children[i], &child_bounds);
        ASSERT_TRUE(
            lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &children[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_scroll_view_get_content_extent(&view), 24);
    EXPECT_EQ(lh_ui_scroll_view_get_max_offset(&view), 12);

    lh_ui_object_set_collapsed(&children[3], lh_bool_true);
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_ui_scroll_view_get_content_extent(&view), 18);
    EXPECT_EQ(lh_ui_scroll_view_get_max_offset(&view), 6);
    lh_ui_scroll_view_scroll_by(&view, 12);
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 6);
}

TEST(lh_ui_scroll_view, child_invalidation_uses_translated_scene_coordinates)
{
    lh_math_rect_t viewport, view_bounds, row_bounds, damage_rectangles[4];
    lh_ui_damage_t damage;
    lh_ui_scroll_view_t view;
    lh_ui_object_t rows[3];
    lh_ui_scene_t scene;

    lh_math_rect_init(&viewport, 0, 0, 40, 12);
    lh_math_rect_init(&view_bounds, 0, 0, 40, 12);
    lh_math_rect_init(&row_bounds, 0, 0, 20, 6);
    lh_ui_scroll_view_init(&view, &view_bounds, 0);
    for (int i = 0; i < 3; ++i)
    {
        lh_ui_object_init(&rows[i], &row_bounds);
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &rows[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_damage_init(&damage, damage_rectangles, 4, &viewport);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_scene_layout(&scene);
    lh_ui_scroll_view_scroll_by(&view, 6);
    lh_ui_damage_clear(&damage);

    lh_ui_object_invalidate(&rows[2]);

    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 0)), 6);
}

TEST(lh_ui_scroll_view, focus_in_nested_child_scrolls_its_ancestor_view)
{
    lh_math_rect_t view_bounds, row_bounds, child_bounds;
    lh_ui_scroll_view_t view;
    lh_ui_object_t rows[3], focusable[3];
    lh_ui_scene_t scene;
    lh_math_rect_init(&view_bounds, 0, 0, 40, 12);
    lh_math_rect_init(&row_bounds, 0, 0, 30, 6);
    lh_math_rect_init(&child_bounds, 0, 0, 10, 6);
    lh_ui_scroll_view_init(&view, &view_bounds, 0);
    for (int i = 0; i < 3; ++i)
    {
        lh_ui_object_init(&rows[i], &row_bounds);
        lh_ui_object_init(&focusable[i], &child_bounds);
        lh_ui_object_set_focusable(&focusable[i], lh_bool_true);
        ASSERT_TRUE(lh_ui_object_try_add_child(&rows[i], &focusable[i]));
        ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &rows[i]));
    }
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_scene_layout(&scene);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &focusable[0]);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &focusable[1]);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &focusable[2]);
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 6);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_object_get_bounds(&rows[2])), 12);
    lh_math_rect_t absolute;
    ASSERT_TRUE(lh_ui_scene_try_get_absolute_bounds(&scene, &rows[2], &absolute));
    EXPECT_EQ(lh_math_rect_get_y(&absolute), 6);
}

TEST(lh_ui_scroll_view, ancestor_intercepts_drag_and_cancels_child_pointer)
{
    lh_math_rect_t view_bounds, child_bounds;
    lh_ui_scroll_view_t view;
    lh_ui_object_t child;
    lh_ui_scene_t scene;
    lh_math_rect_init(&view_bounds, 0, 0, 30, 12);
    lh_math_rect_init(&child_bounds, 0, 0, 30, 30);
    lh_ui_scroll_view_init(&view, &view_bounds, 0);
    lh_ui_object_init(&child, &child_bounds);
    lh_ui_object_set_class(&child, &pointer_child_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&view), &child));
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&view));
    lh_ui_scene_layout(&scene);
    pointer_child_down_count = 0;
    pointer_child_cancel_count = 0;

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 2, 2));
    EXPECT_EQ(pointer_child_down_count, 1);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 2, -6));
    EXPECT_EQ(pointer_child_cancel_count, 1);
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&view), 8);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 2, -6));
}

TEST(lh_ui_scroll_view, nested_scroll_views_handoff_at_inner_boundary)
{
    lh_math_rect_t outer_bounds, inner_bounds, child_bounds, filler_bounds;
    lh_ui_scroll_view_t outer, inner;
    lh_ui_object_t child, filler;
    lh_ui_scene_t scene;
    lh_math_rect_init(&outer_bounds, 0, 0, 30, 12);
    lh_math_rect_init(&inner_bounds, 0, 0, 30, 6);
    lh_math_rect_init(&child_bounds, 0, 0, 30, 30);
    lh_math_rect_init(&filler_bounds, 0, 0, 30, 12);
    lh_ui_scroll_view_init(&outer, &outer_bounds, 0);
    lh_ui_scroll_view_init(&inner, &inner_bounds, 0);
    lh_ui_object_init(&child, &child_bounds);
    lh_ui_object_set_class(&child, &pointer_child_class);
    lh_ui_object_init(&filler, &filler_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&inner), &child));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&outer),
                                           lh_ui_scroll_view_get_object_mut(&inner)));
    ASSERT_TRUE(lh_ui_object_try_add_child(lh_ui_scroll_view_get_object_mut(&outer), &filler));
    lh_ui_scene_init(&scene, lh_ui_scroll_view_get_object_mut(&outer));
    lh_ui_scene_layout(&scene);
    pointer_child_down_count = 0;
    pointer_child_cancel_count = 0;

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_DOWN, 2, 2));
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 2, -26));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&inner), 24);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_MOVE, 2, -30));
    EXPECT_EQ(lh_ui_scroll_view_get_offset(&outer), 6);
    EXPECT_EQ(pointer_child_cancel_count, 1);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 0, LH_UI_POINTER_UP, 2, -30));
}
