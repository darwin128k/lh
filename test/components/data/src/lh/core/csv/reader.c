/**
 * @file reader.c
 * @brief CSV field scanning by RFC 4180: quoting, record ends and errors.
 */

#include <string.h>

#include <lh/core/csv.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
reader_view_of(const char *reader_text)
{
    lh_str_view_t v;

    lh_str_view_init_by_size(&v, reader_text, strlen(reader_text));
    return v;
}

/* Every field of `csv`, read to the end of the text, each in brackets. */
lh_test_string_t
fields_of(const char *csv)
{
    lh_csv_reader_t reader;
    lh_csv_field_t field;
    lh_test_string_t out = {0};

    lh_csv_reader_init(&reader, reader_view_of(csv));
    while (lh_csv_reader_try_next_field(&reader, &field))
    {
        lh_test_string_append_char(&out, '[');
        lh_test_string_append_string(&out, lh_test_string_from_view(lh_csv_field_get_text(&field)));
        lh_test_string_append_char(&out, ']');
    }
    return out;
}

lh_void
csv_reader_reads_plain_and_quoted_fields(lh_test_t *test)
{
    const char *csv = "a,\"b, c\",d";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "a");
    lh_test_check(test, !lh_csv_field_is_quoted(&field));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "b, c");
    lh_test_check(test, lh_csv_field_is_quoted(&field));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "d");

    lh_test_check(test, !lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check(test, lh_csv_reader_is_end(&reader));
    lh_test_check(test, !lh_csv_reader_has_error(&reader));
}

lh_void
csv_reader_keeps_a_doubled_quote_in_the_text_of_a_quoted_field(lh_test_t *test)
{
    const char *csv = "\"a\"\"b\"";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)),
                            "a\"\"b");
    lh_test_check(test, lh_csv_field_is_quoted(&field));
    lh_test_check(test, lh_csv_field_needs_unescape(&field));
    lh_test_check_eq(test, lh_csv_field_get_unescaped_size(&field), 3U);

    char buffer[8] = {0};
    lh_test_check_eq(test, lh_csv_field_unescape(&field, buffer, sizeof(buffer)), 3U);
    lh_test_check_chars_eq(test, buffer, 3U, "a\"b");
}

lh_void
csv_reader_keeps_a_line_break_inside_a_quoted_field(lh_test_t *test)
{
    const char *csv = "\"line1\r\nline2\",x";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)),
                            "line1\r\nline2");
    lh_test_check(test, !lh_csv_reader_is_record_end(&reader));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "x");
}

lh_void
csv_reader_reads_empty_fields(lh_test_t *test)
{
    lh_test_check_string_eq(test, fields_of("a,,b"), "[a][][b]");
    lh_test_check_string_eq(test, fields_of(",,"), "[][][]");
    lh_test_check_string_eq(test, fields_of("a,"), "[a][]");
}

lh_void
csv_reader_reads_an_empty_quoted_field(lh_test_t *test)
{
    const char *csv = "\"\",\"\"";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check(test, lh_csv_field_is_empty(&field));
    lh_test_check(test, lh_csv_field_is_quoted(&field));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check(test, lh_csv_field_is_empty(&field));
}

lh_void
csv_reader_keeps_a_quote_inside_a_plain_field(lh_test_t *test)
{
    lh_test_check_string_eq(test, fields_of("a\"b,c"), "[a\"b][c]");
}

lh_void
csv_reader_steps_over_every_kind_of_record_end(lh_test_t *test)
{
    const char *csvs[] = {"a\r\nb", "a\nb", "a\rb"};

    for (lh_usize_t i_csv = 0; i_csv < sizeof(csvs) / sizeof(csvs[0]); ++i_csv)
    {
        const char *csv = csvs[i_csv];

        lh_csv_reader_t reader;
        lh_csv_field_t field;

        lh_csv_reader_init(&reader, reader_view_of(csv));

        lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
        lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "a");
        lh_test_check(test, lh_csv_reader_is_record_end(&reader));
        lh_test_check(test, lh_csv_reader_skip_record_end(&reader));

        lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
        lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "b");
        lh_test_check(test, lh_csv_reader_is_end(&reader));
        lh_test_check(test, !lh_csv_reader_is_record_end(&reader));
        lh_test_check(test, !lh_csv_reader_skip_record_end(&reader));
    }
}

lh_void
csv_reader_owes_an_empty_field_after_a_comma_at_the_end(lh_test_t *test)
{
    const char *csv = "a,";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "a");
    lh_test_check(test, lh_csv_reader_has_pending(&reader));
    lh_test_check(test, !lh_csv_reader_is_end(&reader));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check(test, lh_csv_field_is_empty(&field));
    lh_test_check(test, !lh_csv_reader_has_pending(&reader));
    lh_test_check(test, lh_csv_reader_is_end(&reader));

    lh_test_check(test, !lh_csv_reader_try_next_field(&reader, &field));
}

lh_void
csv_reader_drops_the_owed_field_at_a_record_end(lh_test_t *test)
{
    const char *csv = "a,\nb";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "a");
    lh_test_check(test, lh_csv_reader_has_pending(&reader));
    lh_test_check(test, lh_csv_reader_is_record_end(&reader));
    lh_test_require(test, lh_csv_reader_skip_record_end(&reader));
    lh_test_check(test, !lh_csv_reader_has_pending(&reader));

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "b");
    lh_test_check(test, !lh_csv_reader_try_next_field(&reader, &field));
}

