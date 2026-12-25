/**
 * @file textbox.cpp
 * @brief Tests for the OS-free single-line text input widget.
 */

#include <gtest/gtest.h>

#include <lh/core/array.h>
#include <lh/core/draw/canvas.h>
#include <lh/core/draw/color.h>
#include <lh/core/draw/machine.h>
#include <lh/core/draw/target.h>
#include <lh/core/draw/target/backend.h>
#include <lh/core/font.h>
#include <lh/core/input/event.h>
#include <lh/core/key.h>
#include <lh/core/math/rect.h>
#include <lh/ui/textbox.h>
#include <lh/ui/widget.h>

#include <cstring>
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

struct text_record
{
    int changes;
    int submits;
    std::size_t last_len;
};

lh_void
record_change(lh_ui_textbox_t *, lh_str_view_t text, lh_ptr context)
{
    auto *rec = static_cast<text_record *>(context);
    ++rec->changes;
    rec->last_len = lh_str_view_get_size(&text);
}

lh_void
record_submit(lh_ui_textbox_t *, lh_str_view_t text, lh_ptr context)
{
    auto *rec = static_cast<text_record *>(context);
    ++rec->submits;
    rec->last_len = lh_str_view_get_size(&text);
}

} // namespace

TEST(ui_textbox, inserts_edits_navigates_and_submits)
{
    lh_char_t buf[8] = {'h', 'i'};
    const lh_math_rect_t bounds = rect(0, 0, 80, 20);
    lh_ui_textbox_t box;
    lh_ui_textbox_init(&box, &bounds, buf, sizeof(buf), 2U, lh_null);

    text_record rec = {0, 0, 0U};
    lh_ui_textbox_set_on_change(&box, record_change, &rec);
    lh_ui_textbox_set_on_submit(&box, record_submit, &rec);

    /* Click inside focuses the textbox. */
    lh_input_event_t click;
    lh_input_event_init_pointer(&click, lh_input_kind_click, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(10), 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &click));
    EXPECT_TRUE(lh_ui_textbox_is_active(&box));

    /* Move left once and insert '!' -> "h!i". */
    lh_input_event_t left_key;
    lh_input_event_init_key(&left_key, lh_key_left, lh_bool_true, lh_bool_false, 0U, 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &left_key));
    EXPECT_EQ(lh_ui_textbox_get_cursor(&box), 1U);

    lh_input_event_t bang;
    lh_input_event_init_text(&bang, '!', 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &bang));
    EXPECT_EQ(lh_ui_textbox_get_length(&box), 3U);
    EXPECT_EQ(std::memcmp(buf, "h!i", 3U), 0);
    EXPECT_EQ(rec.changes, 1);

    /* Backspace removes '!' -> "hi". */
    lh_input_event_t bs;
    lh_input_event_init_key(&bs, lh_key_backspace, lh_bool_true, lh_bool_false, 0U, 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &bs));
    EXPECT_EQ(lh_ui_textbox_get_length(&box), 2U);
    EXPECT_EQ(std::memcmp(buf, "hi", 2U), 0);

    /* Home + Delete removes 'h' -> "i". */
    lh_input_event_t home;
    lh_input_event_init_key(&home, lh_key_home, lh_bool_true, lh_bool_false, 0U, 0U);
    lh_ui_textbox_try_handle(&box, &home);
    lh_input_event_t del;
    lh_input_event_init_key(&del, lh_key_delete, lh_bool_true, lh_bool_false, 0U, 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &del));
    EXPECT_EQ(lh_ui_textbox_get_length(&box), 1U);
    EXPECT_EQ(buf[0], 'i');

    /* Enter fires submit without changing text. */
    lh_input_event_t enter;
    lh_input_event_init_key(&enter, lh_key_enter, lh_bool_true, lh_bool_false, 0U, 0U);
    EXPECT_FALSE(lh_ui_textbox_try_handle(&box, &enter));
    EXPECT_EQ(rec.submits, 1);
    EXPECT_EQ(rec.last_len, 1U);
}

