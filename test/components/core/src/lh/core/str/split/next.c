#include <lh/core/str/split/next.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_split_next_walks_all_fields(lh_test_t *test)
{
    lh_str_cptr str = "192.168.0.1";
    lh_usize_t pos = 0;
    lh_str_cptr field;
    lh_usize_t field_size;
    lh_bool_t had_delim;

    lh_test_require(test,
                    lh_str_ptr_split_next(str, 11, '.', &pos, &field, &field_size, &had_delim));
    lh_test_check_chars_eq(test, field, field_size, "192");
    lh_test_check(test, had_delim);

    lh_test_require(test,
                    lh_str_ptr_split_next(str, 11, '.', &pos, &field, &field_size, &had_delim));
    lh_test_check_chars_eq(test, field, field_size, "168");
    lh_test_check(test, had_delim);

    lh_test_require(test,
                    lh_str_ptr_split_next(str, 11, '.', &pos, &field, &field_size, &had_delim));
    lh_test_check_chars_eq(test, field, field_size, "0");
    lh_test_check(test, had_delim);

    lh_test_require(test,
                    lh_str_ptr_split_next(str, 11, '.', &pos, &field, &field_size, &had_delim));
    lh_test_check_chars_eq(test, field, field_size, "1");
    lh_test_check(test, !had_delim);

    lh_test_check(test,
                  !lh_str_ptr_split_next(str, 11, '.', &pos, &field, &field_size, &had_delim));
}

lh_void
str_ptr_split_next_splits_only_at_first_delim_when_called_once(lh_test_t *test)
{
    lh_str_cptr str = "192.168.0.1:27015";
    lh_usize_t pos = 0;
    lh_str_cptr field;
    lh_usize_t field_size;
    lh_bool_t had_delim;

    lh_test_require(test,
                    lh_str_ptr_split_next(str, 17, ':', &pos, &field, &field_size, &had_delim));
    lh_test_check_chars_eq(test, field, field_size, "192.168.0.1");
    lh_test_check(test, had_delim);
    lh_test_check_chars_eq(test, str + pos, 17 - pos, "27015");
}

lh_void
str_ptr_split_next_reports_empty_field_between_two_delims(lh_test_t *test)
{
    lh_str_cptr str = "a..b";
    lh_usize_t pos = 0;
    lh_str_cptr field;
    lh_usize_t field_size;
    lh_bool_t had_delim;

    lh_test_require(test,
                    lh_str_ptr_split_next(str, 4, '.', &pos, &field, &field_size, &had_delim));
    lh_test_check_eq(test, field_size, 1U);
    lh_test_require(test,
                    lh_str_ptr_split_next(str, 4, '.', &pos, &field, &field_size, &had_delim));
    lh_test_check_eq(test, field_size, 0U); /* empty field between the two dots */
    lh_test_require(test,
                    lh_str_ptr_split_next(str, 4, '.', &pos, &field, &field_size, &had_delim));
    lh_test_check_eq(test, field_size, 1U);
    lh_test_check(test, !had_delim);
}

lh_void
str_ptr_split_next_returns_false_when_nothing_left(lh_test_t *test)
{
    lh_str_cptr str = "x";
    lh_usize_t pos = 0;
    lh_str_cptr field;
    lh_usize_t field_size;
    lh_bool_t had_delim;

    lh_test_require(test,
                    lh_str_ptr_split_next(str, 1, ',', &pos, &field, &field_size, &had_delim));
    lh_test_check(test, !had_delim);
    lh_test_check(test, !lh_str_ptr_split_next(str, 1, ',', &pos, &field, &field_size, &had_delim));
}

lh_void
str_ptr_split_next_empty_input_returns_false(lh_test_t *test)
{
    lh_str_cptr str = "";
    lh_usize_t pos = 0;
    lh_str_cptr field;
    lh_usize_t field_size;
    lh_bool_t had_delim;

    lh_test_check(test, !lh_str_ptr_split_next(str, 0, '.', &pos, &field, &field_size, &had_delim));
}

