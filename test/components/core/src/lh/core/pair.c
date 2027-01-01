#include <lh/core/pair.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
pair_init_both_halves_hold_nothing(lh_test_t *test)
{
    lh_pair_t p;
    lh_pair_init(&p);

    lh_test_check(test, lh_value_is_none(lh_pair_get_first(&p)));
    lh_test_check(test, lh_value_is_none(lh_pair_get_second(&p)));

    const lh_pair_t made = lh_pair_make_none();
    lh_test_check(test, lh_pair_equals(&made, &p));
}

lh_void
pair_make_keeps_any_kinds(lh_test_t *test)
{
    /* A text key with a number value, and the other way round. */
    const lh_pair_t kv =
        lh_pair_make(lh_value_make_str(lh_str_view_lit("port")), lh_value_make_uint(8080u));
    const lh_pair_t iv =
        lh_pair_make(lh_value_make_uint(3u), lh_value_make_str(lh_str_view_lit("third")));

    lh_test_check(test, lh_value_has_kind(lh_pair_get_first(&kv), lh_value_kind_str));
    lh_test_check_eq(test, lh_value_get_uint(lh_pair_get_second(&kv)), 8080u);
    lh_test_check_eq(test, lh_value_get_uint(lh_pair_get_first(&iv)), 3u);
    lh_test_check(test, lh_value_has_kind(lh_pair_get_second(&iv), lh_value_kind_str));
}

lh_void
pair_set_replaces_one_half(lh_test_t *test)
{
    lh_pair_t p = lh_pair_make(lh_value_make_uint(1u), lh_value_make_uint(2u));

    lh_pair_set_second(&p, lh_value_make_bool(lh_bool_true));
    lh_test_check_eq(test, lh_value_get_uint(lh_pair_get_first(&p)), 1u);
    lh_test_check(test, lh_value_get_bool(lh_pair_get_second(&p)));

    lh_pair_set_first(&p, lh_value_make_none());
    lh_test_check(test, lh_value_is_none(lh_pair_get_first(&p)));
}

lh_void
pair_equals_and_assign_compare_both_halves(lh_test_t *test)
{
    const lh_pair_t a = lh_pair_make(lh_value_make_uint(1u), lh_value_make_sint(-1));
    const lh_pair_t b = lh_pair_make(lh_value_make_uint(1u), lh_value_make_sint(-1));
    const lh_pair_t c = lh_pair_make(lh_value_make_uint(1u), lh_value_make_sint(-2));

    lh_test_check(test, lh_pair_equals(&a, &b));
    lh_test_check(test, !lh_pair_equals(&a, &c));

    lh_pair_t d;
    lh_pair_init(&d);
    lh_pair_assign(&d, &c);
    lh_test_check(test, lh_pair_equals(&d, &c));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(pair_init, both_halves_hold_nothing),
    lh_test_entry_of(pair_make, keeps_any_kinds),
    lh_test_entry_of(pair_set, replaces_one_half),
    lh_test_entry_of(pair_equals_and_assign, compare_both_halves),
};

const lh_test_list_t lh_core_pair_tests = lh_test_list_initializer(entries);
