#include <stdlib.h>
#include <string.h>

#include <lh/core/char/map.h>
#include <lh/core/util/str/case/map.h>
#include <lh/core/util/str/ptr.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
str_raw_find_of_char_returns_first_match_or_null(lh_test_t *test)
{
    const lh_char_t a[] = {1, 2, 3, 2};
    lh_str_cptr p = lh_str_ptr_find_of_char(a, 4, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, &a[1]);

    lh_str_cptr miss = lh_str_ptr_find_of_char(a, 4, 9);
    lh_test_check(test, lh_null_eq(miss));
}

lh_void
str_raw_find_of_char_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_ptr_find_of_char(lh_null, 1, 'x'));
}

lh_void
str_raw_rfind_of_char_returns_last_match_or_null(lh_test_t *test)
{
    const lh_char_t a[] = {1, 2, 3, 2};
    lh_str_cptr p = lh_str_ptr_rfind_of_char(a, 4, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, &a[3]);

    lh_str_cptr miss = lh_str_ptr_rfind_of_char(a, 4, 9);
    lh_test_check(test, lh_null_eq(miss));
}

lh_void
str_raw_find_of_null_terminator_by_size_finds_nul_inside_prefix_or_null(lh_test_t *test)
{
    const lh_char_t with_nul[] = {'a', 'b', lh_char_map_nul, 'c'};
    lh_str_cptr p = lh_str_ptr_find_of_null_terminator_by_size(with_nul, 4);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, &with_nul[2]);

    lh_str_cptr miss_before = lh_str_ptr_find_of_null_terminator_by_size(with_nul, 2);
    lh_test_check(test, lh_null_eq(miss_before));

    const lh_char_t no_nul[] = {1, 2, 3};
    lh_str_cptr miss_absent = lh_str_ptr_find_of_null_terminator_by_size(no_nul, 3);
    lh_test_check(test, lh_null_eq(miss_absent));
}

lh_void
str_raw_find_of_null_terminator_by_size_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_ptr_find_of_null_terminator_by_size(lh_null, 1));
}

lh_void
str_raw_find_of_null_terminator_finds_first_nul(lh_test_t *test)
{
    const lh_char_t s[] = {'x', lh_char_map_nul};
    lh_str_cptr p = lh_str_ptr_find_of_null_terminator(s);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, &s[1]);
}

lh_void
str_raw_find_of_null_terminator_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_ptr_find_of_null_terminator(lh_null));
}

lh_void
str_raw_len_counts_chars_before_nul(lh_test_t *test)
{
    const lh_char_t empty[] = {lh_char_map_nul};
    lh_test_check_eq(test, lh_str_ptr_len(empty), 0U);

    const lh_char_t one[] = {'z', lh_char_map_nul};
    lh_test_check_eq(test, lh_str_ptr_len(one), 1U);

    const lh_char_t abc[] = {'a', 'b', 'c', lh_char_map_nul};
    lh_test_check_eq(test, lh_str_ptr_len(abc), 3U);
}

lh_void
str_raw_len_death_no_null_terminator_when_scan_size_is_zero(lh_test_t *test)
{
    // ::lh_memory_scan bound is `LH_USIZE_T_MAX - lh_ptr_to_uaddr(str)` bytes.
    // If that value is 0, no memory is read, no NUL is found, and ::lh_str_ptr_len terminates with
    // ::lh_runtime_error_code_no_null_terminator.
    const lh_uaddr_t addr = (lh_uaddr_t)LH_USIZE_T_MAX;
    lh_str_ptr p = (lh_str_ptr)addr;
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_death_of_assert(test, (lh_void)lh_str_ptr_len(p));
}

lh_void
str_raw_contains_returns_true_if_substring_exists(lh_test_t *test)
{
    const lh_char_t *hay = "hello world";
    lh_test_check(test, lh_str_ptr_contains(hay, "hello", lh_bool_false));
    lh_test_check(test, lh_str_ptr_contains(hay, "world", lh_bool_false));
    lh_test_check(test, lh_str_ptr_contains(hay, "o w", lh_bool_false));
    lh_test_check(test, !lh_str_ptr_contains(hay, "bye", lh_bool_false));
}

lh_void
str_raw_contains_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t *hay = "Hello World";
    lh_test_check(test, lh_str_ptr_contains(hay, "hello", lh_bool_true));
    lh_test_check(test, lh_str_ptr_contains(hay, "WORLD", lh_bool_true));
    lh_test_check(test, !lh_str_ptr_contains(hay, "bye", lh_bool_true));
}

lh_void
str_raw_contains_by_size_returns_true_if_substring_exists(lh_test_t *test)
{
    const lh_char_t hay[] = {'h', 'e', 'l', 'l', 'o'};
    const lh_char_t nd[] = {'l', 'l'};
    const lh_char_t nd2[] = {'x', 'y'};
    lh_test_check(test, lh_str_ptr_contains_by_size(hay, 5, nd, 2, lh_bool_false));
    lh_test_check(test, !lh_str_ptr_contains_by_size(hay, 5, nd2, 2, lh_bool_false));
}

lh_void
str_raw_contains_by_size_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t hay[] = {'H', 'e', 'l', 'l', 'o'};
    const lh_char_t nd[] = {'h', 'e'};
    lh_test_check(test, lh_str_ptr_contains_by_size(hay, 5, nd, 2, lh_bool_true));
    lh_test_check(test, !lh_str_ptr_contains_by_size(hay, 5, nd, 2, lh_bool_false));
}

