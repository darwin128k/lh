/**
 * @file ref.c
 * @brief ::lh_xlsx_ref_*: a cell reference to a column index and a row number,
 *        and back; what is not a reference; the checked forms.
 */

#include <lh/core/xlsx/ref.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
ref_view_of(const char *text)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text, lh_test_text_get_size(text));
    return view;
}

lh_void
xlsx_ref_parses_column_and_row(lh_test_t *test)
{
    const struct
    {
        const char *ref;
        lh_usize_t column;
        lh_usize_t row;
    } cases[] = {
        {"A1", 0U, 1U},       {"B1", 1U, 1U},
        {"Z1", 25U, 1U},      {"AA1", 26U, 1U},
        {"AB12", 27U, 12U},   {"BA1", 52U, 1U},
        {"AZ10", 51U, 10U},   {"XFD1048576", 16383U, 1048576U},
        {"ZZZ7", 18277U, 7U}, {"A007", 0U, 7U},
    };

    for (lh_usize_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        lh_usize_t column = 99U;
        lh_usize_t row = 99U;

        lh_test_at(test, cases[i].ref);
        lh_test_check(test, lh_xlsx_ref_try_parse(ref_view_of(cases[i].ref), &column, &row));
        lh_test_check_eq(test, column, cases[i].column);
        lh_test_check_eq(test, row, cases[i].row);
        lh_test_check(test, lh_xlsx_ref_is_valid(ref_view_of(cases[i].ref)));
    }
}

lh_void
xlsx_ref_what_is_not_a_reference_is_reported_and_leaves_the_outputs_alone(lh_test_t *test)
{
    const char *const cases[] = {"",
                                 "A",
                                 "1",
                                 "1A",
                                 "a1",
                                 "A0",
                                 "AAAA1",
                                 "A1B",
                                 "A 1",
                                 "A1 ",
                                 "A-1",
                                 "A1.5",
                                 "A99999999999999999999999",
                                 "A1\t"};

    for (lh_usize_t i_ref = 0; i_ref < sizeof(cases) / sizeof(cases[0]); ++i_ref)
    {
        const char *ref = cases[i_ref];

        lh_usize_t column = 77U;
        lh_usize_t row = 77U;

        lh_test_at(test, ref);
        lh_test_check(test, !lh_xlsx_ref_try_parse(ref_view_of(ref), &column, &row));
        lh_test_check(test, !lh_xlsx_ref_is_valid(ref_view_of(ref)));
        lh_test_check_eq(test, column, 77U);
        lh_test_check_eq(test, row, 77U);
    }
}

lh_void
xlsx_ref_one_part_at_a_time(lh_test_t *test)
{
    lh_usize_t column = 0U;
    lh_usize_t row = 0U;

    lh_test_check(test, lh_xlsx_ref_try_get_column(ref_view_of("AB12"), &column));
    lh_test_check_eq(test, column, 27U);
    lh_test_check(test, lh_xlsx_ref_try_get_row(ref_view_of("AB12"), &row));
    lh_test_check_eq(test, row, 12U);

    column = 77U;
    lh_test_check(test, !lh_xlsx_ref_try_get_column(ref_view_of("A"), &column));
    lh_test_check_eq(test, column, 77U);
    row = 77U;
    lh_test_check(test, !lh_xlsx_ref_try_get_row(ref_view_of("A"), &row));
    lh_test_check_eq(test, row, 77U);

    lh_test_check_eq(test, lh_xlsx_ref_get_column(ref_view_of("AB12")), 27U);
    lh_test_check_eq(test, lh_xlsx_ref_get_row(ref_view_of("AB12")), 12U);
}

lh_void
xlsx_ref_checked_forms_fail_on_what_is_not_a_reference(lh_test_t *test)
{
    lh_test_check_death(test, lh_xlsx_ref_get_column(ref_view_of("A")));
    lh_test_check_death(test, lh_xlsx_ref_get_row(ref_view_of("A0")));
    lh_test_check_death(test, lh_xlsx_ref_get_column(ref_view_of("")));
    lh_test_check_death_of_assert(test, lh_xlsx_ref_try_get_column(ref_view_of("A1"), lh_null));
}

lh_void
xlsx_ref_writes_the_letters_of_a_column_back(lh_test_t *test)
{
    const struct
    {
        lh_usize_t column;
        const char *letters;
    } cases[] = {
        {0U, "A"},   {1U, "B"},   {25U, "Z"},      {26U, "AA"},     {27U, "AB"},
        {51U, "AZ"}, {52U, "BA"}, {16383U, "XFD"}, {18277U, "ZZZ"},
    };

    for (lh_usize_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        lh_str_t out;

        lh_str_init(&out);
        lh_test_at(test, cases[i].column);
        lh_test_check(test, lh_xlsx_ref_try_append_column(cases[i].column, &out));
        lh_test_check_string_eq(
            test, lh_test_string_from_bytes(lh_str_get_data(&out), lh_str_get_size(&out)),
            cases[i].letters);

        /* What was written, with a row number after it, parses back to the same column. */
        lh_str_append_view(&out, lh_str_view_lit("1"));

        lh_str_view_t written;
        lh_usize_t column = 0U;
        lh_usize_t row = 0U;

        lh_str_as_view(&out, &written);
        lh_test_at(test, cases[i].column);
        lh_test_check(test, lh_xlsx_ref_try_parse(written, &column, &row));
        lh_test_at(test, cases[i].column);
        lh_test_check_eq(test, column, cases[i].column);
        lh_test_check_eq(test, row, 1U);
        lh_str_deinit(&out);
    }
}

lh_void
xlsx_ref_a_column_past_the_last_one_has_no_letters(lh_test_t *test)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_test_check(test, !lh_xlsx_ref_try_append_column(LH_XLSX_REF_COLUMN_MAX + 1U, &out));
    lh_test_check_eq(test, lh_str_get_size(&out), 0u);
    lh_test_check(test, lh_xlsx_ref_try_append_column(LH_XLSX_REF_COLUMN_MAX, &out));
    lh_test_check_chars_eq(test, lh_str_get_data(&out), lh_str_get_size(&out), "ZZZ");
    lh_str_deinit(&out);
}

lh_void
xlsx_ref_checked_append_fails_past_the_last_column(lh_test_t *test)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_test_check_death(test, lh_xlsx_ref_append_column(LH_XLSX_REF_COLUMN_MAX + 1U, &out));
    lh_test_check_death_of_assert(test, lh_xlsx_ref_try_append_column(0U, lh_null));
    lh_str_deinit(&out);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xlsx_ref, parses_column_and_row),
    lh_test_entry_of(xlsx_ref, what_is_not_a_reference_is_reported_and_leaves_the_outputs_alone),
    lh_test_entry_of(xlsx_ref, one_part_at_a_time),
    lh_test_entry_of(xlsx_ref, checked_forms_fail_on_what_is_not_a_reference),
    lh_test_entry_of(xlsx_ref, writes_the_letters_of_a_column_back),
    lh_test_entry_of(xlsx_ref, a_column_past_the_last_one_has_no_letters),
    lh_test_entry_of(xlsx_ref, checked_append_fails_past_the_last_column),
};

const lh_test_list_t lh_core_xlsx_ref_tests = lh_test_list_initializer(entries);
