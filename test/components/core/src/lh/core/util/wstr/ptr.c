#include <wchar.h>
#include <lh/core/char/map.h>
#include <lh/core/util/wchar.h>
#include <lh/core/util/wchar/case/fold.h>
#include <lh/core/util/wstr/ptr.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
expect_wchar_grid_aligned(lh_test_t *test, lh_wstr_cptr base, lh_wstr_cptr p)
{
    lh_test_require(test, lh_null_ne(base));
    lh_test_require(test, lh_null_ne(p));
    const lh_ssize_t byte_diff = (const char *)p - (const char *)base;
    /* Returned pointer must fall on a wchar_t boundary relative to base. */
    lh_test_check_eq(test, byte_diff % (ptrdiff_t)LH_WCHAR_T_SIZE, 0);
}

lh_void
wstr_raw_find_char_returns_aligned_pointer_to_matching_code_unit(lh_test_t *test)
{
    const lh_wchar_t units[] = {1, 2, 3, 2};
    lh_wstr_cptr p = lh_wstr_ptr_find_char(units, 4, (lh_wchar_t)2);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, units, p);
    lh_test_check_eq(test, p, units + 1);
    lh_test_check_eq(test, *p, (lh_wchar_t)2);

    lh_wstr_cptr miss = lh_wstr_ptr_find_char(units, 4, (lh_wchar_t)99);
    lh_test_check(test, lh_null_eq(miss));
}

lh_void
wstr_raw_find_char_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_wstr_ptr_find_char(lh_null, 1, L'x'));
}

lh_void
wstr_raw_rfind_char_returns_last_match_or_null(lh_test_t *test)
{
    const lh_wchar_t units[] = {1, 2, 3, 2};
    lh_wstr_cptr p = lh_wstr_ptr_rfind_char(units, 4, (lh_wchar_t)2);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, units, p);
    lh_test_check_eq(test, p, units + 3);

    lh_wstr_cptr miss = lh_wstr_ptr_rfind_char(units, 4, (lh_wchar_t)99);
    lh_test_check(test, lh_null_eq(miss));
}

lh_void
wstr_raw_find_of_null_terminator_by_size_finds_wide_nul_or_null(lh_test_t *test)
{
    const lh_wchar_t with_nul[] = {L'a', L'b', lh_wstr_ptr_cat_va(lh_char_map_nul), L'c'};
    lh_wstr_cptr p = lh_wstr_ptr_find_of_null_terminator_by_size(with_nul, 4);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, with_nul, p);
    lh_test_check_eq(test, p, with_nul + 2);
    lh_test_check_eq(test, *p, lh_wstr_ptr_cat_va(lh_char_map_nul));

    lh_wstr_cptr miss_before = lh_wstr_ptr_find_of_null_terminator_by_size(with_nul, 2);
    lh_test_check(test, lh_null_eq(miss_before));

    const lh_wchar_t no_nul[] = {1, 2, 3};
    lh_wstr_cptr miss_absent = lh_wstr_ptr_find_of_null_terminator_by_size(no_nul, 3);
    lh_test_check(test, lh_null_eq(miss_absent));
}

lh_void
wstr_raw_find_of_null_terminator_by_size_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_wstr_ptr_find_of_null_terminator_by_size(lh_null, 1));
}

lh_void
wstr_raw_find_of_null_terminator_finds_first_wide_nul(lh_test_t *test)
{
    const lh_wchar_t s[] = {L'x', lh_wstr_ptr_cat_va(lh_char_map_nul)};
    lh_wstr_cptr p = lh_wstr_ptr_find_of_null_terminator(s);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, s, p);
    lh_test_check_eq(test, p, s + 1);
    lh_test_check_eq(test, *p, lh_wstr_ptr_cat_va(lh_char_map_nul));
}

lh_void
wstr_raw_find_of_null_terminator_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_wstr_ptr_find_of_null_terminator(lh_null));
}

lh_void
wstr_raw_len_counts_wide_chars_before_nul(lh_test_t *test)
{
    const lh_wchar_t empty[] = {lh_wstr_ptr_cat_va(lh_char_map_nul)};
    lh_test_check_eq(test, lh_wstr_ptr_len(empty), 0U);

    const lh_wchar_t one[] = {L'z', lh_wstr_ptr_cat_va(lh_char_map_nul)};
    lh_test_check_eq(test, lh_wstr_ptr_len(one), 1U);

    const lh_wchar_t abc[] = {L'a', L'b', L'c', lh_wstr_ptr_cat_va(lh_char_map_nul)};
    lh_test_check_eq(test, lh_wstr_ptr_len(abc), 3U);
}

