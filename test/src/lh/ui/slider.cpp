#include <lh/ui/slider.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

#include <vector>

namespace
{
struct fill_entry
{
    lh_math_rect_t bounds;
    lh_u32_t color;
};

void
capture_fill(void *context, const lh_math_rect_t *bounds, lh_u32_t color)
{
    static_cast<std::vector<fill_entry> *>(context)->push_back({*bounds, color});
}

struct changed_state
{
    int calls = 0;
    lh_u16_t value = 0;
};

void
on_changed(void *context, lh_ui_slider_t *, lh_u16_t value)
{
    auto *state = static_cast<changed_state *>(context);
    ++state->calls;
    state->value = value;
}
} // namespace

TEST(lh_ui_slider, paints_track_fill_and_thumb_from_range)
{
    const lh_ui_painter_ops_t ops{nullptr, capture_fill, nullptr, nullptr, nullptr};
    lh_ui_style_t style;
    std::vector<fill_entry> fills;
    lh_ui_style_init(&style);
    lh_ui_style_t track_style;
    lh_ui_style_init(&track_style);
    lh_ui_style_t thumb_style;
    lh_ui_style_init(&thumb_style);
    lh_ui_style_set_colors(&track_style, LH_UI_STYLE_STATE_NORMAL, 0xFFFFFFFFu, 0x202020FFu);
    lh_ui_style_set_colors(&thumb_style, LH_UI_STYLE_STATE_NORMAL, 0u, 0xFFFFFFFFu);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 20, 100, 16);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &bounds, &style);
    lh_ui_slider_set_track_style(&slider, &track_style);
    lh_ui_slider_set_thumb_style(&slider, &thumb_style);
    lh_ui_slider_change_value(&slider, 50);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &fills);

    lh_ui_slider_paint(lh_ui_slider_get_object_mut(&slider), &painter, &bounds, lh_bool_false);
    ASSERT_EQ(fills.size(), 3u);
    EXPECT_EQ(fills[0].color, 0x202020FFu);
    EXPECT_EQ(lh_math_rect_get_x(&fills[0].bounds), 14);
    EXPECT_EQ(lh_math_rect_get_width(&fills[0].bounds), 92);
    EXPECT_EQ(fills[1].color, 0xFFFFFFFFu);
    EXPECT_EQ(lh_math_rect_get_width(&fills[1].bounds), 46);
    EXPECT_EQ(fills[2].color, 0xFFFFFFFFu);
    EXPECT_EQ(lh_math_rect_get_x(&fills[2].bounds), 56);
    EXPECT_EQ(lh_math_rect_get_width(&fills[2].bounds), 8);
}

/* The slider is a box first: its own background under the parts, and the parts in
   the content left inside its border and padding. Without part styles only the box
   is painted. */
TEST(lh_ui_slider, paints_its_box_then_the_parts_inside_it)
{
    const lh_ui_painter_ops_t ops{nullptr, capture_fill, nullptr, nullptr, nullptr};
    lh_ui_style_t style;
    std::vector<fill_entry> fills;
    lh_ui_style_init(&style);
    lh_ui_style_t track_style;
    lh_ui_style_init(&track_style);
    lh_ui_style_set_colors(&style, LH_UI_STYLE_STATE_NORMAL, 0u, 0x101010FFu);
    lh_ui_style_set_padding(&style, 0, 10, 0, 10);
    lh_ui_style_set_colors(&track_style, LH_UI_STYLE_STATE_NORMAL, 0u, 0x202020FFu);
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 10, 20, 100, 16);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &bounds, &style);
    lh_ui_painter_t painter;
    lh_ui_painter_init(&painter, &ops, &fills);

    lh_ui_slider_paint(lh_ui_slider_get_object_mut(&slider), &painter, &bounds, lh_bool_false);
    ASSERT_EQ(fills.size(), 1u);
    EXPECT_EQ(fills[0].color, 0x101010FFu);

    fills.clear();
    lh_ui_slider_change_track_style(&slider, &track_style);
    EXPECT_EQ(lh_ui_slider_get_track_style(&slider), &track_style);
    lh_ui_slider_paint(lh_ui_slider_get_object_mut(&slider), &painter, &bounds, lh_bool_false);
    ASSERT_EQ(fills.size(), 2u);
    EXPECT_EQ(fills[1].color, 0x202020FFu);
    /* 80 pixels of content from x 20, the thumb's half (4) in from either end. */
    EXPECT_EQ(lh_math_rect_get_x(&fills[1].bounds), 24);
    EXPECT_EQ(lh_math_rect_get_width(&fills[1].bounds), 72);
}