lh_void
str_ptr_split_next_of_matches_char_split_for_single_delim(lh_test_t *test)
{
    lh_str_cptr str = "a..b";
    lh_usize_t pos = 0;
    const lh_char_t delims[] = {'.'};

    lh_usize_t field_size;
    lh_bool_t had_delim;
    lh_str_cptr field;
    lh_test_require(
        test, lh_str_ptr_split_next_of(str, 4, delims, 1, &pos, &field, &field_size, &had_delim));
    lh_test_check_eq(test, field_size, 1U);
    lh_test_require(
        test, lh_str_ptr_split_next_of(str, 4, delims, 1, &pos, &field, &field_size, &had_delim));
    lh_test_check_eq(test, field_size, 0U);
    lh_test_require(
        test, lh_str_ptr_split_next_of(str, 4, delims, 1, &pos, &field, &field_size, &had_delim));
    lh_test_check_eq(test, field_size, 1U);
    lh_test_check(test, !had_delim);
}

lh_void
str_view_split_next_of_splits_on_either_slash(lh_test_t *test)
{
    lh_usize_t pos = 0;
    const lh_char_t seps[] = {'/', '\\'};

    lh_str_view_t text;
    lh_str_view_init(&text, "a/b\\c");
    lh_str_view_t field;
    lh_bool_t had_delim;
    lh_test_require(test, lh_str_view_split_next_of(&text, seps, 2, &pos, &field, &had_delim));
    lh_test_check_eq(test, lh_str_view_get_size(&field), 1U);
    lh_test_check_eq(test, lh_str_view_get_char_from_begin(&field, 0U), 'a');
    lh_test_require(test, lh_str_view_split_next_of(&text, seps, 2, &pos, &field, &had_delim));
    lh_test_check_eq(test, lh_str_view_get_char_from_begin(&field, 0U), 'b');
    lh_test_require(test, lh_str_view_split_next_of(&text, seps, 2, &pos, &field, &had_delim));
    lh_test_check_eq(test, lh_str_view_get_char_from_begin(&field, 0U), 'c');
    lh_test_check(test, !had_delim);
    lh_test_check(test, !lh_str_view_split_next_of(&text, seps, 2, &pos, &field, &had_delim));
}

lh_void
str_view_split_next_of_empty_fields_keep_their_source_address(lh_test_t *test)
{
    const lh_str_view_t text = lh_str_view_lit(",,x");
    const lh_char_t delims[] = {','};
    lh_usize_t pos = 0U;
    lh_str_view_t field;
    lh_bool_t had_delim;
    for (lh_usize_t i = 0U; i < 2U; i = i + 1U)
    {
        lh_test_require(test,
                        lh_str_view_split_next_of(&text, delims, 1U, &pos, &field, &had_delim));
        lh_test_check_eq(test, lh_str_view_get_size(&field), 0U);
        lh_test_check_eq(test, lh_str_view_get_data(&field), lh_str_view_get_data(&text) + i);
        lh_test_check_eq(test, pos, i + 1U);
        lh_test_check(test, had_delim);
    }
    lh_test_require(test, lh_str_view_split_next_of(&text, delims, 1U, &pos, &field, &had_delim));
    lh_test_check_eq(test, lh_str_view_get_size(&field), 1U);
    lh_test_check(test, !had_delim);
    lh_test_check(test, !lh_str_view_split_next_of(&text, delims, 1U, &pos, &field, &had_delim));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_split_next, walks_all_fields),
    lh_test_entry_of(str_ptr_split_next, splits_only_at_first_delim_when_called_once),
    lh_test_entry_of(str_ptr_split_next, reports_empty_field_between_two_delims),
    lh_test_entry_of(str_ptr_split_next, returns_false_when_nothing_left),
    lh_test_entry_of(str_ptr_split_next, empty_input_returns_false),
    lh_test_entry_of(str_ptr_split_next_of, matches_char_split_for_single_delim),
    lh_test_entry_of(str_view_split_next_of, splits_on_either_slash),
    lh_test_entry_of(str_view_split_next_of, empty_fields_keep_their_source_address),
};

const lh_test_list_t lh_core_str_split_next_tests = lh_test_list_initializer(entries);
