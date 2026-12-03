#include <lh/ui/scene.h>

#include <gtest/gtest.h>

typedef struct lh_test_ui_text_input_probe
{
    lh_ui_object_t object;
    lh_u32_t codepoint;
    lh_u8_t received;
} lh_test_ui_text_input_probe_t;

static lh_bool_t
lh_test_ui_text_input_receive(lh_ui_object_t *object, lh_u32_t codepoint)
{
    lh_test_ui_text_input_probe_t *self = (lh_test_ui_text_input_probe_t *)object;
    self->codepoint = codepoint;
    ++self->received;
    return lh_bool_true;
}

static const lh_ui_object_class_t lh_test_ui_text_input_class = {
    nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr,
    nullptr, nullptr, lh_test_ui_text_input_receive,
    nullptr};

static lh_u8_t lh_test_ui_scene_layout_calls;
static lh_ui_object_t *lh_test_ui_scene_layout_mutation_target;
static lh_bool_t lh_test_ui_scene_layout_mutate_once;

static void
lh_test_ui_scene_layout_probe(lh_ui_object_t *)
{
    ++lh_test_ui_scene_layout_calls;
}

static void
lh_test_ui_scene_layout_mutating_probe(lh_ui_object_t *)
{
    ++lh_test_ui_scene_layout_calls;
    if (lh_test_ui_scene_layout_mutate_once)
    {
        lh_test_ui_scene_layout_mutate_once = lh_bool_false;
        lh_ui_object_set_preferred_size(lh_test_ui_scene_layout_mutation_target, 32, 24);
    }
}

static const lh_ui_object_class_t lh_test_ui_scene_layout_class = {
    nullptr, lh_test_ui_scene_layout_probe,
    nullptr, nullptr,
    nullptr, nullptr,
    nullptr, nullptr,
    nullptr, nullptr};
static const lh_ui_object_class_t lh_test_ui_scene_layout_mutating_class = {
    nullptr, lh_test_ui_scene_layout_mutating_probe,
    nullptr, nullptr,
    nullptr, nullptr,
    nullptr, nullptr,
    nullptr, nullptr};

TEST(lh_ui_scene, skips_clean_layout_and_restarts_after_layout_inputs_change)
{
    lh_math_rect_t bounds;
    lh_ui_object_t root, child;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&child, &bounds);
    lh_ui_object_set_class(&root, &lh_test_ui_scene_layout_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &child));
    lh_ui_scene_init(&scene, &root);
    lh_test_ui_scene_layout_calls = 0;

    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_test_ui_scene_layout_calls, 1);
    EXPECT_FALSE(lh_ui_object_is_layout_dirty(&root));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_test_ui_scene_layout_calls, 1);

    lh_ui_object_set_preferred_size(&child, 32, 24);
    EXPECT_TRUE(lh_ui_object_is_layout_dirty(&root));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_test_ui_scene_layout_calls, 2);
    EXPECT_FALSE(lh_ui_object_is_layout_dirty(&root));

    lh_ui_object_set_collapsed(&child, lh_bool_true);
    EXPECT_TRUE(lh_ui_object_is_layout_dirty(&root));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_test_ui_scene_layout_calls, 3);
    EXPECT_FALSE(lh_ui_object_is_layout_dirty(&root));
}

TEST(lh_ui_scene, preserves_layout_invalidation_raised_by_layout_callback)
{
    lh_math_rect_t bounds;
    lh_ui_object_t root, child;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&child, &bounds);
    lh_ui_object_set_class(&root, &lh_test_ui_scene_layout_mutating_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &child));
    lh_ui_scene_init(&scene, &root);
    lh_test_ui_scene_layout_calls = 0;
    lh_test_ui_scene_layout_mutation_target = &child;
    lh_test_ui_scene_layout_mutate_once = lh_bool_true;

    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_test_ui_scene_layout_calls, 1);
    EXPECT_TRUE(lh_ui_object_is_layout_dirty(&root));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_test_ui_scene_layout_calls, 2);
    EXPECT_FALSE(lh_ui_object_is_layout_dirty(&root));
    lh_ui_scene_layout(&scene);
    EXPECT_EQ(lh_test_ui_scene_layout_calls, 2);
}

