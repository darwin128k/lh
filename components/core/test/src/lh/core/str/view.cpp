#include <lh/test/cpp.h>

#include <lh/core/char/map.h>
#include <lh/expect/death.h>
#include <lh/core/str/view.h>
#include <lh/test/out.h>

namespace
{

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

TEST(str_view_init, sets_endpoints_from_cstr)
{
    const lh_char_t s[] = {'a', 'b', 'c', lh_char_map_nul};
    lh_str_view_t v;
    lh_str_view_init(&v, s);

    EXPECT_EQ(lh_str_view_get_data(&v), s);
    EXPECT_EQ(lh_str_view_get_size(&v), 3u);
    EXPECT_EQ(lh_str_view_get_begin(&v), s);
    EXPECT_EQ(lh_str_view_get_end(&v), s + 3);
}

TEST(str_view_lit, uses_sizeof_of_string_literal)
{
    const lh_str_view_t v = lh_str_view_lit("abc");

    EXPECT_EQ(lh_str_view_get_size(&v), 3u);
    EXPECT_EQ(lh_str_view_get_data(&v)[0], 'a');
    EXPECT_EQ(lh_str_view_get_end(&v), lh_str_view_get_begin(&v) + 3);
}

TEST(str_view_init_by_size, uses_explicit_size)
{
    const lh_char_t s[] = {'x', 'y', 'z', 'w'};
    lh_str_view_t v;
    lh_str_view_init_by_size(&v, s, 2);

    EXPECT_EQ(lh_str_view_get_data(&v), s);
    EXPECT_EQ(lh_str_view_get_size(&v), 2u);
    EXPECT_EQ(lh_str_view_get_end(&v), s + 2);
}

TEST(str_view_init_empty, view_is_empty)
{
    lh_str_view_t v;
    lh_str_view_init_empty(&v);
    EXPECT_TRUE(lh_str_view_is_empty(&v));
}

TEST(str_view_init_by_other, copies_endpoints)
{
    const lh_char_t s[] = {'h', 'i', lh_char_map_nul};
    lh_str_view_t src;
    lh_str_view_init(&src, s);

    lh_str_view_t dst;
    lh_str_view_init_by_other(&dst, &src);

    EXPECT_EQ(lh_str_view_get_data(&dst), s);
    EXPECT_EQ(lh_str_view_get_size(&dst), 2u);
}

/* -- getters --------------------------------------------------------------- */

TEST(str_view_getters, begin_end_data_size)
{
    const lh_char_t s[] = {'a', 'b', 'c', lh_char_map_nul};
    lh_str_view_t v = make(s);

    EXPECT_EQ(lh_str_view_get_data(&v), s);
    EXPECT_EQ(lh_str_view_get_begin(&v), s);
    EXPECT_EQ(lh_str_view_get_end(&v), s + 3);
    EXPECT_EQ(lh_str_view_get_size(&v), 3u);
}

/* -- state ----------------------------------------------------------------- */

TEST(str_view_is_empty, empty_view)
{
    lh_str_view_t v;
    lh_str_view_init_empty(&v);
    EXPECT_TRUE(lh_str_view_is_empty(&v));
}

TEST(str_view_is_empty, non_empty_view)
{
    lh_str_view_t v = make("abc");
    EXPECT_FALSE(lh_str_view_is_empty(&v));
}

/* -- find_char ------------------------------------------------------------- */

TEST(str_view_find_char, returns_first_occurrence)
{
    lh_str_view_t v = make("abcabc");
    EXPECT_EQ(lh_str_view_find_char(&v, 'a'), 0u);
    EXPECT_EQ(lh_str_view_find_char(&v, 'b'), 1u);
    EXPECT_EQ(lh_str_view_find_char(&v, 'c'), 2u);
}

TEST(str_view_find_char, returns_invalid_when_absent)
{
    lh_str_view_t v = make("abc");
    EXPECT_EQ(lh_str_view_find_char(&v, 'z'), LH_STR_VIEW_INVALID);
}

/* -- rfind_char ------------------------------------------------------------ */

TEST(str_view_rfind_char, returns_last_occurrence)
{
    lh_str_view_t v = make("abcabc");
    EXPECT_EQ(lh_str_view_rfind_char(&v, 'a'), 3u);
    EXPECT_EQ(lh_str_view_rfind_char(&v, 'c'), 5u);
}

TEST(str_view_rfind_char, returns_invalid_when_absent)
{
    lh_str_view_t v = make("abc");
    EXPECT_EQ(lh_str_view_rfind_char(&v, 'z'), LH_STR_VIEW_INVALID);
}

/* -- contains_char --------------------------------------------------------- */

TEST(str_view_contains_char, returns_true_when_present)
{
    lh_str_view_t v = make("hello");
    EXPECT_TRUE(lh_str_view_contains_char(&v, 'e'));
    EXPECT_FALSE(lh_str_view_contains_char(&v, 'z'));
}

/* -- find ------------------------------------------------------------------ */

TEST(str_view_find, finds_substring_at_start)
{
    lh_str_view_t hay = make("hello world hello");
    lh_str_view_t nd = make("hello");
    EXPECT_EQ(lh_str_view_find(&hay, &nd, lh_bool_false), 0u);
}

TEST(str_view_find, finds_internal_substring)
{
    lh_str_view_t hay = make("hello world");
    lh_str_view_t nd = make("world");
    EXPECT_EQ(lh_str_view_find(&hay, &nd, lh_bool_false), 6u);
}

TEST(str_view_find, returns_invalid_when_absent)
{
    lh_str_view_t hay = make("hello");
    lh_str_view_t nd = make("bye");
    EXPECT_EQ(lh_str_view_find(&hay, &nd, lh_bool_false), LH_STR_VIEW_INVALID);
}

TEST(str_view_find, ignore_case)
{
    lh_str_view_t hay = make("Hello World");
    lh_str_view_t nd = make("world");
    EXPECT_EQ(lh_str_view_find(&hay, &nd, lh_bool_true), 6u);
}

/* -- rfind ----------------------------------------------------------------- */

TEST(str_view_rfind, finds_last_occurrence)
{
    lh_str_view_t hay = make("hello world hello");
    lh_str_view_t nd = make("hello");
    EXPECT_EQ(lh_str_view_rfind(&hay, &nd, lh_bool_false), 12u);
}

TEST(str_view_rfind, returns_invalid_when_absent)
{
    lh_str_view_t hay = make("hello");
    lh_str_view_t nd = make("bye");
    EXPECT_EQ(lh_str_view_rfind(&hay, &nd, lh_bool_false), LH_STR_VIEW_INVALID);
}

TEST(str_view_rfind, ignore_case)
{
    lh_str_view_t hay = make("abcABC");
    lh_str_view_t nd = make("abc");
    EXPECT_EQ(lh_str_view_rfind(&hay, &nd, lh_bool_true), 3u);
}

/* -- contains -------------------------------------------------------------- */

TEST(str_view_contains, returns_true_when_substring_found)
{
    lh_str_view_t hay = make("hello world");
    lh_str_view_t nd  = make("world");
    EXPECT_TRUE(lh_str_view_contains(&hay, &nd, lh_bool_false));
}

TEST(str_view_contains, returns_false_when_absent)
{
    lh_str_view_t hay = make("hello");
    lh_str_view_t nd  = make("bye");
    EXPECT_FALSE(lh_str_view_contains(&hay, &nd, lh_bool_false));
}

TEST(str_view_contains, ignore_case)
{
    lh_str_view_t hay = make("Hello World");
    lh_str_view_t nd  = make("world");
    EXPECT_TRUE(lh_str_view_contains(&hay, &nd, lh_bool_true));
    EXPECT_FALSE(lh_str_view_contains(&hay, &nd, lh_bool_false));
}

/* -- find_of / rfind_of ---------------------------------------------------- */

TEST(str_view_find_of, finds_first_char_in_set)
{
    lh_str_view_t v = make("hello");
    lh_str_view_t chars = make("aeiou");
    EXPECT_EQ(lh_str_view_find_of(&v, &chars), 1u);
}

TEST(str_view_find_of, returns_invalid_when_no_match)
{
    lh_str_view_t v = make("xyz");
    lh_str_view_t chars = make("aeiou");
    EXPECT_EQ(lh_str_view_find_of(&v, &chars), LH_STR_VIEW_INVALID);
}

TEST(str_view_rfind_of, finds_last_char_in_set)
{
    lh_str_view_t v = make("hello");
    lh_str_view_t chars = make("aeiou");
    EXPECT_EQ(lh_str_view_rfind_of(&v, &chars), 4u);
}

TEST(str_view_rfind_of, returns_invalid_when_no_match)
{
    lh_str_view_t v = make("xyz");
    lh_str_view_t chars = make("aeiou");
    EXPECT_EQ(lh_str_view_rfind_of(&v, &chars), LH_STR_VIEW_INVALID);
}

/* -- find_not_of / rfind_not_of -------------------------------------------- */

TEST(str_view_find_not_of, finds_first_char_not_in_set)
{
    lh_str_view_t v = make("aabbc");
    lh_str_view_t chars = make("ab");
    EXPECT_EQ(lh_str_view_find_not_of(&v, &chars), 4u);
}

TEST(str_view_find_not_of, returns_invalid_when_all_match)
{
    lh_str_view_t v = make("aaaa");
    lh_str_view_t chars = make("a");
    EXPECT_EQ(lh_str_view_find_not_of(&v, &chars), LH_STR_VIEW_INVALID);
}

TEST(str_view_rfind_not_of, finds_last_char_not_in_set)
{
    lh_str_view_t v = make("cabba");
    lh_str_view_t chars = make("ab");
    EXPECT_EQ(lh_str_view_rfind_not_of(&v, &chars), 0u);
}

TEST(str_view_rfind_not_of, returns_invalid_when_all_match)
{
    lh_str_view_t v = make("bbbb");
    lh_str_view_t chars = make("b");
    EXPECT_EQ(lh_str_view_rfind_not_of(&v, &chars), LH_STR_VIEW_INVALID);
}

/* -- compare --------------------------------------------------------------- */

TEST(str_view_compare, returns_null_when_equal)
{
    lh_str_view_t a = make("abc");
    lh_str_view_t b = make("abc");
    EXPECT_TRUE(lh_null_eq(lh_str_view_compare(&a, &b, lh_bool_false)));
}

TEST(str_view_compare, returns_pointer_to_first_difference)
{
    lh_str_view_t a = make("axc");
    lh_str_view_t b = make("ayc");
    lh_str_cptr diff = lh_str_view_compare(&a, &b, lh_bool_false);
    ASSERT_TRUE(lh_null_ne(diff));
    EXPECT_EQ(*diff, 'x');
}

TEST(str_view_compare, ignore_case_reports_equal)
{
    lh_str_view_t a = make("ABC");
    lh_str_view_t b = make("abc");
    EXPECT_TRUE(lh_null_eq(lh_str_view_compare(&a, &b, lh_bool_true)));
}

TEST(str_view_rcompare, returns_null_when_suffix_equal)
{
    lh_str_view_t a = make("abc");
    lh_str_view_t b = make("abc");
    EXPECT_TRUE(lh_null_eq(lh_str_view_rcompare(&a, &b, lh_bool_false)));
}

TEST(str_view_rcompare, returns_pointer_to_first_suffix_mismatch)
{
    lh_str_view_t a = make("axc");
    lh_str_view_t b = make("ayc");
    lh_str_cptr diff = lh_str_view_rcompare(&a, &b, lh_bool_false);
    ASSERT_TRUE(lh_null_ne(diff));
    EXPECT_EQ(*diff, 'x');
}

/* -- equals ---------------------------------------------------------------- */

TEST(str_view_equals, equal_content)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("hello");
    EXPECT_TRUE(lh_str_view_equals(&a, &b, lh_bool_false));
}

