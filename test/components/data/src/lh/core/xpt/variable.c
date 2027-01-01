/**
 * @file variable.c
 * @brief One variable of an XPORT dataset: its accessors, its kind and its name.
 */

#include <lh/core/xpt/variable.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
xpt_variable_init_leaves_no_variable(lh_test_t *test)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_set(&variable, lh_str_view_lit("AGE"), 8U, 16U, lh_xpt_variable_kind_character);

    lh_xpt_variable_init(&variable);

    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xpt_variable_get_name(&variable)),
                            "");
    lh_test_check_eq(test, lh_xpt_variable_get_length(&variable), 0U);
    lh_test_check_eq(test, lh_xpt_variable_get_offset(&variable), 0U);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(&variable), lh_xpt_variable_kind_numeric);
    lh_test_check(test, !lh_xpt_variable_is_character(&variable));
}

lh_void
xpt_variable_accessors_store_what_they_are_given(lh_test_t *test)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_init(&variable);

    lh_xpt_variable_set_name(&variable, lh_str_view_lit("RIDAGEYR"));
    lh_xpt_variable_set_length(&variable, 8U);
    lh_xpt_variable_set_offset(&variable, 16U);
    lh_xpt_variable_set_kind(&variable, lh_xpt_variable_kind_character);

    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xpt_variable_get_name(&variable)),
                            "RIDAGEYR");
    lh_test_check_eq(test, lh_xpt_variable_get_length(&variable), 8U);
    lh_test_check_eq(test, lh_xpt_variable_get_offset(&variable), 16U);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(&variable), lh_xpt_variable_kind_character);
    lh_test_check(test, lh_xpt_variable_is_character(&variable));
}

lh_void
xpt_variable_set_stores_the_four_fields_at_once(lh_test_t *test)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_init(&variable);

    lh_xpt_variable_set(&variable, lh_str_view_lit("SEX"), 2U, 0U, lh_xpt_variable_kind_numeric);

    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xpt_variable_get_name(&variable)),
                            "SEX");
    lh_test_check_eq(test, lh_xpt_variable_get_length(&variable), 2U);
    lh_test_check_eq(test, lh_xpt_variable_get_offset(&variable), 0U);
    lh_test_check_eq(test, lh_xpt_variable_get_kind(&variable), lh_xpt_variable_kind_numeric);
    lh_test_check(test, !lh_xpt_variable_is_character(&variable));
}

lh_void
xpt_variable_has_name_compares_byte_for_byte_case_included(lh_test_t *test)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_set(&variable, lh_str_view_lit("AGE"), 8U, 0U, lh_xpt_variable_kind_numeric);

    lh_test_check(test, lh_xpt_variable_has_name(&variable, lh_str_view_lit("AGE")));
    lh_test_check(test, !lh_xpt_variable_has_name(&variable, lh_str_view_lit("age")));
    lh_test_check(test, !lh_xpt_variable_has_name(&variable, lh_str_view_lit("AG")));
    lh_test_check(test, !lh_xpt_variable_has_name(&variable, lh_str_view_lit("AGE ")));
}

lh_void
xpt_variable_has_name_refuses_an_empty_name_on_either_side(lh_test_t *test)
{
    lh_xpt_variable_t named;
    lh_xpt_variable_set(&named, lh_str_view_lit("AGE"), 8U, 0U, lh_xpt_variable_kind_numeric);

    lh_xpt_variable_t nameless;
    lh_xpt_variable_init(&nameless);

    lh_test_check(test, lh_xpt_variable_has_name(&named, lh_str_view_lit("AGE")));
    lh_test_check(test, !lh_xpt_variable_has_name(&named, lh_str_view_empty()));
    lh_test_check(test, !lh_xpt_variable_has_name(&named, lh_str_view_lit("")));
    lh_test_check(test, !lh_xpt_variable_has_name(&nameless, lh_str_view_empty()));
    lh_test_check(test, !lh_xpt_variable_has_name(&nameless, lh_str_view_lit("")));
    lh_test_check(test, !lh_xpt_variable_has_name(&nameless, lh_str_view_lit("AGE")));
}

lh_void
xpt_variable_get_name_is_empty_for_a_variable_that_has_no_name(lh_test_t *test)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_init(&variable);

    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xpt_variable_get_name(&variable)),
                            "");
}

lh_void
xpt_variable_refuses_a_null_variable(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_xpt_variable_get_name(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_variable_get_length(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_variable_get_offset(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_variable_get_kind(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_variable_is_character(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_variable_has_name(lh_null, lh_str_view_lit("AGE")));
    lh_test_check_death_of_assert(test, lh_xpt_variable_init(lh_null));
    lh_test_check_death_of_assert(test, lh_xpt_variable_set(lh_null, lh_str_view_lit("AGE"), 8U, 0U,
                                                            lh_xpt_variable_kind_numeric));
    lh_test_check_death_of_assert(test, lh_xpt_variable_set_name(lh_null, lh_str_view_lit("AGE")));
    lh_test_check_death_of_assert(test, lh_xpt_variable_set_length(lh_null, 8U));
    lh_test_check_death_of_assert(test, lh_xpt_variable_set_offset(lh_null, 8U));
    lh_test_check_death_of_assert(test,
                                  lh_xpt_variable_set_kind(lh_null, lh_xpt_variable_kind_numeric));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xpt_variable_init, leaves_no_variable),
    lh_test_entry_of(xpt_variable_accessors, store_what_they_are_given),
    lh_test_entry_of(xpt_variable_set, stores_the_four_fields_at_once),
    lh_test_entry_of(xpt_variable_has_name, compares_byte_for_byte_case_included),
    lh_test_entry_of(xpt_variable_has_name, refuses_an_empty_name_on_either_side),
    lh_test_entry_of(xpt_variable_get_name, is_empty_for_a_variable_that_has_no_name),
    lh_test_entry_of(xpt_variable, refuses_a_null_variable),
};

const lh_test_list_t lh_core_xpt_variable_tests = lh_test_list_initializer(entries);
