#include <gtest/gtest.h>

#include <lh/test/gl/draw_log.h>
#include <lh/test/gl/tiny_font.h>

#include <lh/gl/text.h>
#include <lh/test/out.h>

namespace
{
using lh_test::rect_is;
using lh_test::rect_of;
using lh_test::tiny_font;

lh_gl_point_t
point_of(int x, int y)
{
    lh_gl_point_t point;
    lh_gl_point_init(lh_addr_of(point), x, y);
    return point;
}

TEST(ui_text, next_code_reads_one_code_and_stops_at_the_end)
{
    const lh_char_t *cursor = "Ab";

    EXPECT_EQ(lh_gl_text_next_code(lh_addr_of(cursor)), static_cast<lh_u32_t>('A'));
    EXPECT_EQ(lh_gl_text_next_code(lh_addr_of(cursor)), static_cast<lh_u32_t>('b'));
    EXPECT_EQ(lh_gl_text_next_code(lh_addr_of(cursor)), 0U);
    EXPECT_EQ(lh_gl_text_next_code(lh_addr_of(cursor)), 0U);
    EXPECT_EQ(lh_ptr_deref(cursor), '\0');
}

TEST(ui_text, lines_split_on_newline)
{
    const lh_char_t *text = "AB\nA\n";

    EXPECT_EQ(lh_gl_text_get_line_end(text), text + 2);
    EXPECT_EQ(lh_gl_text_get_next_line(text), text + 3);
    EXPECT_EQ(lh_gl_text_get_next_line(text + 3), text + 5);
    EXPECT_TRUE(lh_null_eq(lh_gl_text_get_next_line(text + 5)));
    EXPECT_EQ(lh_gl_text_count_lines(text), 3U);
    EXPECT_EQ(lh_gl_text_count_lines(""), 1U);
    EXPECT_EQ(lh_gl_text_count_lines(nullptr), 0U);
}

TEST(ui_text, width_sums_advances_and_takes_the_widest_line)
{
    EXPECT_EQ(lh_gl_text_get_line_width(tiny_font(), "AB\nA"), lh_gl_scalar(7));
    EXPECT_EQ(lh_gl_text_get_line_width(tiny_font(), "AZB"), lh_gl_scalar(7));
    EXPECT_EQ(lh_gl_text_get_width(tiny_font(), "A\nBB\nA"), lh_gl_scalar(8));
    EXPECT_EQ(lh_gl_text_get_width(tiny_font(), nullptr), lh_gl_scalar(0));
}

TEST(ui_text, size_and_rect_are_widest_line_by_lines)
{
    const lh_gl_size_t size = lh_test::out(lh_gl_text_get_size, tiny_font(), "AB\nA");

    EXPECT_EQ(lh_gl_size_get_width(lh_addr_of(size)), lh_gl_scalar(7));
    EXPECT_EQ(lh_gl_size_get_height(lh_addr_of(size)), lh_gl_scalar(4));
    EXPECT_TRUE(rect_is(lh_test::out(lh_gl_text_get_rect, tiny_font(), "AB\nA", point_of(5, 6)), rect_of(5, 6, 7, 4)));
    EXPECT_TRUE(rect_is(lh_test::out(lh_gl_text_get_line_rect, tiny_font(), "B\nAA", point_of(1, 2)), rect_of(1, 2, 4, 2)));
}

TEST(ui_text, the_ink_is_shorter_than_the_line_and_starts_below_its_top)
{
    const lh_gl_font_t *font = lh_gl_font_get_default();
    const lh_gl_point_t origin = point_of(0, 0);
    const lh_gl_size_t size = lh_test::out(lh_gl_text_get_size, font, "Hide panel");
    const lh_gl_rect_t ink = lh_test::out(lh_gl_text_get_ink_rect, font, "Hide panel", origin);

    /* The whole reason the rule exists: Roboto 16 px is a 22 px line whose ink
       starts five rows down, so a size that answered "the line" was centring
       the padding and drew every caption low. */
    EXPECT_LT(lh_gl_size_get_height(lh_addr_of(size)),
              lh_cast_static(lh_gl_scalar_t, lh_gl_font_get_line_height(font)));
    EXPECT_GT(lh_gl_text_get_ink_top(font, "Hide panel"), lh_gl_scalar(0));
    /* @p origin is where the ink goes, and the rect says so. */
    EXPECT_EQ(lh_gl_point_get_y(lh_gl_rect_get_origin(lh_addr_of(ink))),
              lh_gl_point_get_y(lh_addr_of(origin)));
}

/* The box a text is centred in is the cap line down to the baseline — a metric
   of the font, the same for every word it draws. The ink is the other end of
   the same mistake: it is as tall as the tallest and the lowest letter of *this*
   word, so a caption whose text has a descender sat a row lower than the same
   caption without one, and an odd ink in an even box has no exact middle to sit
   on at all. */
TEST(ui_text, the_size_is_the_cap_line_to_the_baseline_and_not_the_ink)
{
    const lh_gl_font_t *font = lh_gl_font_get_default();
    const lh_gl_scalar_t cap = lh_gl_scalar_of(lh_gl_font_get_cap_height(font));
    const lh_gl_point_t origin = point_of(0, 0);
    const lh_gl_size_t with_tail = lh_test::out(lh_gl_text_get_size, font, "Hide panel");
    const lh_gl_size_t without = lh_test::out(lh_gl_text_get_size, font, "Hide");
    const lh_gl_rect_t tail_ink = lh_test::out(lh_gl_text_get_ink_rect, font, "Hide panel", origin);
    const lh_gl_rect_t ink = lh_test::out(lh_gl_text_get_ink_rect, font, "Hide", origin);

    EXPECT_GT(cap, lh_gl_scalar(0));
    EXPECT_EQ(lh_gl_size_get_height(lh_addr_of(with_tail)), cap);
    /* A descender hangs below the box instead of pushing it: the box is where the
       letters stand, and the ink is bigger than the box says. */
    EXPECT_LT(lh_gl_size_get_height(lh_addr_of(with_tail)),
              lh_gl_size_get_height(lh_gl_rect_get_size(lh_addr_of(tail_ink))));
    /* With no descender the two are the same, which is what keeps the box honest
       for the many strings that have none. */
    EXPECT_EQ(lh_gl_size_get_height(lh_addr_of(without)),
              lh_gl_size_get_height(lh_gl_rect_get_size(lh_addr_of(ink))));
    /* The width is still the pen's either way. */
    EXPECT_EQ(lh_gl_size_get_width(lh_addr_of(with_tail)),
              lh_gl_text_get_line_width(font, "Hide panel"));
}

/* Nothing inked is nothing drawn, whatever the font is: a label with a space in
   it has to collapse like an empty one, or every gap in a layout holds a row. */
TEST(ui_text, a_text_with_no_ink_in_it_has_no_height)
{
    const lh_gl_size_t spaces = lh_test::out(lh_gl_text_get_size, tiny_font(), "  ");
    const lh_gl_size_t empty = lh_test::out(lh_gl_text_get_size, tiny_font(), "");
    const lh_gl_size_t none = lh_test::out(lh_gl_text_get_size, tiny_font(), nullptr);

    EXPECT_EQ(lh_gl_scalar_of(lh_gl_text_count_lines("")), lh_gl_scalar(1));
    EXPECT_EQ(lh_gl_size_get_height(lh_addr_of(spaces)), lh_gl_scalar(0));
    EXPECT_EQ(lh_gl_size_get_height(lh_addr_of(empty)), lh_gl_scalar(0));
    EXPECT_EQ(lh_gl_size_get_height(lh_addr_of(none)), lh_gl_scalar(0));
}

TEST(ui_text, the_pixels_land_where_the_ink_rect_says)
{
    lh_test::draw_log log;
    const lh_gl_font_t *font = lh_gl_font_get_default();
    const lh_gl_point_t origin = point_of(3, 4);
    const lh_gl_rect_t ink = lh_test::out(lh_gl_text_get_ink_rect, font, "Hide panel", origin);
    lh_s32_t top = 0;
    lh_s32_t bottom = 0;

    lh_gl_color_t color;
    lh_gl_color_init(lh_addr_of(color), 1, 2, 3, 255);
    lh_gl_canvas_t canvas;
    lh_test::draw_log_init(lh_addr_of(log), lh_addr_of(canvas), false, false, true);

    lh_gl_text_draw(lh_addr_of(canvas), font, "Hide panel", origin, lh_addr_of(color));

    ASSERT_GT(log.mask_count, 0);
    for (int i = 0; i < log.mask_count; ++i)
    {
        const lh_gl_point_t *at = lh_gl_rect_get_origin(lh_addr_of(log.masks[i]));
        const lh_gl_size_t *size = lh_gl_rect_get_size(lh_addr_of(log.masks[i]));
        const lh_s32_t y = static_cast<lh_s32_t>(lh_gl_point_get_y(at));
        const lh_s32_t tail = y + static_cast<lh_s32_t>(lh_gl_size_get_height(size));

        top = i == 0 || y < top ? y : top;
        bottom = i == 0 || tail > bottom ? tail : bottom;
    }
    /* Measure and draw are one rule: the pixels span the measured rect exactly,
       top to bottom. Drawing from the line box would start them rows higher. */
    EXPECT_EQ(top,
              lh_cast_static(lh_s32_t, lh_gl_point_get_y(lh_gl_rect_get_origin(lh_addr_of(ink)))));
    EXPECT_EQ(bottom,
              lh_cast_static(lh_s32_t,
                             lh_gl_point_get_y(lh_gl_rect_get_origin(lh_addr_of(ink))) +
                                 lh_cast_static(lh_s32_t, lh_gl_size_get_height(lh_gl_rect_get_size(
                                                              lh_addr_of(ink))))));
}

TEST(ui_text, draw_places_each_glyph_at_the_pen)
{
    lh_test::draw_log log;
    lh_gl_color_t color;

    lh_gl_color_init(lh_addr_of(color), 1, 2, 3, 255);
    lh_gl_canvas_t canvas;
    lh_test::draw_log_init(lh_addr_of(log), lh_addr_of(canvas), false, false, true);

    lh_gl_text_draw(lh_addr_of(canvas), tiny_font(), "AZB\nB", point_of(10, 20), lh_addr_of(color));

    ASSERT_EQ(log.mask_count, 3);
    EXPECT_TRUE(rect_is(log.masks[0], rect_of(10, 20, 2, 2)));
    EXPECT_TRUE(rect_is(log.masks[1], rect_of(13, 20, 1, 1)));
    EXPECT_TRUE(rect_is(log.masks[2], rect_of(10, 22, 1, 1)));
}

TEST(ui_text, draw_code_returns_the_advance)
{
    lh_test::draw_log log;
    lh_gl_color_t color;

    lh_gl_color_init(lh_addr_of(color), 1, 2, 3, 255);
    lh_gl_canvas_t canvas;
    lh_test::draw_log_init(lh_addr_of(log), lh_addr_of(canvas), false, false, true);

    EXPECT_EQ(lh_gl_text_draw_code(lh_addr_of(canvas), tiny_font(), 'B', point_of(0, 0), lh_addr_of(color)),
              lh_gl_scalar(4));
    EXPECT_EQ(lh_gl_text_draw_code(lh_addr_of(canvas), tiny_font(), 'Z', point_of(0, 0), lh_addr_of(color)),
              lh_gl_scalar(0));
    EXPECT_EQ(log.mask_count, 1);
}

TEST(ui_text, lines_outside_the_clip_are_skipped)
{
    lh_test::draw_log log;
    const lh_gl_rect_t clip = rect_of(0, 0, 100, 3);

    lh_gl_color_t color;
    lh_gl_color_init(lh_addr_of(color), 1, 2, 3, 255);
    lh_gl_canvas_t canvas;
    lh_test::draw_log_init(lh_addr_of(log), lh_addr_of(canvas), false, true, true);
    lh_gl_canvas_push(lh_addr_of(canvas), point_of(0, 0), lh_addr_of(clip));

    /* Lines at y 0, 2, 4, 6: the clip ends at 3, so only the first two show. */
    lh_gl_text_draw(lh_addr_of(canvas), tiny_font(), "A\nA\nA\nA", point_of(0, 0), lh_addr_of(color));
    lh_gl_canvas_pop(lh_addr_of(canvas));

    EXPECT_EQ(log.mask_count, 2);
}

/* The alignment turns a box and a measured text into one point. What matters is
   that the padding is taken off first, that centre really is the middle, and that
   text with nowhere to go starts at the near edge instead of going off it. */

lh_gl_point_t
aligned_at(int box_x, int box_y, int box_w, int box_h, int pad, lh_gl_scalar_t text_w, lh_gl_scalar_t text_h,
           lh_gl_text_align_h_t horizontal, lh_gl_text_align_v_t vertical)
{
    lh_gl_rect_t box;

    lh_gl_rect_init(lh_addr_of(box), box_x, box_y, box_w, box_h);
    lh_gl_insets_t padding;
    lh_gl_insets_init_all(lh_addr_of(padding), pad);
    lh_gl_size_t size;
    lh_gl_size_init(lh_addr_of(size), text_w, text_h);
    return lh_test::out(lh_gl_text_align_get_origin, lh_addr_of(box), lh_addr_of(padding), size, horizontal, vertical);
}

void
expect_origin(const lh_gl_point_t &at, int x, int y)
{
    EXPECT_EQ(lh_gl_point_get_x(lh_addr_of(at)), x);
    EXPECT_EQ(lh_gl_point_get_y(lh_addr_of(at)), y);
}

TEST(ui_text_align, left_and_top_are_the_padded_corner)
{
    expect_origin(aligned_at(10, 20, 100, 40, 5, 30, 10, lh_gl_text_align_h_left, lh_gl_text_align_v_top), 15, 25);
    expect_origin(aligned_at(10, 20, 100, 40, 0, 30, 10, lh_gl_text_align_h_left, lh_gl_text_align_v_top), 10, 20);
}

TEST(ui_text_align, centre_is_the_middle_of_the_room_the_padding_leaves)
{
    /* 100 wide less 5 and 5 leaves 90, text 30: (90 - 30) / 2 = 30 past the left
       inset, so x is 15 + 30. Vertically 40 less 5 and 5 leaves 30, text 10, so
       (30 - 10) / 2 = 10 and y is 25 + 10. */
    expect_origin(aligned_at(10, 20, 100, 40, 5, 30, 10, lh_gl_text_align_h_center, lh_gl_text_align_v_center), 45, 35);
}

TEST(ui_text_align, right_and_bottom_end_at_the_far_edge)
{
    expect_origin(aligned_at(10, 20, 100, 40, 5, 30, 10, lh_gl_text_align_h_right, lh_gl_text_align_v_bottom), 75,
                  45);
}

TEST(ui_text_align, text_wider_or_taller_than_its_box_starts_at_the_near_edge)
{
    /* There is nowhere else to start, and a negative offset would push the first
       glyph off the box and out of the clip with it. */
    expect_origin(aligned_at(10, 20, 40, 12, 0, 100, 40, lh_gl_text_align_h_center, lh_gl_text_align_v_center), 10,
                  20);
    expect_origin(aligned_at(10, 20, 40, 12, 0, 100, 40, lh_gl_text_align_h_right, lh_gl_text_align_v_bottom), 10,
                  20);
}

TEST(ui_text_align, a_null_box_is_the_empty_one_and_a_null_padding_is_none)
{
    lh_gl_size_t size;

    lh_gl_size_init(lh_addr_of(size), 10, 10);
    lh_gl_rect_t box;
    lh_gl_rect_init(lh_addr_of(box), 7, 9, 30, 20);

    expect_origin(lh_test::out(lh_gl_text_align_get_origin, lh_addr_of(box), (const lh_gl_insets_t *)lh_null, size,
                                               lh_gl_text_align_h_left, lh_gl_text_align_v_top),
                  7, 9);
    expect_origin(lh_test::out(lh_gl_text_align_get_origin, (const lh_gl_rect_t *)lh_null, (const lh_gl_insets_t *)lh_null, size,
                                               lh_gl_text_align_h_center, lh_gl_text_align_v_center),
                  0, 0);
}

/* Each axis on its own: none of them is below 0, a centre rounds half up, and text
   bigger than the room starts at the near edge for every alignment. */
TEST(ui_text_align, each_axis_offsets_by_its_own_alignment_and_never_below_zero)
{
    EXPECT_EQ(lh_gl_text_align_get_dx(lh_gl_text_align_h_left, 30, 10), 0);
    EXPECT_EQ(lh_gl_text_align_get_dx(lh_gl_text_align_h_center, 30, 10), 10);
    EXPECT_EQ(lh_gl_text_align_get_dx(lh_gl_text_align_h_center, 30, 9), 11) << "half up";
    EXPECT_EQ(lh_gl_text_align_get_dx(lh_gl_text_align_h_right, 30, 10), 20);
    EXPECT_EQ(lh_gl_text_align_get_dx(lh_gl_text_align_h_right, 10, 30), 0);
    EXPECT_EQ(lh_gl_text_align_get_dx(lh_gl_text_align_h_center, 10, 30), 0);

    EXPECT_EQ(lh_gl_text_align_get_dy(lh_gl_text_align_v_top, 20, 4), 0);
    EXPECT_EQ(lh_gl_text_align_get_dy(lh_gl_text_align_v_center, 20, 4), 8);
    EXPECT_EQ(lh_gl_text_align_get_dy(lh_gl_text_align_v_bottom, 20, 4), 16);
    EXPECT_EQ(lh_gl_text_align_get_dy(lh_gl_text_align_v_bottom, 4, 20), 0);
}

} // namespace

