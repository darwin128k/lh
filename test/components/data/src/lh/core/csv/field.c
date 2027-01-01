/**
 * @file field.c
 * @brief CSV field: quoting, the escaped walk, unescaping and comparison.
 */

#include <lh/core/csv.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* A quoted field whose raw text is `a""b""c`: the value is `a"b"c`. */
lh_csv_field_t
escaped_field(lh_void)
{
    return lh_csv_field_make(lh_str_view_lit("a\"\"b\"\"c"), lh_bool_true);
}

lh_void
csv_field_make_set_and_assign(lh_test_t *test)
{
    const lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("x"), lh_bool_true);

    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&field)), "x");
    lh_test_check(test, lh_csv_field_is_quoted(&field));

    lh_csv_field_t other;
    lh_csv_field_set(&other, lh_str_view_lit("y"), lh_bool_false);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&other)), "y");
    lh_test_check(test, !lh_csv_field_is_quoted(&other));

    lh_csv_field_assign(&other, &field);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_csv_field_get_text(&other)), "x");
    lh_test_check(test, lh_csv_field_is_quoted(&other));
}

lh_void
csv_field_is_empty(lh_test_t *test)
{
    const lh_csv_field_t empty = lh_csv_field_make(lh_str_view_lit(""), lh_bool_false);
    const lh_csv_field_t quoted_empty = lh_csv_field_make(lh_str_view_lit(""), lh_bool_true);
    const lh_csv_field_t one = lh_csv_field_make(lh_str_view_lit("a"), lh_bool_false);

    lh_test_check(test, lh_csv_field_is_empty(&empty));
    lh_test_check(test, lh_csv_field_is_empty(&quoted_empty));
    lh_test_check(test, !lh_csv_field_is_empty(&one));
}

lh_void
csv_field_needs_unescape_only_for_a_doubled_quote_in_a_quoted_field(lh_test_t *test)
{
    const lh_csv_field_t plain = lh_csv_field_make(lh_str_view_lit("a\"b"), lh_bool_false);
    const lh_csv_field_t quoted = lh_csv_field_make(lh_str_view_lit("a b"), lh_bool_true);
    const lh_csv_field_t doubled = lh_csv_field_make(lh_str_view_lit("a\"\"b"), lh_bool_true);

    lh_test_check(test, !lh_csv_field_needs_unescape(&plain));
    lh_test_check(test, !lh_csv_field_needs_unescape(&quoted));
    lh_test_check(test, lh_csv_field_needs_unescape(&doubled));
}

lh_void
csv_field_next_run_walks_the_runs_between_doubled_quotes(lh_test_t *test)
{
    const lh_csv_field_t field = escaped_field();
    lh_usize_t pos = 0U;
    lh_str_view_t run;
    lh_bool_t had_quote = lh_bool_false;

    lh_test_require(test, lh_csv_field_next_run(&field, &pos, &run, &had_quote));
    lh_test_check_string_eq(test, lh_test_string_from_view(run), "a");
    lh_test_check(test, had_quote);

    lh_test_require(test, lh_csv_field_next_run(&field, &pos, &run, &had_quote));
    lh_test_check_string_eq(test, lh_test_string_from_view(run), "b");
    lh_test_check(test, had_quote);

    lh_test_require(test, lh_csv_field_next_run(&field, &pos, &run, &had_quote));
    lh_test_check_string_eq(test, lh_test_string_from_view(run), "c");
    lh_test_check(test, !had_quote);

    lh_test_check(test, !lh_csv_field_next_run(&field, &pos, &run, &had_quote));
}

lh_void
csv_field_unescaped_size_counts_one_character_per_doubled_quote(lh_test_t *test)
{
    const lh_csv_field_t field = escaped_field();
    const lh_csv_field_t plain = lh_csv_field_make(lh_str_view_lit("abc"), lh_bool_false);

    lh_test_check_eq(test, lh_csv_field_get_unescaped_size(&field), 5U);
    lh_test_check_eq(test, lh_csv_field_get_unescaped_size(&plain), 3U);
}

