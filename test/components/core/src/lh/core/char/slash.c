#include <lh/core/char/slash.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
char_is_slash_accepts_solidus(lh_test_t *test)
{
    lh_test_check(test, lh_char_is_slash(lh_char_map_slash));
}

lh_void
char_is_slash_rejects_backslash_and_other(lh_test_t *test)
{
    lh_test_check(test, !lh_char_is_slash(lh_char_map_backslash));
    lh_test_check(test, !lh_char_is_slash(lh_char_map_period));
    lh_test_check(test, !lh_char_is_slash('a'));
}

lh_void
char_is_backslash_accepts_reverse_solidus(lh_test_t *test)
{
    lh_test_check(test, lh_char_is_backslash(lh_char_map_backslash));
}

lh_void
char_is_backslash_rejects_slash_and_other(lh_test_t *test)
{
    lh_test_check(test, !lh_char_is_backslash(lh_char_map_slash));
    lh_test_check(test, !lh_char_is_backslash(lh_char_map_period));
    lh_test_check(test, !lh_char_is_backslash('a'));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_is_slash, accepts_solidus),
    lh_test_entry_of(char_is_slash, rejects_backslash_and_other),
    lh_test_entry_of(char_is_backslash, accepts_reverse_solidus),
    lh_test_entry_of(char_is_backslash, rejects_slash_and_other),
};

const lh_test_list_t lh_core_char_slash_tests = lh_test_list_initializer(entries);
