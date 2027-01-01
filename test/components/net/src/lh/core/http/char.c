#include <string.h>

#include <lh/core/http/char.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
http_is_token_char_letters_digits_and_the_rfc_symbols(lh_test_t *test)
{
    for (int c = 0; c < 256; ++c)
    {
        const lh_bool_t expected = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                                   (c >= '0' && c <= '9') ||
                                   (c != 0 && strchr("!#$%&'*+-.^_`|~", c) != lh_null);
        lh_test_at(test, c);
        lh_test_check_eq(test, lh_http_is_token_char((lh_char_t)c), expected);
    }
}

lh_void
http_is_target_char_visible_ascii_only(lh_test_t *test)
{
    for (int c = 0; c < 256; ++c)
    {
        lh_test_at(test, c);
        lh_test_check_eq(test, lh_http_is_target_char((lh_char_t)c), c >= 0x21 && c <= 0x7e);
    }
}

lh_void
http_is_field_char_tab_space_visible_and_non_ascii(lh_test_t *test)
{
    for (int c = 0; c < 256; ++c)
    {
        lh_test_at(test, c);
        lh_test_check_eq(test, lh_http_is_field_char((lh_char_t)c),
                         c == '\t' || (c >= 0x20 && c != 0x7f));
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_is_token_char, letters_digits_and_the_rfc_symbols),
    lh_test_entry_of(http_is_target_char, visible_ascii_only),
    lh_test_entry_of(http_is_field_char, tab_space_visible_and_non_ascii),
};

const lh_test_list_t lh_core_http_char_tests = lh_test_list_initializer(entries);