lh_void
csv_field_try_unescape_writes_the_value_of_a_doubled_quote(lh_test_t *test)
{
    const lh_csv_field_t field = escaped_field();
    char buffer[8] = {0};
    lh_usize_t size = 0U;

    lh_test_require(test, lh_csv_field_try_unescape(&field, buffer, sizeof(buffer), &size));
    lh_test_check_eq(test, size, 5U);
    lh_test_check_chars_eq(test, buffer, size, "a\"b\"c");
}

lh_void
csv_field_try_unescape_copies_a_field_that_needs_nothing(lh_test_t *test)
{
    const lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("plain"), lh_bool_false);
    char buffer[8] = {0};
    lh_usize_t size = 0U;

    lh_test_require(test, lh_csv_field_try_unescape(&field, buffer, sizeof(buffer), &size));
    lh_test_check_eq(test, size, 5U);
    lh_test_check_chars_eq(test, buffer, size, "plain");
}

lh_void
csv_field_try_unescape_refuses_a_buffer_that_is_too_small(lh_test_t *test)
{
    const lh_csv_field_t field = escaped_field();
    char buffer[4] = {'x', 'x', 'x', 'x'};
    lh_usize_t size = 77U;

    lh_test_check(test, !lh_csv_field_try_unescape(&field, buffer, 4U, &size));
    lh_test_check_eq(test, size, 77U);
    lh_test_check_chars_eq(test, buffer, 4U, "xxxx");
}

lh_void
csv_field_try_unescape_writes_nothing_for_an_empty_field(lh_test_t *test)
{
    const lh_csv_field_t plain = lh_csv_field_make(lh_str_view_lit(""), lh_bool_false);
    const lh_csv_field_t quoted = lh_csv_field_make(lh_str_view_lit(""), lh_bool_true);
    lh_str_view_t null_text;
    lh_str_view_init_empty(&null_text);
    const lh_csv_field_t null_data = lh_csv_field_make(null_text, lh_bool_false);
    lh_usize_t size = 77U;

    lh_test_check(test, lh_csv_field_try_unescape(&plain, lh_null, 0U, &size));
    lh_test_check_eq(test, size, 0U);

    size = 77U;
    lh_test_check(test, lh_csv_field_try_unescape(&quoted, lh_null, 0U, &size));
    lh_test_check_eq(test, size, 0U);

    size = 77U;
    lh_test_check(test, lh_csv_field_try_unescape(&null_data, lh_null, 0U, &size));
    lh_test_check_eq(test, size, 0U);
}

lh_void
csv_field_unescape_checks_the_try_result(lh_test_t *test)
{
    const lh_csv_field_t field = escaped_field();
    char buffer[8] = {0};

    lh_test_check_eq(test, lh_csv_field_unescape(&field, buffer, sizeof(buffer)), 5U);
    lh_test_check_chars_eq(test, buffer, 5U, "a\"b\"c");
    lh_test_check_death(test, lh_csv_field_unescape(&field, buffer, 4U));
}

lh_void
csv_field_equals_compares_values_not_text_as_written(lh_test_t *test)
{
    const lh_csv_field_t field = escaped_field();
    const lh_str_view_t value = lh_str_view_lit("a\"b\"c");
    const lh_str_view_t other = lh_str_view_lit("a\"\"b\"\"c");

    lh_test_check(test, lh_csv_field_equals(&field, &value, lh_bool_false));
    lh_test_check(test, !lh_csv_field_equals(&field, &other, lh_bool_false));
}

lh_void
csv_field_equals_reads_a_field_that_needs_no_unescaping(lh_test_t *test)
{
    const lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("Name"), lh_bool_true);
    const lh_str_view_t same = lh_str_view_lit("Name");
    const lh_str_view_t lower = lh_str_view_lit("name");
    const lh_str_view_t other = lh_str_view_lit("Nam");

    lh_test_check(test, lh_csv_field_equals(&field, &same, lh_bool_false));
    lh_test_check(test, !lh_csv_field_equals(&field, &lower, lh_bool_false));
    lh_test_check(test, lh_csv_field_equals(&field, &lower, lh_bool_true));
    lh_test_check(test, !lh_csv_field_equals(&field, &other, lh_bool_true));
}

