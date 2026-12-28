/**
 * @file textarea.cpp
 * @brief Tests for `lh/ui/textarea.h`.
 */

#include <gtest/gtest.h>

#include <lh/core/memory.h>
#include <lh/os/clipboard/backend/memory.h>
#include <lh/ui/textarea.h>

namespace
{

lh_void
init_test_font(lh_font_t *font, lh_font_range_t *ranges, lh_font_glyph_t *glyphs,
               lh_draw_mask_t *masks)
{
    for (lh_usize_t i = 0U; i < 4U; ++i)
    {
        lh_draw_mask_init(masks + i, lh_null, 0U, 0U, 0U);
    }
    lh_font_glyph_init(glyphs + 0U, 0, 0, 0U);  /* '\n' */
    lh_font_glyph_init(glyphs + 1U, 0, 0, 5U);  /* ' ' */
    lh_font_glyph_init(glyphs + 2U, 0, -8, 8U); /* 'a'..'z' */
    lh_font_glyph_init(glyphs + 3U, 0, -8, 8U); /* 'A'..'Z' */

    lh_font_range_init(ranges + 0U, '\n', 1U, 0U);
    lh_font_range_init(ranges + 1U, ' ', 1U, 1U);
    lh_font_range_init(ranges + 2U, 'a', 1U, 2U);
    lh_font_range_init(ranges + 3U, 'b', 1U, 2U);
    lh_font_range_init(ranges + 4U, 'c', 1U, 2U);
    lh_font_range_init(ranges + 5U, 'd', 1U, 2U);
    lh_font_range_init(ranges + 6U, 'h', 1U, 2U);
    lh_font_range_init(ranges + 7U, 'i', 1U, 2U);
    lh_font_range_init(ranges + 8U, 'w', 1U, 2U);

    lh_font_init(font, ranges, 9U, glyphs, masks, 4U, 10, 14, 8);
}

} // namespace

TEST(ui_textarea, multiline_edit_navigation_and_selection)
{
    lh_font_t font;
    lh_font_range_t ranges[9];
    lh_font_glyph_t glyphs[4];
    lh_draw_mask_t masks[4];
    init_test_font(&font, ranges, glyphs, masks);

    lh_char_t buf[64];
    lh_memory_set(buf, sizeof(buf), 0);

    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 120, 80);

    lh_ui_textarea_t ta;
    lh_ui_textarea_init(&ta, &rect, buf, sizeof(buf), 0U, &font);

    /* Click inside to activate. */
    lh_input_event_t ev;
    lh_input_event_init_pointer(&ev, lh_input_kind_pointer_down, lh_input_device_kind_mouse, 0U,
                                lh_input_button_primary, lh_input_coord_from_int(10),
                                lh_input_coord_from_int(10), 1U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    EXPECT_TRUE(lh_ui_textarea_is_active(&ta));

    /* Type "hi", press Enter, type "abc". */
    lh_input_event_init_text(&ev, 'h', 2U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    lh_input_event_init_text(&ev, 'i', 3U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    lh_input_event_init_key(&ev, lh_key_enter, lh_bool_true, lh_bool_false, 0U, 4U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    lh_input_event_init_text(&ev, 'a', 5U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    lh_input_event_init_text(&ev, 'b', 6U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    lh_input_event_init_text(&ev, 'c', 7U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));

    EXPECT_EQ(lh_ui_textarea_get_length(&ta), 6U);
    EXPECT_EQ(lh_ui_textarea_get_cursor(&ta), 6U);

    /* Move Up from "abc" (col 3 -> clamped to end of "hi", offset 2). */
    lh_input_event_init_key(&ev, lh_key_up, lh_bool_true, lh_bool_false, 0U, 8U);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    EXPECT_EQ(lh_ui_textarea_get_cursor(&ta), 2U);

    /* Shift+Home selects "hi". */
    lh_input_event_init_key(&ev, lh_key_home, lh_bool_true, lh_bool_false, 0U, 9U);
    lh_input_event_set_mods(&ev, LH_INPUT_MODS_SHIFT);
    EXPECT_TRUE(lh_ui_textarea_try_handle(&ta, &ev));
    EXPECT_TRUE(lh_ui_textarea_has_selection(&ta));
    EXPECT_EQ(lh_ui_textarea_get_selection_anchor(&ta), 2U);
    EXPECT_EQ(lh_ui_textarea_get_cursor(&ta), 0U);
}

TEST(ui_textarea, clipboard_copy_cut_paste_via_memory_backend)
{
    lh_font_t font;
    lh_font_range_t ranges[9];
    lh_font_glyph_t glyphs[4];
    lh_draw_mask_t masks[4];
    init_test_font(&font, ranges, glyphs, masks);

    lh_os_clipboard_backend_t cb_backend;
    lh_os_clipboard_t clipboard;
    lh_str_t cb_storage;
    lh_str_init(&cb_storage);
    lh_os_clipboard_backend_memory_init(&cb_backend);
    lh_os_clipboard_init(&clipboard, &cb_backend, &cb_storage);

    lh_char_t buf[64] = "hi abc";
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 0, 0, 120, 80);

    lh_ui_textarea_t ta;
    lh_ui_textarea_init(&ta, &rect, buf, sizeof(buf), 6U, &font);
    lh_ui_textarea_set_clipboard(&ta, &clipboard);
    lh_ui_textarea_set_selection(&ta, 3U, 6U);

    /* Cut "abc". */
    EXPECT_TRUE(lh_ui_textarea_cut(&ta));
    EXPECT_EQ(lh_ui_textarea_get_length(&ta), 3U);
    EXPECT_STREQ(lh_str_get_data(&cb_storage), "abc");

    /* Move to start and paste "abc". */
    lh_ui_textarea_set_cursor(&ta, 0U);
    EXPECT_TRUE(lh_ui_textarea_paste(&ta));
    EXPECT_EQ(lh_ui_textarea_get_length(&ta), 6U);
    buf[6] = '\0';
    EXPECT_STREQ(buf, "abchi ");

    lh_str_deinit(&cb_storage);
}
