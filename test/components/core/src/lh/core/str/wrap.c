/**
 * @file wrap.c
 * @brief Tests for `lh/core/str/wrap.h`.
 *
 * A monospace font of 10 pixels a code — 0 for '~', which has no glyph — breaks
 * texts the ways the line rules say: at the last space before the edge, at a line
 * feed wherever it is, a word wider than the width on a line of its own and cut,
 * a first letter wider than the width still taking its line, spaces hanging past
 * the edge and skipped before the next line, and no breaking at a width of 0.
 */

#include <lh/core/str/wrap.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_s32_t
mono(lh_ptr context, lh_u32_t code)
{
    (lh_void) context;
    return code == '~' ? 0 : 10;
}

/* Every line of @p text broken to @p width, each in brackets. */
lh_test_string_t
lines_of(const lh_char_t *text, lh_s32_t width)
{
    lh_test_string_t lines = {0};
    lh_str_wrap_t line;

    for (const lh_char_t *at = text; lh_str_wrap_measure(&line, at, width, mono, lh_null);
         at = lh_str_wrap_get_next(&line))
    {
        const lh_char_t *begin = lh_str_wrap_get_begin(&line);

        lh_test_string_append(&lines, "[");
        lh_test_string_append_bytes(&lines, begin, lh_ptr_udiff(lh_str_wrap_get_end(&line), begin));
        lh_test_string_append(&lines, "]");
    }
    return lines;
}

lh_void
str_wrap_a_line_feed_or_the_end_ends_a_line(lh_test_t *test)
{
    lh_test_check(test, lh_str_wrap_is_line_end('\n'));
    lh_test_check(test, lh_str_wrap_is_line_end(0U));
    lh_test_check(test, !lh_str_wrap_is_line_end('A'));
    lh_test_check(test, !lh_str_wrap_is_line_end(' '));
}

lh_void
str_wrap_words_break_at_the_last_space_before_the_edge(lh_test_t *test)
{
    /* 6 codes a line. */
    lh_test_check_string_eq(test, lines_of("one two three four", 60), "[one][two][three][four]");
    lh_test_check_string_eq(test, lines_of("ab cd ef gh", 60), "[ab cd][ef gh]");
    /* It breaks at the last space; the spaces before that one stay on the line (they
       hang past the edge), and the next line starts past it. */
    lh_test_check_string_eq(test, lines_of("ab   cd", 30), "[ab  ][cd]");
}

lh_void
str_wrap_a_line_feed_breaks_wherever_it_is(lh_test_t *test)
{
    lh_test_check_string_eq(test, lines_of("ab\ncd\n\nef", 0), "[ab][cd][][ef]");
    /* A line feed at the end opens an empty last line. */
    lh_test_check_string_eq(test, lines_of("ab\n", 60), "[ab][]");
}

lh_void
str_wrap_a_long_word_is_cut_and_a_wide_first_letter_takes_its_line(lh_test_t *test)
{
    lh_test_check_string_eq(test, lines_of("abcdefgh", 30), "[abc][def][gh]");
    /* Every line moves the text on. */
    lh_test_check_string_eq(test, lines_of("ab", 5), "[a][b]");
}

lh_void
str_wrap_a_space_hangs_and_a_code_with_no_glyph_takes_no_width(lh_test_t *test)
{
    lh_str_wrap_t line;

    lh_test_require(test, lh_str_wrap_measure(&line, "abc defg", 30, mono, lh_null));
    /* The space past the edge is not counted. */
    lh_test_check_eq(test, lh_str_wrap_get_width(&line), 30);
    lh_test_check_text_eq(test, lh_str_wrap_get_next(&line), "defg");
    lh_test_require(test, lh_str_wrap_measure(&line, "a~~b", 20, mono, lh_null));
    lh_test_check_eq(test, lh_str_wrap_get_width(&line), 20);
    lh_test_check_eq(test, lh_str_wrap_get_next(&line), lh_null);
    lh_test_check(test, !lh_str_wrap_measure(&line, lh_null, 20, mono, lh_null));
    lh_test_check_eq(test, lh_str_wrap_get_begin(&line), lh_null);
}

lh_void
str_wrap_the_next_line_begins_past_the_break(lh_test_t *test)
{
    const char *text = "ab  cd\nef";

    /* Past the spaces. */
    lh_test_check_text_eq(test, lh_str_wrap_get_next_of(text + 2, 30), "cd\nef");
    /* No width: no skipping. */
    lh_test_check_text_eq(test, lh_str_wrap_get_next_of(text + 2, 0), "  cd\nef");
    /* Past the line feed. */
    lh_test_check_text_eq(test, lh_str_wrap_get_next_of(text + 6, 30), "ef");
    /* The end. */
    lh_test_check_eq(test, lh_str_wrap_get_next_of(text + 9, 30), lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_wrap, a_line_feed_or_the_end_ends_a_line),
    lh_test_entry_of(str_wrap, words_break_at_the_last_space_before_the_edge),
    lh_test_entry_of(str_wrap, a_line_feed_breaks_wherever_it_is),
    lh_test_entry_of(str_wrap, a_long_word_is_cut_and_a_wide_first_letter_takes_its_line),
    lh_test_entry_of(str_wrap, a_space_hangs_and_a_code_with_no_glyph_takes_no_width),
    lh_test_entry_of(str_wrap, the_next_line_begins_past_the_break),
};

const lh_test_list_t lh_core_str_wrap_tests = lh_test_list_initializer(entries);