TEST(lh_ui_scene, starts_at_root_without_focus)
{
    lh_ui_object_t root;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_scene_init(&scene, &root);

    EXPECT_EQ(lh_ui_scene_get_root(&scene), &root);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_navigation_mode(&scene), LH_UI_SCENE_NAVIGATION_TREE);
    EXPECT_FALSE(lh_ui_scene_try_focus_next(&scene));
}

TEST(lh_ui_scene, sends_text_codepoints_only_to_the_focused_handler)
{
    lh_math_rect_t bounds;
    lh_test_ui_text_input_probe_t first{}, second{};
    lh_ui_object_t root;
    lh_ui_scene_t scene;
    lh_ui_input_t input;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first.object, &bounds);
    lh_ui_object_init(&second.object, &bounds);
    lh_ui_object_set_class(&first.object, &lh_test_ui_text_input_class);
    lh_ui_object_set_class(&second.object, &lh_test_ui_text_input_class);
    lh_ui_object_set_focusable(&first.object, lh_bool_true);
    lh_ui_object_set_focusable(&second.object, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first.object));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second.object));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &first.object));
    lh_ui_input_init(&input);
    lh_ui_input_set_text_codepoint_v(&input, 0x1F642u);

    lh_ui_scene_update(&scene, &input);

    EXPECT_EQ(first.received, 1);
    EXPECT_EQ(first.codepoint, 0x1F642u);
    EXPECT_EQ(second.received, 0);
    EXPECT_FALSE(lh_ui_scene_try_text_input(&scene, 0xD800u));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &second.object));
    EXPECT_TRUE(lh_ui_scene_try_text_input(&scene, 'x'));
    EXPECT_EQ(first.received, 1);
    EXPECT_EQ(second.received, 1);
    EXPECT_EQ(second.codepoint, (lh_u32_t)'x');
}

TEST(lh_ui_scene, traverses_focusable_objects_in_tree_order_and_wraps)
{
    lh_ui_object_t root, first, group, nested_first, nested_second, last;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&group, &bounds);
    lh_ui_object_init(&nested_first, &bounds);
    lh_ui_object_init(&nested_second, &bounds);
    lh_ui_object_init(&last, &bounds);
    lh_ui_object_set_focusable(&first, lh_bool_true);
    lh_ui_object_set_focusable(&nested_first, lh_bool_true);
    lh_ui_object_set_focusable(&nested_second, lh_bool_true);
    lh_ui_object_set_focusable(&last, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&group, &nested_first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&group, &nested_second));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &last));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &first);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &nested_first);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &nested_second);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &last);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &first);
    ASSERT_TRUE(lh_ui_scene_try_focus_previous(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &last);
}

TEST(lh_ui_scene, spatial_navigation_chooses_nearest_visible_object_in_each_direction)
{
    lh_math_rect_t root_bounds, source_bounds, right_bounds, down_bounds, left_bounds;
    lh_math_rect_t disabled_bounds, hidden_bounds;
    lh_ui_object_t root, source, right, down, left, disabled, hidden;
    lh_ui_scene_t scene;
    lh_ui_input_t input;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 100);
    lh_math_rect_init(&source_bounds, 40, 40, 10, 10);
    lh_math_rect_init(&right_bounds, 70, 42, 10, 10);
    lh_math_rect_init(&down_bounds, 42, 70, 10, 10);
    lh_math_rect_init(&left_bounds, 10, 40, 10, 10);
    lh_math_rect_init(&disabled_bounds, 52, 40, 10, 10);
    lh_math_rect_init(&hidden_bounds, 54, 40, 10, 10);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&source, &source_bounds);
    lh_ui_object_init(&right, &right_bounds);
    lh_ui_object_init(&down, &down_bounds);
    lh_ui_object_init(&left, &left_bounds);
    lh_ui_object_init(&disabled, &disabled_bounds);
    lh_ui_object_init(&hidden, &hidden_bounds);
    lh_ui_object_set_focusable(&source, lh_bool_true);
    lh_ui_object_set_focusable(&right, lh_bool_true);
    lh_ui_object_set_focusable(&down, lh_bool_true);
    lh_ui_object_set_focusable(&left, lh_bool_true);
    lh_ui_object_set_focusable(&disabled, lh_bool_true);
    lh_ui_object_set_enabled(&disabled, lh_bool_false);
    lh_ui_object_set_focusable(&hidden, lh_bool_true);
    lh_ui_object_set_visible(&hidden, lh_bool_false);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &source));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &right));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &down));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &left));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &disabled));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &hidden));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_set_navigation_mode_v(&scene, LH_UI_SCENE_NAVIGATION_SPATIAL);
    EXPECT_EQ(lh_ui_scene_get_navigation_mode(&scene), LH_UI_SCENE_NAVIGATION_SPATIAL);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &source));

    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &right);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &source));
    ASSERT_TRUE(lh_ui_scene_try_focus_direction(&scene, LH_UI_SCENE_DIRECTION_DOWN));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &down);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &source));
    ASSERT_TRUE(lh_ui_scene_try_focus_direction(&scene, LH_UI_SCENE_DIRECTION_LEFT));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &left);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &source));
    EXPECT_FALSE(lh_ui_scene_try_focus_direction(&scene, LH_UI_SCENE_DIRECTION_UP));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &source);
}