lh_void
str_raw_index_of_returns_first_position_or_invalid(lh_test_t *test)
{
    const lh_char_t *hay = "hello world";
    lh_test_check_eq(test, lh_str_ptr_index_of(hay, "hello", lh_bool_false), 0U);
    lh_test_check_eq(test, lh_str_ptr_index_of(hay, "world", lh_bool_false), 6U);
    lh_test_check_eq(test, lh_str_ptr_index_of(hay, "bye", lh_bool_false), LH_STR_PTR_INVALID);
}

lh_void
str_raw_index_of_supports_ignore_case(lh_test_t *test)
{
    const lh_char_t *hay = "Hello World";
    lh_test_check_eq(test, lh_str_ptr_index_of(hay, "world", lh_bool_true), 6U);
}

lh_void
str_raw_index_of_by_size_supports_non_terminated_buffers(lh_test_t *test)
{
    const lh_char_t hay[] = {'a', 'b', 'c', 'd', 'e'};
    const lh_char_t nd[] = {'c', 'd'};
    lh_test_check_eq(test, lh_str_ptr_index_of_by_size(hay, 5, nd, 2, lh_bool_false), 2U);
    lh_test_check_eq(test, lh_str_ptr_index_of_by_size(hay, 5, nd, 0, lh_bool_false), 0U);
}

lh_void
str_raw_equals_returns_true_only_if_strings_are_identical(lh_test_t *test)
{
    const lh_char_t *s = "test";
    lh_test_check(test, lh_str_ptr_equals(s, "test", lh_bool_false));
    lh_test_check(test, !lh_str_ptr_equals(s, "tes", lh_bool_false));
    lh_test_check(test, !lh_str_ptr_equals(s, "tests", lh_bool_false));
    lh_test_check(test, !lh_str_ptr_equals(s, "TEST", lh_bool_false));
}

lh_void
str_raw_equals_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t *s = "test";
    lh_test_check(test, lh_str_ptr_equals(s, "TEST", lh_bool_true));
}

lh_void
str_raw_equals_by_size_returns_true_only_if_size_and_content_match(lh_test_t *test)
{
    const lh_char_t *s = "test";
    lh_test_check(test, lh_str_ptr_equals_by_size(s, 4, "test", 4, lh_bool_false));
    lh_test_check(test, !lh_str_ptr_equals_by_size(s, 4, "tes", 3, lh_bool_false));
    lh_test_check(test, !lh_str_ptr_equals_by_size(s, 4, "tests", 5, lh_bool_false));
    lh_test_check(test, !lh_str_ptr_equals_by_size(s, 4, "TEST", 4, lh_bool_false));
}

lh_void
str_raw_equals_by_size_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t *s = "test";
    lh_test_check(test, lh_str_ptr_equals_by_size(s, 4, "TEST", 4, lh_bool_true));
    lh_test_check(test, !lh_str_ptr_equals_by_size(s, 4, "TES", 3, lh_bool_true));
}

lh_void
str_raw_starts_with_returns_true_if_str_starts_with_src(lh_test_t *test)
{
    const lh_char_t *s = "hello world";
    lh_test_check(test, lh_str_ptr_starts_with(s, "hello", lh_bool_false));
    lh_test_check(test, lh_str_ptr_starts_with(s, "h", lh_bool_false));
    lh_test_check(test, lh_str_ptr_starts_with(s, "", lh_bool_false));
    lh_test_check(test, !lh_str_ptr_starts_with(s, "world", lh_bool_false));
}

lh_void
str_raw_starts_with_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t *s = "Hello world";
    lh_test_check(test, lh_str_ptr_starts_with(s, "hello", lh_bool_true));
}

lh_void
str_raw_starts_with_by_size_matches_prefix(lh_test_t *test)
{
    const lh_char_t hay[] = {'h', 'e', 'l', 'l', 'o'};
    const lh_char_t prefix[] = {'h', 'e'};
    const lh_char_t other[] = {'l', 'o'};
    lh_test_check(test, lh_str_ptr_starts_with_by_size(hay, 5, prefix, 2, lh_bool_false));
    lh_test_check(test, !lh_str_ptr_starts_with_by_size(hay, 5, other, 2, lh_bool_false));
}

lh_void
str_raw_starts_with_by_size_returns_false_when_prefix_longer(lh_test_t *test)
{
    const lh_char_t hay[] = {'h', 'i'};
    const lh_char_t prefix[] = {'h', 'i', 'x'};
    lh_test_check(test, !lh_str_ptr_starts_with_by_size(hay, 2, prefix, 3, lh_bool_false));
}

lh_void
str_raw_starts_with_by_size_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t hay[] = {'H', 'E', 'l', 'l', 'o'};
    const lh_char_t prefix[] = {'h', 'e'};
    lh_test_check(test, lh_str_ptr_starts_with_by_size(hay, 5, prefix, 2, lh_bool_true));
    lh_test_check(test, !lh_str_ptr_starts_with_by_size(hay, 5, prefix, 2, lh_bool_false));
}

lh_void
str_raw_ends_with_returns_true_if_str_ends_with_src(lh_test_t *test)
{
    const lh_char_t *s = "hello world";
    lh_test_check(test, lh_str_ptr_ends_with(s, "world", lh_bool_false));
    lh_test_check(test, lh_str_ptr_ends_with(s, "d", lh_bool_false));
    lh_test_check(test, lh_str_ptr_ends_with(s, "", lh_bool_false));
    lh_test_check(test, !lh_str_ptr_ends_with(s, "hello", lh_bool_false));
}

