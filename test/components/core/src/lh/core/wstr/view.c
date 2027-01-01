#include <lh/core/wstr/view.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
wstr_view_lit_uses_sizeof_of_wide_string_literal(lh_test_t *test)
{
    const lh_wstr_view_t v = lh_wstr_view_lit(L"abc");

    lh_test_check_eq(test, lh_wstr_view_get_size(&v), 3u);
    lh_test_check_eq(test, lh_wstr_view_get_data(&v)[0], L'a');
    lh_test_check_eq(test, lh_wstr_view_get_end(&v), lh_wstr_view_get_begin(&v) + 3);
}

lh_void
wstr_view_make_empty_string_is_empty(lh_test_t *test)
{
    lh_wstr_view_t a;

    lh_wstr_view_init(lh_addr_of(a), L"");
    lh_wstr_view_t b;

    lh_wstr_view_init(lh_addr_of(b), L"");

    lh_test_check(test, lh_wstr_view_is_empty(&a));
    lh_test_check(test, lh_wstr_view_is_empty(&b));
}

/* The runtime spelling of L"" must agree with the literal spelling, so "present
   and empty" never depends on which spelling was used. Two L"" literals need not
   share one address, so they agree by value: both present, both empty, no
   characters between the endpoints, and the same terminator at the start. */
lh_void
wstr_view_make_empty_string_matches_the_literal_spelling(lh_test_t *test)
{
    const lh_wstr_view_t lit = lh_wstr_view_lit(L"");

    lh_wstr_view_t v;
    lh_wstr_view_init(lh_addr_of(v), L"");

    lh_test_require_ne(test, lh_wstr_view_get_data(&v), lh_null);
    lh_test_require_ne(test, lh_wstr_view_get_data(&lit), lh_null);
    lh_test_check(test, lh_wstr_view_is_empty(&v));
    lh_test_check(test, lh_wstr_view_is_empty(&lit));
    lh_test_check_eq(test, lh_wstr_view_get_size(&v), lh_wstr_view_get_size(&lit));
    lh_test_check_eq(test, lh_wstr_view_get_end(&v) - lh_wstr_view_get_begin(&v),
                     lh_wstr_view_get_end(&lit) - lh_wstr_view_get_begin(&lit));
    lh_test_check_eq(test, lh_wstr_view_get_data(&v)[0], lh_wstr_view_get_data(&lit)[0]);
}

lh_void
wstr_view_make_empty_is_explicit(lh_test_t *test)
{
    lh_wstr_view_t v;

    lh_wstr_view_init_empty(lh_addr_of(v));

    lh_test_check(test, lh_wstr_view_is_empty(&v));
}

/* -- death tests ----------------------------------------------------------- */

/* A null data pointer is a caller error, not an empty view: str_view_init_death
   .null_data pins the same contract on the narrow side. Empty is spelled out with
   init_empty. */
lh_void
wstr_view_init_death_null_data(lh_test_t *test)
{
    lh_wstr_view_t v;
    lh_test_check_death_of_assert(test, lh_wstr_view_init(lh_addr_of(v), lh_null));
}

lh_void
wstr_view_make_from_offset_counts_wide_characters(lh_test_t *test)
{
    const lh_wstr_view_t v = lh_wstr_view_lit(L"key=value");
    lh_wstr_view_t mid;

    lh_wstr_view_from_offset(&v, 3, 1, &mid);

    lh_test_check_eq(test, lh_wstr_view_get_size(&mid), 1u);
    lh_test_check_eq(test, lh_wstr_view_get_data(&mid)[0], L'=');
    lh_test_check_eq(test, lh_wstr_view_get_begin(&mid), lh_wstr_view_get_begin(&v) + 3);
}

lh_void
wstr_view_make_tail_from_offset_to_end_and_empty_at_size(lh_test_t *test)
{
    const lh_wstr_view_t v = lh_wstr_view_lit(L"key=value");
    lh_wstr_view_t value;

    lh_wstr_view_tail(&v, 4, &value);
    lh_wstr_view_t at_end;

    lh_wstr_view_tail(&v, 9, &at_end);

    lh_test_check_eq(test, lh_wstr_view_get_size(&value), 5u);
    lh_test_check_eq(test, lh_wstr_view_get_data(&value)[0], L'v');
    lh_test_check(test, lh_wstr_view_is_empty(&at_end));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(wstr_view_lit, uses_sizeof_of_wide_string_literal),
    lh_test_entry_of(wstr_view_make, empty_string_is_empty),
    lh_test_entry_of(wstr_view_make, empty_string_matches_the_literal_spelling),
    lh_test_entry_of(wstr_view_make, empty_is_explicit),
    lh_test_entry_of(wstr_view_init_death, null_data),
    lh_test_entry_of(wstr_view_make_from_offset, counts_wide_characters),
    lh_test_entry_of(wstr_view_make_tail, from_offset_to_end_and_empty_at_size),
};

const lh_test_list_t lh_core_wstr_view_tests = lh_test_list_initializer(entries);