TEST(lh_ui_scene, skips_objects_hidden_or_disabled_by_ancestors)
{
    lh_ui_object_t root, hidden_group, hidden_child, disabled_group, disabled_child, visible;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&hidden_group, &bounds);
    lh_ui_object_init(&hidden_child, &bounds);
    lh_ui_object_init(&disabled_group, &bounds);
    lh_ui_object_init(&disabled_child, &bounds);
    lh_ui_object_init(&visible, &bounds);
    lh_ui_object_set_visible(&hidden_group, lh_bool_false);
    lh_ui_object_set_enabled(&disabled_group, lh_bool_false);
    lh_ui_object_set_focusable(&hidden_child, lh_bool_true);
    lh_ui_object_set_focusable(&disabled_child, lh_bool_true);
    lh_ui_object_set_focusable(&visible, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &hidden_group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&hidden_group, &hidden_child));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &disabled_group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&disabled_group, &disabled_child));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &visible));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &visible);
    EXPECT_FALSE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &visible);
}

TEST(lh_ui_scene, collapsed_subtree_loses_focus_and_is_skipped_by_navigation)
{
    lh_ui_object_t root, group, child, visible;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_ui_input_t input;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&group, &bounds);
    lh_ui_object_init(&child, &bounds);
    lh_ui_object_init(&visible, &bounds);
    lh_ui_object_set_focusable(&child, lh_bool_true);
    lh_ui_object_set_focusable(&visible, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&group, &child));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &visible));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &child));

    lh_ui_object_set_collapsed(&group, lh_bool_true);
    lh_ui_input_init(&input);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &visible);
    EXPECT_FALSE(lh_ui_scene_try_set_focus(&scene, &child));
}

TEST(lh_ui_scene, rejects_focus_outside_the_tree_or_on_disabled_object)
{
    lh_ui_object_t root, child, outsider;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&child, &bounds);
    lh_ui_object_init(&outsider, &bounds);
    lh_ui_object_set_focusable(&child, lh_bool_true);
    lh_ui_object_set_focusable(&outsider, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &child));
    lh_ui_scene_init(&scene, &root);

    EXPECT_FALSE(lh_ui_scene_try_set_focus(&scene, &outsider));
    lh_ui_object_set_enabled(&child, lh_bool_false);
    EXPECT_FALSE(lh_ui_scene_try_set_focus(&scene, &child));
    EXPECT_TRUE(lh_ui_scene_try_set_focus(&scene, nullptr));
}

TEST(lh_ui_scene, returns_cancel_action_for_application_policy)
{
    lh_ui_object_t root;
    lh_ui_scene_t scene;
    lh_math_rect_t bounds;
    lh_ui_input_t input;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&root, &bounds);
    lh_ui_scene_init(&scene, &root);
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_CANCEL);

    EXPECT_EQ(lh_ui_scene_update(&scene, &input), LH_UI_INPUT_CANCEL);
}