lh_void
wstr_raw_len_death_no_null_terminator_when_scan_size_is_zero(lh_test_t *test)
{
    const lh_uaddr_t addr = (lh_uaddr_t)LH_USIZE_T_MAX;
    lh_wstr_ptr p = (lh_wstr_ptr)addr;
    lh_test_require(test, lh_null_ne(p));
    lh_test_check_death_of_assert(test, (lh_void)lh_wstr_ptr_len(p));
}

lh_void
wstr_raw_copy_copies_code_units(lh_test_t *test)
{
    lh_wchar_t dst[8] = {0};
    const lh_wchar_t src[] = {L'h', L'i', lh_wstr_ptr_cat_va(lh_char_map_nul)};
    lh_wstr_ptr end = lh_wstr_ptr_copy(dst, 8, src, 3);
    lh_test_require(test, lh_null_ne(end));
    expect_wchar_grid_aligned(test, dst, end - 1);
    lh_test_check_eq(test, dst[0], L'h');
    lh_test_check_eq(test, dst[1], L'i');
    lh_test_check_eq(test, dst[2], lh_wstr_ptr_cat_va(lh_char_map_nul));
}

lh_void
wstr_raw_set_fills_with_code_unit(lh_test_t *test)
{
    lh_wchar_t buf[4] = {L'a', L'b', L'c', L'd'};
    lh_wstr_ptr end = lh_wstr_ptr_set(buf, 4, L'z');
    lh_test_require(test, lh_null_ne(end));
    expect_wchar_grid_aligned(test, buf, end - 1);
    for (lh_usize_t i = 0; i < 4; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, buf[i], L'z');
    }
}

lh_void
wstr_raw_set_pattern_repeats_pattern_into_destination(lh_test_t *test)
{
    lh_wchar_t buf[5] = {0};
    const lh_wchar_t pat[] = {L'a', L'b'};
    lh_wstr_ptr end = lh_wstr_ptr_set_pattern(buf, 5, pat, 2);
    lh_test_require(test, lh_null_ne(end));
    expect_wchar_grid_aligned(test, buf, end - 1);
    lh_test_check_eq(test, buf[0], L'a');
    lh_test_check_eq(test, buf[1], L'b');
    lh_test_check_eq(test, buf[2], L'a');
    lh_test_check_eq(test, buf[3], L'b');
    lh_test_check_eq(test, buf[4], L'a');
}

lh_void
wstr_raw_contains_returns_true_if_substring_exists(lh_test_t *test)
{
    const lh_wchar_t *hay = L"hello world";
    lh_test_check(test, lh_wstr_ptr_contains(hay, L"hello", lh_bool_false));
    lh_test_check(test, lh_wstr_ptr_contains(hay, L"world", lh_bool_false));
    lh_test_check(test, lh_wstr_ptr_contains(hay, L"o w", lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_contains(hay, L"bye", lh_bool_false));
}

lh_void
wstr_raw_contains_by_size_returns_true_if_substring_exists(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'h', L'e', L'l', L'l', L'o'};
    const lh_wchar_t nd[] = {L'l', L'l'};
    const lh_wchar_t nd2[] = {L'x', L'y'};
    lh_test_check(test, lh_wstr_ptr_contains_by_size(hay, 5, nd, 2, lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_contains_by_size(hay, 5, nd2, 2, lh_bool_false));
}

lh_void
wstr_raw_contains_by_size_ignore_case(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'H', L'e', L'l', L'l', L'o'};
    const lh_wchar_t nd[] = {L'h', L'e'};
    lh_test_check(test, lh_wstr_ptr_contains_by_size(hay, 5, nd, 2, lh_bool_true));
    lh_test_check(test, !lh_wstr_ptr_contains_by_size(hay, 5, nd, 2, lh_bool_false));
}

