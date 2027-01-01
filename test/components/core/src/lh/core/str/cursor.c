/**
 * @file cursor.c
 * @brief ::lh_str_cursor_t: position, peeking, moving and matching in a borrowed text.
 */

#include <lh/core/str/cursor.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
text_of(lh_str_view_t view)
{
    return lh_test_string_from_bytes(lh_str_view_get_data(&view), lh_str_view_get_size(&view));
}

lh_void
str_cursor_init_starts_at_the_first_character(lh_test_t *test)
{
    lh_str_cursor_t cursor;

    lh_str_cursor_init(&cursor, lh_str_view_lit("ab"));
    lh_test_check_eq(test, lh_str_cursor_get_pos(&cursor), 0U);
    lh_test_check_eq(test, lh_str_cursor_get_left(&cursor), 2U);
    lh_test_check(test, !lh_str_cursor_is_end(&cursor));
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), 'a');
    lh_test_check_eq(test, lh_str_cursor_peek(&cursor, 1U), 'b');
    lh_test_check_eq(test, lh_str_cursor_peek(&cursor, 2U), '\0');
}

lh_void
str_cursor_advance_stops_at_the_end(lh_test_t *test)
{
    lh_str_cursor_t cursor;

    lh_str_cursor_init(&cursor, lh_str_view_lit("abc"));
    lh_str_cursor_advance(&cursor, 2U);
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), 'c');
    lh_str_cursor_advance(&cursor, 10U);
    lh_test_check_eq(test, lh_str_cursor_get_pos(&cursor), 3U);
    lh_test_check(test, lh_str_cursor_is_end(&cursor));
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), '\0');
}

lh_void
str_cursor_rest_and_since_are_views_of_the_text(lh_test_t *test)
{
    lh_str_cursor_t cursor;

    lh_str_cursor_init(&cursor, lh_str_view_lit("key=value"));
    lh_str_cursor_advance(&cursor, 4U);
    lh_str_view_t view;
    lh_str_cursor_get_rest(&cursor, &view);
    lh_test_check_string_eq(test, text_of(view), "value");
    lh_str_cursor_get_since(&cursor, 0U, &view);
    lh_test_check_string_eq(test, text_of(view), "key=");
    lh_str_cursor_get_since(&cursor, 4U, &view);
    lh_test_check_string_eq(test, text_of(view), "");
}

lh_void
str_cursor_skip_char_moves_only_on_a_match(lh_test_t *test)
{
    lh_str_cursor_t cursor;

    lh_str_cursor_init(&cursor, lh_str_view_lit("<a"));
    lh_test_check(test, !lh_str_cursor_skip_char(&cursor, 'a'));
    lh_test_check_eq(test, lh_str_cursor_get_pos(&cursor), 0U);
    lh_test_check(test, lh_str_cursor_skip_char(&cursor, '<'));
    lh_test_check(test, lh_str_cursor_skip_char(&cursor, 'a'));
    lh_test_check(test, !lh_str_cursor_skip_char(&cursor, '\0'));
}

lh_void
str_cursor_words_match_exactly_or_case_folded(lh_test_t *test)
{
    lh_str_cursor_t cursor;

    lh_str_cursor_init(&cursor, lh_str_view_lit("<!DOCTYPE html>"));
    lh_test_check(test, lh_str_cursor_is_word(&cursor, lh_str_view_lit("<!DOC"), lh_bool_false));
    lh_test_check(test,
                  !lh_str_cursor_skip_word(&cursor, lh_str_view_lit("<!doctype"), lh_bool_false));
    lh_test_check_eq(test, lh_str_cursor_get_pos(&cursor), 0U);
    lh_test_check(test,
                  lh_str_cursor_skip_word(&cursor, lh_str_view_lit("<!doctype"), lh_bool_true));
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), ' ');
    lh_test_check(test, !lh_str_cursor_is_word(&cursor, lh_str_view_lit(" html>>"), lh_bool_false));
}

lh_void
str_cursor_find_counts_from_the_position(lh_test_t *test)
{
    lh_str_cursor_t cursor;

    lh_str_cursor_init(&cursor, lh_str_view_lit("a-->b-->"));
    lh_test_check_eq(test, lh_str_cursor_find(&cursor, lh_str_view_lit("-->"), lh_bool_false), 1U);
    lh_str_cursor_advance(&cursor, 4U);
    lh_test_check_eq(test, lh_str_cursor_find(&cursor, lh_str_view_lit("-->"), lh_bool_false), 1U);
    lh_test_check_eq(test, lh_str_cursor_find(&cursor, lh_str_view_lit("<"), lh_bool_false),
                     LH_STR_VIEW_INVALID);
    lh_test_check_eq(test, lh_str_cursor_find(&cursor, lh_str_view_lit("B"), lh_bool_true), 0U);
}

lh_void
str_cursor_skip_whitespace_counts_what_it_skipped(lh_test_t *test)
{
    lh_str_cursor_t cursor;

    lh_str_cursor_init(&cursor, lh_str_view_lit(" \t\r\nx "));
    lh_test_check_eq(test, lh_str_cursor_skip_whitespace(&cursor), 4U);
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), 'x');
    lh_test_check_eq(test, lh_str_cursor_skip_whitespace(&cursor), 0U);
    lh_str_cursor_advance(&cursor, 1U);
    lh_test_check_eq(test, lh_str_cursor_skip_whitespace(&cursor), 1U);
    lh_test_check(test, lh_str_cursor_is_end(&cursor));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_cursor, init_starts_at_the_first_character),
    lh_test_entry_of(str_cursor, advance_stops_at_the_end),
    lh_test_entry_of(str_cursor, rest_and_since_are_views_of_the_text),
    lh_test_entry_of(str_cursor, skip_char_moves_only_on_a_match),
    lh_test_entry_of(str_cursor, words_match_exactly_or_case_folded),
    lh_test_entry_of(str_cursor, find_counts_from_the_position),
    lh_test_entry_of(str_cursor, skip_whitespace_counts_what_it_skipped),
};

const lh_test_list_t lh_core_str_cursor_tests = lh_test_list_initializer(entries);
