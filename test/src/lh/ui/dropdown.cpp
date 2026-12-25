/**
 * @file dropdown.cpp
 * @brief Tests for the OS-free dropdown selector widget.
 */

#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/input/event.h>
#include <lh/core/math/rect.h>
#include <lh/core/str/ptr.h>
#include <lh/ui/dropdown.h>
#include <lh/ui/widget.h>

#include <vector>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_str_view_t
view(const char *s)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, lh_str_ptr_len(s));
    return v;
}

struct drop_record
{
    int calls;
    lh_usize_t last;
};

lh_void
record_drop(lh_ui_dropdown_t *, lh_usize_t index, lh_ptr context)
{
    auto *rec = static_cast<drop_record *>(context);
    ++rec->calls;
    rec->last = index;
}

} // namespace

TEST(ui_dropdown, opens_popup_selects_option_and_paints_rows)
{
    const lh_math_rect_t bounds = rect(0, 0, 60, 16);
    const lh_str_view_t items[3] = {view("ONE"), view("TWO"), view("THREE")};
    lh_ui_dropdown_t dd;
    lh_ui_dropdown_init(&dd, &bounds, items, 3U, lh_null);
    lh_ui_dropdown_set_colors(&dd, 0x111111FFU, 0x222222FFU, 0x333333FFU, 0x00FF00FFU, 0x444444FFU,
                              0xFFFFFFFFU, 0xFFFFFFFFU);

    drop_record rec = {0, 0U};
    lh_ui_dropdown_set_on_change(&dd, record_drop, &rec);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_dropdown_get_widget_api(), &dd);

    /* Click header opens popup. */
    lh_input_event_t click_hdr;
    lh_input_event_init_pointer(&click_hdr, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(20),
                                lh_input_coord_from_int(8), 0U);
    EXPECT_TRUE(lh_ui_widget_try_handle(&w, &click_hdr));
    EXPECT_TRUE(lh_ui_dropdown_is_open(&dd));

    /* Click option 2 (y = 16 + 2 * 16 + 8 = 56) selects index 2 and closes popup. */
    lh_input_event_t click_opt;
    lh_input_event_init_pointer(&click_opt, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(20),
                                lh_input_coord_from_int(56), 0U);
    EXPECT_TRUE(lh_ui_widget_try_handle(&w, &click_opt));
    EXPECT_FALSE(lh_ui_dropdown_is_open(&dd));
    EXPECT_EQ(lh_ui_dropdown_get_selected(&dd), 2);
    EXPECT_EQ(rec.calls, 1);
    EXPECT_EQ(rec.last, 2U);

    /* Re-open and paint into 60x64 target: option 2 row (y=56) is green. */
    lh_ui_dropdown_set_open(&dd, lh_bool_true);
    std::vector<lh_byte_t> pixels(60U * 64U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 60U, 64U, 60U * LH_DRAW_COLOR_PACKED_SIZE);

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
    const lh_math_rect_t full = rect(0, 0, 60, 64);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_data(&list)),
                                         lh_array_get_size(&list), &full));
    lh_array_deinit(&list);

    EXPECT_EQ(lh_draw_color_unpack(pixels.data() + (56U * 60U + 20U) * LH_DRAW_COLOR_PACKED_SIZE),
              0x00FF00FFU);
}
