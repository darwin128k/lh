/**
 * @file string.c
 * @brief A text with its own room: put together, compared, and cut when it is too long.
 */

#include <limits.h>

#include <lh/core/str/lit.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
test_string_is_put_together_from_every_source(lh_test_t *test)
{
    lh_test_string_t text = lh_test_string_from("a");

    lh_test_string_append(&text, "bc");
    lh_test_string_append_char(&text, '-');
    lh_test_string_append_bytes(&text, "xyz", 2U);
    lh_test_string_append_string(&text, lh_test_string_from_char('!', 3U));
    lh_test_check_string_eq(test, text, "abc-xy!!!");
    lh_test_check_eq(test, text.size, 9U);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_str_view_lit("view")), "view");
    lh_test_string_clear(&text);
    lh_test_check_string_eq(test, text, "");
    lh_test_check_string_eq(test, lh_test_string_from(lh_null), "");
}

lh_void
test_string_a_number_is_written_whole(lh_test_t *test)
{
    lh_test_string_t text = lh_test_string_from("");

    lh_test_string_append_number(&text, 0);
    lh_test_string_append_char(&text, ' ');
    lh_test_string_append_number(&text, LLONG_MIN);
    lh_test_string_append_char(&text, ' ');
    lh_test_string_append_number(&text, LLONG_MAX);
    lh_test_check_string_eq(test, text, "0 -9223372036854775808 9223372036854775807");
}

lh_void
test_string_a_nul_is_a_character_like_another(lh_test_t *test)
{
    const lh_test_string_t left = lh_test_string_from_bytes("a\0b", 3U);
    const lh_test_string_t right = lh_test_string_from_bytes("a\0c", 3U);

    lh_test_check_eq(test, left.size, 3U);
    lh_test_check(test, lh_test_string_is_equal(&left, &left));
    lh_test_check(test, !lh_test_string_is_equal(&left, &right));
}

/* What does not fit is gone, so a text that lost something equals nothing. */
lh_void
test_string_a_cut_text_equals_nothing(lh_test_t *test)
{
    lh_test_string_t text = lh_test_string_from_char('x', LH_TEST_STRING_CAPACITY - 1U);

    lh_test_check(test, !text.cut);
    lh_test_check(test, lh_test_string_is_equal(&text, &text));
    lh_test_string_append_char(&text, 'x');
    lh_test_check(test, text.cut);
    lh_test_check_eq(test, text.size, LH_TEST_STRING_CAPACITY - 1U);
    lh_test_check_eq(test, text.data[text.size], '\0');
    lh_test_check(test, !lh_test_string_is_equal(&text, &text));

    lh_test_string_t whole = lh_test_string_from("");

    lh_test_string_append_string(&whole, text);
    lh_test_check(test, whole.cut);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_string, is_put_together_from_every_source),
    lh_test_entry_of(test_string, a_number_is_written_whole),
    lh_test_entry_of(test_string, a_nul_is_a_character_like_another),
    lh_test_entry_of(test_string, a_cut_text_equals_nothing),
};

const lh_test_list_t lh_test_string_tests = lh_test_list_initializer(entries);