TEST(str_view_equals, different_content)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("world");
    EXPECT_FALSE(lh_str_view_equals(&a, &b, lh_bool_false));
}

TEST(str_view_equals, different_size)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("hell");
    EXPECT_FALSE(lh_str_view_equals(&a, &b, lh_bool_false));
}

TEST(str_view_equals, ignore_case_equal)
{
    lh_str_view_t a = make("Hello");
    lh_str_view_t b = make("hello");
    EXPECT_TRUE(lh_str_view_equals(&a, &b, lh_bool_true));
}

TEST(str_view_equals, ignore_case_different_content)
{
    lh_str_view_t a = make("Hello");
    lh_str_view_t b = make("world");
    EXPECT_FALSE(lh_str_view_equals(&a, &b, lh_bool_true));
}

/* -- starts_with ----------------------------------------------------------- */

TEST(str_view_starts_with, matches_prefix)
{
    lh_str_view_t v      = make("hello world");
    lh_str_view_t prefix = make("hello");
    EXPECT_TRUE(lh_str_view_starts_with(&v, &prefix, lh_bool_false));
}

TEST(str_view_starts_with, returns_false_when_no_match)
{
    lh_str_view_t v      = make("hello world");
    lh_str_view_t prefix = make("world");
    EXPECT_FALSE(lh_str_view_starts_with(&v, &prefix, lh_bool_false));
}

