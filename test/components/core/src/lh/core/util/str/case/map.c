#include <lh/core/util/str/case/map.h>
#include <lh/core/util/str/ptr.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
str_raw_to_lower_maps_prefix_in_place(lh_test_t *test)
{
    lh_char_t buf[] = {'H', 'i', '!', '\0'};
    lh_str_cptr end = lh_str_ptr_to_lower(buf, 3);
    lh_test_check_eq(test, end, buf + 3);
    lh_test_check_eq(test, buf[0], 'h');
    lh_test_check_eq(test, buf[1], 'i');
    lh_test_check_eq(test, buf[2], '!');
}

lh_void
str_raw_to_upper_maps_prefix_in_place(lh_test_t *test)
{
    lh_char_t buf[] = {'a', 'B', '\0'};
    lh_str_cptr end = lh_str_ptr_to_upper(buf, 2);
    lh_test_check_eq(test, end, buf + 2);
    lh_test_check_eq(test, buf[0], 'A');
    lh_test_check_eq(test, buf[1], 'B');
}

lh_void
str_raw_to_lower_zero_length_is_no_op(lh_test_t *test)
{
    lh_char_t buf[] = {'X', 'Y', '\0'};
    lh_str_cptr end = lh_str_ptr_to_lower(buf, 0);
    lh_test_check_eq(test, end, buf);
    lh_test_check_eq(test, buf[0], 'X');
}

lh_void
str_raw_to_lower_upper_ascii_roundtrip(lh_test_t *test)
{
    lh_char_t buf[] = {'M', '\0'};
    lh_str_ptr_to_lower(buf, 1);
    lh_test_check_eq(test, buf[0], 'm');
    lh_str_ptr_to_upper(buf, 1);
    lh_test_check_eq(test, buf[0], 'M');
}

lh_void
str_raw_to_lower_upper_digits_unchanged(lh_test_t *test)
{
    lh_char_t buf[] = {'1', 'a', 'B', '\0'};
    lh_str_ptr_to_lower(buf, 3);
    lh_test_check_eq(test, buf[0], '1');
    lh_test_check_eq(test, buf[1], 'a');
    lh_test_check_eq(test, buf[2], 'b');
    lh_str_ptr_to_upper(buf, 3);
    lh_test_check_eq(test, buf[0], '1');
    lh_test_check_eq(test, buf[1], 'A');
    lh_test_check_eq(test, buf[2], 'B');
}

lh_void
str_raw_to_lower_latin1_capital_letters_to_lower(lh_test_t *test)
{
    lh_char_t buf[] = {'\xC0', '\xC1', '\xD6', '\0'}; // À Á Ö
    lh_str_ptr_to_lower(buf, 3);
    lh_test_check_eq(test, (unsigned char)buf[0], 224U); // à
    lh_test_check_eq(test, (unsigned char)buf[1], 225U); // á
    lh_test_check_eq(test, (unsigned char)buf[2], 246U); // ö
}

lh_void
str_raw_to_upper_latin1_small_letters_to_upper(lh_test_t *test)
{
    lh_char_t buf[] = {'\xE0', '\xE1', '\xF6', '\0'}; // à á ö
    lh_str_ptr_to_upper(buf, 3);
    lh_test_check_eq(test, (unsigned char)buf[0], 192U);
    lh_test_check_eq(test, (unsigned char)buf[1], 193U);
    lh_test_check_eq(test, (unsigned char)buf[2], 214U);
}

lh_void
str_raw_to_lower_death_null_buffer(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_ptr_to_lower(lh_null, 0));
}

lh_void
str_raw_to_upper_death_null_buffer(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_str_ptr_to_upper(lh_null, 0));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_raw_to_lower, maps_prefix_in_place),
    lh_test_entry_of(str_raw_to_upper, maps_prefix_in_place),
    lh_test_entry_of(str_raw_to_lower, zero_length_is_no_op),
    lh_test_entry_of(str_raw_to_lower_upper, ascii_roundtrip),
    lh_test_entry_of(str_raw_to_lower_upper, digits_unchanged),
    lh_test_entry_of(str_raw_to_lower, latin1_capital_letters_to_lower),
    lh_test_entry_of(str_raw_to_upper, latin1_small_letters_to_upper),
    lh_test_entry_of(str_raw_to_lower_death, null_buffer),
    lh_test_entry_of(str_raw_to_upper_death, null_buffer),
};

const lh_test_list_t lh_core_util_str_case_map_tests = lh_test_list_initializer(entries);
