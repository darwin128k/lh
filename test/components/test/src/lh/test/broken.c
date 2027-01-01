/**
 * @file broken.c
 * @brief Tests that have to fail, every one of them.
 *
 * A check that cannot fail would pass everywhere and say nothing. broken.cmake runs each of
 * these alone and wants the exit code of a failure and the text it has for the name.
 */

#include <float.h>
#include <math.h>
#include <stdlib.h>

#include <lh/test/block.h>
#include <lh/test/death.h>
#include <lh/test/items.h>
#include <lh/test/list.h>
#include <lh/test/near.h>
#include <lh/test/record.h>
#include <lh/test/string.h>

/* The body went on behind a requirement: end with a code the script does not accept. */
#define BROKEN_NOT_REACHED() _Exit(99)

lh_void
broken_survive(lh_void)
{
}

lh_void
broken_check(lh_test_t *test)
{
    lh_test_check(test, 1 == 2);
}

lh_void
broken_check_never(lh_test_t *test)
{
    lh_test_check_never(test, "reached");
}

lh_void
broken_check_eq(lh_test_t *test)
{
    lh_test_check_eq(test, 1, 2);
}

lh_void
broken_check_eq_of_a_negative_and_the_largest(lh_test_t *test)
{
    lh_test_check_eq(test, -1, ~0ULL);
}

lh_void
broken_check_ne(lh_test_t *test)
{
    lh_test_check_ne(test, 2, 2U);
}

lh_void
broken_check_lt(lh_test_t *test)
{
    lh_test_check_lt(test, 2, 2);
}

lh_void
broken_check_lt_of_different_signs(lh_test_t *test)
{
    lh_test_check_lt(test, 0U, -1);
}

lh_void
broken_check_le(lh_test_t *test)
{
    lh_test_check_le(test, 3, 2);
}

lh_void
broken_check_gt(lh_test_t *test)
{
    lh_test_check_gt(test, 2, 2);
}

lh_void
broken_check_ge(lh_test_t *test)
{
    lh_test_check_ge(test, 1, 2U);
}

lh_void
broken_check_text_eq(lh_test_t *test)
{
    lh_test_check_text_eq(test, "a", "b");
}

lh_void
broken_check_text_eq_of_the_longer(lh_test_t *test)
{
    lh_test_check_text_eq(test, "a", "ab");
}

lh_void
broken_check_text_eq_of_none(lh_test_t *test)
{
    lh_test_check_text_eq(test, "", lh_null);
}

lh_void
broken_check_chars_eq(lh_test_t *test)
{
    lh_test_check_chars_eq(test, "abc", 2U, "abc");
}

lh_void
broken_check_value_eq(lh_test_t *test)
{
    lh_test_check_value_eq(test, lh_test_value_from_bytes("abc", 3U), "abd");
}

lh_void
broken_check_bytes_eq(lh_test_t *test)
{
    lh_test_check_bytes_eq(test, "a\0b", "a\0c", 3U);
}

lh_void
broken_check_near(lh_test_t *test)
{
    lh_test_check_near(test, 1.0, 1.2, 0.1);
}

lh_void
broken_check_near_of_a_nan(lh_test_t *test)
{
    lh_test_check_near(test, nan(""), 1.0, 10.0);
}

lh_void
broken_check_float_eq(lh_test_t *test)
{
    lh_test_check_float_eq(test, 1.0f, 1.0f + 5.0f * FLT_EPSILON);
}

lh_void
broken_check_float_eq_of_nans(lh_test_t *test)
{
    lh_test_check_float_eq(test, nanf(""), nanf(""));
}

lh_void
broken_check_real_eq(lh_test_t *test)
{
    lh_test_check_real_eq(test, 0.5, 0.25);
}

lh_void
broken_check_real_ne(lh_test_t *test)
{
    lh_test_check_real_ne(test, 0.5, 0.5);
}

lh_void
broken_check_real_lt(lh_test_t *test)
{
    lh_test_check_real_lt(test, 0.5, 0.5);
}

lh_void
broken_check_real_le_of_a_nan(lh_test_t *test)
{
    lh_test_check_real_le(test, nan(""), 1.0);
}

lh_void
broken_check_real_gt(lh_test_t *test)
{
    lh_test_check_real_gt(test, 0.5, 0.5);
}

