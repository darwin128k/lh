/**
 * @file cursor.c
 * @brief HTTP cursor whitespace and token scanning tests.
 */

#include <lh/core/http/cursor.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
http_cursor_skip_ows_stops_at_non_http_whitespace(lh_test_t *test)
{
    lh_str_cursor_t cursor;
    lh_str_cursor_init(&cursor, lh_str_view_lit(" \t\n"));
    lh_test_check_eq(test, lh_http_cursor_skip_ows(&cursor), 2U);
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), '\n');
    lh_test_check_eq(test, lh_http_cursor_skip_ows(&cursor), 0U);
}

lh_void
http_cursor_skip_token_stops_at_the_delimiter(lh_test_t *test)
{
    lh_str_cursor_t cursor;
    lh_str_cursor_init(&cursor, lh_str_view_lit("key-1=value"));
    lh_test_check_eq(test, lh_http_cursor_skip_token(&cursor), 5U);
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), '=');
    lh_test_check_eq(test, lh_http_cursor_skip_token(&cursor), 0U);
}

lh_void
http_cursor_try_skip_quoted_accepts_quoted_pairs_and_rejects_invalid_strings(lh_test_t *test)
{
    lh_str_cursor_t cursor;
    lh_str_cursor_init(&cursor, lh_str_view_lit("\"a\\\"b\";"));
    lh_test_check(test, lh_http_cursor_try_skip_quoted(&cursor));
    lh_test_check_eq(test, lh_str_cursor_get_char(&cursor), ';');
    lh_str_cursor_init(&cursor, lh_str_view_lit("\"unterminated"));
    lh_test_check(test, !lh_http_cursor_try_skip_quoted(&cursor));
    lh_str_cursor_init(&cursor, lh_str_view_lit("plain"));
    lh_test_check(test, !lh_http_cursor_try_skip_quoted(&cursor));
}

lh_void
http_cursor_skip_quoted_checks_the_try_result(lh_test_t *test)
{
    lh_str_cursor_t cursor;
    lh_str_cursor_init(&cursor, lh_str_view_lit("\"ok\""));
    lh_http_cursor_skip_quoted(&cursor);
    lh_test_check(test, lh_str_cursor_is_end(&cursor));
    lh_str_cursor_init(&cursor, lh_str_view_lit("\"bad"));
    lh_test_check_death(test, lh_http_cursor_skip_quoted(&cursor));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(http_cursor_skip_ows, stops_at_non_http_whitespace),
    lh_test_entry_of(http_cursor_skip_token, stops_at_the_delimiter),
    lh_test_entry_of(http_cursor_try_skip_quoted, accepts_quoted_pairs_and_rejects_invalid_strings),
    lh_test_entry_of(http_cursor_skip_quoted, checks_the_try_result),
};

const lh_test_list_t lh_core_http_cursor_tests = lh_test_list_initializer(entries);