lh_void
str_raw_ends_with_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t *s = "hello WORLD";
    lh_test_check(test, lh_str_ptr_ends_with(s, "world", lh_bool_true));
}

lh_void
str_raw_ends_with_by_size_matches_suffix(lh_test_t *test)
{
    const lh_char_t hay[] = {'h', 'e', 'l', 'l', 'o'};
    const lh_char_t suffix[] = {'l', 'o'};
    const lh_char_t other[] = {'h', 'e'};
    lh_test_check(test, lh_str_ptr_ends_with_by_size(hay, 5, suffix, 2, lh_bool_false));
    lh_test_check(test, !lh_str_ptr_ends_with_by_size(hay, 5, other, 2, lh_bool_false));
}

lh_void
str_raw_ends_with_by_size_returns_false_when_suffix_longer(lh_test_t *test)
{
    const lh_char_t hay[] = {'h', 'i'};
    const lh_char_t suffix[] = {'x', 'h', 'i'};
    lh_test_check(test, !lh_str_ptr_ends_with_by_size(hay, 2, suffix, 3, lh_bool_false));
}

lh_void
str_raw_ends_with_by_size_ignore_case_ascii(lh_test_t *test)
{
    const lh_char_t hay[] = {'h', 'e', 'l', 'l', 'O'};
    const lh_char_t suffix[] = {'l', 'o'};
    lh_test_check(test, lh_str_ptr_ends_with_by_size(hay, 5, suffix, 2, lh_bool_true));
    lh_test_check(test, !lh_str_ptr_ends_with_by_size(hay, 5, suffix, 2, lh_bool_false));
}

lh_void
str_raw_find_by_ignore_case_finds_needle(lh_test_t *test)
{
    const lh_char_t hay[] = {'x', 'x', 'H', 'e', 'l', 'l', 'o'};
    const lh_char_t nd[] = {'h', 'e', 'l', 'l', 'o'};
    lh_str_cptr p = lh_str_ptr_find_by_ignore_case(hay, 7, nd, 5);
    lh_test_check_eq(test, p, lh_str_ptr_find(hay, 7, nd, 5, lh_bool_true));
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, hay + 2);
}

lh_void
str_raw_compare_by_ignore_case_first_mismatch_after_fold(lh_test_t *test)
{
    const lh_char_t lhs[] = {'A', 'x', 'c'};
    const lh_char_t rhs[] = {'a', 'Y', 'c'};
    lh_str_cptr p = lh_str_ptr_compare_by_ignore_case(lhs, 3, rhs, 3);
    lh_test_check_eq(test, p, lh_str_ptr_compare(lhs, 3, rhs, 3, lh_bool_true));
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, lhs + 1);
}

lh_void
str_raw_trim_custom_trims_left_right_and_all_whitespace(lh_test_t *test)
{
    lh_char_t s1[] = " \t\nabc \t";
    lh_char_t s2[] = " \t\nabc \t";
    lh_char_t s3[] = " \t\n ";
    const lh_char_t ws[] = " \t\n";
    const lh_usize_t ws_size = lh_str_ptr_len(ws);

    lh_test_check_text_eq(test, lh_str_ptr_ltrim_custom(s1, lh_str_ptr_len(s1), ws, ws_size),
                          "abc \t");
    lh_test_check_text_eq(test, lh_str_ptr_rtrim_custom(s2, lh_str_ptr_len(s2), ws, ws_size),
                          " \t\nabc");
    lh_test_check_text_eq(test, lh_str_ptr_trim_custom(s3, lh_str_ptr_len(s3), ws, ws_size), "");
}

lh_void
str_raw_trim_set_and_auto_infer_sizes_correctly(lh_test_t *test)
{
    lh_char_t s1[] = "\n\t abc\t ";
    lh_char_t s2[] = "\n\t abc\t ";
    lh_char_t s3[] = "\n\t abc\t ";
    const lh_char_t ws[] = " \t\n";
    const lh_usize_t ws_size = lh_str_ptr_len(ws);

    lh_test_check_text_eq(test, lh_str_ptr_ltrim_set(s1, ws, ws_size), "abc\t ");
    lh_test_check_text_eq(test, lh_str_ptr_rtrim_set(s2, ws, ws_size), "\n\t abc");
    lh_test_check_text_eq(test, lh_str_ptr_trim_auto(s3, ws), "abc");
}

lh_void
str_raw_trim_entrypoints_produce_same_result(lh_test_t *test)
{
    lh_char_t a[] = "  abc  ";
    lh_char_t b[] = "  abc  ";
    lh_char_t c[] = "  abc  ";
    lh_char_t d[] = "  abc  ";
    lh_char_t e[] = "  abc  ";
    lh_char_t f[] = "  abc  ";
    const lh_char_t ws[] = " ";
    const lh_usize_t ws_size = lh_str_ptr_len(ws);

    lh_test_check_text_eq(test, lh_str_ptr_ltrim_custom(a, lh_str_ptr_len(a), ws, ws_size),
                          "abc  ");
    lh_test_check_text_eq(test, lh_str_ptr_rtrim_custom(b, lh_str_ptr_len(b), ws, ws_size),
                          "  abc");
    lh_test_check_text_eq(test, lh_str_ptr_trim_custom(c, lh_str_ptr_len(c), ws, ws_size), "abc");
    lh_test_check_text_eq(test, lh_str_ptr_trim_set(d, ws, ws_size), "abc");
    lh_test_check_text_eq(test, lh_str_ptr_trim_auto(e, ws), "abc");
    lh_test_check_text_eq(test, lh_str_ptr_trim_set(f, ws, ws_size), "abc");
}