/* -- Where the line is, on the font that is actually in the binary ---------
   The instrument, not a claim: the tiny font has cap height 2 out of a line of 2 and
   an ascent of 2, so all three of its metrics are the same number and it cannot tell
   two rules apart — it says a baseline is 4 and a cap height is 4 and never notices
   they are different questions. This one prints the metrics Roboto 16 has, all of
   them different, and then holds them still.

   Denominator first: the run's own ink is not nothing, or every number below it is
   a reading of nothing. */
TEST(ui_text, roboto_16_has_the_metrics_the_measured_numbers_come_from)
{
    const lh_gl_font_t *font = lh_gl_font_get_default();
    const char *text = "Hide panel";
    int x = 0;

    lh_gl_point_t origin;
    lh_gl_point_init(lh_addr_of(origin), x, 0);
    lh_gl_size_t size = lh_test::out(lh_gl_text_get_size, font, text);
    lh_gl_rect_t ink = lh_test::out(lh_gl_text_get_ink_rect, font, text, origin);
    lh_gl_mask_t cap_mask;
    lh_gl_font_get_glyph(font, 'H', lh_addr_of(cap_mask));
    lh_gl_mask_t x_mask;
    lh_gl_font_get_glyph(font, 'x', lh_addr_of(x_mask));

    fprintf(stderr,
            "        line %d ascent %d cap %d\n"
            "        top(H) %d ink_top(H) %d ink_bottom(H) %d mask(H) %d\n"
            "        top(x) %d ink_top(x) %d ink_bottom(x) %d mask(x) %d\n"
            "        size w %d h %d\n"
            "        ink of the run at y %d..%d (origin y 0)\n"
            "        ink_top(run) %d\n",
            (int)lh_gl_font_get_line_height(font), (int)lh_gl_font_get_ascent(font),
            (int)lh_gl_font_get_cap_height(font), (int)lh_gl_font_get_top(font, 'H'),
            (int)lh_gl_font_get_ink_top(font, 'H'), (int)lh_gl_font_get_ink_bottom(font, 'H'),
            (int)lh_gl_mask_get_height(lh_addr_of(cap_mask)), (int)lh_gl_font_get_top(font, 'x'),
            (int)lh_gl_font_get_ink_top(font, 'x'), (int)lh_gl_font_get_ink_bottom(font, 'x'),
            (int)lh_gl_mask_get_height(lh_addr_of(x_mask)),
            (int)lh_gl_size_get_width(lh_addr_of(size)),
            (int)lh_gl_size_get_height(lh_addr_of(size)),
            (int)lh_gl_point_get_y(lh_gl_rect_get_origin(lh_addr_of(ink))),
            (int)lh_gl_point_get_y(lh_gl_rect_get_origin(lh_addr_of(ink))) +
                (int)lh_gl_size_get_height(lh_gl_rect_get_size(lh_addr_of(ink))),
            (int)lh_gl_text_get_ink_top(font, text));

    EXPECT_EQ(lh_gl_size_get_height(lh_gl_rect_get_size(lh_addr_of(ink))), 15)
        << "the run has no ink, so nothing below it means anything";

    /* These are the numbers the project's own measurements are written in — the
       demo's caption block is 12 rows on it, its baseline lands on row 200 and the
       'x' beside it is 9 rows on 191..199. A font regenerated at another size moves
       all of them, and it has to be said out loud rather than found later in a
       screenshot: every figure the docs quote is read off these. */
    EXPECT_EQ(lh_gl_font_get_line_height(font), 22);
    EXPECT_EQ(lh_gl_font_get_ascent(font), 17);
    EXPECT_EQ(lh_gl_font_get_cap_height(font), 12);
    EXPECT_EQ(lh_gl_font_get_ink_bottom(font, 'H'), 17) << "a capital does not stand on the baseline";
    EXPECT_EQ(lh_gl_font_get_ink_bottom(font, 'x'), 17) << "neither does an x-height letter";
    EXPECT_EQ(lh_gl_font_get_ink_top(font, 'x'), 8);
    EXPECT_EQ(lh_gl_size_get_height(lh_addr_of(size)), 12) << "the block is no longer the cap line";
    EXPECT_EQ(lh_gl_text_get_ink_top(font, text), 5);
}


