#include <lh/core/str/line/reader.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
reader_text(const lh_str_view_t *v)
{
    return lh_test_string_from_bytes(lh_str_view_get_data(v), lh_str_view_get_size(v));
}

lh_void
str_line_reader_reads_lines_and_counts_them(lh_test_t *test)
{
    lh_str_line_reader_t reader;

    lh_str_line_reader_init(&reader, lh_str_view_lit("a\r\n\nb"));
    lh_test_check_eq(test, lh_str_line_reader_get_number(&reader), 0u);

    lh_str_view_t line;
    lh_test_require(test, lh_str_line_reader_next(&reader, &line));
    lh_test_check_string_eq(test, reader_text(&line), "a");
    lh_test_check_eq(test, lh_str_line_reader_get_number(&reader), 1u);

    lh_test_require(test, lh_str_line_reader_next(&reader, &line));
    lh_test_check(test, lh_str_view_is_empty(&line));
    lh_test_check_eq(test, lh_str_line_reader_get_number(&reader), 2u);

    lh_test_require(test, lh_str_line_reader_next(&reader, &line));
    lh_test_check_string_eq(test, reader_text(&line), "b");
    lh_test_check_eq(test, lh_str_line_reader_get_number(&reader), 3u);

    lh_test_check(test, !lh_str_line_reader_next(&reader, &line));
    lh_test_check_eq(test, lh_str_line_reader_get_number(&reader), 3u);
}

lh_void
str_line_reader_empty_text_has_no_lines(lh_test_t *test)
{
    lh_str_line_reader_t reader;

    lh_str_line_reader_init(&reader, lh_str_view_empty());
    lh_str_view_t line;
    lh_test_check(test, !lh_str_line_reader_next(&reader, &line));
    lh_test_check_eq(test, lh_str_line_reader_get_number(&reader), 0u);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_line_reader, reads_lines_and_counts_them),
    lh_test_entry_of(str_line_reader, empty_text_has_no_lines),
};

const lh_test_list_t lh_core_str_line_reader_tests = lh_test_list_initializer(entries);
