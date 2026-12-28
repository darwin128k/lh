#include <gtest/gtest.h>

#include <lh/core/font.h>
#include <lh/core/str/ptr.h>

TEST(font, range_lookup_and_validation)
{
    lh_font_range_t ranges[2];
    lh_font_range_init(&ranges[0], 'A', 3U, 0U);
    lh_font_range_init(&ranges[1], 0x0410U, 2U, 3U);

    EXPECT_TRUE(lh_font_ranges_are_valid(ranges, 2U));

    lh_u32_t index = 99U;
    EXPECT_TRUE(lh_font_ranges_try_find_glyph_index(ranges, 2U, 'B', &index));
    EXPECT_EQ(index, 1U);

    EXPECT_TRUE(lh_font_ranges_try_find_glyph_index(ranges, 2U, 0x0411U, &index));
    EXPECT_EQ(index, 4U);

    EXPECT_FALSE(lh_font_ranges_try_find_glyph_index(ranges, 2U, 'Z', &index));
    EXPECT_EQ(index, 4U);

    /* Overlapping ranges are rejected. */
    lh_font_range_t bad[2];
    lh_font_range_init(&bad[0], 10U, 5U, 0U);
    lh_font_range_init(&bad[1], 14U, 2U, 5U);
    EXPECT_FALSE(lh_font_ranges_are_valid(bad, 2U));

    /* Empty range is rejected. */
    lh_font_range_t empty;
    lh_font_range_init(&empty, 10U, 0U, 0U);
    EXPECT_FALSE(lh_font_ranges_are_valid(&empty, 1U));
}

TEST(font, lookup_and_measure_utf8_text)
{
    const lh_byte_t px_a[4] = {255U, 255U, 255U, 255U};
    const lh_byte_t px_cy[2] = {255U, 255U};

    lh_draw_mask_t masks[3];
    lh_draw_mask_init(&masks[0], lh_null, 0U, 0U, 0U); /* space */
    lh_draw_mask_init(&masks[1], px_a, 2U, 2U, 2U);    /* 'A' */
    lh_draw_mask_init(&masks[2], px_cy, 1U, 2U, 1U);   /* U+0410 */

    lh_font_glyph_t glyphs[3];
    lh_font_glyph_init(&glyphs[0], 0, 0, 4U);
    lh_font_glyph_init(&glyphs[1], 1, -6, 7U);
    lh_font_glyph_init(&glyphs[2], 0, -6, 6U);

    lh_font_range_t ranges[3];
    lh_font_range_init(&ranges[0], ' ', 1U, 0U);
    lh_font_range_init(&ranges[1], 'A', 1U, 1U);
    lh_font_range_init(&ranges[2], 0x0410U, 1U, 2U);

    lh_font_t font;
    lh_font_init(&font, ranges, 3U, glyphs, masks, 3U, 8, 12, 6);

    lh_u16_t idx = 0U;
    ASSERT_TRUE(lh_font_try_find_glyph(&font, 'A', &idx));
    EXPECT_EQ(idx, 1U);
    ASSERT_TRUE(lh_font_try_find_glyph(&font, 0x0410U, &idx));
    EXPECT_EQ(idx, 2U);
    EXPECT_FALSE(lh_font_try_find_glyph(&font, '?', &idx));

    /* Empty text measures (0, 0). */
    lh_str_view_t empty;
    lh_str_view_init_empty(&empty);
    lh_math_size_t size;
    lh_font_measure_text(&font, empty, &size);
    EXPECT_EQ(lh_math_size_get_width(&size), 0);
    EXPECT_EQ(lh_math_size_get_height(&size), 0);

    /* "A ?\xD0\x90" -> 7 + 4 + 0 + 6 = 17, line_height = 12. */
    const char *raw = "A ?\xD0\x90";
    lh_str_view_t text;
    lh_str_view_init_by_size(&text, raw, lh_str_ptr_len(raw));
    lh_font_measure_text(&font, text, &size);
    EXPECT_EQ(lh_math_size_get_width(&size), 17);
    EXPECT_EQ(lh_math_size_get_height(&size), 12);
}