TEST(ui_text, russian_is_measured_and_drawn_and_not_skipped)
{
    /* The whole chain, not the table: bytes -> code point -> run -> glyph -> pen.

       Every one of those can be wrong while the text still *measures*: a font with no
       Cyrillic in it still returns a width for every string, and that width is 0 --
       a plausible number, and a text that is a bit short rather than one that is
       obviously missing. So the width is compared with the sum of the glyphs' advances
       (0 if and only if the lookups found nothing), and then the word is **drawn** and
       the canvas is asked what it was given: one mask per letter, each of them with
       real width, each one further right than the last.

       The transliterated control matters too. Six Cyrillic letters and six Latin ones
       are not the same number of pixels, so a run that returned the *Latin* glyph for
       a Cyrillic code -- the failure that looks like a font with the wrong shapes in it
       rather than a font with none -- would still measure a width. */
    const lh_gl_font_t *font = lh_gl_font_get_default();
    /* "Privet" in UTF-8: 12 bytes, six code points. Spelled as bytes so that the file
       says the same thing whatever the compiler thinks a source encoding is. */
    const char *russian = "\xD0\x9F\xD1\x80\xD0\xB8\xD0\xB2\xD0\xB5\xD1\x82";
    static const lh_u32_t codes[] = {0x041F, 0x0440, 0x0438, 0x0432, 0x0435, 0x0442};
    lh_test::draw_log log;
    int summed = 0;

    ASSERT_EQ(lh_null_eq(font), lh_bool_false);
    for (int i = 0; i < 6; ++i)
    {
        ASSERT_EQ(lh_gl_font_has_code(font, codes[i]), lh_bool_true)
            << "code point U+" << std::hex << codes[i] << " is not in the font at all";
        summed += lh_gl_font_get_advance(font, codes[i]);
    }
    EXPECT_GT(summed, 0) << "six Cyrillic letters that all advance zero";
    EXPECT_EQ(lh_gl_text_get_width(font, russian), lh_gl_scalar_of(summed));
    EXPECT_NE(lh_gl_text_get_width(font, russian), lh_gl_text_get_width(font, "Privet"));

    lh_gl_color_t color;
    lh_gl_color_init(lh_addr_of(color), 1, 2, 3, 255);
    lh_gl_canvas_t canvas;
    lh_test::draw_log_init(lh_addr_of(log), lh_addr_of(canvas), false, false, true);
    lh_gl_text_draw(lh_addr_of(canvas), font, russian, point_of(10, 20), lh_addr_of(color));

    ASSERT_EQ(log.mask_count, 6) << "six letters should have handed the canvas six masks";
    for (int i = 0; i < log.mask_count; ++i)
    {
        const lh_gl_rect_t *mask = lh_addr_of(log.masks[i]);

        EXPECT_GT(lh_cast_static(int, lh_gl_size_get_width(lh_gl_rect_get_size(mask))), 0)
            << "letter " << i << " drew a mask with no width";
        EXPECT_GT(lh_cast_static(int, lh_gl_size_get_height(lh_gl_rect_get_size(mask))), 0)
            << "letter " << i << " drew a mask with no height";
        if (i > 0)
        {
            EXPECT_GT(lh_cast_static(int, lh_gl_rect_get_origin(mask)->x),
                      lh_cast_static(int, lh_gl_rect_get_origin(lh_addr_of(log.masks[i - 1]))->x))
                << "letter " << i << " did not move the pen";
        }
    }
    EXPECT_EQ(lh_cast_static(
                  int, lh_gl_point_get_x(lh_gl_rect_get_origin(lh_addr_of(log.masks[5]))) +
                           lh_gl_size_get_width(lh_gl_rect_get_size(lh_addr_of(log.masks[5])))),
              10 + summed)
        << "the pen ended somewhere other than the width the text measured";
}

