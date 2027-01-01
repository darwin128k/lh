/**
 * @file value.c
 * @brief Values of a check: compared as numbers, addresses and texts, and printed.
 */

#include <limits.h>

#include <lh/test/list.h>
#include <lh/test/record.h>
#include <lh/test/string.h>
#include <lh/test/value.h>

/* Equality says the same from either side. */
lh_bool_t
test_value_equal(lh_test_t *test, lh_test_value_t left, lh_test_value_t right)
{
    const lh_bool_t result = lh_test_value_is_equal(&left, &right);

    lh_test_check_eq(test, result, lh_test_value_is_equal(&right, &left));
    return result;
}

lh_bool_t
test_value_less(lh_test_value_t left, lh_test_value_t right)
{
    return lh_test_value_is_less(&left, &right);
}

lh_test_string_t
test_value_written(lh_test_t *test, lh_test_value_t value)
{
    lh_char_t text[LH_TEST_STRING_CAPACITY];
    lh_test_record_t record;

    lh_test_record_init(&record, text, sizeof(text));
    lh_test_check(test, lh_test_value_write(&value, lh_test_record_get_writer(&record)));
    return lh_test_string_from_bytes(text, lh_test_record_get_size(&record));
}

lh_void
test_value_integers_of_one_sign_are_compared(lh_test_t *test)
{
    const lh_test_value_t minus = lh_test_value_from_sint(-5);
    const lh_test_value_t plus = lh_test_value_from_sint(3);

    lh_test_check(test, test_value_equal(test, minus, lh_test_value_from_sint(-5)));
    lh_test_check(test, test_value_less(minus, plus));
    lh_test_check(test, !test_value_less(plus, minus));
    lh_test_check(test,
                  test_value_less(lh_test_value_from_uint(1), lh_test_value_from_uint(~0ULL)));
}

lh_void
test_value_integers_of_different_signs_are_compared_as_numbers(lh_test_t *test)
{
    const lh_test_value_t minus = lh_test_value_from_sint(-1);
    const lh_test_value_t largest = lh_test_value_from_uint(~0ULL);

    lh_test_check(test,
                  test_value_equal(test, lh_test_value_from_sint(7), lh_test_value_from_uint(7)));
    lh_test_check(test, !test_value_equal(test, minus, largest));
    lh_test_check(test, test_value_less(minus, lh_test_value_from_uint(0)));
    lh_test_check(test, !test_value_less(largest, minus));
    lh_test_check(test, test_value_less(lh_test_value_from_uint(6), lh_test_value_from_sint(7)));
}

lh_void
test_value_texts_are_compared_by_their_characters(lh_test_t *test)
{
    const lh_char_t copy[] = "abc";
    const lh_test_value_t abc = lh_test_value_from_text("abc");
    const lh_test_value_t ab = lh_test_value_from_text("ab");

    lh_test_check(test, test_value_equal(test, abc, lh_test_value_from_text(copy)));
    lh_test_check(test, !test_value_equal(test, abc, ab));
    lh_test_check(test, test_value_less(ab, abc));
    lh_test_check(test,
                  test_value_less(lh_test_value_from_text("z"), lh_test_value_from_text("\xff")));
}

lh_void
test_value_a_null_text_equals_only_a_null_text(lh_test_t *test)
{
    const lh_test_value_t none = lh_test_value_from_text(lh_null);
    const lh_test_value_t empty = lh_test_value_from_text("");

    lh_test_check(test, test_value_equal(test, none, none));
    lh_test_check(test, !test_value_equal(test, none, empty));
    lh_test_check(test, test_value_less(none, empty));
    lh_test_check(test, !test_value_less(none, none));
}

lh_void
test_value_bytes_are_compared_over_a_nul(lh_test_t *test)
{
    const lh_test_value_t left = lh_test_value_from_bytes("a\0b", 3U);

    lh_test_check(test, test_value_equal(test, left, lh_test_value_from_bytes("a\0b", 3U)));
    lh_test_check(test, !test_value_equal(test, left, lh_test_value_from_bytes("a\0c", 3U)));
    lh_test_check(test, !test_value_equal(test, left, lh_test_value_from_bytes("a\0b", 2U)));
    lh_test_check(test, test_value_equal(test, lh_test_value_from_bytes(lh_null, 0U),
                                         lh_test_value_from_bytes("", 0U)));
    lh_test_check(test, test_value_less(lh_test_value_from_bytes("a\0b", 2U), left));
}

