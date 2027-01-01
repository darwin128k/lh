#include <lh/core/char/map.h>
#include <lh/core/str/view.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_str_view_t
make(const lh_char_t *s)
{
    lh_str_view_t v;
    lh_str_view_init(&v, s);
    return v;
}

lh_str_view_t
make_n(const lh_char_t *s, lh_usize_t n)
{
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, n);
    return v;
}

/* -- init ------------------------------------------------------------------ */

lh_void
str_view_init_sets_endpoints_from_cstr(lh_test_t *test)
{
    const lh_char_t s[] = {'a', 'b', 'c', lh_char_map_nul};
    lh_str_view_t v;
    lh_str_view_init(&v, s);

    lh_test_check_eq(test, lh_str_view_get_data(&v), s);
    lh_test_check_eq(test, lh_str_view_get_size(&v), 3u);
    lh_test_check_eq(test, lh_str_view_get_begin(&v), s);
    lh_test_check_eq(test, lh_str_view_get_end(&v), s + 3);
}

lh_void
str_view_lit_uses_sizeof_of_string_literal(lh_test_t *test)
{
    const lh_str_view_t v = lh_str_view_lit("abc");

    lh_test_check_eq(test, lh_str_view_get_size(&v), 3u);
    lh_test_check_eq(test, lh_str_view_get_data(&v)[0], 'a');
    lh_test_check_eq(test, lh_str_view_get_end(&v), lh_str_view_get_begin(&v) + 3);
}

lh_void
str_view_init_by_size_uses_explicit_size(lh_test_t *test)
{
    const lh_char_t s[] = {'x', 'y', 'z', 'w'};
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, 2);

    lh_test_check_eq(test, lh_str_view_get_data(&v), s);
    lh_test_check_eq(test, lh_str_view_get_size(&v), 2u);
    lh_test_check_eq(test, lh_str_view_get_end(&v), s + 2);
}

lh_void
str_view_init_empty_view_is_empty(lh_test_t *test)
{
    lh_str_view_t v;
    lh_str_view_init_empty(&v);
    lh_test_check(test, lh_str_view_is_empty(&v));
}

lh_void
str_view_init_by_other_copies_endpoints(lh_test_t *test)
{
    const lh_char_t s[] = {'h', 'i', lh_char_map_nul};
    lh_str_view_t src;
    lh_str_view_init(&src, s);

    lh_str_view_t dst;
    lh_str_view_init_by_other(&dst, &src);

    lh_test_check_eq(test, lh_str_view_get_data(&dst), s);
    lh_test_check_eq(test, lh_str_view_get_size(&dst), 2u);
}

/* -- getters --------------------------------------------------------------- */

lh_void
str_view_getters_begin_end_data_size(lh_test_t *test)
{
    const lh_char_t s[] = {'a', 'b', 'c', lh_char_map_nul};
    lh_str_view_t v = make(s);

    lh_test_check_eq(test, lh_str_view_get_data(&v), s);
    lh_test_check_eq(test, lh_str_view_get_begin(&v), s);
    lh_test_check_eq(test, lh_str_view_get_end(&v), s + 3);
    lh_test_check_eq(test, lh_str_view_get_size(&v), 3u);
}

/* -- state ----------------------------------------------------------------- */

lh_void
str_view_is_empty_empty_view(lh_test_t *test)
{
    lh_str_view_t v;
    lh_str_view_init_empty(&v);
    lh_test_check(test, lh_str_view_is_empty(&v));
}

lh_void
str_view_is_empty_non_empty_view(lh_test_t *test)
{
    lh_str_view_t v = make("abc");
    lh_test_check(test, !lh_str_view_is_empty(&v));
}

/* -- find_char ------------------------------------------------------------- */

lh_void
str_view_find_char_returns_first_occurrence(lh_test_t *test)
{
    lh_str_view_t v = make("abcabc");
    lh_test_check_eq(test, lh_str_view_find_char(&v, 'a'), 0u);
    lh_test_check_eq(test, lh_str_view_find_char(&v, 'b'), 1u);
    lh_test_check_eq(test, lh_str_view_find_char(&v, 'c'), 2u);
}

lh_void
str_view_find_char_returns_invalid_when_absent(lh_test_t *test)
{
    lh_str_view_t v = make("abc");
    lh_test_check_eq(test, lh_str_view_find_char(&v, 'z'), LH_STR_VIEW_INVALID);
}

/* -- rfind_char ------------------------------------------------------------ */