TEST(str_view_starts_with, returns_false_when_prefix_longer)
{
    lh_str_view_t v      = make("hi");
    lh_str_view_t prefix = make("hello");
    EXPECT_FALSE(lh_str_view_starts_with(&v, &prefix, lh_bool_false));
}

TEST(str_view_starts_with, ignore_case)
{
    lh_str_view_t v      = make("Hello world");
    lh_str_view_t prefix = make("hello");
    EXPECT_TRUE(lh_str_view_starts_with(&v, &prefix, lh_bool_true));
}

/* -- ends_with ------------------------------------------------------------- */

TEST(str_view_ends_with, matches_suffix)
{
    lh_str_view_t v      = make("hello world");
    lh_str_view_t suffix = make("world");
    EXPECT_TRUE(lh_str_view_ends_with(&v, &suffix, lh_bool_false));
}

TEST(str_view_ends_with, returns_false_when_no_match)
{
    lh_str_view_t v      = make("hello world");
    lh_str_view_t suffix = make("hello");
    EXPECT_FALSE(lh_str_view_ends_with(&v, &suffix, lh_bool_false));
}

TEST(str_view_ends_with, returns_false_when_suffix_longer)
{
    lh_str_view_t v      = make("hi");
    lh_str_view_t suffix = make("hello");
    EXPECT_FALSE(lh_str_view_ends_with(&v, &suffix, lh_bool_false));
}