TEST(lh_ui_scene, repeats_held_direction_after_delay_at_fixed_interval)
{
    lh_ui_object_t root, first, second, third;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_ui_input_t input;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&second, &bounds);
    lh_ui_object_init(&third, &bounds);
    lh_ui_object_set_focusable(&first, lh_bool_true);
    lh_ui_object_set_focusable(&second, lh_bool_true);
    lh_ui_object_set_focusable(&third, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &third));
    lh_ui_scene_init(&scene, &root);
    lh_ui_input_init(&input);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &first));

    lh_ui_input_set_pressed(&input, LH_UI_INPUT_DOWN);
    lh_ui_input_set_held(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &second);
    lh_ui_input_set_pressed(&input, 0);
    for (int frame = 0; frame < 17; ++frame)
    {
        lh_ui_scene_update(&scene, &input);
    }
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &second);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &third);
    for (int frame = 0; frame < 3; ++frame)
    {
        lh_ui_scene_update(&scene, &input);
    }
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &third);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &first);

    lh_ui_input_set_held(&input, 0);
    lh_ui_scene_update(&scene, &input);
    lh_ui_input_set_held(&input, LH_UI_INPUT_DOWN);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &second);
}

TEST(lh_ui_scene, focus_scope_restricts_navigation_and_clears_outside_focus)
{
    lh_ui_object_t root, first_group, second_group, first, second, unrelated, outside;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 10, 10);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first_group, &bounds);
    lh_ui_object_init(&second_group, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&second, &bounds);
    lh_ui_object_init(&unrelated, &bounds);
    lh_ui_object_init(&outside, &bounds);
    lh_ui_object_set_focusable(&first, lh_bool_true);
    lh_ui_object_set_focusable(&second, lh_bool_true);
    lh_ui_object_set_focusable(&unrelated, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first_group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second_group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &unrelated));
    ASSERT_TRUE(lh_ui_object_try_add_child(&first_group, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&second_group, &second));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &first));

    ASSERT_TRUE(lh_ui_scene_try_set_focus_scope(&scene, &second_group));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
    EXPECT_FALSE(lh_ui_scene_try_set_focus(&scene, &first));
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &second);
    EXPECT_FALSE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &second);
    EXPECT_FALSE(lh_ui_scene_try_set_focus_scope(&scene, &outside));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), &second_group);
}

TEST(lh_ui_scene, rejects_hidden_or_disabled_focus_scopes)
{
    lh_ui_object_t root, first_scope, second_scope;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_math_rect_init(&bounds, 0, 0, 32, 24);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first_scope, &bounds);
    lh_ui_object_init(&second_scope, &bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first_scope));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second_scope));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus_scope(&scene, &first_scope));

    lh_ui_object_set_visible(&second_scope, lh_bool_false);
    EXPECT_FALSE(lh_ui_scene_try_set_focus_scope(&scene, &second_scope));
    lh_ui_object_set_visible(&second_scope, lh_bool_true);
    lh_ui_object_set_enabled(&second_scope, lh_bool_false);
    EXPECT_FALSE(lh_ui_scene_try_set_focus_scope(&scene, &second_scope));
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), &first_scope);
}

TEST(lh_ui_scene, update_releases_a_scope_that_becomes_unavailable)
{
    lh_ui_object_t root, scope, scoped_child, outside;
    lh_math_rect_t bounds;
    lh_ui_scene_t scene;
    lh_ui_input_t input;
    lh_math_rect_init(&bounds, 0, 0, 32, 24);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&scope, &bounds);
    lh_ui_object_init(&scoped_child, &bounds);
    lh_ui_object_init(&outside, &bounds);
    lh_ui_object_set_focusable(&scoped_child, lh_bool_true);
    lh_ui_object_set_focusable(&outside, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &scope));
    ASSERT_TRUE(lh_ui_object_try_add_child(&scope, &scoped_child));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &outside));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus_scope(&scene, &scope));
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &scoped_child));

    lh_ui_object_set_visible(&scope, lh_bool_false);
    lh_ui_input_init(&input);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focus_scope(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), nullptr);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &outside);
}