lh_void
wstr_raw_equals_returns_true_only_if_strings_are_identical(lh_test_t *test)
{
    const lh_wchar_t *s = L"test";
    lh_test_check(test, lh_wstr_ptr_equals(s, L"test", lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_equals(s, L"tes", lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_equals(s, L"tests", lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_equals(s, L"TEST", lh_bool_false));
}

lh_void
wstr_raw_fold_case_cyrillic_capital_maps_to_lower(lh_test_t *test)
{
    lh_test_check_eq(test, lh_wchar_fold_case((lh_wchar_t)0x0410), (lh_wchar_t)0x0430);
}

lh_void
wstr_raw_equals_ascii_and_cyrillic_ignore_case(lh_test_t *test)
{
    const lh_wchar_t *s = L"test";
    lh_test_check(test, lh_wstr_ptr_equals(s, L"TEST", lh_bool_true));
    const lh_wchar_t cap_a[] = {(lh_wchar_t)0x0410, (lh_wchar_t)0};
    const lh_wchar_t low_a[] = {(lh_wchar_t)0x0430, (lh_wchar_t)0};
    lh_test_check(test, lh_wstr_ptr_equals(cap_a, low_a, lh_bool_true));
}

lh_void
wstr_raw_equals_by_size_returns_true_only_if_size_and_content_match(lh_test_t *test)
{
    const lh_wchar_t *s = L"test";
    lh_test_check(test, lh_wstr_ptr_equals_by_size(s, 4, L"test", 4, lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_equals_by_size(s, 4, L"tes", 3, lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_equals_by_size(s, 4, L"tests", 5, lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_equals_by_size(s, 4, L"TEST", 4, lh_bool_false));
}

lh_void
wstr_raw_equals_by_size_ignore_case(lh_test_t *test)
{
    const lh_wchar_t *s = L"test";
    lh_test_check(test, lh_wstr_ptr_equals_by_size(s, 4, L"TEST", 4, lh_bool_true));
    lh_test_check(test, !lh_wstr_ptr_equals_by_size(s, 4, L"TES", 3, lh_bool_true));
}

lh_void
wstr_raw_contains_finds_substring_ignore_case(lh_test_t *test)
{
    const lh_wchar_t *hay = L"Hello World";
    lh_test_check(test, lh_wstr_ptr_contains(hay, L"hello", lh_bool_true));
    lh_test_check(test, lh_wstr_ptr_contains(hay, L"WORLD", lh_bool_true));
    lh_test_check(test, !lh_wstr_ptr_contains(hay, L"bye", lh_bool_true));
}

lh_void
wstr_raw_index_of_returns_first_position_or_invalid(lh_test_t *test)
{
    const lh_wchar_t *hay = L"hello world";
    lh_test_check_eq(test, lh_wstr_ptr_index_of(hay, L"hello", lh_bool_false), 0U);
    lh_test_check_eq(test, lh_wstr_ptr_index_of(hay, L"world", lh_bool_false), 6U);
    lh_test_check_eq(test, lh_wstr_ptr_index_of(hay, L"bye", lh_bool_false), LH_WSTR_PTR_INVALID);
}

lh_void
wstr_raw_index_of_supports_ignore_case(lh_test_t *test)
{
    const lh_wchar_t *hay = L"Hello World";
    lh_test_check_eq(test, lh_wstr_ptr_index_of(hay, L"world", lh_bool_true), 6U);
}

lh_void
wstr_raw_index_of_by_size_supports_non_terminated_buffers(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'a', L'b', L'c', L'd', L'e'};
    const lh_wchar_t nd[] = {L'c', L'd'};
    lh_test_check_eq(test, lh_wstr_ptr_index_of_by_size(hay, 5, nd, 2, lh_bool_false), 2U);
    lh_test_check_eq(test, lh_wstr_ptr_index_of_by_size(hay, 5, nd, 0, lh_bool_false), 0U);
}

lh_void
wstr_raw_starts_with_returns_true_if_str_starts_with_src(lh_test_t *test)
{
    const lh_wchar_t *s = L"hello world";
    lh_test_check(test, lh_wstr_ptr_starts_with(s, L"hello", lh_bool_false));
    lh_test_check(test, lh_wstr_ptr_starts_with(s, L"h", lh_bool_false));
    lh_test_check(test, lh_wstr_ptr_starts_with(s, L"", lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_starts_with(s, L"world", lh_bool_false));
}

lh_void
wstr_raw_starts_with_ignore_case(lh_test_t *test)
{
    const lh_wchar_t *s = L"Hello world";
    lh_test_check(test, lh_wstr_ptr_starts_with(s, L"hello", lh_bool_true));
}

lh_void
wstr_raw_starts_with_by_size_matches_prefix(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'h', L'e', L'l', L'l', L'o'};
    const lh_wchar_t prefix[] = {L'h', L'e'};
    const lh_wchar_t other[] = {L'l', L'o'};
    lh_test_check(test, lh_wstr_ptr_starts_with_by_size(hay, 5, prefix, 2, lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_starts_with_by_size(hay, 5, other, 2, lh_bool_false));
}

lh_void
wstr_raw_starts_with_by_size_returns_false_when_prefix_longer(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'h', L'i'};
    const lh_wchar_t prefix[] = {L'h', L'i', L'x'};
    lh_test_check(test, !lh_wstr_ptr_starts_with_by_size(hay, 2, prefix, 3, lh_bool_false));
}

lh_void
wstr_raw_starts_with_by_size_ignore_case(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'H', L'E', L'l', L'l', L'o'};
    const lh_wchar_t prefix[] = {L'h', L'e'};
    lh_test_check(test, lh_wstr_ptr_starts_with_by_size(hay, 5, prefix, 2, lh_bool_true));
    lh_test_check(test, !lh_wstr_ptr_starts_with_by_size(hay, 5, prefix, 2, lh_bool_false));
}

lh_void
wstr_raw_ends_with_returns_true_if_str_ends_with_src(lh_test_t *test)
{
    const lh_wchar_t *s = L"hello world";
    lh_test_check(test, lh_wstr_ptr_ends_with(s, L"world", lh_bool_false));
    lh_test_check(test, lh_wstr_ptr_ends_with(s, L"d", lh_bool_false));
    lh_test_check(test, lh_wstr_ptr_ends_with(s, L"", lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_ends_with(s, L"hello", lh_bool_false));
}

lh_void
wstr_raw_ends_with_ignore_case(lh_test_t *test)
{
    const lh_wchar_t *s = L"hello WORLD";
    lh_test_check(test, lh_wstr_ptr_ends_with(s, L"world", lh_bool_true));
}

lh_void
wstr_raw_ends_with_by_size_matches_suffix(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'h', L'e', L'l', L'l', L'o'};
    const lh_wchar_t suffix[] = {L'l', L'o'};
    const lh_wchar_t other[] = {L'h', L'e'};
    lh_test_check(test, lh_wstr_ptr_ends_with_by_size(hay, 5, suffix, 2, lh_bool_false));
    lh_test_check(test, !lh_wstr_ptr_ends_with_by_size(hay, 5, other, 2, lh_bool_false));
}

lh_void
wstr_raw_ends_with_by_size_returns_false_when_suffix_longer(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'h', L'i'};
    const lh_wchar_t suffix[] = {L'x', L'h', L'i'};
    lh_test_check(test, !lh_wstr_ptr_ends_with_by_size(hay, 2, suffix, 3, lh_bool_false));
}

lh_void
wstr_raw_ends_with_by_size_ignore_case(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'h', L'e', L'l', L'l', L'O'};
    const lh_wchar_t suffix[] = {L'l', L'o'};
    lh_test_check(test, lh_wstr_ptr_ends_with_by_size(hay, 5, suffix, 2, lh_bool_true));
    lh_test_check(test, !lh_wstr_ptr_ends_with_by_size(hay, 5, suffix, 2, lh_bool_false));
}

lh_void
wstr_raw_find_substring_match_points_at_needle_first_unit(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'x', L'x', L'h', L'e', L'l', L'l', L'o'};
    const lh_wchar_t nd[] = {L'h', L'e', L'l', L'l', L'o'};
    lh_wstr_cptr p = lh_wstr_ptr_find(hay, 7, nd, 5, lh_bool_false);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, hay, p);
    lh_test_check_eq(test, p, hay + 2);
    lh_test_check_eq(test, *p, L'h');
    lh_test_check_eq(test, p[1], L'e');
}