lh_void
str_view_rfind_char_returns_last_occurrence(lh_test_t *test)
{
    lh_str_view_t v = make("abcabc");
    lh_test_check_eq(test, lh_str_view_rfind_char(&v, 'a'), 3u);
    lh_test_check_eq(test, lh_str_view_rfind_char(&v, 'c'), 5u);
}

lh_void
str_view_rfind_char_returns_invalid_when_absent(lh_test_t *test)
{
    lh_str_view_t v = make("abc");
    lh_test_check_eq(test, lh_str_view_rfind_char(&v, 'z'), LH_STR_VIEW_INVALID);
}

/* -- contains_char --------------------------------------------------------- */

lh_void
str_view_contains_char_returns_true_when_present(lh_test_t *test)
{
    lh_str_view_t v = make("hello");
    lh_test_check(test, lh_str_view_contains_char(&v, 'e'));
    lh_test_check(test, !lh_str_view_contains_char(&v, 'z'));
}

/* -- find ------------------------------------------------------------------ */

lh_void
str_view_find_finds_substring_at_start(lh_test_t *test)
{
    lh_str_view_t hay = make("hello world hello");
    lh_str_view_t nd = make("hello");
    lh_test_check_eq(test, lh_str_view_find(&hay, &nd, lh_bool_false), 0u);
}

lh_void
str_view_find_finds_internal_substring(lh_test_t *test)
{
    lh_str_view_t hay = make("hello world");
    lh_str_view_t nd = make("world");
    lh_test_check_eq(test, lh_str_view_find(&hay, &nd, lh_bool_false), 6u);
}

lh_void
str_view_find_returns_invalid_when_absent(lh_test_t *test)
{
    lh_str_view_t hay = make("hello");
    lh_str_view_t nd = make("bye");
    lh_test_check_eq(test, lh_str_view_find(&hay, &nd, lh_bool_false), LH_STR_VIEW_INVALID);
}

lh_void
str_view_find_ignore_case(lh_test_t *test)
{
    lh_str_view_t hay = make("Hello World");
    lh_str_view_t nd = make("world");
    lh_test_check_eq(test, lh_str_view_find(&hay, &nd, lh_bool_true), 6u);
}

/* -- rfind ----------------------------------------------------------------- */

lh_void
str_view_rfind_finds_last_occurrence(lh_test_t *test)
{
    lh_str_view_t hay = make("hello world hello");
    lh_str_view_t nd = make("hello");
    lh_test_check_eq(test, lh_str_view_rfind(&hay, &nd, lh_bool_false), 12u);
}

lh_void
str_view_rfind_returns_invalid_when_absent(lh_test_t *test)
{
    lh_str_view_t hay = make("hello");
    lh_str_view_t nd = make("bye");
    lh_test_check_eq(test, lh_str_view_rfind(&hay, &nd, lh_bool_false), LH_STR_VIEW_INVALID);
}

lh_void
str_view_rfind_ignore_case(lh_test_t *test)
{
    lh_str_view_t hay = make("abcABC");
    lh_str_view_t nd = make("abc");
    lh_test_check_eq(test, lh_str_view_rfind(&hay, &nd, lh_bool_true), 3u);
}

/* -- contains -------------------------------------------------------------- */

lh_void
str_view_contains_returns_true_when_substring_found(lh_test_t *test)
{
    lh_str_view_t hay = make("hello world");
    lh_str_view_t nd = make("world");
    lh_test_check(test, lh_str_view_contains(&hay, &nd, lh_bool_false));
}

lh_void
str_view_contains_returns_false_when_absent(lh_test_t *test)
{
    lh_str_view_t hay = make("hello");
    lh_str_view_t nd = make("bye");
    lh_test_check(test, !lh_str_view_contains(&hay, &nd, lh_bool_false));
}

lh_void
str_view_contains_ignore_case(lh_test_t *test)
{
    lh_str_view_t hay = make("Hello World");
    lh_str_view_t nd = make("world");
    lh_test_check(test, lh_str_view_contains(&hay, &nd, lh_bool_true));
    lh_test_check(test, !lh_str_view_contains(&hay, &nd, lh_bool_false));
}

/* -- find_of / rfind_of ---------------------------------------------------- */

lh_void
str_view_find_of_finds_first_char_in_set(lh_test_t *test)
{
    lh_str_view_t v = make("hello");
    lh_str_view_t chars = make("aeiou");
    lh_test_check_eq(test, lh_str_view_find_of(&v, &chars), 1u);
}

