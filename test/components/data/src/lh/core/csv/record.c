/**
 * @file record.c
 * @brief CSV record: counting fields, reading one by index, finding a column by
 *        name.
 */

#include <lh/core/csv.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
csv_record_make_and_text(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_record_get_text(&record)), "a,b");

    lh_csv_record_t other;
    lh_csv_record_set_text(&other, lh_str_view_lit("c"));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_record_get_text(&other)), "c");
}

lh_void
csv_record_counts_a_comma_inside_a_quoted_field_as_no_separator(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,\"b, c\",d"));

    lh_test_check_eq(test, lh_csv_record_get_field_count(&record), 3U);
}

lh_void
csv_record_counts_the_empty_field_a_trailing_comma_owes(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b,"));

    lh_test_check_eq(test, lh_csv_record_get_field_count(&record), 3U);
}

lh_void
csv_record_counts_no_field_in_an_empty_record(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit(""));

    lh_test_check_eq(test, lh_csv_record_get_field_count(&record), 0U);
}

lh_void
csv_record_reads_a_field_by_index(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,\"b, c\",d"));
    lh_csv_field_t field;

    lh_test_require(test, lh_csv_record_try_get_field(&record, 0U, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "a");
    lh_test_check(test, !lh_csv_field_is_quoted(&field));

    lh_test_require(test, lh_csv_record_try_get_field(&record, 1U, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "b, c");
    lh_test_check(test, lh_csv_field_is_quoted(&field));

    lh_test_require(test, lh_csv_record_try_get_field(&record, 2U, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "d");
}

lh_void
csv_record_try_get_field_leaves_the_field_alone_when_there_is_none(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("kept"), lh_bool_true);

    lh_test_check(test, !lh_csv_record_try_get_field(&record, 2U, &field));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "kept");
    lh_test_check(test, lh_csv_field_is_quoted(&field));
}

lh_void
csv_record_get_field_checks_the_try_result(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_csv_field_t field;

    lh_csv_record_get_field(&record, 1U, &field);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "b");
    lh_test_check_death(test, lh_csv_record_get_field(&record, 2U, &field));
}

lh_void
csv_record_finds_a_column_by_name(lh_test_t *test)
{
    const lh_csv_record_t header =
        lh_csv_record_make(lh_str_view_lit("name,\"country code\",value"));
    lh_usize_t index = 99U;
    const lh_str_view_t code = lh_str_view_lit("country code");
    const lh_str_view_t value = lh_str_view_lit("value");
    const lh_str_view_t missing = lh_str_view_lit("missing");

    lh_test_require(test, lh_csv_record_try_find_field(&header, &code, &index));
    lh_test_check_eq(test, index, 1U);

    lh_test_require(test, lh_csv_record_try_find_field(&header, &value, &index));
    lh_test_check_eq(test, index, 2U);

    lh_test_check(test, !lh_csv_record_try_find_field(&header, &missing, &index));
    lh_test_check_eq(test, index, 2U);
}

lh_void
csv_record_finds_a_column_whose_name_holds_a_doubled_quote(lh_test_t *test)
{
    const lh_csv_record_t header = lh_csv_record_make(lh_str_view_lit("\"a\"\"b\",c"));
    lh_usize_t index = 99U;
    const lh_str_view_t name = lh_str_view_lit("a\"b");
    const lh_str_view_t as_written = lh_str_view_lit("a\"\"b");

    lh_test_require(test, lh_csv_record_try_find_field(&header, &name, &index));
    lh_test_check_eq(test, index, 0U);

    lh_test_check(test, !lh_csv_record_try_find_field(&header, &as_written, &index));
}

lh_void
csv_record_find_field_checks_the_try_result(lh_test_t *test)
{
    const lh_csv_record_t header = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_usize_t index = 0U;
    const lh_str_view_t name = lh_str_view_lit("a");
    const lh_str_view_t missing = lh_str_view_lit("z");

    lh_csv_record_find_field(&header, &name, &index);
    lh_test_check_eq(test, index, 0U);
    lh_test_check_death(test, lh_csv_record_find_field(&header, &missing, &index));
}

lh_void
csv_record_stops_at_a_field_it_cannot_read(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("\"abc"));
    lh_csv_field_t field;

    lh_test_check_eq(test, lh_csv_record_get_field_count(&record), 0U);
    lh_test_check(test, !lh_csv_record_try_get_field(&record, 0U, &field));
}

lh_void
csv_record_death_rejects_null_references(lh_test_t *test)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_csv_field_t field;
    lh_usize_t index = 0U;
    const lh_str_view_t name = lh_str_view_lit("a");

    lh_test_check_death_of_assert(test, lh_csv_record_get_text(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_record_set_text(lh_null, name));
    lh_test_check_death_of_assert(test, lh_csv_record_get_field_count(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_record_try_get_field(lh_null, 0U, &field));
    lh_test_check_death_of_assert(test, lh_csv_record_try_get_field(&record, 0U, lh_null));
    lh_test_check_death_of_assert(test, lh_csv_record_try_find_field(lh_null, &name, &index));
    lh_test_check_death_of_assert(test, lh_csv_record_try_find_field(&record, lh_null, &index));
    lh_test_check_death_of_assert(test, lh_csv_record_try_find_field(&record, &name, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(csv_record, make_and_text),
    lh_test_entry_of(csv_record, counts_a_comma_inside_a_quoted_field_as_no_separator),
    lh_test_entry_of(csv_record, counts_the_empty_field_a_trailing_comma_owes),
    lh_test_entry_of(csv_record, counts_no_field_in_an_empty_record),
    lh_test_entry_of(csv_record, reads_a_field_by_index),
    lh_test_entry_of(csv_record, try_get_field_leaves_the_field_alone_when_there_is_none),
    lh_test_entry_of(csv_record, get_field_checks_the_try_result),
    lh_test_entry_of(csv_record, finds_a_column_by_name),
    lh_test_entry_of(csv_record, finds_a_column_whose_name_holds_a_doubled_quote),
    lh_test_entry_of(csv_record, find_field_checks_the_try_result),
    lh_test_entry_of(csv_record, stops_at_a_field_it_cannot_read),
    lh_test_entry_of(csv_record_death, rejects_null_references),
};

const lh_test_list_t lh_core_csv_record_tests = lh_test_list_initializer(entries);