TEST(font, measure_x_hit_test_and_word_wrap)
{
    lh_draw_mask_t masks[5];
    lh_draw_mask_init(&masks[0], lh_null, 0U, 0U, 0U); /* ' ' */
    lh_draw_mask_init(&masks[1], lh_null, 0U, 0U, 0U); /* '\n' */
    lh_draw_mask_init(&masks[2], lh_null, 0U, 0U, 0U); /* 'a' */
    lh_draw_mask_init(&masks[3], lh_null, 0U, 0U, 0U); /* 'b' */
    lh_draw_mask_init(&masks[4], lh_null, 0U, 0U, 0U); /* U+0410 */

    lh_font_glyph_t glyphs[5];
    lh_font_glyph_init(&glyphs[0], 0, 0, 4U);  /* ' ': 4 */
    lh_font_glyph_init(&glyphs[1], 0, 0, 0U);  /* '\n': 0 */
    lh_font_glyph_init(&glyphs[2], 0, -6, 6U); /* 'a': 6 */
    lh_font_glyph_init(&glyphs[3], 0, -6, 8U); /* 'b': 8 */
    lh_font_glyph_init(&glyphs[4], 0, -6, 10U); /* U+0410: 10 */

    lh_font_range_t ranges[4];
    lh_font_range_init(&ranges[0], '\n', 1U, 1U);
    lh_font_range_init(&ranges[1], ' ', 1U, 0U);
    lh_font_range_init(&ranges[2], 'a', 2U, 2U);
    lh_font_range_init(&ranges[3], 0x0410U, 1U, 4U);

    lh_font_t font;
    lh_font_init(&font, ranges, 4U, glyphs, masks, 5U, 8, 12, 6);

    const char *raw = "ab \xD0\x90" "a\nbb";
    lh_str_view_t text = lh_str_view_lit("ab \xD0\x90" "a\nbb");

    /* measure_x: "ab " = 6 + 8 + 4 = 18; "ab \xD0\x90" = 28 */
    EXPECT_EQ(lh_font_measure_x(&font, text, 0U), 0);
    EXPECT_EQ(lh_font_measure_x(&font, text, 2U), 14);
    EXPECT_EQ(lh_font_measure_x(&font, text, 3U), 18);
    EXPECT_EQ(lh_font_measure_x(&font, text, 5U), 28);
    EXPECT_EQ(lh_font_measure_x(&font, text, 999U), 50);

    /* hit_test: 'a'=[0..6), 'b'=[6..14), ' '=[14..18), U+0410=[18..28) */
    EXPECT_EQ(lh_font_hit_test(&font, text, -5), 0U);
    EXPECT_EQ(lh_font_hit_test(&font, text, 2), 0U);
    EXPECT_EQ(lh_font_hit_test(&font, text, 3), 1U);
    EXPECT_EQ(lh_font_hit_test(&font, text, 10), 2U);
    EXPECT_EQ(lh_font_hit_test(&font, text, 20), 3U);
    EXPECT_EQ(lh_font_hit_test(&font, text, 24), 5U);
    EXPECT_EQ(lh_font_hit_test(&font, text, 500), lh_str_ptr_len(raw));

    /* wrap_next with max_width = 20:
       line 1: "ab" (end=2, next=3, width=14)
       line 2: "\xD0\x90a" (end=6, next=7, width=16)
       line 3: "bb" (end=9, next=9, width=16) */
    lh_usize_t line_end = 0U;
    lh_usize_t next_offset = 0U;
    lh_math_scalar_t width = 0;

    ASSERT_TRUE(lh_font_wrap_next(&font, text, 0U, 20, &line_end, &next_offset, &width));
    EXPECT_EQ(line_end, 2U);
    EXPECT_EQ(next_offset, 3U);
    EXPECT_EQ(width, 14);

    ASSERT_TRUE(lh_font_wrap_next(&font, text, next_offset, 20, &line_end, &next_offset, &width));
    EXPECT_EQ(line_end, 6U);
    EXPECT_EQ(next_offset, 7U);
    EXPECT_EQ(width, 16);

    ASSERT_TRUE(lh_font_wrap_next(&font, text, next_offset, 20, &line_end, &next_offset, &width));
    EXPECT_EQ(line_end, 9U);
    EXPECT_EQ(next_offset, 9U);
    EXPECT_EQ(width, 16);

    EXPECT_FALSE(lh_font_wrap_next(&font, text, next_offset, 20, &line_end, &next_offset, &width));
}