lh_void
str_view_find_of_returns_invalid_when_no_match(lh_test_t *test)
{
    lh_str_view_t v = make("xyz");
    lh_str_view_t chars = make("aeiou");
    lh_test_check_eq(test, lh_str_view_find_of(&v, &chars), LH_STR_VIEW_INVALID);
}

lh_void
str_view_rfind_of_finds_last_char_in_set(lh_test_t *test)
{
    lh_str_view_t v = make("hello");
    lh_str_view_t chars = make("aeiou");
    lh_test_check_eq(test, lh_str_view_rfind_of(&v, &chars), 4u);
}

lh_void
str_view_rfind_of_returns_invalid_when_no_match(lh_test_t *test)
{
    lh_str_view_t v = make("xyz");
    lh_str_view_t chars = make("aeiou");
    lh_test_check_eq(test, lh_str_view_rfind_of(&v, &chars), LH_STR_VIEW_INVALID);
}

/* -- find_not_of / rfind_not_of -------------------------------------------- */

lh_void
str_view_find_not_of_finds_first_char_not_in_set(lh_test_t *test)
{
    lh_str_view_t v = make("aabbc");
    lh_str_view_t chars = make("ab");
    lh_test_check_eq(test, lh_str_view_find_not_of(&v, &chars), 4u);
}

lh_void
str_view_find_not_of_returns_invalid_when_all_match(lh_test_t *test)
{
    lh_str_view_t v = make("aaaa");
    lh_str_view_t chars = make("a");
    lh_test_check_eq(test, lh_str_view_find_not_of(&v, &chars), LH_STR_VIEW_INVALID);
}

lh_void
str_view_rfind_not_of_finds_last_char_not_in_set(lh_test_t *test)
{
    lh_str_view_t v = make("cabba");
    lh_str_view_t chars = make("ab");
    lh_test_check_eq(test, lh_str_view_rfind_not_of(&v, &chars), 0u);
}

lh_void
str_view_rfind_not_of_returns_invalid_when_all_match(lh_test_t *test)
{
    lh_str_view_t v = make("bbbb");
    lh_str_view_t chars = make("b");
    lh_test_check_eq(test, lh_str_view_rfind_not_of(&v, &chars), LH_STR_VIEW_INVALID);
}

/* -- compare --------------------------------------------------------------- */

lh_void
str_view_compare_returns_null_when_equal(lh_test_t *test)
{
    lh_str_view_t a = make("abc");
    lh_str_view_t b = make("abc");
    lh_test_check(test, lh_null_eq(lh_str_view_compare(&a, &b, lh_bool_false)));
}

lh_void
str_view_compare_returns_pointer_to_first_difference(lh_test_t *test)
{
    lh_str_view_t a = make("axc");
    lh_str_view_t b = make("ayc");
    lh_str_cptr diff = lh_str_view_compare(&a, &b, lh_bool_false);
    lh_test_require(test, lh_null_ne(diff));
    lh_test_check_eq(test, *diff, 'x');
}

lh_void
str_view_compare_ignore_case_reports_equal(lh_test_t *test)
{
    lh_str_view_t a = make("ABC");
    lh_str_view_t b = make("abc");
    lh_test_check(test, lh_null_eq(lh_str_view_compare(&a, &b, lh_bool_true)));
}

lh_void
str_view_rcompare_returns_null_when_suffix_equal(lh_test_t *test)
{
    lh_str_view_t a = make("abc");
    lh_str_view_t b = make("abc");
    lh_test_check(test, lh_null_eq(lh_str_view_rcompare(&a, &b, lh_bool_false)));
}

lh_void
str_view_rcompare_returns_pointer_to_first_suffix_mismatch(lh_test_t *test)
{
    lh_str_view_t a = make("axc");
    lh_str_view_t b = make("ayc");
    lh_str_cptr diff = lh_str_view_rcompare(&a, &b, lh_bool_false);
    lh_test_require(test, lh_null_ne(diff));
    lh_test_check_eq(test, *diff, 'x');
}

/* -- equals ---------------------------------------------------------------- */

lh_void
str_view_equals_equal_content(lh_test_t *test)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("hello");
    lh_test_check(test, lh_str_view_equals(&a, &b, lh_bool_false));
}

lh_void
str_view_equals_different_content(lh_test_t *test)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("world");
    lh_test_check(test, !lh_str_view_equals(&a, &b, lh_bool_false));
}

lh_void
str_view_equals_different_size(lh_test_t *test)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("hell");
    lh_test_check(test, !lh_str_view_equals(&a, &b, lh_bool_false));
}

