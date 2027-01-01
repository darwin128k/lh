/**
 * @file scene.c
 * @brief Tests for the OS-free UI scene.
 */

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/ui/scene.h>

lh_math_rect_t
scene_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_input_event_t
scene_pointer(lh_input_kind_t kind, int x, int y)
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
activate(lh_void)
{
    lh_input_event_t event;
    lh_input_event_init(&event, lh_input_kind_activate, lh_input_device_kind_keyboard, 0U);
    return event;
}

struct activation_record
{
    int calls;
};

typedef struct activation_record activation_record_t;

lh_void
scene_record_activation(lh_ui_button_t *unused, lh_u32_t unused_2, lh_ptr context)
{
    (lh_void) unused;
    (lh_void) unused_2;
    ++((activation_record_t *)context)->calls;
}

lh_void
ui_scene_routes_overlap_pointer_and_click_to_the_topmost_button(lh_test_t *test)
{
    lh_ui_button_t bottom;
    lh_ui_button_t top;
    const lh_math_rect_t bounds = scene_rect(10, 10, 40, 40);
    lh_ui_button_init(&bottom, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&top, &bounds, 4U, 5U, 6U);
    activation_record_t bottom_record = {0};
    activation_record_t top_record = {0};
    lh_ui_button_set_activate(&bottom, scene_record_activation, &bottom_record);
    lh_ui_button_set_activate(&top, scene_record_activation, &top_record);
    lh_ui_button_t *buttons[] = {&bottom, &top};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 2U);

    lh_input_event_t move = scene_pointer(lh_input_kind_pointer_move, 20, 20);
    lh_math_rect_t damage;
    lh_test_check(test, lh_ui_scene_try_handle(&scene, &move, &damage));
    lh_test_check_eq(test, lh_ui_button_get_state(&bottom), lh_ui_button_state_idle);
    lh_test_check_eq(test, lh_ui_button_get_state(&top), lh_ui_button_state_hover);

    lh_input_event_t click = scene_pointer(lh_input_kind_click, 20, 20);
    lh_test_check(test, !lh_ui_scene_try_handle(&scene, &click, &damage));
    lh_test_check_eq(test, bottom_record.calls, 0);
    lh_test_check_eq(test, top_record.calls, 1);
}

lh_void
ui_scene_navigation_wraps_and_moves_the_active_flag(lh_test_t *test)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    lh_ui_button_t third;
    const lh_math_rect_t bounds = scene_rect(0, 0, 10, 10);
    lh_ui_button_init(&first, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&second, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&third, &bounds, 1U, 2U, 3U);
    lh_ui_button_t *buttons[] = {&first, &second, &third};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 3U);
    lh_math_rect_t damage;

    lh_input_event_t right = navigate(1, 0);
    lh_test_check(test, lh_ui_scene_try_handle(&scene, &right, &damage));
    lh_test_check_eq(test, lh_ui_scene_get_active(&scene), 0);
    lh_test_check(test, lh_ui_button_is_active(&first));
    lh_input_event_t right_again = navigate(1, 0);
    lh_ui_scene_try_handle(&scene, &right_again, &damage);
    lh_input_event_t right_wrap = navigate(1, 0);
    lh_ui_scene_try_handle(&scene, &right_wrap, &damage);
    lh_test_check_eq(test, lh_ui_scene_get_active(&scene), 2);
    lh_test_check(test, lh_ui_button_is_active(&third));
    lh_test_check(test, !lh_ui_button_is_active(&first));
    lh_input_event_t left_wrap = navigate(-1, 0);
    lh_ui_scene_try_handle(&scene, &left_wrap, &damage);
    lh_test_check_eq(test, lh_ui_scene_get_active(&scene), 1);
    lh_test_check(test, lh_ui_button_is_active(&second));
    lh_test_check(test, !lh_ui_button_is_active(&third));
}

lh_void
ui_scene_activate_reaches_only_the_active_button(lh_test_t *test)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    const lh_math_rect_t bounds = scene_rect(0, 0, 10, 10);
    lh_ui_button_init(&first, &bounds, 1U, 2U, 3U);
    lh_ui_button_init(&second, &bounds, 1U, 2U, 3U);
    activation_record_t first_record = {0};
    activation_record_t second_record = {0};
    lh_ui_button_set_activate(&first, scene_record_activation, &first_record);
    lh_ui_button_set_activate(&second, scene_record_activation, &second_record);
    lh_ui_button_t *buttons[] = {&first, &second};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 2U);
    lh_math_rect_t damage;
    lh_input_event_t right = navigate(1, 0);
    lh_ui_scene_try_handle(&scene, &right, &damage);
    lh_input_event_t event = activate();
    lh_test_check(test, !lh_ui_scene_try_handle(&scene, &event, &damage));
    lh_test_check_eq(test, first_record.calls, 1);
    lh_test_check_eq(test, second_record.calls, 0);
}

lh_void
ui_scene_damage_unions_buttons_changed_by_window_leave(lh_test_t *test)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    const lh_math_rect_t first_rect = scene_rect(0, 0, 20, 20);
    const lh_math_rect_t second_rect = scene_rect(30, 10, 20, 20);
    lh_ui_button_init(&first, &first_rect, 1U, 2U, 3U);
    lh_ui_button_init(&second, &second_rect, 1U, 2U, 3U);
    lh_ui_button_t *buttons[] = {&first, &second};
    lh_ui_scene_t scene;
    lh_ui_scene_init(&scene, buttons, 2U);
    lh_math_rect_t damage;
    lh_input_event_t enter = scene_pointer(lh_input_kind_pointer_enter, 10, 10);
    lh_ui_scene_try_handle(&scene, &enter, &damage);
    lh_input_event_t move = scene_pointer(lh_input_kind_pointer_move, 40, 20);
    lh_ui_scene_try_handle(&scene, &move, &damage);
    const lh_math_rect_t expected = scene_rect(0, 0, 50, 30);
    lh_input_event_t leave = scene_pointer(lh_input_kind_pointer_leave, 100, 100);
    lh_test_check(test, lh_ui_scene_try_handle(&scene, &leave, &damage));
    lh_test_check(test, lh_math_rect_equals(&damage, &expected));
}

lh_void
ui_scene_paints_all_buttons_in_one_chunk(lh_test_t *test)
{
    lh_ui_button_t first;
    lh_ui_button_t second;
    const lh_math_rect_t bounds = scene_rect(0, 0, 10, 10);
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
    lh_test_check_gt(test, lh_array_get_size(&list), 0U);
    lh_array_deinit(&list);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_scene, routes_overlap_pointer_and_click_to_the_topmost_button),
    lh_test_entry_of(ui_scene, navigation_wraps_and_moves_the_active_flag),
    lh_test_entry_of(ui_scene, activate_reaches_only_the_active_button),
    lh_test_entry_of(ui_scene, damage_unions_buttons_changed_by_window_leave),
    lh_test_entry_of(ui_scene, paints_all_buttons_in_one_chunk),
};

const lh_test_list_t lh_ui_scene_tests = lh_test_list_initializer(entries);