lh_void
broken_check_real_ge_of_a_nan(lh_test_t *test)
{
    lh_test_check_real_ge(test, nan(""), 1.0);
}

lh_void
broken_check_items_eq(lh_test_t *test)
{
    static const int numbers[] = {1, 2, 3};

    lh_test_check_items_eq(test, numbers, 3U, int, 1, 5, 3);
}

lh_void
broken_check_items_eq_of_the_shorter(lh_test_t *test)
{
    static const int numbers[] = {1, 2, 3};

    lh_test_check_items_eq(test, numbers, 2U, int, 1, 2, 3);
}

lh_void
broken_check_string_eq(lh_test_t *test)
{
    lh_test_check_string_eq(test, lh_test_string_from("a"), "b");
}

lh_void
broken_check_strings_eq_over_a_nul(lh_test_t *test)
{
    lh_test_check_strings_eq(test, lh_test_string_from_bytes("a\0b", 3U),
                             lh_test_string_from_bytes("a\0c", 3U));
}

lh_void
broken_check_strings_eq_of_two_cut_ones(lh_test_t *test)
{
    const lh_test_string_t text = lh_test_string_from_char('x', LH_TEST_STRING_CAPACITY);

    lh_test_check_strings_eq(test, text, text);
}

lh_void
broken_check_block_eq(lh_test_t *test)
{
    lh_test_check_block_eq(test, lh_test_block_of(1U, 2U), lh_test_block_of(1U, 3U));
}

lh_void
broken_check_block_eq_of_two_cut_ones(lh_test_t *test)
{
    const lh_test_block_t block = lh_test_block_from_byte(1U, LH_TEST_BLOCK_CAPACITY + 1U);

    lh_test_check_block_eq(test, block, block);
}

lh_void
broken_check_record(lh_test_t *test)
{
    lh_char_t text[8];
    lh_test_record_t record;

    lh_test_record_init(&record, text, sizeof(text));
    lh_test_check_record(test, &record, "a");
}

lh_void
broken_one_of_many(lh_test_t *test)
{
    for (int i = 0; i < 100; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_ne(test, i, 57);
    }
}

lh_void
broken_at_a_text(lh_test_t *test)
{
    lh_test_at_text(test, "outer");
    lh_test_check(test, lh_bool_false);
}

lh_void
broken_at_a_real(lh_test_t *test)
{
    lh_test_at_real(test, 0.5);
    lh_test_check(test, lh_bool_false);
}