lh_void
csv_field_equals_rejects_a_value_that_ends_before_the_field(lh_test_t *test)
{
    const lh_csv_field_t field = escaped_field();
    const lh_str_view_t shorter = lh_str_view_lit("a\"b\"");
    const lh_str_view_t longer = lh_str_view_lit("a\"b\"c\"");
    const lh_str_view_t no_quote = lh_str_view_lit("a\"bc");

    lh_test_check(test, !lh_csv_field_equals(&field, &shorter, lh_bool_false));
    lh_test_check(test, !lh_csv_field_equals(&field, &longer, lh_bool_false));
    lh_test_check(test, !lh_csv_field_equals(&field, &no_quote, lh_bool_false));
}

lh_void
csv_field_death_rejects_null_references(lh_test_t *test)
{
    lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("a"), lh_bool_false);
    lh_str_view_t value = lh_str_view_lit("a");
    lh_usize_t pos = 0U;
    lh_str_view_t run;
    lh_bool_t had_quote = lh_bool_false;
    char buffer[4] = {0};
    lh_usize_t size = 0U;

    lh_test_check_death_of_assert(test, lh_csv_field_get_text(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_field_set_text(lh_null, value));
    lh_test_check_death_of_assert(test, lh_csv_field_is_quoted(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_field_set_quoted(lh_null, lh_bool_true));
    lh_test_check_death_of_assert(test, lh_csv_field_set(lh_null, value, lh_bool_true));
    lh_test_check_death_of_assert(test, lh_csv_field_assign(lh_null, &field));
    lh_test_check_death_of_assert(test, lh_csv_field_assign(&field, lh_null));
    lh_test_check_death_of_assert(test, lh_csv_field_is_empty(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_field_needs_unescape(lh_null));
    lh_test_check_death_of_assert(test, lh_csv_field_next_run(lh_null, &pos, &run, &had_quote));
    lh_test_check_death_of_assert(test, lh_csv_field_next_run(&field, lh_null, &run, &had_quote));
    lh_test_check_death_of_assert(test, lh_csv_field_next_run(&field, &pos, &run, lh_null));
    lh_test_check_death_of_assert(test, lh_csv_field_get_unescaped_size(lh_null));
    lh_test_check_death_of_assert(
        test, lh_csv_field_try_unescape(lh_null, buffer, sizeof(buffer), &size));
    lh_test_check_death_of_assert(
        test, lh_csv_field_try_unescape(&field, buffer, sizeof(buffer), lh_null));
    lh_test_check_death_of_assert(test, lh_csv_field_equals(lh_null, &value, lh_bool_false));
    lh_test_check_death_of_assert(test, lh_csv_field_equals(&field, lh_null, lh_bool_false));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(csv_field, make_set_and_assign),
    lh_test_entry_of(csv_field, is_empty),
    lh_test_entry_of(csv_field, needs_unescape_only_for_a_doubled_quote_in_a_quoted_field),
    lh_test_entry_of(csv_field, next_run_walks_the_runs_between_doubled_quotes),
    lh_test_entry_of(csv_field, unescaped_size_counts_one_character_per_doubled_quote),
    lh_test_entry_of(csv_field, try_unescape_writes_the_value_of_a_doubled_quote),
    lh_test_entry_of(csv_field, try_unescape_copies_a_field_that_needs_nothing),
    lh_test_entry_of(csv_field, try_unescape_refuses_a_buffer_that_is_too_small),
    lh_test_entry_of(csv_field, try_unescape_writes_nothing_for_an_empty_field),
    lh_test_entry_of(csv_field, unescape_checks_the_try_result),
    lh_test_entry_of(csv_field, equals_compares_values_not_text_as_written),
    lh_test_entry_of(csv_field, equals_reads_a_field_that_needs_no_unescaping),
    lh_test_entry_of(csv_field, equals_rejects_a_value_that_ends_before_the_field),
    lh_test_entry_of(csv_field_death, rejects_null_references),
};

const lh_test_list_t lh_core_csv_field_tests = lh_test_list_initializer(entries);
