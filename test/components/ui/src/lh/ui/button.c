/**
 * @file button.c
 * @brief Tests for the OS-free UI button.
 */

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/ui/button.h>

lh_math_rect_t
button_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_input_event_t
button_pointer(lh_input_kind_t kind, lh_input_button_t button, int x, int y)
{
    lh_input_event_t event;
    lh_input_event_init_pointer(&event, kind, lh_input_device_kind_mouse, 0U, button,
                                lh_input_coord_from_int(x), lh_input_coord_from_int(y), 0U);
    return event;
}

lh_input_event_t
click_at(int x, int y, lh_u8_t count)
{
    lh_input_event_t event = button_pointer(lh_input_kind_click, lh_input_button_primary, x, y);
    lh_input_event_set_count(&event, count);
    return event;
}

struct activation_record
{
    int calls;
    lh_u32_t count;
};

typedef struct activation_record activation_record_t;

lh_void
button_record_activation(lh_ui_button_t *unused, lh_u32_t count, lh_ptr context)
{
    (lh_void) unused;
    activation_record_t *record = (activation_record_t *)context;
    ++record->calls;
    record->count = count;
}

lh_void
ui_button_pointer_events_change_only_the_visual_state(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    lh_input_event_t move_in =
        button_pointer(lh_input_kind_pointer_move, lh_input_button_none, 20, 25);
    lh_test_check(test, lh_ui_button_try_handle(&button, &move_in));
    lh_test_check_eq(test, lh_ui_button_get_state(&button), lh_ui_button_state_hover);

    lh_input_event_t down =
        button_pointer(lh_input_kind_pointer_down, lh_input_button_primary, 20, 25);
    lh_test_check(test, lh_ui_button_try_handle(&button, &down));
    lh_test_check_eq(test, lh_ui_button_get_state(&button), lh_ui_button_state_pressed);

    lh_input_event_t cancel =
        button_pointer(lh_input_kind_pointer_cancel, lh_input_button_primary, 20, 25);
    lh_test_check(test, lh_ui_button_try_handle(&button, &cancel));
    lh_test_check_eq(test, lh_ui_button_get_state(&button), lh_ui_button_state_idle);

    lh_input_event_t down_again =
        button_pointer(lh_input_kind_pointer_down, lh_input_button_primary, 20, 25);
    lh_test_check(test, lh_ui_button_try_handle(&button, &down_again));
    lh_input_event_t up = button_pointer(lh_input_kind_pointer_up, lh_input_button_primary, 20, 25);
    lh_test_check(test, lh_ui_button_try_handle(&button, &up));
    lh_test_check_eq(test, lh_ui_button_get_state(&button), lh_ui_button_state_hover);

    lh_input_event_t move_out =
        button_pointer(lh_input_kind_pointer_move, lh_input_button_none, 200, 200);
    lh_test_check(test, lh_ui_button_try_handle(&button, &move_out));
    lh_test_check_eq(test, lh_ui_button_get_state(&button), lh_ui_button_state_idle);
}

lh_void
ui_button_clicks_come_from_the_recognizer_and_activate(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    activation_record_t record = {0, 0U};
    lh_ui_button_set_activate(&button, button_record_activation, &record);

    lh_input_event_t outside = click_at(200, 200, 1U);
    lh_test_check(test, !lh_ui_button_try_handle(&button, &outside));
    lh_test_check_eq(test, record.calls, 0);

    lh_input_event_t inside = click_at(20, 25, 1U);
    lh_test_check(test, !lh_ui_button_try_handle(&button, &inside));
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check_eq(test, record.count, 1U);

    lh_input_event_t second = click_at(20, 25, 2U);
    lh_ui_button_try_handle(&button, &second);
    lh_test_check_eq(test, record.calls, 2);
    lh_test_check_eq(test, record.count, 2U);
}

lh_void
ui_button_keyboard_activate_needs_the_focus_owner(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    activation_record_t record = {0, 0U};
    lh_ui_button_set_activate(&button, button_record_activation, &record);

    lh_input_event_t activate;
    lh_input_event_init_key(&activate, lh_key_enter, lh_bool_true, lh_bool_false, 0U, 0U);
    lh_input_event_set_kind(&activate, lh_input_kind_activate);

    lh_test_check(test, !lh_ui_button_try_handle(&button, &activate));
    lh_test_check_eq(test, record.calls, 0);

    lh_ui_button_set_active(&button, lh_bool_true);
    lh_test_check(test, !lh_ui_button_try_handle(&button, &activate));
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check_eq(test, record.count, 1U);
}

