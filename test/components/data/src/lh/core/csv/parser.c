/**
 * @file parser.c
 * @brief CSV pull parser: records, line ends, blank lines and errors.
 */

#include <string.h>

#include <lh/core/csv.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
parser_view_of(const char *parser_text)
{
    lh_str_view_t v;

    lh_str_view_init_by_size(&v, parser_text, strlen(parser_text));
    return v;
}

/* Every record of `csv`, as written, without its line break, each in brackets. */
lh_test_string_t
records_of(const char *csv)
{
    lh_csv_parser_t parser;
    lh_csv_record_t record;
    lh_test_string_t out = {0};

    lh_csv_parser_init(&parser, parser_view_of(csv));
    while (lh_csv_parser_next(&parser, &record))
    {
        lh_test_string_append_char(&out, '[');
        lh_test_string_append_string(&out,
                                     lh_test_string_from_view(lh_csv_record_get_text(&record)));
        lh_test_string_append_char(&out, ']');
    }
    return out;
}

lh_void
csv_parser_reads_records_with_any_line_end(lh_test_t *test)
{
    lh_test_check_string_eq(test, records_of("a,b\r\nc,d\ne,f\rg,h"), "[a,b][c,d][e,f][g,h]");
}

lh_void
csv_parser_reads_a_last_record_without_a_line_break(lh_test_t *test)
{
    lh_test_check_string_eq(test, records_of("a,b\nc,d"), "[a,b][c,d]");
}

lh_void
csv_parser_skips_blank_lines(lh_test_t *test)
{
    lh_test_check_string_eq(test, records_of("a\n\n\nb\n"), "[a][b]");
    lh_test_check_string_eq(test, records_of("a\n\n"), "[a]");
    lh_test_check_string_eq(test, records_of("\n"), "");
    lh_test_check_string_eq(test, records_of("\r\n\r\n"), "");
}

lh_void
csv_parser_empty_text_has_no_records(lh_test_t *test)
{
    const char *csv = "";
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, parser_view_of(csv));

    lh_test_check(test, !lh_csv_parser_next(&parser, &record));
    lh_test_check(test, !lh_csv_parser_has_error(&parser));
    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 0U);
}

lh_void
csv_parser_keeps_a_line_break_inside_a_quoted_field_in_one_record(lh_test_t *test)
{
    lh_test_check_string_eq(test, records_of("\"x\r\ny\",z\nnext,1"), "[\"x\r\ny\",z][next,1]");
}

lh_void
csv_parser_reads_a_record_of_one_empty_quoted_field(lh_test_t *test)
{
    lh_test_check_string_eq(test, records_of("\"\"\n"), "[\"\"]");
}

lh_void
csv_parser_counts_the_records_it_reads(lh_test_t *test)
{
    const char *csv = "a\nb\nc\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, parser_view_of(csv));

    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 0U);
    lh_test_require(test, lh_csv_parser_next(&parser, &record));
    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 1U);
    lh_test_require(test, lh_csv_parser_next(&parser, &record));
    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 2U);
    lh_test_require(test, lh_csv_parser_next(&parser, &record));
    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 3U);
    lh_test_check(test, !lh_csv_parser_next(&parser, &record));
    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 3U);
}

lh_void
csv_parser_stops_on_a_syntax_error(lh_test_t *test)
{
    const char *csv = "\"abc\nx,y\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, parser_view_of(csv));

    lh_test_check(test, !lh_csv_parser_next(&parser, &record));
    lh_test_check(test, lh_csv_parser_has_error(&parser));
    lh_test_check_eq(test, lh_csv_reader_get_error(lh_csv_parser_get_reader(&parser)),
                     lh_csv_error_unterminated_quote);
    lh_test_check(test, !lh_csv_parser_next(&parser, &record));
    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 0U);
}

lh_void
csv_parser_resumes_after_the_error_is_cleared(lh_test_t *test)
{
    const char *csv = "\"abc\nx,y\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, parser_view_of(csv));

    lh_test_require(test, !lh_csv_parser_next(&parser, &record));
    lh_test_require(test, lh_csv_parser_has_error(&parser));

    lh_csv_reader_t *reader = lh_csv_parser_get_reader_mut(&parser);
    lh_csv_reader_set_error(reader, lh_csv_error_none);
    lh_csv_reader_set_pending(reader, lh_bool_false);
    lh_str_cursor_set_pos(lh_csv_reader_get_cursor_mut(reader), 5U);

    lh_test_require(test, lh_csv_parser_next(&parser, &record));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_record_get_text(&record)), "x,y");
    lh_test_check_eq(test, lh_csv_parser_get_number(&parser), 1U);
    lh_test_check(test, !lh_csv_parser_next(&parser, &record));
    lh_test_check(test, !lh_csv_parser_has_error(&parser));
}

lh_void
csv_parser_hands_out_records_whose_fields_can_be_read(lh_test_t *test)
{
    const char *csv = "name,value\n\"a, b\",1\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;
    lh_csv_field_t field;
    lh_usize_t name_column = 0U;
    lh_usize_t value_column = 0U;
    const lh_str_view_t name = lh_str_view_lit("name");
    const lh_str_view_t value = lh_str_view_lit("value");

    lh_csv_parser_init(&parser, parser_view_of(csv));

    lh_test_require(test, lh_csv_parser_next(&parser, &record));
    lh_test_require(test, lh_csv_record_try_find_field(&record, &name, &name_column));
    lh_test_require(test, lh_csv_record_try_find_field(&record, &value, &value_column));
    lh_test_check_eq(test, name_column, 0U);
    lh_test_check_eq(test, value_column, 1U);

    lh_test_require(test, lh_csv_parser_next(&parser, &record));
    lh_test_require(test, lh_csv_record_try_get_field(&record, name_column, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "a, b");
    lh_test_check(test, lh_csv_field_is_quoted(&field));
    lh_test_require(test, lh_csv_record_try_get_field(&record, value_column, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "1");
}

lh_void
csv_parser_death_rejects_null_references(lh_test_t *test)
{
    lh_csv_parser_t parser;
    lh_csv_record_t record;
    lh_csv_parser_init(&parser, lh_str_view_lit("a\n"));

    lh_test_check_death_of_assert(test, lh_csv_parser_get_reader(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_parser_get_reader_mut(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_parser_get_number(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_parser_set_number(lh_null, 1U));
    lh_test_check_death_of_assert(test, lh_csv_parser_has_error(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_parser_init(lh_null, lh_str_view_lit("a")));
    lh_test_check_death_of_assert(test, lh_csv_parser_next(lh_null, &record));
    lh_test_check_death_of_assert(test, lh_csv_parser_next(&parser, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(csv_parser, reads_records_with_any_line_end),
    lh_test_entry_of(csv_parser, reads_a_last_record_without_a_line_break),
    lh_test_entry_of(csv_parser, skips_blank_lines),
    lh_test_entry_of(csv_parser, empty_text_has_no_records),
    lh_test_entry_of(csv_parser, keeps_a_line_break_inside_a_quoted_field_in_one_record),
    lh_test_entry_of(csv_parser, reads_a_record_of_one_empty_quoted_field),
    lh_test_entry_of(csv_parser, counts_the_records_it_reads),
    lh_test_entry_of(csv_parser, stops_on_a_syntax_error),
    lh_test_entry_of(csv_parser, resumes_after_the_error_is_cleared),
    lh_test_entry_of(csv_parser, hands_out_records_whose_fields_can_be_read),
    lh_test_entry_of(csv_parser_death, rejects_null_references),
};

const lh_test_list_t lh_core_csv_parser_tests = lh_test_list_initializer(entries);