TEST(str_view_ends_with, ignore_case)
{
    lh_str_view_t v      = make("hello WORLD");
    lh_str_view_t suffix = make("world");
    EXPECT_TRUE(lh_str_view_ends_with(&v, &suffix, lh_bool_true));
}

/* -- null terminator ------------------------------------------------------- */

TEST(str_view_find_null_terminator, finds_nul_inside_view)
{
    const lh_char_t s[] = {'a', 'b', lh_char_map_nul, 'c'};
    lh_str_view_t v = make_n(s, 4);
    EXPECT_EQ(lh_str_view_find_null_terminator(&v), 2u);
}

TEST(str_view_find_null_terminator, returns_invalid_when_absent)
{
    const lh_char_t s[] = {'a', 'b', 'c'};
    lh_str_view_t v = make_n(s, 3);
    EXPECT_EQ(lh_str_view_find_null_terminator(&v), LH_STR_VIEW_INVALID);
}

TEST(str_view_is_null_terminated, true_when_nul_present)
{
    const lh_char_t s[] = {'a', lh_char_map_nul, 'b'};
    lh_str_view_t v = make_n(s, 3);
    EXPECT_TRUE(lh_str_view_is_null_terminated(&v));
}

TEST(str_view_is_null_terminated, false_when_nul_absent)
{
    const lh_char_t s[] = {'a', 'b', 'c'};
    lh_str_view_t v = make_n(s, 3);
    EXPECT_FALSE(lh_str_view_is_null_terminated(&v));
}