lh_void
csv_reader_reports_an_unterminated_quote_and_stays_stopped(lh_test_t *test)
{
    const char *csv = "\"abc";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_check(test, !lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_eq(test, lh_csv_reader_get_error(&reader), lh_csv_error_unterminated_quote);
    lh_test_check(test, lh_csv_reader_has_error(&reader));
    lh_test_check(test, !lh_csv_reader_try_next_field(&reader, &field));
}

lh_void
csv_reader_reports_text_after_a_closing_quote(lh_test_t *test)
{
    const char *csv = "\"a\"b";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_check(test, !lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_eq(test, lh_csv_reader_get_error(&reader), lh_csv_error_text_after_quote);
}

lh_void
csv_reader_try_read_quoted_needs_a_quote(lh_test_t *test)
{
    const char *csv = "abc";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_check(test, !lh_csv_reader_try_read_quoted(&reader, &field));
    lh_test_check_eq(test, lh_csv_reader_get_error(&reader), lh_csv_error_expected_quote);
}

lh_void
csv_reader_try_read_plain_reads_up_to_the_delimiter(lh_test_t *test)
{
    const char *csv = "ab,cd";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, lh_csv_reader_try_read_plain(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "ab");
    lh_test_check(test, !lh_csv_field_is_quoted(&field));
}

lh_void
csv_reader_resumes_after_the_error_is_cleared(lh_test_t *test)
{
    const char *csv = "\"bad,ok";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_test_require(test, !lh_csv_reader_try_next_field(&reader, &field));
    lh_test_require_eq(test, lh_csv_reader_get_error(&reader), lh_csv_error_unterminated_quote);

    lh_csv_reader_set_error(&reader, lh_csv_error_none);
    lh_str_cursor_set_pos(lh_csv_reader_get_cursor_mut(&reader), 5U);

    lh_test_require(test, lh_csv_reader_try_next_field(&reader, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "ok");
    lh_test_check(test, !lh_csv_reader_has_error(&reader));
}

lh_void
csv_reader_next_field_checks_the_try_result(lh_test_t *test)
{
    const char *csv = "a";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));

    lh_csv_reader_next_field(&reader, &field);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "a");
    lh_test_check_death(test, lh_csv_reader_next_field(&reader, &field));
}

lh_void
csv_reader_next_field_checks_a_syntax_error_too(lh_test_t *test)
{
    const char *csv = "\"abc";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, reader_view_of(csv));
    lh_test_check_death(test, lh_csv_reader_next_field(&reader, &field));
}

lh_void
csv_reader_death_rejects_null_references(lh_test_t *test)
{
    lh_csv_reader_t reader;
    lh_csv_field_t field;
    lh_csv_reader_init(&reader, lh_str_view_lit("a,b"));

    lh_test_check_death_of_assert(test, lh_csv_reader_get_cursor(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_get_cursor_mut(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_get_error(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_set_error(lh_null, lh_csv_error_none));
    lh_test_check_death_of_assert(test, lh_csv_reader_has_error(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_has_pending(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_set_pending(lh_null, lh_bool_false));
    lh_test_check_death_of_assert(test, lh_csv_reader_fail(lh_null, lh_csv_error_none));
    lh_test_check_death_of_assert(test, lh_csv_reader_init(lh_null, lh_str_view_lit("a")));
    lh_test_check_death_of_assert(test, lh_csv_reader_is_end(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_is_record_end(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_skip_record_end(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_try_read_plain(lh_null, &field));
    lh_test_check_death_of_assert(test, lh_csv_reader_try_read_plain(&reader, lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_try_read_quoted(lh_null, &field));
    lh_test_check_death_of_assert(test, lh_csv_reader_try_read_quoted(&reader, lh_null));
    lh_test_check_death_of_assert(test, lh_csv_reader_try_next_field(lh_null, &field));
    lh_test_check_death_of_assert(test, lh_csv_reader_try_next_field(&reader, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(csv_reader, reads_plain_and_quoted_fields),
    lh_test_entry_of(csv_reader, keeps_a_doubled_quote_in_the_text_of_a_quoted_field),
    lh_test_entry_of(csv_reader, keeps_a_line_break_inside_a_quoted_field),
    lh_test_entry_of(csv_reader, reads_empty_fields),
    lh_test_entry_of(csv_reader, reads_an_empty_quoted_field),
    lh_test_entry_of(csv_reader, keeps_a_quote_inside_a_plain_field),
    lh_test_entry_of(csv_reader, steps_over_every_kind_of_record_end),
    lh_test_entry_of(csv_reader, owes_an_empty_field_after_a_comma_at_the_end),
    lh_test_entry_of(csv_reader, drops_the_owed_field_at_a_record_end),
    lh_test_entry_of(csv_reader, reports_an_unterminated_quote_and_stays_stopped),
    lh_test_entry_of(csv_reader, reports_text_after_a_closing_quote),
    lh_test_entry_of(csv_reader, try_read_quoted_needs_a_quote),
    lh_test_entry_of(csv_reader, try_read_plain_reads_up_to_the_delimiter),
    lh_test_entry_of(csv_reader, resumes_after_the_error_is_cleared),
    lh_test_entry_of(csv_reader, next_field_checks_the_try_result),
    lh_test_entry_of(csv_reader, next_field_checks_a_syntax_error_too),
    lh_test_entry_of(csv_reader_death, rejects_null_references),
};

const lh_test_list_t lh_core_csv_reader_tests = lh_test_list_initializer(entries);