lh_void
str_view_equals_ignore_case_equal(lh_test_t *test)
{
    lh_str_view_t a = make("Hello");
    lh_str_view_t b = make("hello");
    lh_test_check(test, lh_str_view_equals(&a, &b, lh_bool_true));
}

lh_void
str_view_equals_ignore_case_different_content(lh_test_t *test)
{
    lh_str_view_t a = make("Hello");
    lh_str_view_t b = make("world");
    lh_test_check(test, !lh_str_view_equals(&a, &b, lh_bool_true));
}

/* -- starts_with ----------------------------------------------------------- */

lh_void
str_view_starts_with_matches_prefix(lh_test_t *test)
{
    lh_str_view_t v = make("hello world");
    lh_str_view_t prefix = make("hello");
    lh_test_check(test, lh_str_view_starts_with(&v, &prefix, lh_bool_false));
}

lh_void
str_view_starts_with_returns_false_when_no_match(lh_test_t *test)
{
    lh_str_view_t v = make("hello world");
    lh_str_view_t prefix = make("world");
    lh_test_check(test, !lh_str_view_starts_with(&v, &prefix, lh_bool_false));
}

lh_void
str_view_starts_with_returns_false_when_prefix_longer(lh_test_t *test)
{
    lh_str_view_t v = make("hi");
    lh_str_view_t prefix = make("hello");
    lh_test_check(test, !lh_str_view_starts_with(&v, &prefix, lh_bool_false));
}

lh_void
str_view_starts_with_ignore_case(lh_test_t *test)
{
    lh_str_view_t v = make("Hello world");
    lh_str_view_t prefix = make("hello");
    lh_test_check(test, lh_str_view_starts_with(&v, &prefix, lh_bool_true));
}

/* -- ends_with ------------------------------------------------------------- */

lh_void
str_view_ends_with_matches_suffix(lh_test_t *test)
{
    lh_str_view_t v = make("hello world");
    lh_str_view_t suffix = make("world");
    lh_test_check(test, lh_str_view_ends_with(&v, &suffix, lh_bool_false));
}

lh_void
str_view_ends_with_returns_false_when_no_match(lh_test_t *test)
{
    lh_str_view_t v = make("hello world");
    lh_str_view_t suffix = make("hello");
    lh_test_check(test, !lh_str_view_ends_with(&v, &suffix, lh_bool_false));
}

lh_void
str_view_ends_with_returns_false_when_suffix_longer(lh_test_t *test)
{
    lh_str_view_t v = make("hi");
    lh_str_view_t suffix = make("hello");
    lh_test_check(test, !lh_str_view_ends_with(&v, &suffix, lh_bool_false));
}

lh_void
str_view_ends_with_ignore_case(lh_test_t *test)
{
    lh_str_view_t v = make("hello WORLD");
    lh_str_view_t suffix = make("world");
    lh_test_check(test, lh_str_view_ends_with(&v, &suffix, lh_bool_true));
}

/* -- null terminator ------------------------------------------------------- */

lh_void
str_view_find_null_terminator_finds_nul_inside_view(lh_test_t *test)
{
    const lh_char_t s[] = {'a', 'b', lh_char_map_nul, 'c'};
    lh_str_view_t v = make_n(s, 4);
    lh_test_check_eq(test, lh_str_view_find_null_terminator(&v), 2u);
}

lh_void
str_view_find_null_terminator_returns_invalid_when_absent(lh_test_t *test)
{
    const lh_char_t s[] = {'a', 'b', 'c'};
    lh_str_view_t v = make_n(s, 3);
    lh_test_check_eq(test, lh_str_view_find_null_terminator(&v), LH_STR_VIEW_INVALID);
}

lh_void
str_view_is_null_terminated_true_when_nul_present(lh_test_t *test)
{
    const lh_char_t s[] = {'a', lh_char_map_nul, 'b'};
    lh_str_view_t v = make_n(s, 3);
    lh_test_check(test, lh_str_view_is_null_terminated(&v));
}

lh_void
str_view_is_null_terminated_false_when_nul_absent(lh_test_t *test)
{
    const lh_char_t s[] = {'a', 'b', 'c'};
    lh_str_view_t v = make_n(s, 3);
    lh_test_check(test, !lh_str_view_is_null_terminated(&v));
}

/* -- character access ------------------------------------------------------ */

lh_void
str_view_char_access_first_and_last(lh_test_t *test)
{
    lh_str_view_t v = make("xyz");
    lh_test_check_eq(test, lh_str_view_get_first_char(&v), 'x');
    lh_test_check_eq(test, lh_str_view_get_last_char(&v), 'z');
}

