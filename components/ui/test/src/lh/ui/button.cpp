/**
 * @file button.cpp
 * @brief Tests for the OS-free UI button.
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
#include <lh/ui/button.h>

namespace
{

lh_math_rect_t
rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t result;
    lh_math_rect_init(&result, x, y, w, h);
    return result;
}

lh_input_event_t
pointer(lh_input_kind_t kind, lh_input_button_t button, int x, int y)
{
    lh_input_event_t event;
    lh_input_event_init_pointer(&event, kind, lh_input_device_kind_mouse, 0U, button,
                                lh_input_coord_from_int(x), lh_input_coord_from_int(y), 0U);
    return event;
}

lh_input_event_t
click_at(int x, int y, lh_u8_t count)
{
    lh_input_event_t event = pointer(lh_input_kind_click, lh_input_button_primary, x, y);
    lh_input_event_set_count(&event, count);
    return event;
}

struct activation_record
{
    int calls;
    lh_u32_t count;
};

lh_void
record_activation(lh_ui_button_t *, lh_u32_t count, lh_ptr context)
{
    auto *record = static_cast<activation_record *>(context);
    ++record->calls;
    record->count = count;
}

} // namespace

TEST(ui_button, pointer_events_change_only_the_visual_state)
{
    const lh_math_rect_t bounds = rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    auto move_in = pointer(lh_input_kind_pointer_move, lh_input_button_none, 20, 25);
    EXPECT_TRUE(lh_ui_button_try_handle(&button, &move_in));
    EXPECT_EQ(lh_ui_button_get_state(&button), lh_ui_button_state_hover);

    auto down = pointer(lh_input_kind_pointer_down, lh_input_button_primary, 20, 25);
    EXPECT_TRUE(lh_ui_button_try_handle(&button, &down));
    EXPECT_EQ(lh_ui_button_get_state(&button), lh_ui_button_state_pressed);

    auto cancel = pointer(lh_input_kind_pointer_cancel, lh_input_button_primary, 20, 25);
    EXPECT_TRUE(lh_ui_button_try_handle(&button, &cancel));
    EXPECT_EQ(lh_ui_button_get_state(&button), lh_ui_button_state_idle);

    auto down_again = pointer(lh_input_kind_pointer_down, lh_input_button_primary, 20, 25);
    EXPECT_TRUE(lh_ui_button_try_handle(&button, &down_again));
    auto up = pointer(lh_input_kind_pointer_up, lh_input_button_primary, 20, 25);
    EXPECT_TRUE(lh_ui_button_try_handle(&button, &up));
    EXPECT_EQ(lh_ui_button_get_state(&button), lh_ui_button_state_hover);

    auto move_out = pointer(lh_input_kind_pointer_move, lh_input_button_none, 200, 200);
    EXPECT_TRUE(lh_ui_button_try_handle(&button, &move_out));
    EXPECT_EQ(lh_ui_button_get_state(&button), lh_ui_button_state_idle);
}

TEST(ui_button, clicks_come_from_the_recognizer_and_activate)
{
    const lh_math_rect_t bounds = rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    activation_record record{0, 0U};
    lh_ui_button_set_activate(&button, record_activation, &record);

    auto outside = click_at(200, 200, 1U);
    EXPECT_FALSE(lh_ui_button_try_handle(&button, &outside));
    EXPECT_EQ(record.calls, 0);

    auto inside = click_at(20, 25, 1U);
    EXPECT_FALSE(lh_ui_button_try_handle(&button, &inside));
    EXPECT_EQ(record.calls, 1);
    EXPECT_EQ(record.count, 1U);

    auto second = click_at(20, 25, 2U);
    lh_ui_button_try_handle(&button, &second);
    EXPECT_EQ(record.calls, 2);
    EXPECT_EQ(record.count, 2U);
}

TEST(ui_button, keyboard_activate_needs_the_focus_owner)
{
    const lh_math_rect_t bounds = rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    activation_record record{0, 0U};
    lh_ui_button_set_activate(&button, record_activation, &record);

    lh_input_event_t activate;
    lh_input_event_init_key(&activate, lh_key_enter, lh_bool_true, lh_bool_false, 0U, 0U);
    lh_input_event_set_kind(&activate, lh_input_kind_activate);

    EXPECT_FALSE(lh_ui_button_try_handle(&button, &activate));
    EXPECT_EQ(record.calls, 0);

    lh_ui_button_set_active(&button, lh_bool_true);
    EXPECT_FALSE(lh_ui_button_try_handle(&button, &activate));
    EXPECT_EQ(record.calls, 1);
    EXPECT_EQ(record.count, 1U);
}

TEST(ui_button, keyboard_and_other_events_do_not_change_the_look)
{
    const lh_math_rect_t bounds = rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);
    lh_input_event_t key;
    lh_input_event_init_key(&key, lh_key_enter, lh_bool_true, lh_bool_false, 0U, 0U);

    EXPECT_FALSE(lh_ui_button_try_handle(&button, &key));
    EXPECT_EQ(lh_ui_button_get_state(&button), lh_ui_button_state_idle);
}

TEST(ui_button, paints_through_draw_canvas_without_an_os)
{
    const lh_math_rect_t bounds = rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    EXPECT_EQ(lh_array_get_size(&list), 25U);
    lh_array_deinit(&list);
}

TEST(ui_button, active_paint_adds_four_focus_fills_inside_the_button)
{
    const lh_math_rect_t bounds = rect(10, 20, 80, 30);
    lh_ui_button_t button;
    lh_ui_button_init(&button, &bounds, 1U, 2U, 3U);
    EXPECT_EQ(lh_ui_button_get_focus_color(&button), 0xFFD24AFFU);
    lh_ui_button_set_focus_color(&button, 9U);
    EXPECT_EQ(lh_ui_button_get_focus_color(&button), 9U);
    lh_ui_button_set_active(&button, lh_bool_true);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    EXPECT_EQ(lh_array_get_size(&list), 77U);
    lh_array_deinit(&list);
}

TEST(ui_button, short_active_button_keeps_only_the_top_and_bottom_strips)
{
    const lh_math_rect_t bounds = rect(10, 20, 40, 6);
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
    EXPECT_EQ(lh_array_get_size(&list), 51U);
    lh_array_deinit(&list);
}

TEST(ui_button, focus_frame_paints_its_colour_on_the_strips_and_body_in_the_middle)
{
    const lh_math_rect_t bounds = rect(2, 2, 12, 12);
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

    std::vector<lh_byte_t> pixels(16 * 16 * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 16, 16, 16 * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    const lh_math_rect_t screen = rect(0, 0, 16, 16);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
                                         lh_array_get_size(&list), &screen));

    /* Top strip lies at y = 4..5 for x in 4..11; the centre (8, 8) is body only. */
    EXPECT_EQ(lh_draw_target_get_color(&target, 6, 4), 0xFFD24AFFU);
    EXPECT_EQ(lh_draw_target_get_color(&target, 8, 8), 0x112233FFU);
    lh_array_deinit(&list);
}

