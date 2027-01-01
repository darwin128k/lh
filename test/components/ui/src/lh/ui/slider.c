/**
 * @file slider.c
 * @brief Tests for the OS-free horizontal integer slider control.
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
#include <lh/ui/slider.h>
#include <lh/ui/widget.h>

lh_math_rect_t
slider_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

struct value_record
{
    int calls;
    lh_s32_t last;
};

typedef struct value_record value_record_t;

lh_void
record_value(lh_ui_slider_t *unused, lh_s32_t value, lh_ptr context)
{
    (lh_void) unused;
    value_record_t *record = (value_record_t *)context;
    ++record->calls;
    record->last = value;
}

lh_void
ui_slider_pointer_drag_updates_value_and_fires_callback(lh_test_t *test)
{
    const lh_math_rect_t bounds = slider_rect(0, 0, 108, 16);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &bounds, 0, 100, 0);

    value_record_t record = {0, 0};
    lh_ui_slider_set_on_change(&slider, record_value, &record);

    /* thumb_w = 8, travel = 100; center at x = 54 -> value 50. */
    lh_input_event_t down;
    lh_input_event_init_pointer(&down, lh_input_kind_pointer_down, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(54),
                                lh_input_coord_from_int(8), 0U);
    lh_test_check(test, lh_ui_slider_try_handle(&slider, &down));
    lh_test_check(test, lh_ui_slider_is_dragging(&slider));
    lh_test_check_eq(test, lh_ui_slider_get_value(&slider), 50);
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check_eq(test, record.last, 50);

    /* Drag to right end -> value 100. */
    lh_input_event_t move;
    lh_input_event_init_pointer(&move, lh_input_kind_pointer_move, lh_input_device_kind_mouse, 0U,
                                lh_input_button_none, lh_input_coord_from_int(104),
                                lh_input_coord_from_int(8), 0U);
    lh_test_check(test, lh_ui_slider_try_handle(&slider, &move));
    lh_test_check_eq(test, lh_ui_slider_get_value(&slider), 100);
    lh_test_check_eq(test, record.calls, 2);

    lh_input_event_t up;
    lh_input_event_init_pointer(&up, lh_input_kind_pointer_up, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(104),
                                lh_input_coord_from_int(8), 0U);
    lh_test_check(test, lh_ui_slider_try_handle(&slider, &up));
    lh_test_check(test, !lh_ui_slider_is_dragging(&slider));
}

lh_void
ui_slider_keyboard_navigate_steps_value_when_active(lh_test_t *test)
{
    const lh_math_rect_t bounds = slider_rect(0, 0, 100, 16);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &bounds, 0, 20, 10);
    lh_ui_slider_set_step(&slider, 5);

    lh_input_event_t nav_right;
    lh_input_event_init(&nav_right, lh_input_kind_navigate, lh_input_device_kind_keyboard, 0U);
    lh_input_event_set_delta(&nav_right, 1, 0);

    lh_test_check(test, !lh_ui_slider_try_handle(&slider, &nav_right));
    lh_test_check_eq(test, lh_ui_slider_get_value(&slider), 10);

    lh_ui_slider_set_active(&slider, lh_bool_true);
    lh_test_check(test, lh_ui_slider_try_handle(&slider, &nav_right));
    lh_test_check_eq(test, lh_ui_slider_get_value(&slider), 15);
}

lh_u32_t
slider_pixel_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 40U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
ui_slider_paints_track_fill_and_thumb(lh_test_t *test)
{
    const lh_math_rect_t bounds = slider_rect(0, 0, 40, 12);
    lh_ui_slider_t slider;
    lh_ui_slider_init(&slider, &bounds, 0, 100, 50);
    lh_ui_slider_set_colors(&slider, 0x222222FFU, 0x00FF00FFU, 0xFFFFFFFFU);

    lh_byte_t pixels[40U * 12U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 40U, 12U, 40U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_slider_get_widget_api(), &slider);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_widget_paint(&w, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_data(&list),
                                             lh_array_get_size(&list), &bounds));
    lh_array_deinit(&list);

    /* Left track filled (x=2, y=6), center thumb (x=19, y=6), right track unfilled (x=35, y=6). */
    lh_test_check_eq(test, slider_pixel_at(pixels, 2U, 6U), 0x00FF00FFU);
    lh_test_check_eq(test, slider_pixel_at(pixels, 19U, 6U), 0xFFFFFFFFU);
    lh_test_check_eq(test, slider_pixel_at(pixels, 35U, 6U), 0x222222FFU);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_slider, pointer_drag_updates_value_and_fires_callback),
    lh_test_entry_of(ui_slider, keyboard_navigate_steps_value_when_active),
    lh_test_entry_of(ui_slider, paints_track_fill_and_thumb),
};

const lh_test_list_t lh_ui_slider_tests = lh_test_list_initializer(entries);
