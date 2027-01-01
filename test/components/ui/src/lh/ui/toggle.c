/**
 * @file toggle.c
 * @brief Tests for the OS-free UI switch/toggle control.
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
#include <lh/ui/toggle.h>
#include <lh/ui/widget.h>

lh_math_rect_t
toggle_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

struct change_record
{
    int calls;
    lh_bool_t last;
};

typedef struct change_record change_record_t;

lh_void
toggle_record_change(lh_ui_toggle_t *unused, lh_bool_t checked, lh_ptr context)
{
    (lh_void) unused;
    change_record_t *record = (change_record_t *)context;
    ++record->calls;
    record->last = checked;
}

/* The colour of the toggle, painted over @p bounds, at one pixel. */
lh_u32_t
render_and_sample(lh_test_t *test, lh_ui_toggle_t *toggle, const lh_math_rect_t *bounds,
                  lh_u32_t sx, lh_u32_t sy)
{
    lh_byte_t pixels[20 * 10 * LH_DRAW_COLOR_PACKED_SIZE] = {0U};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 20U, 10U, 20U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_toggle_get_widget_api(), toggle);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_widget_paint(&w, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    lh_test_check(test,
                  lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_data(&list),
                                           lh_array_get_size(&list), bounds));
    lh_array_deinit(&list);

    return lh_draw_color_unpack(pixels + (sy * 20U + sx) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
ui_toggle_click_and_activate_flip_checked_and_fire_callback(lh_test_t *test)
{
    const lh_math_rect_t bounds = toggle_rect(10, 10, 32, 16);
    lh_ui_toggle_t toggle;
    lh_ui_toggle_init(&toggle, &bounds, lh_bool_false);

    change_record_t record = {0, lh_bool_false};
    lh_ui_toggle_set_on_change(&toggle, toggle_record_change, &record);

    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(20),
                                lh_input_coord_from_int(15), 0U);
    lh_input_event_set_count(&click, 1U);

    lh_test_check(test, lh_ui_toggle_try_handle(&toggle, &click));
    lh_test_check(test, lh_ui_toggle_is_checked(&toggle));
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check(test, record.last);

    lh_input_event_t activate;
    lh_input_event_init(&activate, lh_input_kind_activate, lh_input_device_kind_keyboard, 0U);
    /* Not active -> ignored. */
    lh_test_check(test, !lh_ui_toggle_try_handle(&toggle, &activate));
    lh_test_check_eq(test, record.calls, 1);

    lh_ui_toggle_set_active(&toggle, lh_bool_true);
    lh_test_check(test, lh_ui_toggle_try_handle(&toggle, &activate));
    lh_test_check(test, !lh_ui_toggle_is_checked(&toggle));
    lh_test_check_eq(test, record.calls, 2);
    lh_test_check(test, !record.last);
}

lh_void
ui_toggle_paints_thumb_on_left_when_off_and_right_when_on(lh_test_t *test)
{
    const lh_math_rect_t bounds = toggle_rect(0, 0, 20, 10);
    lh_ui_toggle_t toggle;
    lh_ui_toggle_init(&toggle, &bounds, lh_bool_false);
    lh_ui_toggle_set_colors(&toggle, 0x111111FFU, 0x228822FFU, 0xFFFFFFFFU, 0x111111FFU);

    /* Off: thumb on left (x=3), track on right (x=15). */
    lh_test_check_eq(test, render_and_sample(test, &toggle, &bounds, 3U, 5U), 0xFFFFFFFFU);
    lh_test_check_eq(test, render_and_sample(test, &toggle, &bounds, 15U, 5U), 0x111111FFU);

    /* On: track on left (x=3), thumb on right (x=15). */
    lh_ui_toggle_set_checked(&toggle, lh_bool_true);
    lh_test_check_eq(test, render_and_sample(test, &toggle, &bounds, 3U, 5U), 0x228822FFU);
    lh_test_check_eq(test, render_and_sample(test, &toggle, &bounds, 15U, 5U), 0xFFFFFFFFU);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_toggle, click_and_activate_flip_checked_and_fire_callback),
    lh_test_entry_of(ui_toggle, paints_thumb_on_left_when_off_and_right_when_on),
};

const lh_test_list_t lh_ui_toggle_tests = lh_test_list_initializer(entries);
