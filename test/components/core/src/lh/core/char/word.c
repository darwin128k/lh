#include <lh/core/char/word.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
char_is_word_accepts_letters_digits_and_underscore(lh_test_t *test)
{
    lh_test_check(test, lh_char_is_word('a'));
    lh_test_check(test, lh_char_is_word('Z'));
    lh_test_check(test, lh_char_is_word('0'));
    lh_test_check(test, lh_char_is_word('9'));
    lh_test_check(test, lh_char_is_word(lh_char_map_underscore));
}

lh_void
char_is_word_rejects_other_chars(lh_test_t *test)
{
    lh_test_check(test, !lh_char_is_word(lh_char_map_nul));
    lh_test_check(test, !lh_char_is_word('-'));
    lh_test_check(test, !lh_char_is_word('.'));
    lh_test_check(test, !lh_char_is_word('{'));
    lh_test_check(test, !lh_char_is_word(' '));
    lh_test_check(test, !lh_char_is_word((lh_char_t)0xC3));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_is_word, accepts_letters_digits_and_underscore),
    lh_test_entry_of(char_is_word, rejects_other_chars),
};

const lh_test_list_t lh_core_char_word_tests = lh_test_list_initializer(entries);
