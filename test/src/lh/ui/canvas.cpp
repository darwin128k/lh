#include <lh/ui/canvas.h>
#include <lh/ui/scene.h>

#include <gtest/gtest.h>

struct canvas_state
{
    lh_math_rect_t bounds;
    lh_math_rect_t clip;
    lh_u32_t color = 0;
    lh_u8_t draws = 0;
    lh_bool_t focused = lh_bool_false;
};

static void
set_clip(void *context, const lh_math_rect_t *clip)
{
    auto *state = static_cast<canvas_state *>(context);
    lh_math_rect_init(&state->clip, lh_math_rect_get_x(clip), lh_math_rect_get_y(clip),
                   lh_math_rect_get_width(clip), lh_math_rect_get_height(clip));
}

static void
fill_rect(void *context, const lh_math_rect_t *bounds, lh_u32_t rgba)
{
    auto *state = static_cast<canvas_state *>(context);
    lh_math_rect_init(&state->bounds, lh_math_rect_get_x(bounds), lh_math_rect_get_y(bounds),
                   lh_math_rect_get_width(bounds), lh_math_rect_get_height(bounds));
    state->color = rgba;
    ++state->draws;
}

static void
draw_canvas(void *context, lh_ui_painter_t *painter, const lh_math_rect_t *bounds, lh_bool_t focused)
{
    auto *state = static_cast<canvas_state *>(context);
    state->focused = focused;
    lh_ui_painter_fill_rect(painter, bounds, 0x294867FFu);
}

TEST(lh_ui_canvas, exposes_level_one_accessors_for_callback_state)
{
    lh_ui_canvas_t canvas;
    lh_math_rect_t bounds;
    canvas_state first{}, second{};
    lh_math_rect_init(&bounds, 0, 0, 8, 8);
    lh_ui_canvas_init(&canvas, &bounds, draw_canvas, &first);

    EXPECT_EQ(lh_ui_canvas_get_draw(&canvas), draw_canvas);
    EXPECT_EQ(lh_ui_canvas_get_context(&canvas), &first);
    lh_ui_canvas_set_draw_callback(&canvas, nullptr);
    lh_ui_canvas_set_context(&canvas, &second);
    EXPECT_EQ(lh_ui_canvas_get_draw(&canvas), nullptr);
    EXPECT_EQ(lh_ui_canvas_get_context(&canvas), &second);
}

TEST(lh_ui_canvas, draws_through_shared_painter_with_scene_clip_and_focus)
{
    const lh_ui_painter_ops_t ops = {set_clip, fill_rect, nullptr, nullptr, nullptr};
    lh_ui_object_t root;
    lh_ui_canvas_t canvas;
    lh_ui_scene_t scene;
    lh_ui_painter_t painter;
    lh_math_rect_t root_bounds, bounds, viewport;
    canvas_state state{};

    lh_math_rect_init(&root_bounds, 0, 0, 20, 20);
    lh_math_rect_init(&bounds, 10, 12, 24, 16);
    lh_math_rect_init(&viewport, 0, 0, 20, 20);
    lh_ui_object_init(&root, &root_bounds);
    lh_ui_canvas_init(&canvas, &bounds, draw_canvas, &state);
    lh_ui_object_set_focusable(lh_ui_canvas_get_object_mut(&canvas), lh_bool_true);
    ASSERT_TRUE(lh_ui_object_try_add_child(&root, lh_ui_canvas_get_object_mut(&canvas)));
    lh_ui_scene_init(&scene, &root);
    ASSERT_TRUE(lh_ui_scene_try_set_focus(&scene, lh_ui_canvas_get_object_mut(&canvas)));
    lh_ui_painter_init(&painter, &ops, &state);

    lh_ui_scene_paint(&scene, &painter, &viewport);

    EXPECT_EQ(state.draws, 1);
    EXPECT_TRUE(state.focused);
    EXPECT_EQ(lh_math_rect_get_x(&state.bounds), 10);
    EXPECT_EQ(lh_math_rect_get_y(&state.bounds), 12);
    EXPECT_EQ(lh_math_rect_get_width(&state.bounds), 24);
    EXPECT_EQ(lh_math_rect_get_height(&state.bounds), 16);
    EXPECT_EQ(lh_math_rect_get_x(&state.clip), 10);
    EXPECT_EQ(lh_math_rect_get_y(&state.clip), 12);
    EXPECT_EQ(lh_math_rect_get_width(&state.clip), 10);
    EXPECT_EQ(lh_math_rect_get_height(&state.clip), 8);
    EXPECT_EQ(state.color, 0x294867FFu);
}

TEST(lh_ui_canvas, replacing_draw_callback_invalidates_its_bounds)
{
    lh_ui_canvas_t canvas;
    lh_ui_damage_t damage;
    lh_math_rect_t bounds, viewport, dirty_rectangle;
    lh_ui_canvas_draw_cb original = draw_canvas;
    canvas_state state{};
    lh_math_rect_init(&bounds, 3, 5, 20, 10);
    lh_math_rect_init(&viewport, 0, 0, 256, 240);
    lh_ui_canvas_init(&canvas, &bounds, original, &state);
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, lh_ui_canvas_get_object_mut(&canvas));
    lh_ui_damage_init(&damage, &dirty_rectangle, 1, &viewport);
    lh_ui_scene_set_damage(&scene, &damage);
    lh_ui_damage_clear(&damage);

    lh_ui_canvas_change_draw(&canvas, nullptr, nullptr);

    ASSERT_EQ(lh_ui_damage_get_size(&damage), 1);
    const lh_math_rect_t *dirty = lh_ui_damage_get_rectangle(&damage, 0);
    EXPECT_EQ(lh_math_rect_get_x(dirty), 3);
    EXPECT_EQ(lh_math_rect_get_y(dirty), 5);
    EXPECT_EQ(lh_math_rect_get_width(dirty), 20);
    EXPECT_EQ(lh_math_rect_get_height(dirty), 10);
}
