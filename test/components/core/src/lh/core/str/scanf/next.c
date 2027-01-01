#include <lh/core/str/scanf/next.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
str_ptr_scanf_next_walks_literals_and_conversions(lh_test_t *test)
{
    lh_str_cptr fmt = "%u.%u";
    lh_usize_t pos = 0;
    lh_str_scanf_spec_t spec;

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_uint);

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_literal);
    lh_test_check_chars_eq(test, lh_str_scanf_spec_get_literal(&spec),
                           lh_str_scanf_spec_get_literal_size(&spec), ".");

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_uint);

    lh_test_check(test, !lh_str_ptr_scanf_next(fmt, &pos, &spec));
}

lh_void
str_ptr_scanf_next_parses_flags_width_precision(lh_test_t *test)
{
    lh_str_cptr fmt = "%-05.3s";
    lh_usize_t pos = 0;
    lh_str_scanf_spec_t spec;

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_str);
    lh_test_check(test, lh_str_scanf_spec_get_left_justify(&spec));
    lh_test_check(test, lh_str_scanf_spec_get_zero_pad(&spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_width(&spec), 5U);
    lh_test_check(test, lh_str_scanf_spec_get_have_precision(&spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_precision(&spec), 3U);
}

lh_void
str_ptr_scanf_next_distinguishes_hex_case(lh_test_t *test)
{
    lh_str_cptr fmt = "%x%X";
    lh_usize_t pos = 0;
    lh_str_scanf_spec_t spec;

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_hex);
    lh_test_check(test, !lh_str_scanf_spec_get_uppercase(&spec));

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_hex);
    lh_test_check(test, lh_str_scanf_spec_get_uppercase(&spec));
}

lh_void
str_ptr_scanf_next_percent_literal(lh_test_t *test)
{
    lh_str_cptr fmt = "100%%";
    lh_usize_t pos = 0;
    lh_str_scanf_spec_t spec;

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_literal);

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_percent);

    lh_test_check(test, !lh_str_ptr_scanf_next(fmt, &pos, &spec));
}

lh_void
str_ptr_scanf_next_unknown_conversion_is_invalid(lh_test_t *test)
{
    lh_str_cptr fmt = "%q";
    lh_usize_t pos = 0;
    lh_str_scanf_spec_t spec;

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_invalid);
}

lh_void
str_ptr_scanf_next_trailing_percent_is_invalid(lh_test_t *test)
{
    lh_str_cptr fmt = "%";
    lh_usize_t pos = 0;
    lh_str_scanf_spec_t spec;

    lh_test_require(test, lh_str_ptr_scanf_next(fmt, &pos, &spec));
    lh_test_check_eq(test, lh_str_scanf_spec_get_kind(&spec), lh_str_scanf_spec_kind_invalid);
}

lh_void
str_ptr_scanf_next_empty_mask_returns_false(lh_test_t *test)
{
    lh_str_cptr fmt = "";
    lh_usize_t pos = 0;
    lh_str_scanf_spec_t spec;

    lh_test_check(test, !lh_str_ptr_scanf_next(fmt, &pos, &spec));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_scanf_next, walks_literals_and_conversions),
    lh_test_entry_of(str_ptr_scanf_next, parses_flags_width_precision),
    lh_test_entry_of(str_ptr_scanf_next, distinguishes_hex_case),
    lh_test_entry_of(str_ptr_scanf_next, percent_literal),
    lh_test_entry_of(str_ptr_scanf_next, unknown_conversion_is_invalid),
    lh_test_entry_of(str_ptr_scanf_next, trailing_percent_is_invalid),
    lh_test_entry_of(str_ptr_scanf_next, empty_mask_returns_false),
};

const lh_test_list_t lh_core_str_scanf_next_tests = lh_test_list_initializer(entries);