/* -- character access ------------------------------------------------------ */

TEST(str_view_char_access, first_and_last)
{
    lh_str_view_t v = make("xyz");
    EXPECT_EQ(lh_str_view_get_first_char(&v), 'x');
    EXPECT_EQ(lh_str_view_get_last_char(&v), 'z');
}

TEST(str_view_char_access, from_begin)
{
    lh_str_view_t v = make("abcde");
    EXPECT_EQ(lh_str_view_get_char_from_begin(&v, 0), 'a');
    EXPECT_EQ(lh_str_view_get_char_from_begin(&v, 2), 'c');
    EXPECT_EQ(lh_str_view_get_char_from_begin(&v, 4), 'e');
}

TEST(str_view_char_access, from_end)
{
    lh_str_view_t v = make("abcde");
    EXPECT_EQ(lh_str_view_get_char_from_end(&v, 0), 'e');
    EXPECT_EQ(lh_str_view_get_char_from_end(&v, 2), 'c');
    EXPECT_EQ(lh_str_view_get_char_from_end(&v, 4), 'a');
}

TEST(str_view_char_access, by_signed_offset)
{
    lh_str_view_t v = make("abcde");
    EXPECT_EQ(lh_str_view_get_char_by_offset(&v, 0), 'a');
    EXPECT_EQ(lh_str_view_get_char_by_offset(&v, 3), 'd');
}

/* -- mutation -------------------------------------------------------------- */

TEST(str_view_clear, resets_to_empty)
{
    lh_str_view_t v = make("hello");
    lh_str_view_clear(&v);
    EXPECT_TRUE(lh_str_view_is_empty(&v));
}

TEST(str_view_assign, copies_source_into_self)
{
    lh_str_view_t src = make("world");
    lh_str_view_t dst = make("hello");
    lh_str_view_assign(&dst, &src);
    EXPECT_TRUE(lh_str_view_equals(&dst, &src, lh_bool_false));
}

TEST(str_view_swap, exchanges_contents)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("world");
    lh_str_cptr a_data = lh_str_view_get_data(&a);
    lh_str_cptr b_data = lh_str_view_get_data(&b);

    lh_str_view_swap(&a, &b);

    EXPECT_EQ(lh_str_view_get_data(&a), b_data);
    EXPECT_EQ(lh_str_view_get_data(&b), a_data);
}

TEST(str_view_swap_and_clear, moves_other_into_self_clears_other)
{
    lh_str_view_t a = make("hello");
    lh_str_view_t b = make("world");
    lh_str_cptr b_data = lh_str_view_get_data(&b);

    lh_str_view_swap_and_clear(&a, &b);

    EXPECT_EQ(lh_str_view_get_data(&a), b_data);
    EXPECT_TRUE(lh_str_view_is_empty(&b));
}

/* -- death tests ----------------------------------------------------------- */

#if LH_TEST_EXPECT_DEATH_ENABLED

TEST(str_view_init_death, null_self)
{
    const lh_char_t s[] = {'a', lh_char_map_nul};
    LH_EXPECT_DEATH(lh_str_view_init(lh_null, s));
}

TEST(str_view_init_death, null_data)
{
    lh_str_view_t v;
    LH_EXPECT_DEATH(lh_str_view_init(&v, lh_null));
}

TEST(str_view_find_char_death, null_self)
{
    LH_EXPECT_DEATH(
        lh_str_view_find_char(lh_null, 'a'));
}

TEST(str_view_find_death, null_self)
{
    lh_str_view_t nd = make("x");
    LH_EXPECT_DEATH(
        lh_str_view_find(lh_null, &nd, lh_bool_false));
}

