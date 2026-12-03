#include <lh/ui/scene.h>

#include <gtest/gtest.h>

struct scene_paint_state
{
    lh_math_rect_t bounds;
    lh_math_rect_t clip;
    lh_math_rect_t shadow_clip;
    const lh_ui_object_t *watch_first;
    const lh_ui_object_t *watch_second;
    lh_u8_t calls;
    lh_u8_t first_calls;
    lh_u8_t second_calls;
    lh_u8_t dispatch_calls;
    lh_u8_t paint_order[8];
    lh_s16_t paint_region_x[8];
    lh_u8_t paint_order_size;
    lh_bool_t focused;
};

static scene_paint_state *paint_state;

static void
record_clip(void *, const lh_math_rect_t *clip)
{
    lh_math_rect_init(&paint_state->clip, lh_math_rect_get_x(clip), lh_math_rect_get_y(clip),
                   lh_math_rect_get_width(clip), lh_math_rect_get_height(clip));
}

static void
record_fill(void *, const lh_math_rect_t *bounds, lh_u32_t)
{
    lh_math_rect_init(&paint_state->bounds, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                   lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
    ++paint_state->calls;
}

static void
ignore_text(void *, const lh_math_rect_t *, const char *, lh_u16_t, lh_u16_t, lh_u32_t, lh_u8_t)
{
}

static void
ignore_image(void *, const lh_math_rect_t *, lh_u16_t)
{
}

static void
paint_widget(const lh_ui_object_t *object, lh_ui_painter_t *painter, const lh_math_rect_t *bounds,
             lh_bool_t focused)
{
    paint_state->focused = focused;
    if (object == paint_state->watch_first)
    {
        ++paint_state->first_calls;
        if (paint_state->paint_order_size < 8)
        {
            paint_state->paint_order[paint_state->paint_order_size] = 1;
            paint_state->paint_region_x[paint_state->paint_order_size++] =
                lh_math_rect_get_x(&paint_state->clip);
        }
    }
    if (object == paint_state->watch_second)
    {
        ++paint_state->second_calls;
        if (paint_state->paint_order_size < 8)
        {
            paint_state->paint_order[paint_state->paint_order_size] = 2;
            paint_state->paint_region_x[paint_state->paint_order_size++] =
                lh_math_rect_get_x(&paint_state->clip);
        }
    }
    lh_ui_painter_fill_rect(painter, bounds, 0xFFFFFFFFu);
}

static const lh_ui_object_class_t paint_widget_class = {
    paint_widget, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};

static void
paint_shadow_widget(const lh_ui_object_t *, lh_ui_painter_t *painter, const lh_math_rect_t *bounds,
                    lh_bool_t)
{
    lh_math_rect_init(&paint_state->shadow_clip, lh_math_rect_get_x(&paint_state->clip),
                   lh_math_rect_get_y(&paint_state->clip), lh_math_rect_get_width(&paint_state->clip),
                   lh_math_rect_get_height(&paint_state->clip));
    lh_ui_painter_draw_shadow(painter, bounds, 3, 4, 0x000000FFu);
    lh_ui_painter_fill_rect(painter, bounds, 0xFFFFFFFFu);
}

static const lh_ui_object_class_t shadow_widget_class = {paint_shadow_widget,
                                                         nullptr,
                                                         nullptr,
                                                         nullptr,
                                                         nullptr,
                                                         nullptr,
                                                         nullptr,
                                                         nullptr,
                                                         nullptr,
                                                         nullptr};

static void
dispatch_paint(void *context, lh_ui_object_paint_cb paint, const lh_ui_object_t *object,
               lh_ui_painter_t *painter, const lh_math_rect_t *bounds, lh_bool_t focused)
{
    auto *state = static_cast<scene_paint_state *>(context);
    ++state->dispatch_calls;
    paint(object, painter, bounds, focused);
}

TEST(lh_ui_scene, optional_paint_dispatch_wraps_callbacks_and_can_be_cleared)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_object_t root, widget;
    lh_math_rect_t root_bounds, widget_bounds, viewport;
    scene_paint_state state{};
    paint_state = &state;

    lh_math_rect_init(&root_bounds, 0, 0, 32, 24);
    lh_math_rect_init(&widget_bounds, 2, 2, 8, 8);
    lh_math_rect_init(&viewport, 0, 0, 32, 24);
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&widget, &widget_bounds);
    lh_ui_object_set_class(&widget, &paint_widget_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &widget));
    state.watch_first = &widget;
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_bind_paint_dispatch(&scene, dispatch_paint, &state);
    EXPECT_EQ(lh_ui_scene_get_paint_dispatch(&scene), dispatch_paint);
    EXPECT_EQ(lh_ui_scene_get_paint_dispatch_context(&scene), &state);

    lh_ui_scene_paint(&scene, &painter, &viewport);
    EXPECT_EQ(state.dispatch_calls, 1);
    EXPECT_EQ(state.first_calls, 1);

    lh_ui_scene_bind_paint_dispatch(&scene, nullptr, &state);
    EXPECT_EQ(lh_ui_scene_get_paint_dispatch(&scene), nullptr);
    EXPECT_EQ(lh_ui_scene_get_paint_dispatch_context(&scene), nullptr);
    lh_ui_scene_paint(&scene, &painter, &viewport);
    EXPECT_EQ(state.dispatch_calls, 1);
    EXPECT_EQ(state.first_calls, 2);
}

