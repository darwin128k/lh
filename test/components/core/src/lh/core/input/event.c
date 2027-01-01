/**
 * @file event.c
 * @brief ::lh_input_event_t: each way of building one, and every accessor.
 */

#include <lh/core/input/event.h>
#include <lh/core/input/event/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
input_event_initializer_follows_the_field_order(lh_test_t *test)
{
    const lh_input_event_t event = lh_input_event_initializer(
        lh_input_kind_pointer_down, lh_input_device_kind_touch, 3U, 2U, lh_input_button_primary,
        0x2U, lh_input_coord_from_int(10), lh_input_coord_from_int(20), 5, -6, lh_input_axis_left_x,
        7, lh_key_tab, 8U, 9U, LH_INPUT_MODS_SHIFT, 1000U, 1U, LH_INPUT_FLAG_PRIMARY);

    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_pointer_down);
    lh_test_check_eq(test, lh_input_event_get_device_kind(&event), lh_input_device_kind_touch);
    lh_test_check_eq(test, lh_input_event_get_device(&event), 3U);
    lh_test_check_eq(test, lh_input_event_get_pointer(&event), 2U);
    lh_test_check_eq(test, lh_input_event_get_button(&event), lh_input_button_primary);
    lh_test_check_eq(test, lh_input_event_get_buttons(&event), 0x2U);
    lh_test_check_eq(test, lh_input_event_get_x(&event), 2560);
    lh_test_check_eq(test, lh_input_event_get_y(&event), 5120);
    lh_test_check_eq(test, lh_input_event_get_dx(&event), 5);
    lh_test_check_eq(test, lh_input_event_get_dy(&event), -6);
    lh_test_check_eq(test, lh_input_event_get_axis(&event), lh_input_axis_left_x);
    lh_test_check_eq(test, lh_input_event_get_value(&event), 7);
    lh_test_check_eq(test, lh_input_event_get_key(&event), lh_key_tab);
    lh_test_check_eq(test, lh_input_event_get_scancode(&event), 8U);
    lh_test_check_eq(test, lh_input_event_get_code(&event), 9U);
    lh_test_check_eq(test, lh_input_event_get_mods(&event), LH_INPUT_MODS_SHIFT);
    lh_test_check_eq(test, lh_input_event_get_time(&event), 1000U);
    lh_test_check_eq(test, lh_input_event_get_count(&event), 1U);
    lh_test_check_eq(test, lh_input_event_get_flags(&event), LH_INPUT_FLAG_PRIMARY);
}

lh_void
input_event_empty_initializer_matches_init(lh_test_t *test)
{
    const lh_input_event_t empty = lh_input_event_empty_initializer();
    lh_input_event_t event;

    lh_input_event_init(&event, lh_input_kind_none, lh_input_device_kind_none, 0U);
    lh_test_check_eq(test, lh_input_event_get_kind(&empty), lh_input_event_get_kind(&event));
    lh_test_check_eq(test, lh_input_event_get_device_kind(&empty),
                     lh_input_event_get_device_kind(&event));
    lh_test_check_eq(test, lh_input_event_get_button(&empty), lh_input_event_get_button(&event));
    lh_test_check_eq(test, lh_input_event_get_buttons(&empty), lh_input_event_get_buttons(&event));
    lh_test_check_eq(test, lh_input_event_get_x(&empty), lh_input_event_get_x(&event));
    lh_test_check_eq(test, lh_input_event_get_axis(&empty), lh_input_event_get_axis(&event));
    lh_test_check_eq(test, lh_input_event_get_key(&empty), lh_input_event_get_key(&event));
    lh_test_check_eq(test, lh_input_event_get_mods(&empty), lh_input_event_get_mods(&event));
    lh_test_check_eq(test, lh_input_event_get_time(&empty), lh_input_event_get_time(&event));
    lh_test_check_eq(test, lh_input_event_get_count(&empty), lh_input_event_get_count(&event));
    lh_test_check_eq(test, lh_input_event_get_flags(&empty), lh_input_event_get_flags(&event));
}

lh_void
input_event_pointer_zero_is_primary_and_others_are_not(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init_pointer(&event, lh_input_kind_pointer_up, lh_input_device_kind_mouse, 0U,
                                lh_input_button_secondary, lh_input_coord_from_int(-1), 384, 42U);
    lh_test_check(test, lh_input_event_is_pointer(&event));
    lh_test_check(test, lh_input_event_is_primary(&event));
    lh_test_check(test, !lh_input_event_is_keyboard(&event));
    lh_test_check_eq(test, lh_input_coord_to_int(lh_input_event_get_x(&event)), -1);
    lh_test_check_eq(test, lh_input_coord_to_int(lh_input_event_get_y(&event)), 1);
    lh_test_check_eq(test, lh_input_event_get_button(&event), lh_input_button_secondary);
    lh_test_check_eq(test, lh_input_event_get_time(&event), 42U);

    lh_input_event_init_pointer(&event, lh_input_kind_pointer_down, lh_input_device_kind_touch, 1U,
                                lh_input_button_primary, 0, 0, 0U);
    lh_test_check(test, !lh_input_event_is_primary(&event));
}

lh_void
input_event_wheel_is_a_mouse_pointer_event_in_notch_units(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init_wheel(&event, 0, 0, 0, -LH_INPUT_WHEEL_NOTCH, 7U);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_wheel);
    lh_test_check_eq(test, lh_input_event_get_device_kind(&event), lh_input_device_kind_mouse);
    lh_test_check_eq(test, lh_input_event_get_dy(&event), -120);
    lh_test_check(test, lh_input_event_is_pointer(&event));
}