lh_void
test_value_addresses_are_compared_by_position(lh_test_t *test)
{
    const int numbers[2] = {1, 1};
    const lh_test_value_t first = lh_test_value_from_ptr(numbers);
    const lh_test_value_t second = lh_test_value_from_ptr(numbers + 1);

    lh_test_check(test, test_value_equal(test, first, first));
    lh_test_check(test, !test_value_equal(test, first, second));
    lh_test_check(test, test_value_less(first, second));
}

lh_void
test_value_different_families_are_never_equal(lh_test_t *test)
{
    const lh_test_value_t address = lh_test_value_from_ptr(lh_null);

    lh_test_check(test, !test_value_equal(test, lh_test_value_from_uint(0), address));
    lh_test_check(test, !test_value_equal(test, address, lh_test_value_from_text(lh_null)));
    lh_test_check(test, !test_value_less(lh_test_value_from_sint(0), lh_test_value_from_text("a")));
}

/* A type without a family was compared by its owner: here it is only a text to show. */
lh_void
test_value_another_type_equals_nothing(lh_test_t *test)
{
    const lh_test_value_t other = lh_test_value_from_other("0.5");

    lh_test_check(test, !test_value_equal(test, other, other));
    lh_test_check(test, !test_value_less(other, other));
}

lh_void
test_value_is_written_for_a_reader(lh_test_t *test)
{
    const lh_test_string_t address = test_value_written(test, lh_test_value_from_ptr(lh_null));

    lh_test_check_string_eq(test, test_value_written(test, lh_test_value_from_sint(LLONG_MIN)),
                            "-9223372036854775808");
    lh_test_check_string_eq(test, test_value_written(test, lh_test_value_from_uint(~0ULL)),
                            "18446744073709551615");
    lh_test_check_string_eq(test, test_value_written(test, lh_test_value_from_text("a b")),
                            "\"a b\"");
    lh_test_check_string_eq(test, test_value_written(test, lh_test_value_from_text(lh_null)),
                            "(null)");
    lh_test_check_string_eq(test, test_value_written(test, lh_test_value_from_other("0.5")), "0.5");
    lh_test_check_string_eq(test,
                            test_value_written(test, lh_test_value_from_bytes("a\0\n\xff", 4U)),
                            "\"a\\x00\\x0a\\xff\"");
    lh_test_check_chars_eq(test, address.data, 2U, "0x");
}

lh_void
test_value_a_text_longer_than_the_print_buffer_is_written_whole(lh_test_t *test)
{
    const lh_test_string_t text = lh_test_string_from_char('x', 3U * LH_IO_WRITER_PRINT_CAPACITY);
    lh_test_string_t quoted = lh_test_string_from("\"");

    lh_test_string_append_string(&quoted, text);
    lh_test_string_append(&quoted, "\"");
    lh_test_check_strings_eq(test, test_value_written(test, lh_test_value_from_text(text.data)),
                             quoted);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_value, integers_of_one_sign_are_compared),
    lh_test_entry_of(test_value, integers_of_different_signs_are_compared_as_numbers),
    lh_test_entry_of(test_value, texts_are_compared_by_their_characters),
    lh_test_entry_of(test_value, a_null_text_equals_only_a_null_text),
    lh_test_entry_of(test_value, bytes_are_compared_over_a_nul),
    lh_test_entry_of(test_value, addresses_are_compared_by_position),
    lh_test_entry_of(test_value, different_families_are_never_equal),
    lh_test_entry_of(test_value, another_type_equals_nothing),
    lh_test_entry_of(test_value, is_written_for_a_reader),
    lh_test_entry_of(test_value, a_text_longer_than_the_print_buffer_is_written_whole),
};

const lh_test_list_t lh_test_value_tests = lh_test_list_initializer(entries);
