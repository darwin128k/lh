#include <lh/core/char/dot.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
char_is_dot_accepts_period(lh_test_t *test)
{
    lh_test_check(test, lh_char_is_dot(lh_char_map_period));
}

lh_void
char_is_dot_rejects_other_chars(lh_test_t *test)
{
    lh_test_check(test, !lh_char_is_dot(lh_char_map_nul));
    lh_test_check(test, !lh_char_is_dot('a'));
    lh_test_check(test, !lh_char_is_dot('/'));
    lh_test_check(test, !lh_char_is_dot('\\'));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_is_dot, accepts_period),
    lh_test_entry_of(char_is_dot, rejects_other_chars),
};

const lh_test_list_t lh_core_char_dot_tests = lh_test_list_initializer(entries);