lh_void
input_event_key_carries_direction_repeat_and_scancode(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init_key(&event, lh_key_enter, lh_bool_true, lh_bool_true, 0x0DU, 5U);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_key_down);
    lh_test_check_eq(test, lh_input_event_get_device_kind(&event), lh_input_device_kind_keyboard);
    lh_test_check(test, lh_input_event_is_repeat(&event));
    lh_test_check(test, lh_input_event_is_keyboard(&event));
    lh_test_check(test, lh_input_event_is_key_down(&event, lh_key_enter));
    lh_test_check(test, !lh_input_event_is_key_down(&event, lh_key_tab));
    lh_test_check_eq(test, lh_input_event_get_scancode(&event), 0x0DU);

    lh_input_event_init_key(&event, lh_key_enter, lh_bool_false, lh_bool_false, 0U, 6U);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_key_up);
    lh_test_check(test, !lh_input_event_is_repeat(&event));
    lh_test_check(test, !lh_input_event_is_key_down(&event, lh_key_enter));
}

lh_void
input_event_text_carries_the_code_point(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init_text(&event, 0x1F600U, 1U);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_text);
    lh_test_check_eq(test, lh_input_event_get_code(&event), 0x1F600U);
    lh_test_check(test, lh_input_event_is_keyboard(&event));
}

lh_void
input_event_controller_button_and_axis(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init_controller_button(&event, 2U, lh_input_button_south, lh_bool_true, 3U);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_controller_button_down);
    lh_test_check_eq(test, lh_input_event_get_device(&event), 2U);
    lh_test_check_eq(test, lh_input_event_get_button(&event), lh_input_button_south);
    lh_test_check(test, lh_input_event_is_controller(&event));
    lh_test_check(test, !lh_input_event_is_pointer(&event));

    lh_input_event_init_controller_button(&event, 2U, lh_input_button_south, lh_bool_false, 4U);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_controller_button_up);

    lh_input_event_init_controller_axis(&event, 1U, lh_input_axis_trigger_left, 32767, 5U);
    lh_test_check_eq(test, lh_input_event_get_kind(&event), lh_input_kind_controller_axis);
    lh_test_check_eq(test, lh_input_event_get_axis(&event), lh_input_axis_trigger_left);
    lh_test_check_eq(test, lh_input_event_get_value(&event), 32767);
    lh_test_check(test, lh_input_event_is_controller(&event));
}

lh_void
input_event_setters_and_flag_queries(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init(&event, lh_input_kind_click, lh_input_device_kind_mouse, 9U);
    lh_input_event_set_mods(&event, LH_INPUT_MODS_SHIFT | LH_INPUT_MODS_CONTROL);
    lh_input_event_set_buttons(&event, lh_input_button_to_mask(lh_input_button_middle));
    lh_input_event_set_device(&event, 4U);
    lh_input_event_set_count(&event, 2U);
    lh_input_event_set_delta(&event, 3, -4);
    lh_input_event_set_flags(&event, LH_INPUT_FLAG_SYNTHESIZED | LH_INPUT_FLAG_CANCELLED);

    lh_test_check(test, lh_input_event_has_mods(&event, LH_INPUT_MODS_SHIFT));
    lh_test_check(test,
                  lh_input_event_has_mods(&event, LH_INPUT_MODS_SHIFT | LH_INPUT_MODS_CONTROL));
    lh_test_check(test, !lh_input_event_has_mods(&event, LH_INPUT_MODS_ALT));
    lh_test_check_eq(test, lh_input_event_get_buttons(&event), 0x8U);
    lh_test_check_eq(test, lh_input_event_get_device(&event), 4U);
    lh_test_check_eq(test, lh_input_event_get_count(&event), 2U);
    lh_test_check_eq(test, lh_input_event_get_dx(&event), 3);
    lh_test_check_eq(test, lh_input_event_get_dy(&event), -4);
    lh_test_check(test, lh_input_event_has_flag(&event, LH_INPUT_FLAG_SYNTHESIZED));
    lh_test_check(test, !lh_input_event_has_flag(&event, LH_INPUT_FLAG_REPEAT));
    lh_test_check(test, lh_input_event_is_synthesized(&event));
    lh_test_check(test, lh_input_event_is_cancelled(&event));
    lh_test_check(test, !lh_input_event_is_repeat(&event));
    lh_test_check(test, !lh_input_event_is_primary(&event));
    lh_test_check(test, lh_input_event_is_pointer(&event));
}

lh_void
input_event_focus_and_devices_are_neither_pointer_nor_keyboard(lh_test_t *test)
{
    lh_input_event_t event;

    lh_input_event_init(&event, lh_input_kind_focus_out, lh_input_device_kind_none, 0U);
    lh_test_check(test, !lh_input_event_is_pointer(&event));
    lh_test_check(test, !lh_input_event_is_keyboard(&event));
    lh_test_check(test, !lh_input_event_is_controller(&event));
    lh_input_event_init(&event, lh_input_kind_navigate, lh_input_device_kind_none, 0U);
    lh_test_check(test, !lh_input_event_is_pointer(&event));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(input_event, initializer_follows_the_field_order),
    lh_test_entry_of(input_event, empty_initializer_matches_init),
    lh_test_entry_of(input_event, pointer_zero_is_primary_and_others_are_not),
    lh_test_entry_of(input_event, wheel_is_a_mouse_pointer_event_in_notch_units),
    lh_test_entry_of(input_event, key_carries_direction_repeat_and_scancode),
    lh_test_entry_of(input_event, text_carries_the_code_point),
    lh_test_entry_of(input_event, controller_button_and_axis),
    lh_test_entry_of(input_event, setters_and_flag_queries),
    lh_test_entry_of(input_event, focus_and_devices_are_neither_pointer_nor_keyboard),
};

const lh_test_list_t lh_core_input_event_tests = lh_test_list_initializer(entries);