TEST(ui_text, a_code_the_font_has_no_glyph_for_draws_nothing_and_moves_nothing)
{
    /* The two codes Roboto has no glyph for. They are not in a run, so a text holding
       one is not a shorter text -- it is a text with a gap in it, and the gap must not
       become a space. */
    const lh_gl_font_t *font = lh_gl_font_get_default();
    lh_test::draw_log log;

    ASSERT_EQ(lh_null_eq(font), lh_bool_false);
    ASSERT_EQ(lh_gl_font_has_code(font, 0x00ADU), lh_bool_false); /* soft hyphen */
    ASSERT_EQ(lh_gl_font_has_code(font, 0x00B8U), lh_bool_false); /* spacing diaeresis */
    EXPECT_EQ(lh_gl_font_get_advance(font, 0x00ADU), 0);
    EXPECT_EQ(lh_gl_text_get_width(font, "\xC2\xAD"), lh_gl_scalar(0));

    lh_gl_color_t color;
    lh_gl_color_init(lh_addr_of(color), 1, 2, 3, 255);
    lh_gl_canvas_t canvas;
    lh_test::draw_log_init(lh_addr_of(log), lh_addr_of(canvas), false, false, true);
    lh_gl_text_draw(lh_addr_of(canvas), font, "\xC2\xAD", point_of(10, 20), lh_addr_of(color));
    EXPECT_EQ(log.mask_count, 0);
}