TEST(lh_ui_scene, paints_in_absolute_bounds_with_ancestor_clip_and_focus)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_object_t root, parent, widget;
    lh_math_rect_t root_bounds, parent_bounds, widget_bounds, viewport;
    scene_paint_state state{};
    paint_state = &state;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&parent_bounds, 10, 10, 20, 20);
    lh_math_rect_init(&widget_bounds, 15, 5, 20, 10);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&parent, &parent_bounds);
    lh_ui_object_init(&widget, &widget_bounds);
    lh_ui_object_set_class(&widget, &paint_widget_class);
    lh_ui_object_set_focusable(&widget, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &parent));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &widget));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &widget));

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(state.calls, 1);
    EXPECT_EQ(lh_math_rect_get_x(&state.bounds), 25);
    EXPECT_EQ(lh_math_rect_get_y(&state.bounds), 15);
    EXPECT_EQ(lh_math_rect_get_width(&state.bounds), 20);
    EXPECT_EQ(lh_math_rect_get_x(&state.clip), 25);
    EXPECT_EQ(lh_math_rect_get_y(&state.clip), 15);
    EXPECT_EQ(lh_math_rect_get_width(&state.clip), 5);
    EXPECT_EQ(lh_math_rect_get_height(&state.clip), 10);
    EXPECT_TRUE(state.focused);
}

TEST(lh_ui_scene, computes_nested_composition_clip_from_root_to_leaf_offsets)
{
    lh_ui_scene_t scene;
    lh_ui_object_t root, layer, group, widget;
    lh_math_rect_t root_bounds, layer_bounds, group_bounds, widget_bounds, viewport, bounds, clip;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&layer_bounds, 10, 8, 32, 30);
    lh_math_rect_init(&group_bounds, 10, 10, 24, 20);
    lh_math_rect_init(&widget_bounds, 12, 4, 20, 12);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&layer, &layer_bounds);
    lh_ui_object_init(&group, &group_bounds);
    lh_ui_object_init(&widget, &widget_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &layer));
    ASSERT_TRUE(lh_ui_object_try_add_child(&layer, &group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&group, &widget));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_get_clip(&scene, &widget, &viewport, &bounds, &clip));

    EXPECT_EQ(lh_math_rect_get_x(&bounds), 32);
    EXPECT_EQ(lh_math_rect_get_y(&bounds), 22);
    EXPECT_EQ(lh_math_rect_get_width(&bounds), 20);
    EXPECT_EQ(lh_math_rect_get_height(&bounds), 12);
    EXPECT_EQ(lh_math_rect_get_x(&clip), 32);
    EXPECT_EQ(lh_math_rect_get_y(&clip), 22);
    EXPECT_EQ(lh_math_rect_get_width(&clip), 10);
    EXPECT_EQ(lh_math_rect_get_height(&clip), 12);
}

