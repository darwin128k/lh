/**
 * @file button.cpp
 * @brief Tests for the OS-free UI button.
 */

#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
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

    EXPECT_GT(lh_array_get_size(&list), 0U);
    lh_array_deinit(&list);
}