lh_void
str_raw_trim_default_uses_builtin_whitespace_set(lh_test_t *test)
{
    lh_char_t s1[] = " \r\n\tabc \v";
    lh_char_t s2[] = " \r\n\tabc \v";
    lh_char_t s3[] = " \r\n\tabc \v";

    lh_test_check_text_eq(test, lh_str_ptr_ltrim(s1), "abc \v");
    lh_test_check_text_eq(test, lh_str_ptr_rtrim(s2), " \r\n\tabc");
    lh_test_check_text_eq(test, lh_str_ptr_trim(s3), "abc");
}

lh_void
str_raw_trim_death_null_arguments(lh_test_t *test)
{
    lh_char_t s[] = "abc";
    const lh_char_t ws[] = " ";

    lh_test_check_death_of_assert(test, lh_str_ptr_ltrim_custom(lh_null, lh_str_ptr_len(s), ws, 1));
    lh_test_check_death_of_assert(test, lh_str_ptr_rtrim_custom(lh_null, lh_str_ptr_len(s), ws, 1));
    lh_test_check_death_of_assert(test, lh_str_ptr_trim_custom(lh_null, lh_str_ptr_len(s), ws, 1));

    lh_test_check_death_of_assert(test, lh_str_ptr_ltrim_custom(s, lh_str_ptr_len(s), lh_null, 1));
}

lh_void
str_raw_trim_auto_ltrim_and_rtrim_variants(lh_test_t *test)
{
    lh_char_t s1[] = "  abc  ";
    lh_char_t s2[] = "  abc  ";
    const lh_char_t ws[] = " ";

    lh_test_check_text_eq(test, lh_str_ptr_ltrim_auto(s1, ws), "abc  ");
    lh_test_check_text_eq(test, lh_str_ptr_rtrim_auto(s2, ws), "  abc");
}

/* -- find_of_chars / rfind_of_chars ---------------------------------------- */

lh_void
str_raw_find_of_chars_returns_first_char_from_set_or_null(lh_test_t *test)
{
    const lh_char_t str[] = {'x', 'b', 'a', 'y'};
    const lh_char_t set[] = {'a', 'b'};

    lh_str_cptr p = lh_str_ptr_find_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, str + 1);

    const lh_char_t no_match[] = {'x', 'y', 'z'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_find_of_chars(no_match, 3, set, 2)));
}

lh_void
str_raw_rfind_of_chars_returns_last_char_from_set_or_null(lh_test_t *test)
{
    const lh_char_t str[] = {'a', 'x', 'b', 'y'};
    const lh_char_t set[] = {'a', 'b'};

    lh_str_cptr p = lh_str_ptr_rfind_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, str + 2);

    const lh_char_t no_match[] = {'x', 'y', 'z'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_rfind_of_chars(no_match, 3, set, 2)));
}

/* -- find_not_of_chars / rfind_not_of_chars -------------------------------- */

lh_void
str_raw_find_not_of_chars_returns_first_char_outside_set_or_null(lh_test_t *test)
{
    const lh_char_t str[] = {'a', 'a', 'b', 'x'};
    const lh_char_t set[] = {'a', 'b'};

    lh_str_cptr p = lh_str_ptr_find_not_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, str + 3);

    const lh_char_t all_in[] = {'a', 'b', 'a'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_find_not_of_chars(all_in, 3, set, 2)));
}

lh_void
str_raw_rfind_not_of_chars_returns_last_char_outside_set_or_null(lh_test_t *test)
{
    const lh_char_t str[] = {'x', 'a', 'b', 'b'};
    const lh_char_t set[] = {'a', 'b'};

    lh_str_cptr p = lh_str_ptr_rfind_not_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, str + 0);

    const lh_char_t all_in[] = {'a', 'b', 'a'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_rfind_not_of_chars(all_in, 3, set, 2)));
}

/* -- contains_char --------------------------------------------------------- */

lh_void
str_raw_contains_char_finds_char_in_set_or_not(lh_test_t *test)
{
    const lh_char_t set[] = {'a', 'b', 'c'};
    lh_test_check(test, lh_str_ptr_contains_char(set, 3, 'b'));
    lh_test_check(test, !lh_str_ptr_contains_char(set, 3, 'z'));
    lh_test_check(test, !lh_str_ptr_contains_char(set, 0, 'a'));
}

/* -- find / rfind ---------------------------------------------------------- */

lh_void
str_raw_find_dispatches_exact_and_ignore_case(lh_test_t *test)
{
    const lh_char_t hay[] = {'a', 'B', 'c', 'd'};
    const lh_char_t nd[] = {'b', 'c'};

    lh_test_check(test, lh_null_eq(lh_str_ptr_find(hay, 4, nd, 2, lh_bool_false)));
    lh_str_cptr p = lh_str_ptr_find(hay, 4, nd, 2, lh_bool_true);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, hay + 1);
}

lh_void
str_raw_rfind_returns_last_occurrence(lh_test_t *test)
{
    const lh_char_t hay[] = {'a', 'b', 'x', 'a', 'b'};
    const lh_char_t nd[] = {'a', 'b'};

    lh_str_cptr p = lh_str_ptr_rfind(hay, 5, nd, 2, lh_bool_false);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, hay + 3);
}