TEST(lh_ui_scene, rejects_nested_clip_when_an_ancestor_origin_overflows)
{
    lh_ui_scene_t scene;
    lh_ui_object_t root, parent, child;
    lh_math_rect_t root_bounds, parent_bounds, child_bounds, viewport, bounds, clip;

    lh_math_rect_init(&root_bounds, 1000, 0, 32000, 32);
    lh_math_rect_init(&parent_bounds, 32767, 0, 100, 32);
    lh_math_rect_init(&child_bounds, -1001, 0, 32, 16);
    lh_math_rect_init(&viewport, -32768, -16, 65535, 64);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&parent, &parent_bounds);
    lh_ui_object_init(&child, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &parent));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &child));
    lh_ui_scene_init(&scene, &root);

    EXPECT_FALSE(lh_ui_scene_try_get_clip(&scene, &child, &viewport, &bounds, &clip));
}

TEST(lh_ui_scene, rejects_nested_clip_when_the_visible_origin_overflows)
{
    lh_ui_scene_t scene;
    lh_ui_object_t root, parent, child;
    lh_math_rect_t root_bounds, parent_bounds, child_bounds, viewport, bounds, clip;

    lh_math_rect_init(&root_bounds, 32767, 0, 100, 32);
    lh_math_rect_init(&parent_bounds, 1, 0, 20, 32);
    lh_math_rect_init(&child_bounds, -1, 0, 20, 16);
    lh_math_rect_init(&viewport, -32768, -16, 65535, 64);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&parent, &parent_bounds);
    lh_ui_object_init(&child, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &parent));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &child));
    lh_ui_scene_init(&scene, &root);

    EXPECT_FALSE(lh_ui_scene_try_get_clip(&scene, &child, &viewport, &bounds, &clip));
}

TEST(lh_ui_scene, clips_visible_child_inside_ancestor_with_out_of_range_origin)
{
    lh_ui_scene_t scene;
    lh_ui_object_t root, parent, child;
    lh_math_rect_t root_bounds, parent_bounds, child_bounds, viewport, bounds, clip;

    lh_math_rect_init(&root_bounds, -30000, 0, 65535, 32);
    lh_math_rect_init(&parent_bounds, -10000, 0, 20000, 32);
    lh_math_rect_init(&child_bounds, 10000, 0, 8, 16);
    lh_math_rect_init(&viewport, -32768, 0, 65535, 32);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&parent, &parent_bounds);
    lh_ui_object_init(&child, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &parent));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &child));
    lh_ui_scene_init(&scene, &root);

    ASSERT_TRUE(lh_ui_scene_try_get_clip(&scene, &child, &viewport, &bounds, &clip));

    EXPECT_EQ(lh_math_rect_get_x(&bounds), -30000);
    EXPECT_EQ(lh_math_rect_get_x(&clip), -30000);
    EXPECT_EQ(lh_math_rect_get_width(&clip), 8);
}

TEST(lh_ui_scene, damage_repaints_only_intersecting_objects_with_dirty_clip)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_object_t root, first, second;
    lh_math_rect_t root_bounds, first_bounds, second_bounds, viewport, dirty, storage[2];
    lh_ui_damage_t damage;
    scene_paint_state state{};
    paint_state = &state;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&first_bounds, 2, 3, 8, 8);
    lh_math_rect_init(&second_bounds, 20, 10, 8, 8);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_math_rect_init(&dirty, 22, 12, 3, 4);
    lh_ui_damage_init(&damage, storage, 2, &viewport);
    lh_ui_damage_mark(&damage, &dirty);
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_set_class(&first, &paint_widget_class);
    lh_ui_object_set_class(&second, &paint_widget_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second));
    lh_ui_scene_init(&scene, &root);
    state.watch_first = &first;
    state.watch_second = &second;

    lh_ui_scene_paint_damage(&scene, &painter, &viewport, &damage);

    EXPECT_EQ(state.first_calls, 0);
    EXPECT_EQ(state.second_calls, 1);
    EXPECT_EQ(state.calls, 1);
    EXPECT_EQ(lh_math_rect_get_x(&state.clip), 22);
    EXPECT_EQ(lh_math_rect_get_y(&state.clip), 12);
    EXPECT_EQ(lh_math_rect_get_width(&state.clip), 3);
    EXPECT_EQ(lh_math_rect_get_height(&state.clip), 4);
}

