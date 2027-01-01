/**
 * @file check.c
 * @brief The checks of integers, texts and bytes; broken.c has those that fail.
 */

#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
test_check_integers_are_numbers_whatever_their_signs(lh_test_t *test)
{
    lh_test_check_eq(test, 7, 7U);
    lh_test_check_ne(test, -1, ~0U);
    lh_test_check_lt(test, -1, 0U);
    lh_test_check_gt(test, 0U, -1);
    lh_test_check_le(test, -1, ~0ULL);
    lh_test_check_ge(test, ~0ULL, -1);
}

lh_void
test_check_arguments_are_evaluated_once(lh_test_t *test)
{
    int calls = 0;

    lh_test_check_eq(test, ++calls, 1);
    lh_test_check(test, ++calls == 2);
    lh_test_require_eq(test, ++calls, 3);
    lh_test_require(test, ++calls == 4);
    lh_test_check_eq(test, calls, 4);
}

lh_void
test_check_characters_need_no_nul_and_bytes_may_be_one(lh_test_t *test)
{
    const lh_char_t text[] = {'a', 'b', 'c'};

    lh_test_check_chars_eq(test, text, 2U, "ab");
    lh_test_check_chars_eq(test, lh_null, 0U, "");
    lh_test_check_bytes_eq(test, "a\0b", "a\0b", 3U);
    lh_test_check_value_eq(test, lh_test_value_from_bytes(text, 3U), "abc");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_check, integers_are_numbers_whatever_their_signs),
    lh_test_entry_of(test_check, arguments_are_evaluated_once),
    lh_test_entry_of(test_check, characters_need_no_nul_and_bytes_may_be_one),
};

const lh_test_list_t lh_test_check_tests = lh_test_list_initializer(entries);