lh_void
str_raw_rfind_dispatches_ignore_case(lh_test_t *test)
{
    const lh_char_t hay[] = {'A', 'B', 'x', 'A', 'B'};
    const lh_char_t nd[] = {'a', 'b'};

    lh_test_check(test, lh_null_eq(lh_str_ptr_rfind(hay, 5, nd, 2, lh_bool_false)));

    lh_str_cptr icase = lh_str_ptr_rfind(hay, 5, nd, 2, lh_bool_true);
    lh_test_require(test, lh_null_ne(icase));
    lh_test_check_eq(test, icase, hay + 3);
}

/* -- compare / rcompare ---------------------------------------------------- */

lh_void
str_raw_compare_returns_null_when_prefix_matches(lh_test_t *test)
{
    const lh_char_t a[] = {'a', 'b', 'c'};
    const lh_char_t b[] = {'a', 'b', 'c'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_compare(a, 3, b, 3, lh_bool_false)));
}

lh_void
str_raw_compare_returns_pointer_to_first_mismatch(lh_test_t *test)
{
    const lh_char_t a[] = {'a', 'x', 'c'};
    const lh_char_t b[] = {'a', 'y', 'c'};
    lh_str_cptr p = lh_str_ptr_compare(a, 3, b, 3, lh_bool_false);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, a + 1);
}

lh_void
str_raw_compare_ignore_case_reports_equal(lh_test_t *test)
{
    const lh_char_t a[] = {'A', 'B', 'C'};
    const lh_char_t b[] = {'a', 'b', 'c'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_compare(a, 3, b, 3, lh_bool_true)));
}

lh_void
str_raw_rcompare_returns_null_when_suffix_matches(lh_test_t *test)
{
    const lh_char_t a[] = {'a', 'b', 'c'};
    const lh_char_t b[] = {'a', 'b', 'c'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(a, 3, b, 3, lh_bool_false)));
}

lh_void
str_raw_rcompare_returns_pointer_to_suffix_mismatch(lh_test_t *test)
{
    const lh_char_t a[] = {'a', 'x', 'c'};
    const lh_char_t b[] = {'a', 'y', 'c'};
    lh_str_cptr p = lh_str_ptr_rcompare(a, 3, b, 3, lh_bool_false);
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, a + 1);
}

lh_void
str_raw_rcompare_ignore_case_reports_equal(lh_test_t *test)
{
    const lh_char_t a[] = {'A', 'B', 'C'};
    const lh_char_t b[] = {'a', 'b', 'c'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(a, 3, b, 3, lh_bool_true)));
}

/* -- rcompare_by_ignore_case ----------------------------------------------- */

lh_void
str_raw_rcompare_by_ignore_case_first_suffix_mismatch_after_fold(lh_test_t *test)
{
    const lh_char_t lhs[] = {'A', 'x', 'C'};
    const lh_char_t rhs[] = {'a', 'Y', 'c'};
    lh_str_cptr p = lh_str_ptr_rcompare_by_ignore_case(lhs, 3, rhs, 3);
    lh_test_check_eq(test, p, lh_str_ptr_rcompare(lhs, 3, rhs, 3, lh_bool_true));
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, lhs + 1);
}

lh_void
str_raw_rcompare_by_ignore_case_returns_null_when_suffix_folds_equal(lh_test_t *test)
{
    const lh_char_t lhs[] = {'A', 'B', 'C'};
    const lh_char_t rhs[] = {'a', 'b', 'c'};
    lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare_by_ignore_case(lhs, 3, rhs, 3)));
}

/* -- empty operands ------------------------------------------------------- */

/* A buffer is asserted only for the characters it is asked for: a side of size 0 is
 * never read, so an empty string view (a null data pointer) is a valid operand. */
