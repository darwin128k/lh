extern "C"
{
#include <lh/ui/scene.h>
#include <lh/ui/theme.h>
}

#include <gtest/gtest.h>

namespace
{
const lh_ui_object_class_t class_a = {};
const lh_ui_object_class_t class_b = {};

lh_bool_t
matches_class(const lh_ui_object_t *object, const void *context)
{
    return lh_ui_object_get_class(object) == context;
}
} // namespace

TEST(lh_ui_theme, resolves_first_match_fallback_and_local_overrides)
{
    lh_ui_rect_t bounds;
    lh_ui_object_t root, first, second;
    lh_ui_scene_t scene;
    lh_ui_style_t first_style, second_style, fallback_style, local_style;
    lh_ui_theme_rule_t rules[3];
    lh_ui_theme_t theme;
    lh_ui_rect_set(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_init(&second, &bounds);
    lh_ui_object_set_class(&first, &class_a);
    lh_ui_object_set_class(&second, &class_b);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second));
    lh_ui_style_init(&first_style);
    lh_ui_style_init(&second_style);
    lh_ui_style_init(&fallback_style);
    lh_ui_style_init(&local_style);
    lh_ui_theme_rule_init(&rules[0], matches_class, &class_a, &first_style);
    lh_ui_theme_rule_init(&rules[1], matches_class, &class_a, &fallback_style);
    lh_ui_theme_rule_init(&rules[2], matches_class, &class_b, &second_style);
    lh_ui_theme_init(&theme, rules, 3, &fallback_style);
    lh_ui_scene_init(&scene, &root);

    lh_ui_scene_set_theme(&scene, &theme);
    EXPECT_EQ(lh_ui_object_get_style(&root), &fallback_style);
    EXPECT_EQ(lh_ui_object_get_style(&first), &first_style);
    EXPECT_EQ(lh_ui_object_get_style(&second), &second_style);

    lh_ui_object_set_style(&first, &local_style);
    lh_ui_theme_rule_set_style(&rules[0], &second_style);
    lh_ui_scene_sync_styles(&scene);
    EXPECT_EQ(lh_ui_object_get_style(&first), &local_style);
    EXPECT_EQ(lh_ui_object_get_style(&second), &second_style);

    lh_ui_object_set_style(&first, nullptr);
    lh_ui_scene_sync_styles(&scene);
    EXPECT_EQ(lh_ui_object_get_style(&first), &second_style);

    lh_ui_scene_set_theme(&scene, nullptr);
    EXPECT_EQ(lh_ui_object_get_style(&first), nullptr);
    EXPECT_EQ(lh_ui_object_get_style(&second), nullptr);
}

TEST(lh_ui_theme, ignores_null_rule_storage)
{
    lh_ui_theme_t theme;
    lh_ui_object_t object{};
    lh_ui_style_t fallback;
    lh_ui_style_init(&fallback);
    lh_ui_theme_init(&theme, nullptr, 4, &fallback);

    EXPECT_EQ(lh_ui_theme_get_rules(&theme), nullptr);
    EXPECT_EQ(lh_ui_theme_get_count(&theme), 0);
    EXPECT_EQ(lh_ui_theme_get_style(&theme, &object), &fallback);
}

TEST(lh_ui_theme, level_one_accessors_round_trip_theme_and_rule_fields)
{
    lh_ui_style_t first_style, second_style, fallback_style;
    lh_ui_theme_rule_t rule;
    lh_ui_theme_rule_t rules[1];
    lh_ui_theme_t theme;

    lh_ui_style_init(&first_style);
    lh_ui_style_init(&second_style);
    lh_ui_style_init(&fallback_style);
    lh_ui_theme_rule_init(&rule, matches_class, &class_a, &first_style);
    lh_ui_theme_rule_set_match(&rule, matches_class);
    lh_ui_theme_rule_set_context(&rule, &class_b);
    lh_ui_theme_rule_set_style(&rule, &second_style);
    EXPECT_EQ(lh_ui_theme_rule_get_match(&rule), matches_class);
    EXPECT_EQ(lh_ui_theme_rule_get_context(&rule), &class_b);
    EXPECT_EQ(lh_ui_theme_rule_get_style(&rule), &second_style);

    rules[0] = rule;
    lh_ui_theme_init(&theme, rules, 1, &fallback_style);
    lh_ui_theme_set_rules(&theme, rules);
    lh_ui_theme_set_count(&theme, 1);
    lh_ui_theme_set_fallback(&theme, &first_style);
    EXPECT_EQ(lh_ui_theme_get_rules(&theme), rules);
    EXPECT_EQ(lh_ui_theme_get_count(&theme), 1);
    EXPECT_EQ(lh_ui_theme_get_fallback(&theme), &first_style);
}