lh_void
str_view_char_access_from_begin(lh_test_t *test)
{
    lh_str_view_t v = make("abcde");
    lh_test_check_eq(test, lh_str_view_get_char_from_begin(&v, 0), 'a');
    lh_test_check_eq(test, lh_str_view_get_char_from_begin(&v, 2), 'c');
    lh_test_check_eq(test, lh_str_view_get_char_from_begin(&v, 4), 'e');
}

lh_void
str_view_char_access_from_end(lh_test_t *test)
{
    lh_str_view_t v = make("abcde");
    lh_test_check_eq(test, lh_str_view_get_char_from_end(&v, 0), 'e');
    lh_test_check_eq(test, lh_str_view_get_char_from_end(&v, 2), 'c');
    lh_test_check_eq(test, lh_str_view_get_char_from_end(&v, 4), 'a');
}

lh_void
str_view_char_access_by_signed_offset(lh_test_t *test)
{
    lh_str_view_t v = make("abcde");
    lh_test_check_eq(test, lh_str_view_get_char_by_offset(&v, 0), 'a');
    lh_test_check_eq(test, lh_str_view_get_char_by_offset(&v, 3), 'd');
}

/* -- mutation -------------------------------------------------------------- */

lh_void
str_view_clear_resets_to_empty(lh_test_t *test)
{
    lh_str_view_t v = make("hello");
    lh_str_view_clear(&v);
    lh_test_check(test, lh_str_view_is_empty(&v));
}

lh_void
str_view_assign_copies_source_into_self(lh_test_t *test)
{
    lh_str_view_t src = make("world");
    lh_str_view_t dst = make("hello");
    lh_str_view_assign(&dst, &src);
    lh_test_check(test, lh_str_view_equals(&dst, &src, lh_bool_false));
}

lh_void
str_view_swap_exchanges_contents(lh_test_t *test)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("world");
    lh_str_cptr a_data = lh_str_view_get_data(&a);
    lh_str_cptr b_data = lh_str_view_get_data(&b);

    lh_str_view_swap(&a, &b);

    lh_test_check_eq(test, lh_str_view_get_data(&a), b_data);
    lh_test_check_eq(test, lh_str_view_get_data(&b), a_data);
}

lh_void
str_view_swap_and_clear_moves_other_into_self_clears_other(lh_test_t *test)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("world");
    lh_str_cptr b_data = lh_str_view_get_data(&b);

    lh_str_view_swap_and_clear(&a, &b);

    lh_test_check_eq(test, lh_str_view_get_data(&a), b_data);
    lh_test_check(test, lh_str_view_is_empty(&b));
}

/* -- death tests ----------------------------------------------------------- */

lh_void
str_view_init_death_null_self(lh_test_t *test)
{
    const lh_char_t s[] = {'a', lh_char_map_nul};
    lh_test_check_death_of_assert(test, lh_str_view_init(lh_null, s));
}

lh_void
str_view_init_death_null_data(lh_test_t *test)
{
    lh_str_view_t v;
    lh_test_check_death_of_assert(test, lh_str_view_init(&v, lh_null));
}

lh_void
str_view_find_char_death_null_self(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_view_find_char(lh_null, 'a'));
}

lh_void
str_view_find_death_null_self(lh_test_t *test)
{
    lh_str_view_t nd = make("x");
    lh_test_check_death_of_assert(test, lh_str_view_find(lh_null, &nd, lh_bool_false));
}

lh_void
str_view_find_of_death_null_self(lh_test_t *test)
{
    lh_str_view_t chars = make("ab");
    lh_test_check_death_of_assert(test, lh_str_view_find_of(lh_null, &chars));
}

lh_void
str_view_equals_death_null_self(lh_test_t *test)
{
    lh_str_view_t b = make("x");
    lh_test_check_death_of_assert(test, lh_str_view_equals(lh_null, &b, lh_bool_false));
}

lh_void
str_view_make_from_offset_middle_part(lh_test_t *test)
{
    const lh_str_view_t v = lh_str_view_lit("key=value");
    lh_str_view_t key;

    lh_str_view_from_offset(&v, 0, 3, &key);
    lh_str_view_t mid;

    lh_str_view_from_offset(&v, 3, 1, &mid);

    lh_test_check_eq(test, lh_str_view_get_size(&key), 3u);
    lh_test_check_eq(test, lh_str_view_get_data(&key), lh_str_view_get_data(&v));
    lh_test_check_eq(test, lh_str_view_get_first_char(&mid), '=');
}