lh_void
str_raw_compare_zero_size_is_equal_whatever_the_pointers(lh_test_t *test)
{
    const lh_char_t a[] = {'a'};
    const lh_char_t b[] = {'b'};

    const lh_bool_t ignore_cases[] = {lh_bool_false, lh_bool_true};

    for (lh_usize_t i_ignore_case = 0;
         i_ignore_case < sizeof(ignore_cases) / sizeof(ignore_cases[0]); ++i_ignore_case)
    {
        const lh_bool_t ignore_case = ignore_cases[i_ignore_case];

        lh_test_check(test, lh_null_eq(lh_str_ptr_compare(a, 0, b, 0, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_compare(lh_null, 0, b, 0, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_compare(a, 0, lh_null, 0, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_compare(lh_null, 0, lh_null, 0, ignore_case)));
        /* One empty side against a non-empty one compares no characters. */
        lh_test_check(test, lh_null_eq(lh_str_ptr_compare(a, 0, b, 1, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_compare(a, 1, b, 0, ignore_case)));
    }
}

lh_void
str_raw_rcompare_zero_size_is_equal_whatever_the_pointers(lh_test_t *test)
{
    const lh_char_t a[] = {'a'};
    const lh_char_t b[] = {'b'};

    const lh_bool_t ignore_cases[] = {lh_bool_false, lh_bool_true};

    for (lh_usize_t i_ignore_case = 0;
         i_ignore_case < sizeof(ignore_cases) / sizeof(ignore_cases[0]); ++i_ignore_case)
    {
        const lh_bool_t ignore_case = ignore_cases[i_ignore_case];

        lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(a, 0, b, 0, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(lh_null, 0, b, 0, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(a, 0, lh_null, 0, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(lh_null, 0, lh_null, 0, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(a, 0, b, 1, ignore_case)));
        lh_test_check(test, lh_null_eq(lh_str_ptr_rcompare(a, 1, b, 0, ignore_case)));
    }
}

lh_void
str_raw_equals_by_size_two_empty_views_are_equal(lh_test_t *test)
{
    const lh_bool_t ignore_cases[] = {lh_bool_false, lh_bool_true};

    for (lh_usize_t i_ignore_case = 0;
         i_ignore_case < sizeof(ignore_cases) / sizeof(ignore_cases[0]); ++i_ignore_case)
    {
        const lh_bool_t ignore_case = ignore_cases[i_ignore_case];

        lh_test_check(test, lh_str_ptr_equals_by_size(lh_null, 0, lh_null, 0, ignore_case));
    }
}

/* -- rfind_by_ignore_case -------------------------------------------------- */

lh_void
str_raw_rfind_by_ignore_case_finds_last_needle(lh_test_t *test)
{
    const lh_char_t hay[] = {'H', 'i', 'x', 'h', 'I'};
    const lh_char_t nd[] = {'h', 'i'};
    lh_str_cptr p = lh_str_ptr_rfind_by_ignore_case(hay, 5, nd, 2);
    lh_test_check_eq(test, p, lh_str_ptr_rfind(hay, 5, nd, 2, lh_bool_true));
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_eq(test, p, hay + 3);
}

/* -- copy / move ----------------------------------------------------------- */

lh_void
str_raw_copy_copies_min_of_both_sizes(lh_test_t *test)
{
    const lh_char_t src[] = {'a', 'b', 'c', 'd'};
    lh_char_t dst[4] = {0};

    lh_str_ptr end = lh_str_ptr_copy(dst, 4, src, 4);
    lh_test_check_eq(test, end, dst + 4);
    lh_test_check_eq(test, dst[0], 'a');
    lh_test_check_eq(test, dst[3], 'd');
}

lh_void
str_raw_copy_respects_dst_size_limit(lh_test_t *test)
{
    const lh_char_t src[] = {'a', 'b', 'c', 'd'};
    lh_char_t dst[2] = {0};

    lh_str_ptr end = lh_str_ptr_copy(dst, 2, src, 4);
    lh_test_check_eq(test, end, dst + 2);
    lh_test_check_eq(test, dst[0], 'a');
    lh_test_check_eq(test, dst[1], 'b');
}

lh_void
str_ptr_copy_cstr_copies_and_terminates(lh_test_t *test)
{
    const lh_char_t src[] = {'a', 'b', 'c'};
    lh_char_t dst[8];

    lh_test_check_eq(test, lh_str_ptr_copy_cstr(dst, sizeof(dst), src, 3), 3U);
    lh_test_check_text_eq(test, dst, "abc");
}

lh_void
str_ptr_copy_cstr_cuts_to_keep_room_for_the_terminator(lh_test_t *test)
{
    const lh_char_t src[] = {'a', 'b', 'c', 'd'};
    lh_char_t dst[3];

    lh_test_check_eq(test, lh_str_ptr_copy_cstr(dst, sizeof(dst), src, 4), 2U);
    lh_test_check_text_eq(test, dst, "ab");
    lh_test_check_eq(test, lh_str_ptr_copy_cstr(dst, 1, src, 4), 0U);
    lh_test_check_text_eq(test, dst, "");
}

lh_void
str_ptr_copy_cstr_empty_source_is_an_empty_string(lh_test_t *test)
{
    lh_char_t dst[4] = {'x', 'x', 'x', 'x'};

    lh_test_check_eq(test, lh_str_ptr_copy_cstr(dst, sizeof(dst), "", 0), 0U);
    lh_test_check_text_eq(test, dst, "");
}

lh_void
str_raw_move_handles_overlapping_buffers(lh_test_t *test)
{
    lh_char_t buf[] = {'a', 'b', 'c', 'd', 'e'};
    lh_str_ptr end = lh_str_ptr_move(buf + 1, 3, buf, 3);
    lh_test_check_eq(test, end, buf + 4);
    lh_test_check_eq(test, buf[1], 'a');
    lh_test_check_eq(test, buf[2], 'b');
    lh_test_check_eq(test, buf[3], 'c');
}

/* -- set / set_pattern ----------------------------------------------------- */

lh_void
str_raw_set_fills_buffer_with_char(lh_test_t *test)
{
    lh_char_t buf[4] = {0};
    lh_str_ptr end = lh_str_ptr_set(buf, 4, 'z');
    lh_test_check_eq(test, end, buf + 4);
    lh_test_check_eq(test, buf[0], 'z');
    lh_test_check_eq(test, buf[3], 'z');
}

lh_void
str_raw_set_pattern_repeats_pattern(lh_test_t *test)
{
    lh_char_t buf[6] = {0};
    const lh_char_t pat[] = {'a', 'b'};
    lh_str_ptr end = lh_str_ptr_set_pattern(buf, 6, pat, 2);
    lh_test_check_eq(test, end, buf + 6);
    lh_test_check_eq(test, buf[0], 'a');
    lh_test_check_eq(test, buf[1], 'b');
    lh_test_check_eq(test, buf[2], 'a');
    lh_test_check_eq(test, buf[3], 'b');
    lh_test_check_eq(test, buf[4], 'a');
    lh_test_check_eq(test, buf[5], 'b');
}

/* -- to_lower / to_upper --------------------------------------------------- */

lh_void
str_raw_to_lower_lowercases_ascii_letters(lh_test_t *test)
{
    lh_char_t s[] = {'A', 'B', 'C', '1'};
    lh_str_ptr end = lh_str_ptr_to_lower(s, 4);
    lh_test_check_eq(test, end, s + 4);
    lh_test_check_eq(test, s[0], 'a');
    lh_test_check_eq(test, s[1], 'b');
    lh_test_check_eq(test, s[2], 'c');
    lh_test_check_eq(test, s[3], '1');
}

lh_void
str_raw_to_upper_uppercases_ascii_letters(lh_test_t *test)
{
    lh_char_t s[] = {'a', 'b', 'c', '1'};
    lh_str_ptr end = lh_str_ptr_to_upper(s, 4);
    lh_test_check_eq(test, end, s + 4);
    lh_test_check_eq(test, s[0], 'A');
    lh_test_check_eq(test, s[1], 'B');
    lh_test_check_eq(test, s[2], 'C');
    lh_test_check_eq(test, s[3], '1');
}

lh_void
str_raw_copy_except_drops_excepted_characters(lh_test_t *test)
{
    const lh_char_t src[] = {'a', '/', 'b', '-', 'c'};
    const lh_char_t except[] = {'/', '-', '\\'};
    lh_char_t dst[8];
    lh_str_ptr end = lh_str_ptr_copy_except(dst, sizeof(dst), src, 5, except, 3, lh_null);
    lh_test_check_eq(test, end, dst + 3);
    lh_test_check_eq(test, dst[0], 'a');
    lh_test_check_eq(test, dst[1], 'b');
    lh_test_check_eq(test, dst[2], 'c');
}

lh_void
str_raw_copy_except_replaces_excepted_characters(lh_test_t *test)
{
    const lh_char_t src[] = {'a', '/', 'b'};
    const lh_char_t except[] = {'/'};
    const lh_char_t replace = '_';
    lh_char_t dst[8];
    lh_str_ptr end = lh_str_ptr_copy_except(dst, sizeof(dst), src, 3, except, 1, &replace);
    lh_test_check_eq(test, end, dst + 3);
    lh_test_check_eq(test, dst[0], 'a');
    lh_test_check_eq(test, dst[1], '_');
    lh_test_check_eq(test, dst[2], 'b');
}

lh_void
str_raw_clear_writes_nul_at_index_zero(lh_test_t *test)
{
    lh_char_t s[] = "abc";
    lh_test_check_eq(test, lh_str_ptr_clear(s), s);
    lh_test_check_eq(test, s[0], lh_char_map_nul);
    lh_test_check_eq(test, lh_str_ptr_len(s), 0U);
}

lh_void
str_raw_erase_writes_nul_at_index(lh_test_t *test)
{
    lh_char_t s[] = "abc";
    lh_test_check_eq(test, lh_str_ptr_erase(s, 1), s);
    lh_test_check_eq(test, s[0], 'a');
    lh_test_check_eq(test, s[1], lh_char_map_nul);
    lh_test_check_eq(test, lh_str_ptr_len(s), 1U);
}

/* Equality of two NUL-terminated strings must not read past either terminator:
   under AddressSanitizer exact heap blocks catch any word-sized read beyond it. */
lh_void
str_raw_equals_reads_nothing_past_the_terminator(lh_test_t *test)
{
    for (size_t size = 1; size < 40; ++size)
    {
        char *a = (char *)(malloc(size));
        char *b = (char *)(malloc(size));
        lh_test_require_ne(test, a, lh_null);
        lh_test_require_ne(test, b, lh_null);
        memset(a, 'q', size - 1);
        memset(b, 'q', size - 1);
        a[size - 1] = 0;
        b[size - 1] = 0;
        lh_test_at(test, size);
        lh_test_check(test, lh_str_ptr_equals(a, b, lh_bool_false));
        if (size > 1)
        {
            b[size - 2] = 'r';
            lh_test_at(test, size);
            lh_test_check(test, !lh_str_ptr_equals(a, b, lh_bool_false));
        }
        free(a);
        free(b);
    }
}

lh_void
str_raw_clear_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_ptr_clear(lh_null));
}

lh_void
str_raw_erase_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_ptr_erase(lh_null, 0));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_raw_find_of_char, returns_first_match_or_null),
    lh_test_entry_of(str_raw_find_of_char_death, null_str),
    lh_test_entry_of(str_raw_rfind_of_char, returns_last_match_or_null),
    lh_test_entry_of(str_raw_find_of_null_terminator_by_size, finds_nul_inside_prefix_or_null),
    lh_test_entry_of(str_raw_find_of_null_terminator_by_size_death, null_str),
    lh_test_entry_of(str_raw_find_of_null_terminator, finds_first_nul),
    lh_test_entry_of(str_raw_find_of_null_terminator_death, null_str),
    lh_test_entry_of(str_raw_len, counts_chars_before_nul),
    lh_test_entry_of(str_raw_len_death, no_null_terminator_when_scan_size_is_zero),
    lh_test_entry_of(str_raw_contains, returns_true_if_substring_exists),
    lh_test_entry_of(str_raw_contains, ignore_case_ascii),
    lh_test_entry_of(str_raw_contains_by_size, returns_true_if_substring_exists),
    lh_test_entry_of(str_raw_contains_by_size, ignore_case_ascii),
    lh_test_entry_of(str_raw_index_of, returns_first_position_or_invalid),
    lh_test_entry_of(str_raw_index_of, supports_ignore_case),
    lh_test_entry_of(str_raw_index_of_by_size, supports_non_terminated_buffers),
    lh_test_entry_of(str_raw_equals, returns_true_only_if_strings_are_identical),
    lh_test_entry_of(str_raw_equals, ignore_case_ascii),
    lh_test_entry_of(str_raw_equals_by_size, returns_true_only_if_size_and_content_match),
    lh_test_entry_of(str_raw_equals_by_size, ignore_case_ascii),
    lh_test_entry_of(str_raw_starts_with, returns_true_if_str_starts_with_src),
    lh_test_entry_of(str_raw_starts_with, ignore_case_ascii),
    lh_test_entry_of(str_raw_starts_with_by_size, matches_prefix),
    lh_test_entry_of(str_raw_starts_with_by_size, returns_false_when_prefix_longer),
    lh_test_entry_of(str_raw_starts_with_by_size, ignore_case_ascii),
    lh_test_entry_of(str_raw_ends_with, returns_true_if_str_ends_with_src),
    lh_test_entry_of(str_raw_ends_with, ignore_case_ascii),
    lh_test_entry_of(str_raw_ends_with_by_size, matches_suffix),
    lh_test_entry_of(str_raw_ends_with_by_size, returns_false_when_suffix_longer),
    lh_test_entry_of(str_raw_ends_with_by_size, ignore_case_ascii),
    lh_test_entry_of(str_raw_find_by_ignore_case, finds_needle),
    lh_test_entry_of(str_raw_compare_by_ignore_case, first_mismatch_after_fold),
    lh_test_entry_of(str_raw_trim_custom, trims_left_right_and_all_whitespace),
    lh_test_entry_of(str_raw_trim_set_and_auto, infer_sizes_correctly),
    lh_test_entry_of(str_raw_trim, entrypoints_produce_same_result),
    lh_test_entry_of(str_raw_trim_default, uses_builtin_whitespace_set),
    lh_test_entry_of(str_raw_trim_death, null_arguments),
    lh_test_entry_of(str_raw_trim_auto, ltrim_and_rtrim_variants),
    lh_test_entry_of(str_raw_find_of_chars, returns_first_char_from_set_or_null),
    lh_test_entry_of(str_raw_rfind_of_chars, returns_last_char_from_set_or_null),
    lh_test_entry_of(str_raw_find_not_of_chars, returns_first_char_outside_set_or_null),
    lh_test_entry_of(str_raw_rfind_not_of_chars, returns_last_char_outside_set_or_null),
    lh_test_entry_of(str_raw_contains_char, finds_char_in_set_or_not),
    lh_test_entry_of(str_raw_find, dispatches_exact_and_ignore_case),
    lh_test_entry_of(str_raw_rfind, returns_last_occurrence),
    lh_test_entry_of(str_raw_rfind, dispatches_ignore_case),
    lh_test_entry_of(str_raw_compare, returns_null_when_prefix_matches),
    lh_test_entry_of(str_raw_compare, returns_pointer_to_first_mismatch),
    lh_test_entry_of(str_raw_compare, ignore_case_reports_equal),
    lh_test_entry_of(str_raw_rcompare, returns_null_when_suffix_matches),
    lh_test_entry_of(str_raw_rcompare, returns_pointer_to_suffix_mismatch),
    lh_test_entry_of(str_raw_rcompare, ignore_case_reports_equal),
    lh_test_entry_of(str_raw_rcompare_by_ignore_case, first_suffix_mismatch_after_fold),
    lh_test_entry_of(str_raw_rcompare_by_ignore_case, returns_null_when_suffix_folds_equal),
    lh_test_entry_of(str_raw_compare, zero_size_is_equal_whatever_the_pointers),
    lh_test_entry_of(str_raw_rcompare, zero_size_is_equal_whatever_the_pointers),
    lh_test_entry_of(str_raw_equals_by_size, two_empty_views_are_equal),
    lh_test_entry_of(str_raw_rfind_by_ignore_case, finds_last_needle),
    lh_test_entry_of(str_raw_copy, copies_min_of_both_sizes),
    lh_test_entry_of(str_raw_copy, respects_dst_size_limit),
    lh_test_entry_of(str_ptr_copy_cstr, copies_and_terminates),
    lh_test_entry_of(str_ptr_copy_cstr, cuts_to_keep_room_for_the_terminator),
    lh_test_entry_of(str_ptr_copy_cstr, empty_source_is_an_empty_string),
    lh_test_entry_of(str_raw_move, handles_overlapping_buffers),
    lh_test_entry_of(str_raw_set, fills_buffer_with_char),
    lh_test_entry_of(str_raw_set_pattern, repeats_pattern),
    lh_test_entry_of(str_raw_to_lower, lowercases_ascii_letters),
    lh_test_entry_of(str_raw_to_upper, uppercases_ascii_letters),
    lh_test_entry_of(str_raw_copy_except, drops_excepted_characters),
    lh_test_entry_of(str_raw_copy_except, replaces_excepted_characters),
    lh_test_entry_of(str_raw_clear, writes_nul_at_index_zero),
    lh_test_entry_of(str_raw_erase, writes_nul_at_index),
    lh_test_entry_of(str_raw_equals, reads_nothing_past_the_terminator),
    lh_test_entry_of(str_raw_clear_death, null_str),
    lh_test_entry_of(str_raw_erase_death, null_str),
};

const lh_test_list_t lh_core_util_str_ptr_tests = lh_test_list_initializer(entries);