/* -- Lines a width breaks -------------------------------------------------- */

/* The tiny font: 'A' 3 wide and inked, ' ' no glyph and no width. Three words of
   "AA" are 6 each; in 7 the second word would not fit after the first, so every word
   is a line. */
TEST(ui_text, a_width_breaks_text_before_the_word_that_would_not_fit)
{
    const lh_gl_font_t *font = lh_test::tiny_font();
    const lh_gl_scalar_t line = lh_gl_scalar_of(lh_gl_font_get_line_height(font));
    const lh_gl_size_t one = lh_test::out(lh_gl_text_get_size, font, "AA AA AA");
    const lh_gl_size_t three = lh_test::out(lh_gl_text_get_size_wrapped, font, "AA AA AA", lh_gl_scalar(7));

    EXPECT_EQ(lh_gl_size_get_height(&three), lh_gl_size_get_height(&one) + 2 * line);
    EXPECT_EQ(lh_gl_size_get_width(&three), lh_gl_scalar(6)) << "the widest line is one word";
    /* With no width it is the plain text, line breaks and all. */
    const lh_gl_size_t none = lh_test::out(lh_gl_text_get_size_wrapped, font, "AA AA AA", lh_gl_scalar(0));
    EXPECT_EQ(lh_gl_size_get_height(&none), lh_gl_size_get_height(&one));
    EXPECT_EQ(lh_gl_size_get_width(&none), lh_gl_size_get_width(&one));
}

