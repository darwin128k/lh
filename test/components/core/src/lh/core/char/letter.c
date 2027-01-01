#include <lh/core/char/letter.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
char_is_upper_accepts_ascii_uppercase(lh_test_t *test)
{
    for (lh_char_t c = 'A'; c <= 'Z'; c++)
    {
        lh_test_check(test, lh_char_is_upper(c));
        lh_test_check(test, !lh_char_is_lower(c));
    }
}

lh_void
char_is_lower_accepts_ascii_lowercase(lh_test_t *test)
{
    for (lh_char_t c = 'a'; c <= 'z'; c++)
    {
        lh_test_check(test, lh_char_is_lower(c));
        lh_test_check(test, !lh_char_is_upper(c));
    }
}

lh_void
char_is_letter_accepts_ascii_letters(lh_test_t *test)
{
    for (lh_char_t c = 'A'; c <= 'Z'; c++)
    {
        lh_test_check(test, lh_char_is_letter(c));
    }
    for (lh_char_t c = 'a'; c <= 'z'; c++)
    {
        lh_test_check(test, lh_char_is_letter(c));
    }
}

lh_void
char_is_letter_rejects_non_letters(lh_test_t *test)
{
    lh_test_check(test, !lh_char_is_upper('0'));
    lh_test_check(test, !lh_char_is_lower('0'));
    lh_test_check(test, !lh_char_is_letter('0'));
    lh_test_check(test, !lh_char_is_letter('9'));
    lh_test_check(test, !lh_char_is_letter('@'));
    lh_test_check(test, !lh_char_is_letter('['));
    lh_test_check(test, !lh_char_is_letter('`'));
    lh_test_check(test, !lh_char_is_letter('{'));
    lh_test_check(test, !lh_char_is_letter(' '));
    lh_test_check(test, !lh_char_is_letter(':'));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_is_upper, accepts_ascii_uppercase),
    lh_test_entry_of(char_is_lower, accepts_ascii_lowercase),
    lh_test_entry_of(char_is_letter, accepts_ascii_letters),
    lh_test_entry_of(char_is_letter, rejects_non_letters),
};

const lh_test_list_t lh_core_char_letter_tests = lh_test_list_initializer(entries);
