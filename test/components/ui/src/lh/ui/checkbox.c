/**
 * @file checkbox.c
 * @brief Tests for the OS-free UI checkbox widget.
 */

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/core/str/ptr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/ui/checkbox.h>
#include <lh/ui/widget.h>

lh_math_rect_t
checkbox_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_str_view_t
checkbox_view(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

struct check_record
{
    int calls;
    lh_bool_t last;
};

typedef struct check_record check_record_t;

lh_void
record_check(lh_ui_checkbox_t *unused, lh_bool_t checked, lh_ptr context)
{
    (lh_void) unused;
    check_record_t *rec = (check_record_t *)context;
    ++rec->calls;
    rec->last = checked;
}

lh_void
ui_checkbox_click_and_activate_toggle_checked_and_paint_mark(lh_test_t *test)
{
    const lh_math_rect_t bounds = checkbox_rect(0, 0, 60, 16);
    lh_ui_checkbox_t cb;
    lh_ui_checkbox_init(&cb, &bounds, lh_bool_false, lh_null, checkbox_view("OPT"));
    lh_ui_checkbox_set_colors(&cb, 0x111111FFU, 0x00FF00FFU, 0x444444FFU, 0xFFFFFFFFU, 0xFFFFFFFFU);

    check_record_t rec = {0, lh_bool_false};
    lh_ui_checkbox_set_on_change(&cb, record_check, &rec);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_checkbox_get_widget_api(), &cb);

    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(30),
                                lh_input_coord_from_int(8), 0U);
    lh_test_check(test, lh_ui_widget_try_handle(&w, &click));
    lh_test_check(test, lh_ui_checkbox_is_checked(&cb));
    lh_test_check_eq(test, rec.calls, 1);
    lh_test_check(test, rec.last);

    lh_byte_t pixels[60U * 16U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 60U, 16U, 60U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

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

    /* Center of checkbox square (6, 8) has green check mark. */
    lh_test_check_eq(test,
                     lh_draw_color_unpack(pixels + (8U * 60U + 6U) * LH_DRAW_COLOR_PACKED_SIZE),
                     0x00FF00FFU);

    /* Activate when focused unchecks. */
    lh_ui_widget_set_active(&w, lh_bool_true);
    lh_input_event_t activate;
    lh_input_event_init(&activate, lh_input_kind_activate, lh_input_device_kind_keyboard, 0U);
    lh_test_check(test, lh_ui_widget_try_handle(&w, &activate));
    lh_test_check(test, !lh_ui_checkbox_is_checked(&cb));
    lh_test_check_eq(test, rec.calls, 2);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_checkbox, click_and_activate_toggle_checked_and_paint_mark),
};

const lh_test_list_t lh_ui_checkbox_tests = lh_test_list_initializer(entries);