/* A word wider than the whole width is cut inside it, never before its first
   letter: "AAAA" in 7 is "AA" and "AA", and in 1 it is a letter a line. */
TEST(ui_text, a_word_wider_than_the_width_is_cut_and_a_line_always_takes_a_letter)
{
    const lh_gl_font_t *font = lh_test::tiny_font();
    const lh_gl_scalar_t line = lh_gl_scalar_of(lh_gl_font_get_line_height(font));
    const lh_gl_size_t one = lh_test::out(lh_gl_text_get_size, font, "AAAA");
    const lh_gl_size_t two = lh_test::out(lh_gl_text_get_size_wrapped, font, "AAAA", lh_gl_scalar(7));
    const lh_gl_size_t four = lh_test::out(lh_gl_text_get_size_wrapped, font, "AAAA", lh_gl_scalar(1));

    EXPECT_EQ(lh_gl_size_get_height(&two), lh_gl_size_get_height(&one) + line);
    EXPECT_EQ(lh_gl_size_get_height(&four), lh_gl_size_get_height(&one) + 3 * line);
}

/* Every letter is drawn once, wrapped or not, and each line of a centred paragraph
   is centred on its own: "A" under "AAA" starts 3 in. */
TEST(ui_text, wrapped_lines_are_drawn_and_a_centred_line_is_centred_on_its_own)
{
    lh_test::draw_log log;
    const lh_gl_font_t *font = lh_test::tiny_font();
    const lh_gl_point_t origin = point_of(0, 10);

    lh_gl_color_t color;
    lh_gl_color_init(lh_addr_of(color), 1, 2, 3, 255);
    lh_gl_canvas_t canvas;
    lh_test::draw_log_init(lh_addr_of(log), lh_addr_of(canvas), false, false, true);
    lh_gl_text_draw_wrapped(lh_addr_of(canvas), font, "AAA A", origin, lh_addr_of(color), lh_gl_scalar(10),
                            lh_gl_text_align_h_center);
    ASSERT_EQ(log.mask_count, 4);
    EXPECT_EQ((int)lh_gl_point_get_x(lh_gl_rect_get_origin(lh_addr_of(log.masks[0]))), 0);
    EXPECT_EQ((int)lh_gl_point_get_x(lh_gl_rect_get_origin(lh_addr_of(log.masks[3]))), 3)
        << "the one-letter line is centred under the three-letter one";
}