TEST(ui_button, corner_radius_paints_rounded_body_and_cuts_corners)
{
    lh_ui_button_t button;
    const lh_math_rect_t bounds = rect(1, 1, 10, 10);
    lh_ui_button_init(&button, &bounds, 0x112233FFU, 0x445566FFU, 0x778899FFU);
    EXPECT_EQ(lh_ui_button_get_corner_radius(&button), 0U);
    lh_ui_button_set_corner_radius(&button, 4U);

    lh_array_t list;
    lh_array_init(&list, 1U);
    lh_draw_canvas_t canvas;
    lh_draw_canvas_init(&canvas, &list);
    lh_draw_canvas_begin_chunk(&canvas, LH_DRAW_CHUNK_FLAG_NONE);
    lh_ui_button_paint(&button, &canvas);
    lh_draw_canvas_end_chunk(&canvas);

    std::vector<lh_byte_t> pixels(12 * 12 * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 12, 12, 12 * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_backend_t backend;
    lh_draw_target_backend_init(&backend);
    lh_draw_machine_t machine;
    lh_draw_machine_init(&machine, &backend, &target);
    const lh_math_rect_t screen = rect(0, 0, 12, 12);
    ASSERT_TRUE(lh_draw_machine_try_play(&machine,
                                         static_cast<const lh_byte_t *>(lh_array_get_begin(&list)),
                                         lh_array_get_size(&list), &screen));

    /* Outer corner (1,1) stays untouched 0, center (5,5) is idle color. */
    EXPECT_EQ(lh_draw_target_get_color(&target, 1, 1), 0U);
    EXPECT_EQ(lh_draw_target_get_color(&target, 5, 5), 0x112233FFU);
    lh_array_deinit(&list);
}