TEST(str_view_find_of_death, null_self)
{
    lh_str_view_t chars = make("ab");
    LH_EXPECT_DEATH(
        lh_str_view_find_of(lh_null, &chars));
}

TEST(str_view_equals_death, null_self)
{
    lh_str_view_t b = make("x");
    LH_EXPECT_DEATH(
        lh_str_view_equals(lh_null, &b, lh_bool_false));
}

#endif /* LH_TEST_EXPECT_DEATH_ENABLED */

TEST(str_view_make_from_offset, middle_part)
{
    const lh_str_view_t v = lh_str_view_lit("key=value");
    const lh_str_view_t key = lh::test::out(lh_str_view_from_offset, &v, 0, 3);
    const lh_str_view_t mid = lh::test::out(lh_str_view_from_offset, &v, 3, 1);

    EXPECT_EQ(lh_str_view_get_size(&key), 3u);
    EXPECT_EQ(lh_str_view_get_data(&key), lh_str_view_get_data(&v));
    EXPECT_EQ(lh_str_view_get_first_char(&mid), '=');
}

TEST(str_view_make_tail, from_offset_to_end)
{
    const lh_str_view_t v = lh_str_view_lit("key=value");
    const lh_str_view_t value = lh::test::out(lh_str_view_tail, &v, 4);

    EXPECT_EQ(lh_str_view_get_size(&value), 5u);
    EXPECT_EQ(lh_str_view_get_first_char(&value), 'v');
    EXPECT_EQ(lh_str_view_get_end(&value), lh_str_view_get_end(&v));
}

TEST(str_view_make_tail, at_size_and_on_empty_is_empty)
{
    const lh_str_view_t v = lh_str_view_lit("abc");
    lh_str_view_t empty;

    lh_str_view_init_empty(lh_addr_of(empty));
    const lh_str_view_t at_end = lh::test::out(lh_str_view_tail, &v, 3);
    const lh_str_view_t of_empty = lh::test::out(lh_str_view_tail, &empty, 0);

    EXPECT_TRUE(lh_str_view_is_empty(&at_end));
    EXPECT_TRUE(lh_str_view_is_empty(&of_empty));
}

TEST(str_view_make, empty_string_is_empty)
{
    lh_str_view_t v;

    lh_str_view_init(lh_addr_of(v), "");

    EXPECT_TRUE(lh_str_view_is_empty(&v));
}

/* The runtime spelling of "" must agree with the literal spelling, so "present
   and empty" never depends on which spelling was used. Two "" literals need not
   share one address, so they agree by value: both present, both empty, no
   characters between the endpoints, and the same terminator at the start. */
TEST(str_view_make, empty_string_matches_the_literal_spelling)
{
    const lh_str_view_t lit = lh_str_view_lit("");

    lh_str_view_t v;
    lh_str_view_init(lh_addr_of(v), "");

    ASSERT_NE(lh_str_view_get_data(&v), lh_null);
    ASSERT_NE(lh_str_view_get_data(&lit), lh_null);
    EXPECT_TRUE(lh_str_view_is_empty(&v));
    EXPECT_TRUE(lh_str_view_is_empty(&lit));
    EXPECT_EQ(lh_str_view_get_size(&v), lh_str_view_get_size(&lit));
    EXPECT_EQ(lh_str_view_get_end(&v) - lh_str_view_get_begin(&v),
              lh_str_view_get_end(&lit) - lh_str_view_get_begin(&lit));
    EXPECT_EQ(lh_str_view_get_data(&v)[0], lh_str_view_get_data(&lit)[0]);
}

TEST(str_view_skip_bom, drops_leading_mark)
{
    lh_str_view_t v = lh_str_view_lit("\xEF\xBB\xBFkey");
    lh_str_view_skip_bom(&v);

    EXPECT_EQ(lh_str_view_get_size(&v), 3u);
    EXPECT_EQ(lh_str_view_get_first_char(&v), 'k');
}