lh_void
wstr_raw_rfind_rightmost_substring_starts_at_expected_unit(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'a', L'b', L'a', L'b', L'a'};
    const lh_wchar_t nd[] = {L'b', L'a'};
    lh_wstr_cptr p = lh_wstr_ptr_rfind(hay, 5, nd, 2, lh_bool_false);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, hay, p);
    lh_test_check_eq(test, p, hay + 3);
    lh_test_check_eq(test, *p, L'b');
    lh_test_check_eq(test, p[1], L'a');
}

lh_void
wstr_raw_compare_first_mismatch_points_into_lhs(lh_test_t *test)
{
    const lh_wchar_t lhs[] = {L'a', L'x', L'c'};
    const lh_wchar_t rhs[] = {L'a', L'y', L'c'};
    lh_wstr_cptr p = lh_wstr_ptr_compare(lhs, 3, rhs, 3, lh_bool_false);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, lhs, p);
    lh_test_check_eq(test, p, lhs + 1);
    lh_test_check_eq(test, *p, L'x');
}

lh_void
wstr_raw_compare_a_difference_in_any_byte_points_at_its_character(lh_test_t *test)
{
    // One pair differs in the low byte, the other above it: on either byte order one
    // of them puts the first differing byte inside the character, not at its start.
    const lh_wchar_t lhs[] = {L'a', (lh_wchar_t)0x0101, L'c'};
    const lh_wchar_t low[] = {L'a', (lh_wchar_t)0x0102, L'c'};
    const lh_wchar_t high[] = {L'a', (lh_wchar_t)0x0201, L'c'};

    lh_wstr_cptr p = lh_wstr_ptr_compare(lhs, 3, low, 3, lh_bool_false);
    expect_wchar_grid_aligned(test, lhs, p);
    lh_test_check_eq(test, p, lhs + 1);

    p = lh_wstr_ptr_compare(lhs, 3, high, 3, lh_bool_false);
    expect_wchar_grid_aligned(test, lhs, p);
    lh_test_check_eq(test, p, lhs + 1);

    p = lh_wstr_ptr_rcompare(lhs, 3, low, 3, lh_bool_false);
    expect_wchar_grid_aligned(test, lhs, p);
    lh_test_check_eq(test, p, lhs + 1);

    p = lh_wstr_ptr_rcompare(lhs, 3, high, 3, lh_bool_false);
    expect_wchar_grid_aligned(test, lhs, p);
    lh_test_check_eq(test, p, lhs + 1);
}