lh_void
ui_button_keyboard_and_other_events_do_not_change_the_look(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);
    lh_input_event_t key;
    lh_input_event_init_key(&key, lh_key_enter, lh_bool_true, lh_bool_false, 0U, 0U);

    lh_test_check(test, !lh_ui_button_try_handle(&button, &key));
    lh_test_check_eq(test, lh_ui_button_get_state(&button), lh_ui_button_state_idle);
}

lh_void
ui_button_paints_through_draw_canvas_without_an_os(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_test_check_eq(test, lh_array_get_size(&list), 25U);
    lh_array_deinit(&list);
}

lh_void
ui_button_active_paint_adds_four_focus_fills_inside_the_button(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);
    lh_test_check_eq(test, lh_ui_button_get_focus_color(&button), 0xFFD24AFFU);
    lh_ui_button_set_focus_color(&button, 9U);
    lh_test_check_eq(test, lh_ui_button_get_focus_color(&button), 9U);
    lh_ui_button_set_active(&button, lh_bool_true);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_test_check_eq(test, lh_array_get_size(&list), 77U);
    lh_array_deinit(&list);
}

lh_void
ui_button_short_active_button_keeps_only_the_top_and_bottom_strips(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(10, 20, 40, 6);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);
    lh_ui_button_set_active(&button, lh_bool_true);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    /* 1 body fill + 2 strips; a 6-pixel-high button has no room for the side strips. */
    lh_test_check_eq(test, lh_array_get_size(&list), 51U);
    lh_array_deinit(&list);
}

lh_void
ui_button_focus_frame_paints_its_colour_on_the_strips_and_body_in_the_middle(lh_test_t *test)
{
    const lh_math_rect_t bounds = button_rect(2, 2, 12, 12);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 0x112233FFU, 0x445566FFU, 0x778899FFU);
    lh_ui_button_set_active(&button, lh_bool_true);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_byte_t pixels[16 * 16 * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 16, 16, 16 * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    const lh_math_rect_t screen = button_rect(0, 0, 16, 16);
    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_begin(&list),
                                             lh_array_get_size(&list), &screen));

    /* Top strip lies at y = 4..5 for x in 4..11; the centre (8, 8) is body only. */
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 6, 4), 0xFFD24AFFU);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 8, 8), 0x112233FFU);
    lh_array_deinit(&list);
}

lh_void
ui_button_corner_radius_paints_rounded_body_and_cuts_corners(lh_test_t *test)
{
    lh_ui_button_t button;
    const lh_math_rect_t bounds = button_rect(1, 1, 10, 10);
    lh_ui_button_init(&button, &bounds, 0x112233FFU, 0x445566FFU, 0x778899FFU);
    lh_test_check_eq(test, lh_ui_button_get_corner_radius(&button), 0U);
    lh_ui_button_set_corner_radius(&button, 4U);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_byte_t pixels[12 * 12 * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 12, 12, 12 * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    const lh_math_rect_t screen = button_rect(0, 0, 12, 12);
    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_begin(&list),
                                             lh_array_get_size(&list), &screen));

    /* Outer corner (1,1) stays untouched 0, center (5,5) is idle color. */
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 1, 1), 0U);
    lh_test_check_eq(test, lh_draw_target_get_color(&target, 5, 5), 0x112233FFU);
    lh_array_deinit(&list);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_button, pointer_events_change_only_the_visual_state),
    lh_test_entry_of(ui_button, clicks_come_from_the_recognizer_and_activate),
    lh_test_entry_of(ui_button, keyboard_activate_needs_the_focus_owner),
    lh_test_entry_of(ui_button, keyboard_and_other_events_do_not_change_the_look),
    lh_test_entry_of(ui_button, paints_through_draw_canvas_without_an_os),
    lh_test_entry_of(ui_button, active_paint_adds_four_focus_fills_inside_the_button),
    lh_test_entry_of(ui_button, short_active_button_keeps_only_the_top_and_bottom_strips),
    lh_test_entry_of(ui_button, focus_frame_paints_its_colour_on_the_strips_and_body_in_the_middle),
    lh_test_entry_of(ui_button, corner_radius_paints_rounded_body_and_cuts_corners),
};

const lh_test_list_t lh_ui_button_tests = lh_test_list_initializer(entries);