lh_void
str_view_make_tail_from_offset_to_end(lh_test_t *test)
{
    const lh_str_view_t v = lh_str_view_lit("key=value");
    lh_str_view_t value;

    lh_str_view_tail(&v, 4, &value);

    lh_test_check_eq(test, lh_str_view_get_size(&value), 5u);
    lh_test_check_eq(test, lh_str_view_get_first_char(&value), 'v');
    lh_test_check_eq(test, lh_str_view_get_end(&value), lh_str_view_get_end(&v));
}

lh_void
str_view_make_tail_at_size_and_on_empty_is_empty(lh_test_t *test)
{
    const lh_str_view_t v = lh_str_view_lit("abc");
    lh_str_view_t empty;

    lh_str_view_init_empty(lh_addr_of(empty));
    lh_str_view_t at_end;

    lh_str_view_tail(&v, 3, &at_end);
    lh_str_view_t of_empty;

    lh_str_view_tail(&empty, 0, &of_empty);

    lh_test_check(test, lh_str_view_is_empty(&at_end));
    lh_test_check(test, lh_str_view_is_empty(&of_empty));
}

lh_void
str_view_make_empty_string_is_empty(lh_test_t *test)
{
    lh_str_view_t v;

    lh_str_view_init(lh_addr_of(v), "");

    lh_test_check(test, lh_str_view_is_empty(&v));
}

/* The runtime spelling of "" must agree with the literal spelling, so "present
   and empty" never depends on which spelling was used. Two "" literals need not
   share one address, so they agree by value: both present, both empty, no
   characters between the endpoints, and the same terminator at the start. */
lh_void
str_view_make_empty_string_matches_the_literal_spelling(lh_test_t *test)
{
    const lh_str_view_t lit = lh_str_view_lit("");

    lh_str_view_t v;
    lh_str_view_init(lh_addr_of(v), "");

    lh_test_require_ne(test, lh_str_view_get_data(&v), lh_null);
    lh_test_require_ne(test, lh_str_view_get_data(&lit), lh_null);
    lh_test_check(test, lh_str_view_is_empty(&v));
    lh_test_check(test, lh_str_view_is_empty(&lit));
    lh_test_check_eq(test, lh_str_view_get_size(&v), lh_str_view_get_size(&lit));
    lh_test_check_eq(test, lh_str_view_get_end(&v) - lh_str_view_get_begin(&v),
                     lh_str_view_get_end(&lit) - lh_str_view_get_begin(&lit));
    lh_test_check_eq(test, lh_str_view_get_data(&v)[0], lh_str_view_get_data(&lit)[0]);
}

lh_void
str_view_skip_bom_drops_leading_mark(lh_test_t *test)
{
    lh_str_view_t v = lh_str_view_lit("\xEF\xBB\xBFkey");
    lh_str_view_skip_bom(&v);

    lh_test_check_eq(test, lh_str_view_get_size(&v), 3u);
    lh_test_check_eq(test, lh_str_view_get_first_char(&v), 'k');
}

lh_void
str_view_skip_bom_leaves_text_without_mark(lh_test_t *test)
{
    lh_str_view_t v = lh_str_view_lit("key\xEF\xBB\xBF");
    lh_str_view_t partial = lh_str_view_lit("\xEF\xBBkey");
    lh_str_view_t empty = lh_str_view_empty();

    lh_str_view_skip_bom(&v);
    lh_str_view_skip_bom(&partial);
    lh_str_view_skip_bom(&empty);

    lh_test_check_eq(test, lh_str_view_get_size(&v), 6u);
    lh_test_check_eq(test, lh_str_view_get_size(&partial), 5u);
    lh_test_check(test, lh_str_view_is_empty(&empty));
}

lh_void
str_view_skip_bom_only_mark_leaves_empty(lh_test_t *test)
{
    lh_str_view_t v = lh_str_view_lit("\xEF\xBB\xBF");
    lh_str_view_skip_bom(&v);

    lh_test_check(test, lh_str_view_is_empty(&v));
}

lh_void
str_view_contains_of_true_when_any_char_in_set(lh_test_t *test)
{
    lh_str_view_t v = make("a]b");
    lh_str_view_t brackets = make("[]");
    lh_str_view_t vowels = make("eiou");
    lh_test_check(test, lh_str_view_contains_of(&v, &brackets));
    lh_test_check(test, !lh_str_view_contains_of(&v, &vowels));
}