lh_void
wstr_raw_rcompare_suffix_mismatch_points_into_lhs(lh_test_t *test)
{
    const lh_wchar_t lhs[] = {L'a', L'b', L'c'};
    const lh_wchar_t rhs[] = {L'x', L'b', L'c'};
    lh_wstr_cptr p = lh_wstr_ptr_rcompare(lhs, 3, rhs, 3, lh_bool_false);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, lhs, p);
    lh_test_check_eq(test, p, lhs);
    lh_test_check_eq(test, *p, L'a');
}

lh_void
wstr_raw_compare_by_ignore_case_first_mismatch_after_case_norm(lh_test_t *test)
{
    const lh_wchar_t lhs[] = {L'A', L'x', L'c'};
    const lh_wchar_t rhs[] = {L'a', L'Y', L'c'};
    lh_wstr_cptr p = lh_wstr_ptr_compare_by_ignore_case(lhs, 3, rhs, 3);
    lh_test_check_eq(test, p, lh_wstr_ptr_compare(lhs, 3, rhs, 3, lh_bool_true));
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, lhs, p);
    lh_test_check_eq(test, p, lhs + 1);
}

lh_void
wstr_raw_find_by_ignore_case_finds_needle(lh_test_t *test)
{
    const lh_wchar_t hay[] = {L'x', L'x', L'H', L'e', L'l', L'l', L'o'};
    const lh_wchar_t nd[] = {L'h', L'e', L'l', L'l', L'o'};
    lh_wstr_cptr p = lh_wstr_ptr_find_by_ignore_case(hay, 7, nd, 5);
    lh_test_check_eq(test, p, lh_wstr_ptr_find(hay, 7, nd, 5, lh_bool_true));
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, hay, p);
    lh_test_check_eq(test, p, hay + 2);
}

/* -- find_of_chars / rfind_of_chars ---------------------------------------- */

lh_void
wstr_raw_find_of_chars_returns_first_code_unit_from_set_or_null(lh_test_t *test)
{
    const lh_wchar_t str[] = {L'x', L'b', L'a', L'y'};
    const lh_wchar_t set[] = {L'a', L'b'};

    lh_wstr_cptr p = lh_wstr_ptr_find_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, str, p);
    lh_test_check_eq(test, p, str + 1);

    const lh_wchar_t no_match[] = {L'x', L'y', L'z'};
    lh_test_check(test, lh_null_eq(lh_wstr_ptr_find_of_chars(no_match, 3, set, 2)));
}

lh_void
wstr_raw_rfind_of_chars_returns_last_code_unit_from_set_or_null(lh_test_t *test)
{
    const lh_wchar_t str[] = {L'a', L'x', L'b', L'y'};
    const lh_wchar_t set[] = {L'a', L'b'};

    lh_wstr_cptr p = lh_wstr_ptr_rfind_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, str, p);
    lh_test_check_eq(test, p, str + 2);

    const lh_wchar_t no_match[] = {L'x', L'y', L'z'};
    lh_test_check(test, lh_null_eq(lh_wstr_ptr_rfind_of_chars(no_match, 3, set, 2)));
}