TEST(lh_ui_scene, damage_replays_each_region_in_tree_order)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_object_t root, parent, child, untouched;
    lh_math_rect_t root_bounds, full_bounds, untouched_bounds, viewport, first_dirty, last_dirty;
    lh_math_rect_t storage[4];
    lh_ui_damage_t damage;
    scene_paint_state state{};
    paint_state = &state;

    lh_math_rect_init(&root_bounds, 0, 0, 100, 50);
    lh_math_rect_init(&full_bounds, 0, 0, 100, 50);
    lh_math_rect_init(&untouched_bounds, 40, 0, 8, 8);
    lh_math_rect_init(&viewport, 0, 0, 100, 50);
    lh_math_rect_init(&first_dirty, 1, 1, 4, 4);
    lh_math_rect_init(&last_dirty, 90, 1, 4, 4);
    lh_ui_damage_init(&damage, storage, 4, &viewport);
    lh_ui_damage_mark(&damage, &first_dirty);
    lh_ui_damage_mark(&damage, &last_dirty);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 2);

    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&parent, &full_bounds);
    lh_ui_object_init(&child, &full_bounds);
    lh_ui_object_init(&untouched, &untouched_bounds);
    lh_ui_object_set_class(&parent, &paint_widget_class);
    lh_ui_object_set_class(&child, &paint_widget_class);
    lh_ui_object_set_class(&untouched, &paint_widget_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &parent));
    ASSERT_TRUE(lh_ui_object_try_add_child(&parent, &child));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &untouched));
    lh_ui_scene_init(&scene, &root);
    lh_ui_painter_init(&painter, &ops, nullptr);
    state.watch_first = &parent;
    state.watch_second = &child;

    lh_ui_scene_paint_damage(&scene, &painter, &viewport, &damage);

    EXPECT_EQ(state.first_calls, 2);
    EXPECT_EQ(state.second_calls, 2);
    EXPECT_EQ(state.calls, 4);
    ASSERT_EQ(state.paint_order_size, 4);
    EXPECT_EQ(state.paint_order[0], 1);
    EXPECT_EQ(state.paint_region_x[0], 1);
    EXPECT_EQ(state.paint_order[1], 2);
    EXPECT_EQ(state.paint_region_x[1], 1);
    EXPECT_EQ(state.paint_order[2], 1);
    EXPECT_EQ(state.paint_region_x[2], 90);
    EXPECT_EQ(state.paint_order[3], 2);
    EXPECT_EQ(state.paint_region_x[3], 90);
    EXPECT_EQ(lh_math_rect_get_x(&state.clip), 90);
    EXPECT_EQ(lh_math_rect_get_width(&state.clip), 4);
}

TEST(lh_ui_scene, paint_outsets_escape_widget_bounds_but_children_remain_clipped)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_object_t root, shadow, child;
    lh_math_rect_t root_bounds, shadow_bounds, child_bounds, viewport;
    scene_paint_state state{};
    paint_state = &state;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&shadow_bounds, 10, 10, 5, 5);
    lh_math_rect_init(&child_bounds, -2, 0, 4, 4);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&shadow, &shadow_bounds);
    lh_ui_object_init(&child, &child_bounds);
    lh_ui_object_set_class(&shadow, &shadow_widget_class);
    lh_ui_object_set_paint_outsets(&shadow, 0, 3, 4, 0);
    lh_ui_object_set_class(&child, &paint_widget_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &shadow));
    ASSERT_TRUE(lh_ui_object_try_add_child(&shadow, &child));
    lh_ui_scene_init(&scene, &root);
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(lh_math_rect_get_x(&state.shadow_clip), 10);
    EXPECT_EQ(lh_math_rect_get_y(&state.shadow_clip), 10);
    EXPECT_EQ(lh_math_rect_get_width(&state.shadow_clip), 8);
    EXPECT_EQ(lh_math_rect_get_height(&state.shadow_clip), 9);
    EXPECT_EQ(lh_math_rect_get_x(&state.clip), 10);
    EXPECT_EQ(lh_math_rect_get_y(&state.clip), 10);
    EXPECT_EQ(lh_math_rect_get_width(&state.clip), 2);
    EXPECT_EQ(lh_math_rect_get_height(&state.clip), 4);
}

