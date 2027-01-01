/**
 * @file name.c
 * @brief ASCII JavaScript name classification.
 */

#include <lh/core/web/js/lexer/name.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
js_lexer_is_name_start_accepts_ascii_letters_dollar_and_underscore(lh_test_t *test)
{
    lh_test_check(test, lh_web_js_lexer_is_name_start('a'));
    lh_test_check(test, lh_web_js_lexer_is_name_start('Z'));
    lh_test_check(test, lh_web_js_lexer_is_name_start('$'));
    lh_test_check(test, lh_web_js_lexer_is_name_start('_'));
    lh_test_check(test, !lh_web_js_lexer_is_name_start('1'));
    lh_test_check(test, !lh_web_js_lexer_is_name_start('-'));
}

lh_void
js_lexer_is_name_part_also_accepts_ascii_digits(lh_test_t *test)
{
    lh_test_check(test, lh_web_js_lexer_is_name_part('_'));
    lh_test_check(test, lh_web_js_lexer_is_name_part('0'));
    lh_test_check(test, lh_web_js_lexer_is_name_part('9'));
    lh_test_check(test, !lh_web_js_lexer_is_name_part(' '));
}

lh_void
js_lexer_name_is_ascii_identifier_recognizes_the_complete_ascii_name(lh_test_t *test)
{
    const lh_str_view_t valid = lh_str_view_initializer_lit("a_$Z09");
    const lh_str_view_t keyword = lh_str_view_initializer_lit("null");
    const lh_str_view_t empty = lh_str_view_initializer_lit("");
    const lh_str_view_t initial_digit = lh_str_view_initializer_lit("1x");
    const lh_str_view_t punctuation = lh_str_view_initializer_lit("a-b");
    const lh_str_view_t utf8 = lh_str_view_initializer_lit("\xc3\xa9");
    lh_test_check(test, lh_web_js_lexer_name_is_ascii_identifier(lh_addr_of(valid)));
    lh_test_check(test, lh_web_js_lexer_name_is_ascii_identifier(lh_addr_of(keyword)));
    lh_test_check(test, !lh_web_js_lexer_name_is_ascii_identifier(lh_addr_of(empty)));
    lh_test_check(test, !lh_web_js_lexer_name_is_ascii_identifier(lh_addr_of(initial_digit)));
    lh_test_check(test, !lh_web_js_lexer_name_is_ascii_identifier(lh_addr_of(punctuation)));
    lh_test_check(test, !lh_web_js_lexer_name_is_ascii_identifier(lh_addr_of(utf8)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(js_lexer_is_name_start, accepts_ascii_letters_dollar_and_underscore),
    lh_test_entry_of(js_lexer_is_name_part, also_accepts_ascii_digits),
    lh_test_entry_of(js_lexer_name_is_ascii_identifier, recognizes_the_complete_ascii_name),
};

const lh_test_list_t lh_core_web_js_lexer_name_tests = lh_test_list_initializer(entries);