/* -- find_not_of_chars / rfind_not_of_chars -------------------------------- */

lh_void
wstr_raw_find_not_of_chars_returns_first_code_unit_outside_set_or_null(lh_test_t *test)
{
    const lh_wchar_t str[] = {L'a', L'a', L'b', L'x'};
    const lh_wchar_t set[] = {L'a', L'b'};

    lh_wstr_cptr p = lh_wstr_ptr_find_not_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, str, p);
    lh_test_check_eq(test, p, str + 3);

    const lh_wchar_t all_in[] = {L'a', L'b', L'a'};
    lh_test_check(test, lh_null_eq(lh_wstr_ptr_find_not_of_chars(all_in, 3, set, 2)));
}

lh_void
wstr_raw_rfind_not_of_chars_returns_last_code_unit_outside_set_or_null(lh_test_t *test)
{
    const lh_wchar_t str[] = {L'x', L'a', L'b', L'b'};
    const lh_wchar_t set[] = {L'a', L'b'};

    lh_wstr_cptr p = lh_wstr_ptr_rfind_not_of_chars(str, 4, set, 2);
    lh_test_require(test, lh_null_ne(p));
    expect_wchar_grid_aligned(test, str, p);
    lh_test_check_eq(test, p, str + 0);

    const lh_wchar_t all_in[] = {L'a', L'b', L'a'};
    lh_test_check(test, lh_null_eq(lh_wstr_ptr_rfind_not_of_chars(all_in, 3, set, 2)));
}

/* -- contains_char --------------------------------------------------------- */

lh_void
wstr_raw_contains_char_finds_code_unit_in_set_or_not(lh_test_t *test)
{
    const lh_wchar_t set[] = {L'a', L'b', L'c'};
    lh_test_check(test, lh_wstr_ptr_contains_char(set, 3, L'b'));
    lh_test_check(test, !lh_wstr_ptr_contains_char(set, 3, L'z'));
    lh_test_check(test, !lh_wstr_ptr_contains_char(set, 0, L'a'));
}

lh_void
wstr_raw_trim_custom_trims_left_right_and_all_whitespace(lh_test_t *test)
{
    lh_wchar_t s1[] = L" \t\nabc \t";
    lh_wchar_t s2[] = L" \t\nabc \t";
    lh_wchar_t s3[] = L" \t\n ";
    const lh_wchar_t ws[] = L" \t\n";
    const lh_usize_t ws_size = lh_wstr_ptr_len(ws);

    lh_test_check(test, wcscmp(lh_wstr_ptr_ltrim_custom(s1, lh_wstr_ptr_len(s1), ws, ws_size),
                               L"abc \t") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_rtrim_custom(s2, lh_wstr_ptr_len(s2), ws, ws_size),
                               L" \t\nabc") == 0);
    lh_test_check(test,
                  wcscmp(lh_wstr_ptr_trim_custom(s3, lh_wstr_ptr_len(s3), ws, ws_size), L"") == 0);
}

lh_void
wstr_raw_trim_set_and_auto_infer_sizes_correctly(lh_test_t *test)
{
    lh_wchar_t s1[] = L"\n\t abc\t ";
    lh_wchar_t s2[] = L"\n\t abc\t ";
    lh_wchar_t s3[] = L"\n\t abc\t ";
    const lh_wchar_t ws[] = L" \t\n";
    const lh_usize_t ws_size = lh_wstr_ptr_len(ws);

    lh_test_check(test, wcscmp(lh_wstr_ptr_ltrim_set(s1, ws, ws_size), L"abc\t ") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_rtrim_set(s2, ws, ws_size), L"\n\t abc") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_trim_auto(s3, ws), L"abc") == 0);
}

lh_void
wstr_raw_trim_entrypoints_produce_same_result(lh_test_t *test)
{
    lh_wchar_t a[] = L"  abc  ";
    lh_wchar_t b[] = L"  abc  ";
    lh_wchar_t c[] = L"  abc  ";
    lh_wchar_t d[] = L"  abc  ";
    lh_wchar_t e[] = L"  abc  ";
    lh_wchar_t f[] = L"  abc  ";
    const lh_wchar_t ws[] = L" ";
    const lh_usize_t ws_size = lh_wstr_ptr_len(ws);

    lh_test_check(
        test, wcscmp(lh_wstr_ptr_ltrim_custom(a, lh_wstr_ptr_len(a), ws, ws_size), L"abc  ") == 0);
    lh_test_check(
        test, wcscmp(lh_wstr_ptr_rtrim_custom(b, lh_wstr_ptr_len(b), ws, ws_size), L"  abc") == 0);
    lh_test_check(test,
                  wcscmp(lh_wstr_ptr_trim_custom(c, lh_wstr_ptr_len(c), ws, ws_size), L"abc") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_trim_set(d, ws, ws_size), L"abc") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_trim_auto(e, ws), L"abc") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_trim_set(f, ws, ws_size), L"abc") == 0);
}