TEST(lh_ui_scene, collapsed_parent_hides_descendants_from_paint_and_hit_test)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_object_t root, group, child;
    lh_math_rect_t bounds, viewport;
    scene_paint_state state{};
    paint_state = &state;

    lh_math_rect_init(&bounds, 0, 0, 64, 48);
    lh_ui_object_init(&root, &bounds);
    lh_ui_object_init(&group, &bounds);
    lh_ui_object_init(&child, &bounds);
    lh_ui_object_set_class(&child, &paint_widget_class);
    lh_ui_object_set_focusable(&child, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &group));
    ASSERT_TRUE(lh_ui_object_try_add_child(&group, &child));
    lh_ui_object_set_collapsed(&group, lh_bool_true);
    lh_ui_scene_init(&scene, &root);
    lh_ui_painter_init(&painter, &ops, nullptr);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(state.calls, 0);
    EXPECT_EQ(lh_ui_scene_hit_test(&scene, 4, 4), nullptr);
}

TEST(lh_ui_scene, object_geometry_changes_mark_old_and_new_bounds)
{
    lh_ui_scene_t scene;
    lh_ui_object_t root, child;
    lh_math_rect_t root_bounds, child_bounds, moved, viewport, storage[4];
    lh_ui_damage_t damage;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&child_bounds, 2, 3, 8, 8);
    lh_math_rect_init(&moved, 30, 20, 8, 8);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_damage_init(&damage, storage, 4, &viewport);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&child, &child_bounds);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &child));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_object_set_bounds(&child, &moved);

    ASSERT_EQ(lh_ui_damage_get_size(&damage), 2);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 2);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 0)), 3);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 1)), 30);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 1)), 20);

    lh_ui_damage_clear(&damage);
    lh_ui_object_set_visible(&child, lh_bool_false);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 30);
}

TEST(lh_ui_scene, focus_changes_mark_both_affected_objects)
{
    lh_ui_scene_t scene;
    lh_ui_object_t root, first, second;
    lh_math_rect_t root_bounds, first_bounds, second_bounds, viewport, storage[4];
    lh_ui_damage_t damage;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&first_bounds, 2, 2, 8, 8);
    lh_math_rect_init(&second_bounds, 30, 20, 8, 8);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_damage_init(&damage, storage, 4, &viewport);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&first, &first_bounds);
    lh_ui_object_init(&second, &second_bounds);
    lh_ui_object_set_focusable(&first, lh_bool_true);
    lh_ui_object_set_focusable(&second, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &second));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);

    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, &first));
    lh_ui_damage_clear(&damage);
    ASSERT_TRUE(lh_ui_scene_try_focus_next(&scene));

    ASSERT_EQ(lh_ui_damage_get_size(&damage), 2);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 2);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 1)), 30);
}