lh_void
broken_require_leaves(lh_test_t *test)
{
    lh_test_require(test, 1 == 2);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_eq_leaves(lh_test_t *test)
{
    lh_test_require_eq(test, 1, 2);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_ne_leaves(lh_test_t *test)
{
    lh_test_require_ne(test, 1, 1);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_lt_leaves(lh_test_t *test)
{
    lh_test_require_lt(test, 1, 1);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_le_leaves(lh_test_t *test)
{
    lh_test_require_le(test, 1, 0);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_gt_leaves(lh_test_t *test)
{
    lh_test_require_gt(test, 1, 1);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_ge_leaves(lh_test_t *test)
{
    lh_test_require_ge(test, 0, 1);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_near_leaves(lh_test_t *test)
{
    lh_test_require_near(test, 0, 1, 0.5);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_real_eq_leaves(lh_test_t *test)
{
    lh_test_require_real_eq(test, 0.5, 1.0);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_real_ne_leaves(lh_test_t *test)
{
    lh_test_require_real_ne(test, 0.5, 0.5);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_real_lt_leaves(lh_test_t *test)
{
    lh_test_require_real_lt(test, 0.5, 0.5);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_real_le_leaves(lh_test_t *test)
{
    lh_test_require_real_le(test, 1.0, 0.5);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_real_gt_leaves(lh_test_t *test)
{
    lh_test_require_real_gt(test, 0.5, 0.5);
    BROKEN_NOT_REACHED();
}

lh_void
broken_require_real_ge_leaves(lh_test_t *test)
{
    lh_test_require_real_ge(test, 0.5, 1.0);
    BROKEN_NOT_REACHED();
}

lh_void
broken_in_an_else(lh_test_t *test)
{
    if (test == lh_null)
    {
        lh_test_check(test, lh_bool_true);
    }
    else
    {
        lh_test_check(test, lh_bool_false);
    }
}

lh_void
broken_skipped_after_a_failure(lh_test_t *test)
{
    lh_test_check(test, lh_bool_false);
    lh_test_skip(test, "too late");
}

#if LH_TEST_HAS_DEATH

lh_void
broken_death_of_a_statement_that_comes_back(lh_test_t *test)
{
    lh_test_check_death(test, broken_survive());
}

lh_void
broken_death_without_the_text(lh_test_t *test)
{
    lh_test_check_death_with(test, abort(), "never written");
}

lh_void
broken_death_of_the_second(lh_test_t *test)
{
    lh_test_check_death(test, abort());
    lh_test_check_death(test, broken_survive());
    lh_test_check_death(test, abort());
}

#endif /* LH_TEST_HAS_DEATH */

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(broken, check),
    lh_test_entry_of(broken, check_never),
    lh_test_entry_of(broken, check_eq),
    lh_test_entry_of(broken, check_eq_of_a_negative_and_the_largest),
    lh_test_entry_of(broken, check_ne),
    lh_test_entry_of(broken, check_lt),
    lh_test_entry_of(broken, check_lt_of_different_signs),
    lh_test_entry_of(broken, check_le),
    lh_test_entry_of(broken, check_gt),
    lh_test_entry_of(broken, check_ge),
    lh_test_entry_of(broken, check_text_eq),
    lh_test_entry_of(broken, check_text_eq_of_the_longer),
    lh_test_entry_of(broken, check_text_eq_of_none),
    lh_test_entry_of(broken, check_chars_eq),
    lh_test_entry_of(broken, check_value_eq),
    lh_test_entry_of(broken, check_bytes_eq),
    lh_test_entry_of(broken, check_near),
    lh_test_entry_of(broken, check_near_of_a_nan),
    lh_test_entry_of(broken, check_float_eq),
    lh_test_entry_of(broken, check_float_eq_of_nans),
    lh_test_entry_of(broken, check_real_eq),
    lh_test_entry_of(broken, check_real_ne),
    lh_test_entry_of(broken, check_real_lt),
    lh_test_entry_of(broken, check_real_le_of_a_nan),
    lh_test_entry_of(broken, check_real_gt),
    lh_test_entry_of(broken, check_real_ge_of_a_nan),
    lh_test_entry_of(broken, check_items_eq),
    lh_test_entry_of(broken, check_items_eq_of_the_shorter),
    lh_test_entry_of(broken, check_string_eq),
    lh_test_entry_of(broken, check_strings_eq_over_a_nul),
    lh_test_entry_of(broken, check_strings_eq_of_two_cut_ones),
    lh_test_entry_of(broken, check_block_eq),
    lh_test_entry_of(broken, check_block_eq_of_two_cut_ones),
    lh_test_entry_of(broken, check_record),
    lh_test_entry_of(broken, one_of_many),
    lh_test_entry_of(broken, at_a_text),
    lh_test_entry_of(broken, at_a_real),
    lh_test_entry_of(broken, require_leaves),
    lh_test_entry_of(broken, require_eq_leaves),
    lh_test_entry_of(broken, require_ne_leaves),
    lh_test_entry_of(broken, require_lt_leaves),
    lh_test_entry_of(broken, require_le_leaves),
    lh_test_entry_of(broken, require_gt_leaves),
    lh_test_entry_of(broken, require_ge_leaves),
    lh_test_entry_of(broken, require_near_leaves),
    lh_test_entry_of(broken, require_real_eq_leaves),
    lh_test_entry_of(broken, require_real_ne_leaves),
    lh_test_entry_of(broken, require_real_lt_leaves),
    lh_test_entry_of(broken, require_real_le_leaves),
    lh_test_entry_of(broken, require_real_gt_leaves),
    lh_test_entry_of(broken, require_real_ge_leaves),
    lh_test_entry_of(broken, in_an_else),
    lh_test_entry_of(broken, skipped_after_a_failure),
#if LH_TEST_HAS_DEATH
    lh_test_entry_of(broken, death_of_a_statement_that_comes_back),
    lh_test_entry_of(broken, death_without_the_text),
    lh_test_entry_of(broken, death_of_the_second),
#endif /* LH_TEST_HAS_DEATH */
};

const lh_test_list_t lh_test_broken_tests = lh_test_list_initializer(entries);