lh_void
wstr_raw_trim_default_uses_builtin_whitespace_set(lh_test_t *test)
{
    lh_wchar_t s1[] = L" \r\n\tabc \v";
    lh_wchar_t s2[] = L" \r\n\tabc \v";
    lh_wchar_t s3[] = L" \r\n\tabc \v";

    lh_test_check(test, wcscmp(lh_wstr_ptr_ltrim(s1), L"abc \v") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_rtrim(s2), L" \r\n\tabc") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_trim(s3), L"abc") == 0);
}

lh_void
wstr_raw_trim_auto_ltrim_and_rtrim_variants(lh_test_t *test)
{
    lh_wchar_t s1[] = L"  abc  ";
    lh_wchar_t s2[] = L"  abc  ";
    const lh_wchar_t ws[] = L" ";

    lh_test_check(test, wcscmp(lh_wstr_ptr_ltrim_auto(s1, ws), L"abc  ") == 0);
    lh_test_check(test, wcscmp(lh_wstr_ptr_rtrim_auto(s2, ws), L"  abc") == 0);
}

lh_void
wstr_raw_trim_death_null_arguments(lh_test_t *test)
{
    lh_wchar_t s[] = L"abc";
    const lh_wchar_t ws[] = L" ";

    lh_test_check_death_of_assert(test,
                                  lh_wstr_ptr_ltrim_custom(lh_null, lh_wstr_ptr_len(s), ws, 1));
    lh_test_check_death_of_assert(test,
                                  lh_wstr_ptr_rtrim_custom(lh_null, lh_wstr_ptr_len(s), ws, 1));
    lh_test_check_death_of_assert(test,
                                  lh_wstr_ptr_trim_custom(lh_null, lh_wstr_ptr_len(s), ws, 1));

    lh_test_check_death_of_assert(test,
                                  lh_wstr_ptr_ltrim_custom(s, lh_wstr_ptr_len(s), lh_null, 1));
}

lh_void
wstr_raw_clear_writes_nul_at_index_zero(lh_test_t *test)
{
    lh_wchar_t s[] = L"abc";
    lh_test_check_eq(test, lh_wstr_ptr_clear(s), s);
    lh_test_check_eq(test, s[0], lh_wstr_ptr_cat_va(lh_char_map_nul));
    lh_test_check_eq(test, lh_wstr_ptr_len(s), 0U);
}

lh_void
wstr_raw_erase_writes_nul_at_index(lh_test_t *test)
{
    lh_wchar_t s[] = L"abc";
    lh_test_check_eq(test, lh_wstr_ptr_erase(s, 1), s);
    lh_test_check_eq(test, s[0], L'a');
    lh_test_check_eq(test, s[1], lh_wstr_ptr_cat_va(lh_char_map_nul));
    lh_test_check_eq(test, lh_wstr_ptr_len(s), 1U);
}

lh_void
wstr_raw_clear_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_wstr_ptr_clear(lh_null));
}