/* The pointer is measured in the content, as the parts are painted there: with 10
   pixels of padding at either end, the ends of the travel are 10 pixels in. */
TEST(lh_ui_slider, the_pointer_follows_the_thumb_inside_the_padding)
{
    lh_math_rect_t root_bounds, slider_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 160, 80);
    lh_math_rect_init(&slider_bounds, 10, 20, 100, 16);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_style_t style;
    lh_ui_style_init(&style);
    lh_ui_style_set_padding(&style, 0, 10, 0, 10);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &slider_bounds, &style);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_slider_get_object_mut(&slider)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);

    /* Content from x 20 to 100: the thumb's centre runs from 24 to 96. */
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_DOWN, 96, 28));
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 100);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 60, 28));
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 50);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_MOVE, 24, 28));
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 0);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 1, LH_UI_POINTER_UP, 24, 28));
}

TEST(lh_ui_slider, directional_input_adjusts_value_and_keeps_focus)
{
    lh_math_rect_t bounds, root_bounds, next_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 200, 80);
    lh_math_rect_init(&bounds, 0, 0, 100, 16);
    lh_math_rect_init(&next_bounds, 120, 0, 10, 10);
    lh_ui_object_t root, next;
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_object_init(&next, &next_bounds);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &bounds, nullptr);
    lh_ui_slider_set_range(&slider, 10, 20);
    lh_ui_slider_set_step_v(&slider, 3);
    lh_ui_object_set_focusable(&next, lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_slider_get_object_mut(&slider)));
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, &next));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_slider_get_object_mut(&slider)));

    lh_ui_input_t input;
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 13);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_slider_get_object_mut(&slider));

    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_LEFT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 10);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_slider_get_object_mut(&slider));

    lh_ui_slider_change_vertical(&slider, lh_bool_true);
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_UP);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 13);
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &next);

    lh_ui_scene_set_navigation_mode_v(&scene, LH_UI_SCENE_NAVIGATION_SPATIAL);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_slider_get_object_mut(&slider)));
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_UP);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 16);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), lh_ui_slider_get_object_mut(&slider));
    lh_ui_input_init(&input);
    lh_ui_input_set_pressed(&input, LH_UI_INPUT_RIGHT);
    lh_ui_scene_update(&scene, &input);
    EXPECT_EQ(lh_ui_scene_get_focused(&scene), &next);
}

TEST(lh_ui_slider, pointer_capture_updates_value_and_notifies_only_on_change)
{
    lh_math_rect_t root_bounds, slider_bounds;
    lh_math_rect_init(&root_bounds, 0, 0, 160, 80);
    lh_math_rect_init(&slider_bounds, 10, 20, 100, 16);
    lh_ui_object_t root;
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &slider_bounds, nullptr);
    changed_state state;
    lh_ui_slider_bind_changed(&slider, on_changed, &state);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_slider_get_object_mut(&slider)));
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, &root);

    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_DOWN, 109, 28));
    EXPECT_TRUE(lh_ui_slider_is_dragging(&slider));
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 100);
    EXPECT_EQ(state.calls, 1);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_MOVE, 14, 28));
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 0);
    EXPECT_EQ(state.calls, 2);
    EXPECT_TRUE(lh_ui_scene_try_pointer_event(&scene, 4, LH_UI_POINTER_UP, 14, 28));
    EXPECT_FALSE(lh_ui_slider_is_dragging(&slider));
}

TEST(lh_ui_slider, range_clamps_value_and_preserves_full_u16_domain)
{
    lh_math_rect_t bounds;
    lh_math_rect_init(&bounds, 0, 0, 32, 8);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &bounds, nullptr);
    lh_ui_slider_set_range(&slider, 100, 50);
    EXPECT_EQ(lh_ui_slider_get_minimum(&slider), 100);
    EXPECT_EQ(lh_ui_slider_get_maximum(&slider), 100);
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 100);
    lh_ui_slider_set_range(&slider, 0, 65535);
    lh_ui_slider_change_value(&slider, 65535);
    EXPECT_EQ(lh_ui_slider_get_value(&slider), 65535);
}
