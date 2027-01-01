#include <string.h>

#include <lh/core/str/split/line.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
split_lines(const char *text)
{
    lh_test_string_t lines = {0};
    lh_usize_t pos = 0;
    lh_str_cptr line;
    lh_usize_t line_size;

    while (lh_str_ptr_split_next_line(text, strlen(text), &pos, &line, &line_size))
    {
        lh_test_string_append(&lines, "[");
        lh_test_string_append_bytes(&lines, line, line_size);
        lh_test_string_append(&lines, "]");
    }
    return lines;
}

lh_void
str_ptr_split_next_line_splits_at_lf(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\nbc\nd"), "[a][bc][d]");
}

lh_void
str_ptr_split_next_line_treats_crlf_as_one_end(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\r\nbc\r\nd"), "[a][bc][d]");
}

lh_void
str_ptr_split_next_line_splits_at_lone_cr(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\rbc\rd"), "[a][bc][d]");
}

lh_void
str_ptr_split_next_line_handles_mixed_ends(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\r\nb\nc\rd"), "[a][b][c][d]");
}

lh_void
str_ptr_split_next_line_trailing_end_adds_no_line(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\n"), "[a]");
    lh_test_check_string_eq(test, split_lines("a\r\n"), "[a]");
    lh_test_check_string_eq(test, split_lines("a\r"), "[a]");
}

lh_void
str_ptr_split_next_line_keeps_empty_lines(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\n\nb"), "[a][][b]");
    lh_test_check_string_eq(test, split_lines("a\r\n\r\nb"), "[a][][b]");
    lh_test_check_string_eq(test, split_lines("\n"), "[]");
    lh_test_check_string_eq(test, split_lines("a\n\n"), "[a][]");
}

lh_void
str_ptr_split_next_line_cr_then_cr_lf_is_two_ends(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\r\r\nb"), "[a][][b]");
}

lh_void
str_ptr_split_next_line_lf_then_cr_is_two_ends(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines("a\n\rb"), "[a][][b]");
}

lh_void
str_ptr_split_next_line_empty_text_has_no_lines(lh_test_t *test)
{
    lh_test_check_string_eq(test, split_lines(""), "");
}

lh_void
str_view_split_next_line_walks_lines_as_views(lh_test_t *test)
{
    const lh_str_view_t text = lh_str_view_lit("key\r\n\r\nvalue");
    lh_usize_t pos = 0;
    lh_str_view_t line;

    lh_test_require(test, lh_str_view_split_next_line(&text, &pos, &line));
    lh_test_check_chars_eq(test, lh_str_view_get_data(&line), lh_str_view_get_size(&line), "key");

    lh_test_require(test, lh_str_view_split_next_line(&text, &pos, &line));
    lh_test_check(test, lh_str_view_is_empty(&line));

    lh_test_require(test, lh_str_view_split_next_line(&text, &pos, &line));
    lh_test_check_chars_eq(test, lh_str_view_get_data(&line), lh_str_view_get_size(&line), "value");

    lh_test_check(test, !lh_str_view_split_next_line(&text, &pos, &line));
}

lh_void
str_view_split_next_line_empty_view_has_no_lines(lh_test_t *test)
{
    const lh_str_view_t text = lh_str_view_empty();
    lh_usize_t pos = 0;
    lh_str_view_t line;

    lh_test_check(test, !lh_str_view_split_next_line(&text, &pos, &line));
}

lh_void
str_view_split_next_line_empty_lines_keep_their_source_address(lh_test_t *test)
{
    const char *texts[] = {"\n", "\r", "\r\n", "\n\n", "\r\n\r\n"};

    for (lh_usize_t i_text = 0; i_text < sizeof(texts) / sizeof(texts[0]); ++i_text)
    {
        const char *text = texts[i_text];

        lh_str_view_t source;
        lh_str_view_init_by_size(&source, text, strlen(text));
        lh_usize_t pos = 0U;
        lh_str_view_t line;
        while (pos < strlen(text))
        {
            const lh_usize_t start = pos;
            lh_test_require(test, lh_str_view_split_next_line(&source, &pos, &line));
            lh_test_check_eq(test, lh_str_view_get_size(&line), 0U);
            lh_test_check_eq(test, lh_str_view_get_data(&line), text + start);
            lh_test_check_gt(test, pos, start);
        }
        lh_test_check(test, !lh_str_view_split_next_line(&source, &pos, &line));
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_split_next_line, splits_at_lf),
    lh_test_entry_of(str_ptr_split_next_line, treats_crlf_as_one_end),
    lh_test_entry_of(str_ptr_split_next_line, splits_at_lone_cr),
    lh_test_entry_of(str_ptr_split_next_line, handles_mixed_ends),
    lh_test_entry_of(str_ptr_split_next_line, trailing_end_adds_no_line),
    lh_test_entry_of(str_ptr_split_next_line, keeps_empty_lines),
    lh_test_entry_of(str_ptr_split_next_line, cr_then_cr_lf_is_two_ends),
    lh_test_entry_of(str_ptr_split_next_line, lf_then_cr_is_two_ends),
    lh_test_entry_of(str_ptr_split_next_line, empty_text_has_no_lines),
    lh_test_entry_of(str_view_split_next_line, walks_lines_as_views),
    lh_test_entry_of(str_view_split_next_line, empty_view_has_no_lines),
    lh_test_entry_of(str_view_split_next_line, empty_lines_keep_their_source_address),
};

const lh_test_list_t lh_core_str_split_line_tests = lh_test_list_initializer(entries);