lh_void
wstr_raw_erase_death_null_str(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_wstr_ptr_erase(lh_null, 0));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(wstr_raw_find_char, returns_aligned_pointer_to_matching_code_unit),
    lh_test_entry_of(wstr_raw_find_char_death, null_str),
    lh_test_entry_of(wstr_raw_rfind_char, returns_last_match_or_null),
    lh_test_entry_of(wstr_raw_find_of_null_terminator_by_size, finds_wide_nul_or_null),
    lh_test_entry_of(wstr_raw_find_of_null_terminator_by_size_death, null_str),
    lh_test_entry_of(wstr_raw_find_of_null_terminator, finds_first_wide_nul),
    lh_test_entry_of(wstr_raw_find_of_null_terminator_death, null_str),
    lh_test_entry_of(wstr_raw_len, counts_wide_chars_before_nul),
    lh_test_entry_of(wstr_raw_len_death, no_null_terminator_when_scan_size_is_zero),
    lh_test_entry_of(wstr_raw_copy, copies_code_units),
    lh_test_entry_of(wstr_raw_set, fills_with_code_unit),
    lh_test_entry_of(wstr_raw_set_pattern, repeats_pattern_into_destination),
    lh_test_entry_of(wstr_raw_contains, returns_true_if_substring_exists),
    lh_test_entry_of(wstr_raw_contains_by_size, returns_true_if_substring_exists),
    lh_test_entry_of(wstr_raw_contains_by_size, ignore_case),
    lh_test_entry_of(wstr_raw_equals, returns_true_only_if_strings_are_identical),
    lh_test_entry_of(wstr_raw_fold_case, cyrillic_capital_maps_to_lower),
    lh_test_entry_of(wstr_raw_equals, ascii_and_cyrillic_ignore_case),
    lh_test_entry_of(wstr_raw_equals_by_size, returns_true_only_if_size_and_content_match),
    lh_test_entry_of(wstr_raw_equals_by_size, ignore_case),
    lh_test_entry_of(wstr_raw_contains, finds_substring_ignore_case),
    lh_test_entry_of(wstr_raw_index_of, returns_first_position_or_invalid),
    lh_test_entry_of(wstr_raw_index_of, supports_ignore_case),
    lh_test_entry_of(wstr_raw_index_of_by_size, supports_non_terminated_buffers),
    lh_test_entry_of(wstr_raw_starts_with, returns_true_if_str_starts_with_src),
    lh_test_entry_of(wstr_raw_starts_with, ignore_case),
    lh_test_entry_of(wstr_raw_starts_with_by_size, matches_prefix),
    lh_test_entry_of(wstr_raw_starts_with_by_size, returns_false_when_prefix_longer),
    lh_test_entry_of(wstr_raw_starts_with_by_size, ignore_case),
    lh_test_entry_of(wstr_raw_ends_with, returns_true_if_str_ends_with_src),
    lh_test_entry_of(wstr_raw_ends_with, ignore_case),
    lh_test_entry_of(wstr_raw_ends_with_by_size, matches_suffix),
    lh_test_entry_of(wstr_raw_ends_with_by_size, returns_false_when_suffix_longer),
    lh_test_entry_of(wstr_raw_ends_with_by_size, ignore_case),
    lh_test_entry_of(wstr_raw_find, substring_match_points_at_needle_first_unit),
    lh_test_entry_of(wstr_raw_rfind, rightmost_substring_starts_at_expected_unit),
    lh_test_entry_of(wstr_raw_compare, first_mismatch_points_into_lhs),
    lh_test_entry_of(wstr_raw_compare, a_difference_in_any_byte_points_at_its_character),
    lh_test_entry_of(wstr_raw_rcompare, suffix_mismatch_points_into_lhs),
    lh_test_entry_of(wstr_raw_compare_by_ignore_case, first_mismatch_after_case_norm),
    lh_test_entry_of(wstr_raw_find_by_ignore_case, finds_needle),
    lh_test_entry_of(wstr_raw_find_of_chars, returns_first_code_unit_from_set_or_null),
    lh_test_entry_of(wstr_raw_rfind_of_chars, returns_last_code_unit_from_set_or_null),
    lh_test_entry_of(wstr_raw_find_not_of_chars, returns_first_code_unit_outside_set_or_null),
    lh_test_entry_of(wstr_raw_rfind_not_of_chars, returns_last_code_unit_outside_set_or_null),
    lh_test_entry_of(wstr_raw_contains_char, finds_code_unit_in_set_or_not),
    lh_test_entry_of(wstr_raw_trim_custom, trims_left_right_and_all_whitespace),
    lh_test_entry_of(wstr_raw_trim_set_and_auto, infer_sizes_correctly),
    lh_test_entry_of(wstr_raw_trim, entrypoints_produce_same_result),
    lh_test_entry_of(wstr_raw_trim_default, uses_builtin_whitespace_set),
    lh_test_entry_of(wstr_raw_trim_auto, ltrim_and_rtrim_variants),
    lh_test_entry_of(wstr_raw_trim_death, null_arguments),
    lh_test_entry_of(wstr_raw_clear, writes_nul_at_index_zero),
    lh_test_entry_of(wstr_raw_erase, writes_nul_at_index),
    lh_test_entry_of(wstr_raw_clear_death, null_str),
    lh_test_entry_of(wstr_raw_erase_death, null_str),
};

const lh_test_list_t lh_core_util_wstr_ptr_tests = lh_test_list_initializer(entries);
