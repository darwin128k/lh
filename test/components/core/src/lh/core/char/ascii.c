#include <lh/core/char/ascii.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
char_is_ascii_every_byte_up_to_del(lh_test_t *test)
{
    for (int c = 0; c <= 0x7F; ++c)
    {
        lh_test_at(test, c);
        lh_test_check(test, lh_char_is_ascii((lh_char_t)c));
    }
}

lh_void
char_is_ascii_no_byte_from_0x80(lh_test_t *test)
{
    for (int c = 0x80; c <= 0xFF; ++c)
    {
        lh_test_at(test, c);
        lh_test_check(test, !lh_char_is_ascii((lh_char_t)c));
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_is_ascii, every_byte_up_to_del),
    lh_test_entry_of(char_is_ascii, no_byte_from_0x80),
};

const lh_test_list_t lh_core_char_ascii_tests = lh_test_list_initializer(entries);
