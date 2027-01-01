/**
 * @file panel.c
 * @brief Tests for the OS-free UI panel container widget.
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
#include <lh/ui/panel.h>

lh_math_rect_t
panel_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

struct activation_record
{
    int calls;
    lh_u32_t count;
};

typedef struct activation_record activation_record_t;

lh_void
panel_record_activation(lh_ui_button_t *unused, lh_u32_t count, lh_ptr context)
{
    (lh_void) unused;
    activation_record_t *record = (activation_record_t *)context;
    ++record->calls;
    record->count = count;
}

lh_u32_t
panel_pixel_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 12U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
ui_panel_paints_background_border_and_child_in_order(lh_test_t *test)
{
    const lh_math_rect_t bounds = panel_rect(0, 0, 12, 12);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 0x00FF00FFU, 0x00AA00FFU, 0x005500FFU);

    lh_ui_widget_t child;
    lh_ui_widget_init(&child, lh_ui_button_get_widget_api(), &button);

    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds, 0x112233FFU);
    lh_ui_panel_set_border(&panel, 2U, 0xFF0000FFU);
    lh_ui_panel_set_padding(&panel, 1);
    lh_ui_panel_set_child(&panel, &child);

    lh_ui_widget_t panel_widget;
    lh_ui_widget_init(&panel_widget, lh_ui_panel_get_widget_api(), &panel);
    lh_ui_widget_arrange(&panel_widget, &bounds);

    const lh_math_rect_t *child_rect = lh_ui_button_get_rect(&button);
    lh_test_check_eq(test, lh_math_rect_get_x(child_rect), 3);
    lh_test_check_eq(test, lh_math_rect_get_y(child_rect), 3);
    lh_test_check_eq(test, lh_math_rect_get_width(child_rect), 6);
    lh_test_check_eq(test, lh_math_rect_get_height(child_rect), 6);

    lh_byte_t pixels[12U * 12U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 12U, 12U, 12U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_widget_paint(&panel_widget, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);

    lh_test_require(test,
                    lh_draw_machine_try_play(&machine, (const lh_byte_t *)lh_array_get_data(&list),
                                             lh_array_get_size(&list), &bounds));

    /* Border at (0,0), padding/bg at (2,2), child button at (4,4). */
    lh_test_check_eq(test, panel_pixel_at(pixels, 0U, 0U), 0xFF0000FFU);
    lh_test_check_eq(test, panel_pixel_at(pixels, 2U, 2U), 0x112233FFU);
    lh_test_check_eq(test, panel_pixel_at(pixels, 4U, 4U), 0x00FF00FFU);

    lh_array_deinit(&list);
}

lh_void
ui_panel_measure_adds_border_and_padding_inset(lh_test_t *test)
{
    const lh_math_rect_t child_bounds = panel_rect(0, 0, 20, 10);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &child_bounds, 1U, 2U, 3U);

    lh_ui_widget_t child;
    lh_ui_widget_init(&child, lh_ui_button_get_widget_api(), &button);

    const lh_math_rect_t empty = panel_rect(0, 0, 0, 0);
    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &empty, 0U);
    lh_ui_panel_set_border(&panel, 2U, 0xFFFFFFFFU);
    lh_ui_panel_set_padding(&panel, 3);
    lh_ui_panel_set_child(&panel, &child);

    lh_math_size_t available;
    lh_math_size_init(&available, 100, 100);
    lh_math_size_t desired;
    lh_ui_panel_measure(&panel, &available, &desired);

    /* Inset is (2 + 3) * 2 = 10 on each axis. */
    lh_test_check_eq(test, lh_math_size_get_width(&desired), 30);
    lh_test_check_eq(test, lh_math_size_get_height(&desired), 20);
}

lh_void
ui_panel_forwards_input_and_active_to_child(lh_test_t *test)
{
    const lh_math_rect_t bounds = panel_rect(0, 0, 40, 20);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    activation_record_t record = {0, 0U};
    lh_ui_button_set_activate(&button, panel_record_activation, &record);

    lh_ui_widget_t child;
    lh_ui_widget_init(&child, lh_ui_button_get_widget_api(), &button);

    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds, 0x111111FFU);
    lh_ui_panel_set_border(&panel, 1U, 0xFFFFFFFFU);
    lh_ui_panel_set_padding(&panel, 2);
    lh_ui_panel_set_child(&panel, &child);
    lh_ui_panel_arrange(&panel, &bounds);

    lh_input_event_t move_in;
    lh_input_event_init_pointer(&move_in, lh_input_kind_pointer_move, lh_input_device_kind_mouse,
                                0U, lh_input_button_none, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(10), 0U);
    lh_test_check(test, lh_ui_panel_try_handle(&panel, &move_in));
    lh_test_check_eq(test, lh_ui_button_get_state(&button), lh_ui_button_state_hover);

    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(10), 0U);
    lh_input_event_set_count(&click, 1U);

    lh_test_check(test, !lh_ui_panel_try_handle(&panel, &click));
    lh_test_check_eq(test, record.calls, 1);
    lh_test_check_eq(test, record.count, 1U);

    lh_ui_panel_set_active(&panel, lh_bool_true);
    lh_test_check(test, lh_ui_button_is_active(&button));
}

lh_void
ui_panel_empty_panel_handles_no_child_safely(lh_test_t *test)
{
    const lh_math_rect_t bounds = panel_rect(0, 0, 10, 10);
    lh_ui_panel_t panel;
    lh_ui_panel_init(&panel, &bounds, 0x223344FFU);
    lh_ui_panel_set_corner_radius(&panel, 2U);

    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(5),
                                lh_input_coord_from_int(5), 0U);
    lh_test_check(test, !lh_ui_panel_try_handle(&panel, &click));
    lh_ui_panel_set_active(&panel, lh_bool_true);

    lh_math_size_t available;
    lh_math_size_init(&available, 50, 50);
    lh_math_size_t desired;
    lh_ui_panel_measure(&panel, &available, &desired);
    lh_test_check_eq(test, lh_math_size_get_width(&desired), 10);
    lh_test_check_eq(test, lh_math_size_get_height(&desired), 10);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_panel, paints_background_border_and_child_in_order),
    lh_test_entry_of(ui_panel, measure_adds_border_and_padding_inset),
    lh_test_entry_of(ui_panel, forwards_input_and_active_to_child),
    lh_test_entry_of(ui_panel, empty_panel_handles_no_child_safely),
};

const lh_test_list_t lh_ui_panel_tests = lh_test_list_initializer(entries);