lh_void
str_view_trim_whitespace_only_becomes_empty(lh_test_t *test)
{
    lh_str_view_t v = make(" \t\r\n ");
    lh_str_view_t w = make("  a b  ");

    lh_str_view_trim(&v);
    lh_str_view_trim(&w);
    lh_test_check(test, lh_str_view_is_empty(&v));
    lh_test_check_eq(test, lh_str_view_get_size(&w), 3u);
}

lh_void
str_view_get_whitespace_is_the_trim_set(lh_test_t *test)
{
    const lh_str_view_t ws = lh_str_view_get_whitespace();
    lh_str_view_t line = make("\t key");

    lh_test_check_eq(test, lh_str_view_get_size(&ws), lh_str_ptr_get_whitespace_size());
    lh_test_check_eq(test, lh_str_view_get_data(&ws), lh_str_ptr_get_whitespace());
    lh_test_check_eq(test, lh_str_view_find_not_of(&line, &ws), 2u);
}

lh_void
str_view_trim_strips_vertical_tab_and_form_feed(lh_test_t *test)
{
    lh_str_view_t v = make("\v\fkey\f\v");

    lh_str_view_trim(&v);
    lh_test_check_eq(test, lh_str_view_get_size(&v), 3u);
    lh_test_check_eq(test, lh_str_view_get_first_char(&v), 'k');
}

lh_void
str_view_find_in_gives_the_index_of_the_first_equal_view(lh_test_t *test)
{
    const lh_str_view_t list[] = {lh_str_view_lit("br"), lh_str_view_lit("meta"),
                                  lh_str_view_lit("br")};
    const lh_str_view_t meta = lh_str_view_lit("META");
    const lh_str_view_t br = lh_str_view_lit("br");
    const lh_str_view_t b = lh_str_view_lit("b");

    lh_test_check_eq(test, lh_str_view_find_in(&br, list, 3U, lh_bool_false), 0u);
    lh_test_check_eq(test, lh_str_view_find_in(&meta, list, 3U, lh_bool_false),
                     LH_STR_VIEW_INVALID);
    lh_test_check_eq(test, lh_str_view_find_in(&meta, list, 3U, lh_bool_true), 1u);
    lh_test_check_eq(test, lh_str_view_find_in(&b, list, 3U, lh_bool_true), LH_STR_VIEW_INVALID);
    lh_test_check_eq(test, lh_str_view_find_in(&br, list, 0U, lh_bool_false), LH_STR_VIEW_INVALID);
}