TEST(lh_ui_scene, explicit_style_sync_invalidates_objects_that_share_a_style)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_style_t theme, style;
    lh_ui_object_t root, child;
    lh_math_rect_t root_bounds, child_bounds, viewport, storage[2];
    lh_ui_damage_t damage;
    scene_paint_state state{};
    paint_state = &state;

    lh_math_rect_init(&root_bounds, 0, 0, 64, 48);
    lh_math_rect_init(&child_bounds, 20, 10, 8, 8);
    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_damage_init(&damage, storage, 2, &viewport);
    lh_ui_style_init(&theme);
    lh_ui_style_init(&style);
    ASSERT_TRUE(lh_ui_style_try_set_parent(&style, &theme));
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&child, &child_bounds);
    lh_ui_object_set_class(&child, &paint_widget_class);
    lh_ui_object_change_style(&child, &style);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &child));
    lh_ui_scene_init(&scene, &root);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);
    lh_ui_painter_init(&painter, &ops, nullptr);

    lh_ui_style_set_colors(&theme, LH_UI_STYLE_STATE_NORMAL, 0x123456FFu, 0);
    lh_ui_scene_sync_styles(&scene);
    lh_ui_scene_paint_damage(&scene, &painter, &viewport, &damage);

    EXPECT_EQ(state.calls, 1);
    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    EXPECT_EQ(lh_math_rect_get_x(lh_ui_damage_get_rectangle(&damage, 0)), 20);
    EXPECT_EQ(lh_math_rect_get_y(lh_ui_damage_get_rectangle(&damage, 0)), 10);
}

TEST(lh_ui_scene, preserves_clipping_and_sibling_order_after_a_deep_branch)
{
    const lh_ui_painter_ops_t ops = {record_clip, record_fill, ignore_text, nullptr, ignore_image};
    scene_paint_state state{};
    paint_state = &state;
    lh_ui_painter_t painter;
    lh_ui_scene_t scene;
    lh_ui_object_t root, first, second, third, leaf, sibling;
    lh_math_rect_t viewport, bounds, region, dirty_storage[2];
    lh_ui_damage_t damage;

    lh_math_rect_init(&viewport, 0, 0, 64, 48);
    lh_ui_object_init(&root, &viewport);
    lh_math_rect_init(&bounds, 3, 4, 40, 40);
    lh_ui_object_init(&first, &bounds);
    lh_ui_object_change_children_offset(&first, 5, lh_bool_true);
    lh_math_rect_init(&bounds, 2, 3, 24, 30);
    lh_ui_object_init(&second, &bounds);
    lh_ui_object_change_children_offset(&second, -2, lh_bool_false);
    lh_math_rect_init(&bounds, 3, 4, 12, 10);
    lh_ui_object_init(&third, &bounds);
    lh_math_rect_init(&bounds, 2, 2, 20, 10);
    lh_ui_object_init(&leaf, &bounds);
    lh_ui_object_set_class(&leaf, &paint_widget_class);
    lh_math_rect_init(&bounds, 30, 20, 12, 10);
    lh_ui_object_init(&sibling, &bounds);
    lh_ui_object_set_class(&sibling, &paint_widget_class);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &first));
    ASSERT_TRUE(lh_ui_object_try_add_child(&first, &second));
    ASSERT_TRUE(lh_ui_object_try_add_child(&second, &third));
    ASSERT_TRUE(lh_ui_object_try_add_child(&third, &leaf));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &sibling));
    lh_ui_scene_init(&scene, &root);
    lh_ui_painter_init(&painter, &ops, nullptr);
    state.watch_first = &leaf;
    state.watch_second = &sibling;

    lh_math_rect_init(&region, 18, 10, 12, 20);
    lh_ui_damage_init(&damage, dirty_storage, 2, &viewport);
    lh_ui_damage_mark(&damage, &region);
    lh_ui_scene_paint_damage(&scene, &painter, &viewport, &damage);
    EXPECT_EQ(state.first_calls, 1);
    EXPECT_EQ(state.second_calls, 0);
    EXPECT_EQ(lh_math_rect_get_x(&state.bounds), 15);
    EXPECT_EQ(lh_math_rect_get_y(&state.bounds), 11);
    EXPECT_EQ(lh_math_rect_get_x(&state.clip), 18);
    EXPECT_EQ(lh_math_rect_get_width(&state.clip), 7);

    lh_ui_scene_paint(&scene, &painter, &viewport);
    EXPECT_EQ(state.first_calls, 2);
    EXPECT_EQ(state.second_calls, 1);
    EXPECT_EQ(lh_math_rect_get_x(&state.bounds), 30);
    EXPECT_EQ(lh_math_rect_get_y(&state.bounds), 20);
}
