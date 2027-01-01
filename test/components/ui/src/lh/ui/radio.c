/**
 * @file radio.c
 * @brief Tests for the OS-free UI radio button group.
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
#include <lh/ui/radio.h>
#include <lh/ui/widget.h>

lh_math_rect_t
radio_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_str_view_t
radio_view(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

struct radio_record
{
    int calls;
    lh_usize_t last;
};

typedef struct radio_record radio_record_t;

lh_void
record_radio(lh_ui_radio_t *unused, lh_usize_t index, lh_ptr context)
{
    (lh_void) unused;
    radio_record_t *rec = (radio_record_t *)context;
    ++rec->calls;
    rec->last = index;
}

lh_u32_t
radio_pixel_at(lh_byte_t *pixels, lh_u32_t x, lh_u32_t y)
{
    return lh_draw_color_unpack(pixels + (y * 80U + x) * LH_DRAW_COLOR_PACKED_SIZE);
}

lh_void
ui_radio_selects_by_click_and_navigate_and_paints_active_dot(lh_test_t *test)
{
    const lh_math_rect_t bounds = radio_rect(0, 0, 80, 48);
    const lh_str_view_t items[3] = {radio_view("A"), radio_view("B"), radio_view("C")};
    lh_ui_radio_t radio;
    lh_ui_radio_init(&radio, &bounds, items, 3U, 16, lh_null);
    lh_ui_radio_set_colors(&radio, 0x222222FFU, 0x00FF00FFU, 0xFFFFFFFFU, 0xFFFFFFFFU);

    radio_record_t rec = {0, 0U};
    lh_ui_radio_set_on_change(&radio, record_radio, &rec);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_radio_get_widget_api(), &radio);

    /* Click second option (y=24). */
    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(24), 0U);
    lh_test_check(test, lh_ui_widget_try_handle(&w, &click));
    lh_test_check_eq(test, lh_ui_radio_get_selected(&radio), 1);
    lh_test_check_eq(test, rec.calls, 1);
    lh_test_check_eq(test, rec.last, 1U);

    lh_byte_t pixels[80U * 48U * LH_DRAW_COLOR_PACKED_SIZE] = {0};
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels, 80U, 48U, 80U * LH_DRAW_COLOR_PACKED_SIZE);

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

    /* Row 1 circle center (6, 24) has green dot, row 0 center (6, 8) stays dark. */
    lh_test_check_eq(test, radio_pixel_at(pixels, 6U, 24U), 0x00FF00FFU);
    lh_test_check_eq(test, radio_pixel_at(pixels, 6U, 8U), 0x222222FFU);

    /* Navigate down when focused selects option 2. */
    lh_ui_widget_set_active(&w, lh_bool_true);
    lh_input_event_t nav;
    lh_input_event_init(&nav, lh_input_kind_navigate, lh_input_device_kind_keyboard, 0U);
    lh_input_event_set_delta(&nav, 0, 1);
    lh_test_check(test, lh_ui_widget_try_handle(&w, &nav));
    lh_test_check_eq(test, lh_ui_radio_get_selected(&radio), 2);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ui_radio, selects_by_click_and_navigate_and_paints_active_dot),
};

const lh_test_list_t lh_ui_radio_tests = lh_test_list_initializer(entries);
