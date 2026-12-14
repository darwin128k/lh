/**
 * @file scene.cpp
 * @brief Tests for the OS-free UI scene.
 */

#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/ui/scene.h>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_input_event_t
pointer(lh_input_kind_t kind, int x, int y)
{
    lh_input_event_t event;
    lh_input_event_init_pointer(&event, kind, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(x),
                                lh_input_coord_from_int(y), 0U);
    return event;
}

lh_input_event_t
navigate(int dx, int dy)
{
    lh_input_event_t event;
    lh_input_event_init(&event, lh_input_kind_navigate, lh_input_device_kind_keyboard, 0U);
    lh_input_event_set_delta(&event, dx, dy);
    return event;
}

lh_input_event_t
activate()
{
    lh_input_event_t event;
    lh_input_event_init(&event, lh_input_kind_activate, lh_input_device_kind_keyboard, 0U);
    return event;
}

struct activation_record
{
    int calls;
};

lh_void
record_activation(lh_ui_button_t *, lh_u32_t, lh_ptr context)
{
    ++static_cast<activation_record *>(context)->calls;
}

} // namespace

TEST(ui_scene, routes_overlap_pointer_and_click_to_the_topmost_button)
{
    lh_ui_button_t bottom;
    lh_ui_button_t top;
    const lh_math_rect_t bounds = rect(10, 10, 40, 40);
    lh_ui_button_init(&bottom, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&top, &bounds, 4U, 5U, 6U);
    activation_record bottom_record{0};
    activation_record top_record{0};
    lh_ui_button_set_activate(&bottom, record_activation, &bottom_record);
    lh_ui_button_set_activate(&top, record_activation, &top_record);
    lh_ui_button_t *buttons[] = {&bottom, &top};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 2U);

    auto move = pointer(lh_input_kind_pointer_move, 20, 20);
    lh_math_rect_t damage;
    EXPECT_TRUE(lh_ui_scene_try_handle(&scene, &move, &damage));
    EXPECT_EQ(lh_ui_button_get_state(&bottom), lh_ui_button_state_idle);
    EXPECT_EQ(lh_ui_button_get_state(&top), lh_ui_button_state_hover);

    auto click = pointer(lh_input_kind_click, 20, 20);
    EXPECT_FALSE(lh_ui_scene_try_handle(&scene, &click, &damage));
    EXPECT_EQ(bottom_record.calls, 0);
    EXPECT_EQ(top_record.calls, 1);
}

TEST(ui_scene, navigation_wraps_and_moves_the_active_flag)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    lh_ui_button_t third;
    const lh_math_rect_t bounds = rect(0, 0, 10, 10);
    lh_ui_button_init(&first, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&second, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&third, &bounds, 1U, 2U, 3U);
    lh_ui_button_t *buttons[] = {&first, &second, &third};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 3U);
    lh_math_rect_t damage;

    auto right = navigate(1, 0);
    EXPECT_TRUE(lh_ui_scene_try_handle(&scene, &right, &damage));
    EXPECT_EQ(lh_ui_scene_get_active(&scene), 0);
    EXPECT_TRUE(lh_ui_button_is_active(&first));
    auto right_again = navigate(1, 0);
    lh_ui_scene_try_handle(&scene, &right_again, &damage);
    auto right_wrap = navigate(1, 0);
    lh_ui_scene_try_handle(&scene, &right_wrap, &damage);
    EXPECT_EQ(lh_ui_scene_get_active(&scene), 2);
    EXPECT_TRUE(lh_ui_button_is_active(&third));
    EXPECT_FALSE(lh_ui_button_is_active(&first));
    auto left_wrap = navigate(-1, 0);
    lh_ui_scene_try_handle(&scene, &left_wrap, &damage);
    EXPECT_EQ(lh_ui_scene_get_active(&scene), 1);
    EXPECT_TRUE(lh_ui_button_is_active(&second));
    EXPECT_FALSE(lh_ui_button_is_active(&third));
}

TEST(ui_scene, activate_reaches_only_the_active_button)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    const lh_math_rect_t bounds = rect(0, 0, 10, 10);
    lh_ui_button_init(&first, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&second, &bounds, 1U, 2U, 3U);
    activation_record first_record{0};
    activation_record second_record{0};
    lh_ui_button_set_activate(&first, record_activation, &first_record);
    lh_ui_button_set_activate(&second, record_activation, &second_record);
    lh_ui_button_t *buttons[] = {&first, &second};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 2U);
    lh_math_rect_t damage;
    auto right = navigate(1, 0);
    lh_ui_scene_try_handle(&scene, &right, &damage);
    auto event = activate();
    EXPECT_FALSE(lh_ui_scene_try_handle(&scene, &event, &damage));
    EXPECT_EQ(first_record.calls, 1);
    EXPECT_EQ(second_record.calls, 0);
}

TEST(ui_scene, damage_unions_buttons_changed_by_window_leave)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    const lh_math_rect_t first_rect = rect(0, 0, 20, 20);
    const lh_math_rect_t second_rect = rect(30, 10, 20, 20);
    lh_ui_button_init(&first, &first_rect, 1U, 2U, 3U);
    lh_ui_button_init(&second, &second_rect, 1U, 2U, 3U);
    lh_ui_button_t *buttons[] = {&first, &second};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 2U);
    lh_math_rect_t damage;
    auto enter = pointer(lh_input_kind_pointer_enter, 10, 10);
    lh_ui_scene_try_handle(&scene, &enter, &damage);
    auto move = pointer(lh_input_kind_pointer_move, 40, 20);
    lh_ui_scene_try_handle(&scene, &move, &damage);
    const lh_math_rect_t expected = rect(0, 0, 50, 30);
    auto leave = pointer(lh_input_kind_pointer_leave, 100, 100);
    EXPECT_TRUE(lh_ui_scene_try_handle(&scene, &leave, &damage));
    EXPECT_TRUE(lh_math_rect_equals(&damage, &expected));
}

TEST(ui_scene, paints_all_buttons_in_one_chunk)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    const lh_math_rect_t bounds = rect(0, 0, 10, 10);
    lh_ui_button_init(&first, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&second, &bounds, 4U, 5U, 6U);
    lh_ui_button_t *buttons[] = {&first, &second};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 2U);
    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_ui_scene_paint(&scene, &canvas);
    EXPECT_GT(lh_array_get_size(&list), 0U);
    lh_array_deinit(&list);
}