lh_void
str_view_make_tail_death_offset_past_end(lh_test_t *test)
{
    const lh_str_view_t v = lh_str_view_lit("abc");
    lh_str_view_t view_tail;

    lh_test_check_death_of_assert(test, lh_str_view_tail(&v, 4, &view_tail));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_view_init, sets_endpoints_from_cstr),
    lh_test_entry_of(str_view_lit, uses_sizeof_of_string_literal),
    lh_test_entry_of(str_view_init_by_size, uses_explicit_size),
    lh_test_entry_of(str_view_init_empty, view_is_empty),
    lh_test_entry_of(str_view_init_by_other, copies_endpoints),
    lh_test_entry_of(str_view_getters, begin_end_data_size),
    lh_test_entry_of(str_view_is_empty, empty_view),
    lh_test_entry_of(str_view_is_empty, non_empty_view),
    lh_test_entry_of(str_view_find_char, returns_first_occurrence),
    lh_test_entry_of(str_view_find_char, returns_invalid_when_absent),
    lh_test_entry_of(str_view_rfind_char, returns_last_occurrence),
    lh_test_entry_of(str_view_rfind_char, returns_invalid_when_absent),
    lh_test_entry_of(str_view_contains_char, returns_true_when_present),
    lh_test_entry_of(str_view_find, finds_substring_at_start),
    lh_test_entry_of(str_view_find, finds_internal_substring),
    lh_test_entry_of(str_view_find, returns_invalid_when_absent),
    lh_test_entry_of(str_view_find, ignore_case),
    lh_test_entry_of(str_view_rfind, finds_last_occurrence),
    lh_test_entry_of(str_view_rfind, returns_invalid_when_absent),
    lh_test_entry_of(str_view_rfind, ignore_case),
    lh_test_entry_of(str_view_contains, returns_true_when_substring_found),
    lh_test_entry_of(str_view_contains, returns_false_when_absent),
    lh_test_entry_of(str_view_contains, ignore_case),
    lh_test_entry_of(str_view_find_of, finds_first_char_in_set),
    lh_test_entry_of(str_view_find_of, returns_invalid_when_no_match),
    lh_test_entry_of(str_view_rfind_of, finds_last_char_in_set),
    lh_test_entry_of(str_view_rfind_of, returns_invalid_when_no_match),
    lh_test_entry_of(str_view_find_not_of, finds_first_char_not_in_set),
    lh_test_entry_of(str_view_find_not_of, returns_invalid_when_all_match),
    lh_test_entry_of(str_view_rfind_not_of, finds_last_char_not_in_set),
    lh_test_entry_of(str_view_rfind_not_of, returns_invalid_when_all_match),
    lh_test_entry_of(str_view_compare, returns_null_when_equal),
    lh_test_entry_of(str_view_compare, returns_pointer_to_first_difference),
    lh_test_entry_of(str_view_compare, ignore_case_reports_equal),
    lh_test_entry_of(str_view_rcompare, returns_null_when_suffix_equal),
    lh_test_entry_of(str_view_rcompare, returns_pointer_to_first_suffix_mismatch),
    lh_test_entry_of(str_view_equals, equal_content),
    lh_test_entry_of(str_view_equals, different_content),
    lh_test_entry_of(str_view_equals, different_size),
    lh_test_entry_of(str_view_equals, ignore_case_equal),
    lh_test_entry_of(str_view_equals, ignore_case_different_content),
    lh_test_entry_of(str_view_starts_with, matches_prefix),
    lh_test_entry_of(str_view_starts_with, returns_false_when_no_match),
    lh_test_entry_of(str_view_starts_with, returns_false_when_prefix_longer),
    lh_test_entry_of(str_view_starts_with, ignore_case),
    lh_test_entry_of(str_view_ends_with, matches_suffix),
    lh_test_entry_of(str_view_ends_with, returns_false_when_no_match),
    lh_test_entry_of(str_view_ends_with, returns_false_when_suffix_longer),
    lh_test_entry_of(str_view_ends_with, ignore_case),
    lh_test_entry_of(str_view_find_null_terminator, finds_nul_inside_view),
    lh_test_entry_of(str_view_find_null_terminator, returns_invalid_when_absent),
    lh_test_entry_of(str_view_is_null_terminated, true_when_nul_present),
    lh_test_entry_of(str_view_is_null_terminated, false_when_nul_absent),
    lh_test_entry_of(str_view_char_access, first_and_last),
    lh_test_entry_of(str_view_char_access, from_begin),
    lh_test_entry_of(str_view_char_access, from_end),
    lh_test_entry_of(str_view_char_access, by_signed_offset),
    lh_test_entry_of(str_view_clear, resets_to_empty),
    lh_test_entry_of(str_view_assign, copies_source_into_self),
    lh_test_entry_of(str_view_swap, exchanges_contents),
    lh_test_entry_of(str_view_swap_and_clear, moves_other_into_self_clears_other),
    lh_test_entry_of(str_view_init_death, null_self),
    lh_test_entry_of(str_view_init_death, null_data),
    lh_test_entry_of(str_view_find_char_death, null_self),
    lh_test_entry_of(str_view_find_death, null_self),
    lh_test_entry_of(str_view_find_of_death, null_self),
    lh_test_entry_of(str_view_equals_death, null_self),
    lh_test_entry_of(str_view_make_from_offset, middle_part),
    lh_test_entry_of(str_view_make_tail, from_offset_to_end),
    lh_test_entry_of(str_view_make_tail, at_size_and_on_empty_is_empty),
    lh_test_entry_of(str_view_make, empty_string_is_empty),
    lh_test_entry_of(str_view_make, empty_string_matches_the_literal_spelling),
    lh_test_entry_of(str_view_skip_bom, drops_leading_mark),
    lh_test_entry_of(str_view_skip_bom, leaves_text_without_mark),
    lh_test_entry_of(str_view_skip_bom, only_mark_leaves_empty),
    lh_test_entry_of(str_view_contains_of, true_when_any_char_in_set),
    lh_test_entry_of(str_view_trim, whitespace_only_becomes_empty),
    lh_test_entry_of(str_view_get_whitespace, is_the_trim_set),
    lh_test_entry_of(str_view_trim, strips_vertical_tab_and_form_feed),
    lh_test_entry_of(str_view_find_in, gives_the_index_of_the_first_equal_view),
    lh_test_entry_of(str_view_make_tail_death, offset_past_end),
};

const lh_test_list_t lh_core_str_view_tests = lh_test_list_initializer(entries);