TEST(ui_textbox, paints_background_border_and_active_cursor)
{
    lh_char_t buf[8] = {};
    const lh_math_rect_t bounds = rect(0, 0, 20, 12);
    lh_ui_textbox_t box;
    lh_ui_textbox_init(&box, &bounds, buf, sizeof(buf), 0U, lh_null);
    lh_ui_textbox_set_colors(&box, 0x101010FFU, 0x444444FFU, 0x00FF00FFU, 0xFFFFFFFFU, 0xFF0000FFU);
    lh_ui_textbox_set_padding(&box, 2);
    lh_ui_textbox_set_active(&box, lh_bool_true);

    std::vector<lh_byte_t> pixels(20U * 12U * LH_DRAW_COLOR_PACKED_SIZE, 0U);
    lh_draw_target_t target;
    lh_draw_target_init(&target, pixels.data(), 20U, 12U, 20U * LH_DRAW_COLOR_PACKED_SIZE);

    lh_array_t list;
    lh_draw_canvas_t canvas;
    lh_array_init(&list, 1U);
    lh_draw_canvas_init(&canvas, &list);

    lh_ui_widget_t w;
    lh_ui_widget_init(&w, lh_ui_textbox_get_widget_api(), &box);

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
    { return lh_draw_color_unpack(pixels.data() + (y * 20U + x) * LH_DRAW_COLOR_PACKED_SIZE); };

    /* Focus border (0,0) green, caret (2,4) red, background (10,6) dark. */
    EXPECT_EQ(pixel_at(0U, 0U), 0x00FF00FFU);
    EXPECT_EQ(pixel_at(2U, 4U), 0xFF0000FFU);
    EXPECT_EQ(pixel_at(10U, 6U), 0x101010FFU);
}

TEST(ui_textbox, utf8_editing_and_horizontal_scroll)
{
    lh_char_t buf[32] = {};
    lh_font_t font;
    lh_font_range_t range;
    lh_font_glyph_t glyph;
    lh_draw_mask_t mask;
    lh_byte_t px[8] = {255U, 255U, 255U, 255U, 255U, 255U, 255U, 255U};
    lh_draw_mask_init(&mask, px, 4U, 2U, 4U);
    lh_font_glyph_init(&glyph, 0, -2, 8U);
    lh_font_range_init(&range, 'A', 1U, 0U);
    lh_font_init(&font, &range, 1U, &glyph, &mask, 1U, 2, 4, 2);

    /* Inner width = 20 - 4*2 - 1 = 11 px; each 'A' is 8 px wide. */
    const lh_math_rect_t bounds = rect(0, 0, 20, 14);
    lh_ui_textbox_t box;
    lh_ui_textbox_init(&box, &bounds, buf, sizeof(buf), 0U, &font);
    lh_ui_textbox_set_active(&box, lh_bool_true);

    /* Insert Cyrillic 'А' (U+0410 -> 2 UTF-8 bytes 0xD0 0x90). */
    lh_input_event_t cyr;
    lh_input_event_init_text(&cyr, 0x0410U, 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &cyr));
    EXPECT_EQ(lh_ui_textbox_get_length(&box), 2U);
    EXPECT_EQ(lh_ui_textbox_get_cursor(&box), 2U);
    EXPECT_EQ(static_cast<lh_byte_t>(buf[0]), 0xD0U);
    EXPECT_EQ(static_cast<lh_byte_t>(buf[1]), 0x90U);

    /* Left moves by one full UTF-8 codepoint (2 bytes -> 0), Backspace/Delete removes full char. */
    lh_input_event_t left_key;
    lh_input_event_init_key(&left_key, lh_key_left, lh_bool_true, lh_bool_false, 0U, 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &left_key));
    EXPECT_EQ(lh_ui_textbox_get_cursor(&box), 0U);

    lh_input_event_t del_key;
    lh_input_event_init_key(&del_key, lh_key_delete, lh_bool_true, lh_bool_false, 0U, 0U);
    EXPECT_TRUE(lh_ui_textbox_try_handle(&box, &del_key));
    EXPECT_EQ(lh_ui_textbox_get_length(&box), 0U);

    /* Typing three 'A's (24 px > 11 px) triggers horizontal scroll_x > 0. */
    lh_input_event_t ins_a;
    lh_input_event_init_text(&ins_a, 'A', 0U);
    lh_ui_textbox_try_handle(&box, &ins_a);
    lh_ui_textbox_try_handle(&box, &ins_a);
    lh_ui_textbox_try_handle(&box, &ins_a);
    EXPECT_GT(lh_ui_textbox_get_scroll_x(&box), 0);

    lh_input_event_t home_key;
    lh_input_event_init_key(&home_key, lh_key_home, lh_bool_true, lh_bool_false, 0U, 0U);
    lh_ui_textbox_try_handle(&box, &home_key);
    EXPECT_EQ(lh_ui_textbox_get_scroll_x(&box), 0);
}
