#include <lh/core/util/char/case/map.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_char_t
byte(int v)
{
    return (lh_char_t)((unsigned char)v);
}

lh_void
char_to_lower_maps_ascii_letters_and_leaves_the_rest(lh_test_t *test)
{
    for (int c = 0; c < 128; ++c)
    {
        const int want = (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
        lh_test_at(test, c);
        lh_test_check_eq(test, lh_char_to_lower(byte(c)), byte(want));
    }
}

lh_void
char_to_upper_maps_ascii_letters_and_leaves_the_rest(lh_test_t *test)
{
    for (int c = 0; c < 128; ++c)
    {
        const int want = (c >= 'a' && c <= 'z') ? c - ('a' - 'A') : c;
        lh_test_at(test, c);
        lh_test_check_eq(test, lh_char_to_upper(byte(c)), byte(want));
    }
}

lh_void
char_to_lower_maps_latin1_capitals(lh_test_t *test)
{
    lh_test_check_eq(test, lh_char_to_lower(byte(0xC0)), byte(0xE0)); /* A WITH GRAVE */
    lh_test_check_eq(test, lh_char_to_lower(byte(0xDE)), byte(0xFE)); /* THORN */
    lh_test_check_eq(test, lh_char_to_lower(byte(0xD7)), byte(0xD7)); /* MULTIPLICATION SIGN */
    lh_test_check_eq(test, lh_char_to_lower(byte(0xE0)), byte(0xE0)); /* already lower */
    lh_test_check_eq(test, lh_char_to_lower(byte(0x80)), byte(0x80));
}

lh_void
char_to_upper_maps_latin1_smalls_that_stay_in_one_byte(lh_test_t *test)
{
    lh_test_check_eq(test, lh_char_to_upper(byte(0xE0)), byte(0xC0));
    lh_test_check_eq(test, lh_char_to_upper(byte(0xFE)), byte(0xDE));
    lh_test_check_eq(test, lh_char_to_upper(byte(0xF7)), byte(0xF7)); /* DIVISION SIGN */
    lh_test_check_eq(test, lh_char_to_upper(byte(0xFF)), byte(0xFF)); /* Y WITH DIAERESIS: U+0178 */
    lh_test_check_eq(test, lh_char_to_upper(byte(0xB5)), byte(0xB5)); /* MICRO SIGN: U+039C */
}

lh_void
char_to_lower_nonascii_agrees_with_the_inline_form(lh_test_t *test)
{
    for (int c = 128; c < 256; ++c)
    {
        lh_test_at(test, c);
        lh_test_check_eq(test, lh_char_to_lower(byte(c)), lh_char_to_lower_nonascii(byte(c)));
        lh_test_at(test, c);
        lh_test_check_eq(test, lh_char_to_upper(byte(c)), lh_char_to_upper_nonascii(byte(c)));
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(char_to_lower, maps_ascii_letters_and_leaves_the_rest),
    lh_test_entry_of(char_to_upper, maps_ascii_letters_and_leaves_the_rest),
    lh_test_entry_of(char_to_lower, maps_latin1_capitals),
    lh_test_entry_of(char_to_upper, maps_latin1_smalls_that_stay_in_one_byte),
    lh_test_entry_of(char_to_lower, nonascii_agrees_with_the_inline_form),
};

const lh_test_list_t lh_core_util_char_case_map_tests = lh_test_list_initializer(entries);
