#include <lh/core/ini/entry.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
ini_entry_init_is_nothing(lh_test_t *test)
{
    lh_ini_entry_t e;
    lh_ini_entry_init(&e);

    lh_test_check_eq(test, lh_ini_entry_get_kind(&e), lh_ini_entry_kind_none);
    const lh_str_view_t section = lh_ini_entry_get_section(&e);
    lh_test_check(test, lh_str_view_is_empty(&section));
}

lh_void
ini_entry_make_section_carries_its_own_name(lh_test_t *test)
{
    const lh_ini_entry_t e = lh_ini_entry_make_section(lh_str_view_lit("server"));

    lh_test_check(test, lh_ini_entry_has_kind(&e, lh_ini_entry_kind_section));
    lh_test_check(test, !lh_ini_entry_has_kind(&e, lh_ini_entry_kind_pair));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_section(&e)), "server");
}

lh_void
ini_entry_make_pair_holds_key_and_value_as_str_values(lh_test_t *test)
{
    const lh_ini_entry_t e = lh_ini_entry_make_pair(
        lh_str_view_lit("server"), lh_str_view_lit("port"), lh_str_view_lit("27015"));

    lh_test_check(test, lh_ini_entry_has_kind(&e, lh_ini_entry_kind_pair));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_section(&e)), "server");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_key(&e)), "port");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_value(&e)), "27015");

    const lh_pair_t *pair = lh_ini_entry_get_pair_v(&e);
    lh_test_check(test, lh_value_has_kind(lh_pair_get_first(pair), lh_value_kind_str));
    lh_test_check(test, lh_value_has_kind(lh_pair_get_second(pair), lh_value_kind_str));
}

lh_void
ini_entry_assign_copies_everything(lh_test_t *test)
{
    const lh_ini_entry_t src =
        lh_ini_entry_make_pair(lh_str_view_lit("a"), lh_str_view_lit("k"), lh_str_view_lit("v"));
    lh_ini_entry_t dst;
    lh_ini_entry_init(&dst);

    lh_ini_entry_assign(&dst, &src);

    lh_test_check(test, lh_ini_entry_has_kind(&dst, lh_ini_entry_kind_pair));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_ini_entry_get_section(&dst)), "a");
    lh_test_check(test, lh_pair_equals(lh_ini_entry_get_pair(&dst), lh_ini_entry_get_pair(&src)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(ini_entry_init, is_nothing),
    lh_test_entry_of(ini_entry_make_section, carries_its_own_name),
    lh_test_entry_of(ini_entry_make_pair, holds_key_and_value_as_str_values),
    lh_test_entry_of(ini_entry_assign, copies_everything),
};

const lh_test_list_t lh_core_ini_entry_tests = lh_test_list_initializer(entries);
