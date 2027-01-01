#include <lh/core/str/scanf/spec.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_str_scanf_spec_t
make_dirty_spec(lh_str_ptr literal)
{
    lh_str_scanf_spec_t spec;
    lh_str_scanf_spec_set_kind(&spec, lh_str_scanf_spec_kind_hex);
    lh_str_scanf_spec_set_zero_pad(&spec, lh_bool_true);
    lh_str_scanf_spec_set_left_justify(&spec, lh_bool_true);
    lh_str_scanf_spec_set_uppercase(&spec, lh_bool_true);
    lh_str_scanf_spec_set_length(&spec, lh_str_scanf_spec_length_long_long);
    lh_str_scanf_spec_set_width(&spec, 7U);
    lh_str_scanf_spec_set_have_precision(&spec, lh_bool_true);
    lh_str_scanf_spec_set_precision(&spec, 3U);
    lh_str_scanf_spec_set_literal(&spec, literal);
    lh_str_scanf_spec_set_literal_size(&spec, 4U);
    return spec;
}

lh_void
str_scanf_spec_clear_resets_every_field(lh_test_t *test)
{
    lh_char_t old_text[] = "old!";
    lh_char_t fmt[] = "%u";
    lh_str_scanf_spec_t spec = make_dirty_spec(old_text);

    lh_str_scanf_spec_clear(&spec, fmt);

    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_invalid);
    lh_test_check(test, !lh_str_scanf_spec_get_zero_pad(&spec));
    lh_test_check(test, !lh_str_scanf_spec_get_left_justify(&spec));
    lh_test_check(test, !lh_str_scanf_spec_get_uppercase(&spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_length(&spec), lh_str_scanf_spec_length_none);
    lh_test_check_eq(test, lh_str_scanf_spec_get_width(&spec), 0U);
    lh_test_check(test, !lh_str_scanf_spec_get_have_precision(&spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_precision(&spec), 0U);
    lh_test_check_eq(test, lh_str_scanf_spec_get_literal(&spec), fmt);
    lh_test_check_eq(test, lh_str_scanf_spec_get_literal_size(&spec), 0U);
}

lh_void
str_scanf_spec_limit_is_the_width_when_smaller(lh_test_t *test)
{
    lh_char_t fmt[] = "";
    lh_str_scanf_spec_t spec;
    lh_str_scanf_spec_clear(&spec, fmt);

    lh_test_check_eq(test, lh_str_scanf_spec_get_limit(&spec, 10U), 10U);
    lh_str_scanf_spec_set_width(&spec, 4U);
    lh_test_check_eq(test, lh_str_scanf_spec_get_limit(&spec, 10U), 4U);
    lh_test_check_eq(test, lh_str_scanf_spec_get_limit(&spec, 3U), 3U);
}

lh_void
str_scanf_spec_pad_reaches_the_width(lh_test_t *test)
{
    lh_char_t fmt[] = "";
    lh_str_scanf_spec_t spec;
    lh_str_scanf_spec_clear(&spec, fmt);

    lh_test_check_eq(test, lh_str_scanf_spec_get_pad(&spec, 2U), 0U);
    lh_str_scanf_spec_set_width(&spec, 5U);
    lh_test_check_eq(test, lh_str_scanf_spec_get_pad(&spec, 2U), 3U);
    lh_test_check_eq(test, lh_str_scanf_spec_get_pad(&spec, 9U), 0U);
}

lh_void
str_scanf_spec_conversion_sets_kind_and_case(lh_test_t *test)
{
    lh_char_t fmt[] = "";
    lh_str_scanf_spec_t spec;

    lh_str_scanf_spec_clear(&spec, fmt);
    lh_str_scanf_spec_set_conversion(&spec, 'X');
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_hex);
    lh_test_check(test, lh_str_scanf_spec_get_uppercase(&spec));

    lh_str_scanf_spec_clear(&spec, fmt);
    lh_str_scanf_spec_set_conversion(&spec, 'i');
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_sint);

    lh_str_scanf_spec_clear(&spec, fmt);
    lh_str_scanf_spec_set_conversion(&spec, 'q');
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_invalid);
}

lh_void
str_scanf_spec_clear_checks_self_before_writing(lh_test_t *test)
{
    lh_char_t fmt[] = "";
    lh_test_check_death_of_assert(test, lh_str_scanf_spec_clear(lh_null, fmt));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_scanf_spec, clear_resets_every_field),
    lh_test_entry_of(str_scanf_spec, limit_is_the_width_when_smaller),
    lh_test_entry_of(str_scanf_spec, pad_reaches_the_width),
    lh_test_entry_of(str_scanf_spec, conversion_sets_kind_and_case),
    lh_test_entry_of(str_scanf_spec, clear_checks_self_before_writing),
};

const lh_test_list_t lh_core_str_scanf_spec_tests = lh_test_list_initializer(entries);