TEST(str_view_skip_bom, leaves_text_without_mark)
{
    lh_str_view_t v = lh_str_view_lit("key\xEF\xBB\xBF");
    lh_str_view_t partial = lh_str_view_lit("\xEF\xBBkey");
    lh_str_view_t empty = lh_str_view_empty();

    lh_str_view_skip_bom(&v);
    lh_str_view_skip_bom(&partial);
    lh_str_view_skip_bom(&empty);

    EXPECT_EQ(lh_str_view_get_size(&v), 6u);
    EXPECT_EQ(lh_str_view_get_size(&partial), 5u);
    EXPECT_TRUE(lh_str_view_is_empty(&empty));
}

TEST(str_view_skip_bom, only_mark_leaves_empty)
{
    lh_str_view_t v = lh_str_view_lit("\xEF\xBB\xBF");
    lh_str_view_skip_bom(&v);

    EXPECT_TRUE(lh_str_view_is_empty(&v));
}

TEST(str_view_contains_of, true_when_any_char_in_set)
{
    lh_str_view_t v = make("a]b");
    lh_str_view_t brackets = make("[]");
    lh_str_view_t vowels = make("eiou");
    EXPECT_TRUE(lh_str_view_contains_of(&v, &brackets));
    EXPECT_FALSE(lh_str_view_contains_of(&v, &vowels));
}

TEST(str_view_trim, whitespace_only_becomes_empty)
{
    lh_str_view_t v = make(" \t\r\n ");
    lh_str_view_t w = make("  a b  ");

    lh_str_view_trim(&v);
    lh_str_view_trim(&w);
    EXPECT_TRUE(lh_str_view_is_empty(&v));
    EXPECT_EQ(lh_str_view_get_size(&w), 3u);
}

TEST(str_view_get_whitespace, is_the_trim_set)
{
    const lh_str_view_t ws = lh_str_view_get_whitespace();
    lh_str_view_t line = make("\t key");

    EXPECT_EQ(lh_str_view_get_size(&ws), lh_str_ptr_get_whitespace_size());
    EXPECT_EQ(lh_str_view_get_data(&ws), lh_str_ptr_get_whitespace());
    EXPECT_EQ(lh_str_view_find_not_of(&line, &ws), 2u);
}

TEST(str_view_trim, strips_vertical_tab_and_form_feed)
{
    lh_str_view_t v = make("\v\fkey\f\v");

    lh_str_view_trim(&v);
    EXPECT_EQ(lh_str_view_get_size(&v), 3u);
    EXPECT_EQ(lh_str_view_get_first_char(&v), 'k');
}

TEST(str_view_find_in, gives_the_index_of_the_first_equal_view)
{
    const lh_str_view_t list[] = {lh_str_view_lit("br"), lh_str_view_lit("meta"),
                                  lh_str_view_lit("br")};
    const lh_str_view_t meta = lh_str_view_lit("META");
    const lh_str_view_t br = lh_str_view_lit("br");
    const lh_str_view_t b = lh_str_view_lit("b");

    EXPECT_EQ(lh_str_view_find_in(&br, list, 3U, lh_bool_false), 0u);
    EXPECT_EQ(lh_str_view_find_in(&meta, list, 3U, lh_bool_false), LH_STR_VIEW_INVALID);
    EXPECT_EQ(lh_str_view_find_in(&meta, list, 3U, lh_bool_true), 1u);
    EXPECT_EQ(lh_str_view_find_in(&b, list, 3U, lh_bool_true), LH_STR_VIEW_INVALID);
    EXPECT_EQ(lh_str_view_find_in(&br, list, 0U, lh_bool_false), LH_STR_VIEW_INVALID);
}

#if LH_TEST_EXPECT_DEATH_ENABLED
TEST(str_view_make_tail_death, offset_past_end)
{
    const lh_str_view_t v = lh_str_view_lit("abc");
    LH_EXPECT_DEATH(lh::test::out(lh_str_view_tail, &v, 4));
}
#endif /* LH_TEST_EXPECT_DEATH_ENABLED */

} // namespace
