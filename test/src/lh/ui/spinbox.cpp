/**
 * @file spinbox.cpp
 * @brief Tests for the OS-free integer spinbox widget.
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
#include <lh/ui/spinbox.h>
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

struct spin_record
{
    int calls;
    lh_s32_t last;
};

lh_void
record_spin(lh_ui_spinbox_t *, lh_s32_t value, lh_ptr context)
{
    auto *rec = static_cast<spin_record *>(context);
    ++rec->calls;
    rec->last = value;
}

} // namespace

TEST(ui_spinbox, steps_on_minus_plus_clicks_and_keyboard_navigate)
{
    const lh_math_rect_t bounds = rect(0, 0, 60, 16);
    lh_ui_spinbox_t sb;
    lh_ui_spinbox_init(&sb, &bounds, 0, 20, 10, lh_null);
    lh_ui_spinbox_set_step(&sb, 5);

    spin_record rec = {0, 0};
    lh_ui_spinbox_set_on_change(&sb, record_spin, &rec);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_spinbox_get_widget_api(), &sb);

    /* Click '-' button (x=8, y=8). */
    lh_input_event_t click_minus;
    lh_input_event_init_pointer(&click_minus, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(8),
                                lh_input_coord_from_int(8), 0U);
    EXPECT_TRUE(lh_ui_widget_try_handle(&w, &click_minus));
    EXPECT_EQ(lh_ui_spinbox_get_value(&sb), 5);
    EXPECT_EQ(rec.calls, 1);

    /* Click '+' button (x=52, y=8). */
    lh_input_event_t click_plus;
    lh_input_event_init_pointer(&click_plus, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(52),
                                lh_input_coord_from_int(8), 0U);
    EXPECT_TRUE(lh_ui_widget_try_handle(&w, &click_plus));
    EXPECT_EQ(lh_ui_spinbox_get_value(&sb), 10);

    /* Keyboard navigate right when focused increments and clamps at 20. */
    lh_ui_widget_set_active(&w, lh_bool_true);
    lh_input_event_t nav_right;
    lh_input_event_init(&nav_right, lh_input_kind_navigate, lh_input_device_kind_keyboard, 0U);
    lh_input_event_set_delta(&nav_right, 1, 0);
    EXPECT_TRUE(lh_ui_widget_try_handle(&w, &nav_right));
    EXPECT_EQ(lh_ui_spinbox_get_value(&sb), 15);
    EXPECT_TRUE(lh_ui_widget_try_handle(&w, &nav_right));
    EXPECT_EQ(lh_ui_spinbox_get_value(&sb), 20);
    EXPECT_FALSE(lh_ui_widget_try_handle(&w, &nav_right));
}

TEST(ui_spinbox, paints_minus_plus_buttons_and_frame)
{
    const lh_math_rect_t bounds = rect(0, 0, 60, 16);
    lh_ui_spinbox_t sb;
    lh_ui_spinbox_init(&sb, &bounds, 0, 100, 42, lh_null);
    lh_ui_spinbox_set_colors(&sb, 0x111111FFU, 0x224466FFU, 0x888888FFU, 0xFFFFFFFFU, 0xFFFFFFFFU);

    std::vector<lh_byte_t> pixels(60U * 16U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 60U, 16U, 60U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_spinbox_get_widget_api(), &sb);

    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_widget_paint(&w, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_data(&list)),
                                         lh_array_get_size(&list), &bounds));
    lh_array_deinit(&list);

    const auto pixel_at = [&](lh_u32_t x, lh_u32_t y)
    { return lh_draw_color_unpack(pixels.data() + (y * 60U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    /* Border at (0,0), '-' bar at (8,8), center bg at (30,8), '+' bar at (52,8). */
    EXPECT_EQ(pixel_at(0U, 0U), 0x888888FFU);
    EXPECT_EQ(pixel_at(8U, 8U), 0xFFFFFFFFU);
    EXPECT_EQ(pixel_at(30U, 8U), 0x111111FFU);
    EXPECT_EQ(pixel_at(52U, 8U), 0xFFFFFFFFU);
}
