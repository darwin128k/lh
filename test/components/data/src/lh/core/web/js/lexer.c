#include <string.h>

#include <lh/core/web/js.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/near.h>
#include <lh/test/string.h>

struct token_info
{
    lh_web_js_token_kind_t kind;
    lh_test_string_t text;
    lh_real_t value;
};

typedef struct token_info token_info_t;

/* The text of a token: a pointer into the source and a length, not owned. */
lh_test_string_t
lexer_text_of(const lh_web_js_token_t *token)
{
    const char *text = lh_web_js_token_get_text(token);

    if (text == lh_null)
    {
        return lh_test_string_from("");
    }
    return lh_test_string_from_bytes(text, lh_web_js_token_get_text_len(token));
}

enum
{
    tokens_max = 8
};

/* What the lexer saw in a whole text. */
struct tokens
{
    struct token_info items[tokens_max];
    lh_usize_t count;
};

typedef struct tokens tokens_t;

/* Scan the whole text and keep what the lexer saw. */
struct tokens
scan(const char *source)
{
    struct tokens out;
    lh_web_js_lexer_t lexer;

    out.count = 0U;
    lh_web_js_lexer_init(&lexer, source, strlen(source));
    while (lh_web_js_lexer_next(&lexer) && out.count < tokens_max)
    {
        const lh_web_js_token_t *token = lh_web_js_lexer_get_token(&lexer);
        struct token_info *info = &out.items[out.count++];

        info->kind = lh_web_js_token_get_kind(token);
        info->text = lexer_text_of(token);
        info->value = lh_web_js_token_get_value(token);
    }
    return out;
}

/* A text of one number has the value @p value. */
lh_void
check_number(lh_test_t *test, const char *source, lh_real_t value)
{
    const struct tokens tokens_t = scan(source);

    lh_test_at_text(test, source);
    lh_test_require_eq(test, tokens_t.count, 1U);
    lh_test_check_real_eq(test, tokens_t.items[0].value, value);
}

/* @p source is one token of the kind @p kind, whose text is all of it. */
lh_void
check_single(lh_test_t *test, const char *source, lh_web_js_token_kind_t kind)
{
    const struct tokens tokens_t = scan(source);

    lh_test_at_text(test, source);
    lh_test_require_eq(test, tokens_t.count, 1U);
    lh_test_check_eq(test, tokens_t.items[0].kind, kind);
    lh_test_check_string_eq(test, tokens_t.items[0].text, source);
}

/* Scan the whole text and return the failure, if there is one. */
lh_test_string_t
failure_of(const char *source)
{
    lh_str_ptr message = lh_null;
    lh_usize_t len = 0;

    lh_web_js_lexer_t lexer;
    lh_web_js_lexer_init(&lexer, source, strlen(source));
    while (lh_web_js_lexer_next(&lexer))
    {
    }
    if (!lh_web_js_lexer_get_error(&lexer, &message, &len))
    {
        return lh_test_string_from("");
    }
    return lh_test_string_from_bytes(message, len);
}

lh_void
js_token_holds_its_kind_text_and_value(lh_test_t *test)
{
    lh_web_js_token_t token;

    lh_web_js_token_set_kind(&token, lh_web_js_token_kind_number);
    lh_web_js_token_set_text(&token, "12");
    lh_web_js_token_set_text_len(&token, 2);
    lh_web_js_token_set_value(&token, 12.0);
    lh_test_check_eq(test, lh_web_js_token_get_kind(&token), lh_web_js_token_kind_number);
    lh_test_check_chars_eq(test, lh_web_js_token_get_text(&token),
                           lh_web_js_token_get_text_len(&token), "12");
    lh_test_check_real_eq(test, lh_web_js_token_get_value(&token), 12.0);
}

lh_void
js_lexer_scans_names(lh_test_t *test)
{
    const struct tokens tokens_t = scan("count $name _name name2");

    lh_test_require_eq(test, tokens_t.count, 4U);
    lh_test_check_eq(test, tokens_t.items[0].kind, lh_web_js_token_kind_identifier);
    lh_test_check_string_eq(test, tokens_t.items[0].text, "count");
    lh_test_check_eq(test, tokens_t.items[1].kind, lh_web_js_token_kind_identifier);
    lh_test_check_string_eq(test, tokens_t.items[1].text, "$name");
    lh_test_check_eq(test, tokens_t.items[2].kind, lh_web_js_token_kind_identifier);
    lh_test_check_string_eq(test, tokens_t.items[2].text, "_name");
    lh_test_check_eq(test, tokens_t.items[3].kind, lh_web_js_token_kind_identifier);
    lh_test_check_string_eq(test, tokens_t.items[3].text, "name2");
}

lh_void
js_lexer_scans_keywords(lh_test_t *test)
{
    const struct tokens tokens_t = scan("if while function return");

    lh_test_require_eq(test, tokens_t.count, 4U);
    lh_test_check_eq(test, tokens_t.items[0].kind, lh_web_js_token_kind_keyword);
    lh_test_check_string_eq(test, tokens_t.items[0].text, "if");
    lh_test_check_eq(test, tokens_t.items[1].kind, lh_web_js_token_kind_keyword);
    lh_test_check_string_eq(test, tokens_t.items[1].text, "while");
    lh_test_check_eq(test, tokens_t.items[2].kind, lh_web_js_token_kind_keyword);
    lh_test_check_string_eq(test, tokens_t.items[2].text, "function");
    lh_test_check_eq(test, tokens_t.items[3].kind, lh_web_js_token_kind_keyword);
    lh_test_check_string_eq(test, tokens_t.items[3].text, "return");
}

lh_void
js_lexer_scans_every_number_form(lh_test_t *test)
{
    check_number(test, "0", 0.0);
    check_number(test, "12", 12.0);
    check_number(test, "1.5", 1.5);
    check_number(test, ".5", 0.5);
    check_number(test, "1e10", 1e10);
    check_number(test, "1.5e-3", 0.0015);
    check_number(test, "1E+3", 1000.0);
    check_number(test, "0x1f", 31.0);
    check_number(test, "0X1F", 31.0);
    check_number(test, "0o17", 15.0);
    check_number(test, "0b1010", 10.0);
}

lh_void
js_lexer_keeps_the_text_of_a_number(lh_test_t *test)
{
    const struct tokens tokens_t = scan("1.5e-3");

    lh_test_require_eq(test, tokens_t.count, 1U);
    lh_test_check_eq(test, tokens_t.items[0].kind, lh_web_js_token_kind_number);
    lh_test_check_string_eq(test, tokens_t.items[0].text, "1.5e-3");
}

lh_void
js_lexer_scans_a_number_above_uint32(lh_test_t *test)
{
    check_number(test, "0x100000000", 4294967296.0);
}

lh_void
js_lexer_scans_strings_with_every_escape(lh_test_t *test)
{
    const char *const sources[] = {"'\\\\'",  "'\\''",     "'\\\"'",      "'\\n'", "'\\r'",
                                   "'\\t'",   "'\\b'",     "'\\f'",       "'\\v'", "'\\0'",
                                   "'\\x41'", "'\\u0041'", "'\\u{1F600}'"};

    for (lh_usize_t i_source = 0; i_source < sizeof(sources) / sizeof(sources[0]); ++i_source)
    {
        const char *source = sources[i_source];

        check_single(test, source, lh_web_js_token_kind_string);
    }
}

lh_void
js_lexer_scans_a_string_in_both_quotes(lh_test_t *test)
{
    const struct tokens tokens_t = scan("'one' \"two\"");

    lh_test_require_eq(test, tokens_t.count, 2U);
    lh_test_check_eq(test, tokens_t.items[0].kind, lh_web_js_token_kind_string);
    lh_test_check_string_eq(test, tokens_t.items[0].text, "'one'");
    lh_test_check_eq(test, tokens_t.items[1].kind, lh_web_js_token_kind_string);
    lh_test_check_string_eq(test, tokens_t.items[1].text, "\"two\"");
}

lh_void
js_lexer_skips_a_line_comment(lh_test_t *test)
{
    const struct tokens tokens_t = scan("a // the rest\nb");

    lh_test_require_eq(test, tokens_t.count, 3U);
    lh_test_check_string_eq(test, tokens_t.items[0].text, "a");
    lh_test_check_eq(test, tokens_t.items[1].kind, lh_web_js_token_kind_newline);
    lh_test_check_string_eq(test, tokens_t.items[2].text, "b");
}

lh_void
js_lexer_skips_a_block_comment(lh_test_t *test)
{
    const struct tokens tokens_t = scan("a /* the rest */ b");

    lh_test_require_eq(test, tokens_t.count, 2U);
    lh_test_check_string_eq(test, tokens_t.items[0].text, "a");
    lh_test_check_string_eq(test, tokens_t.items[1].text, "b");
}

lh_void
js_lexer_counts_the_line_inside_a_block_comment(lh_test_t *test)
{
    const char *source = "/* one\ntwo */ x";
    lh_web_js_lexer_t lexer;

    lh_web_js_lexer_init(&lexer, source, strlen(source));
    lh_test_require(test, lh_web_js_lexer_next(&lexer));
    lh_test_check_string_eq(test, lexer_text_of(lh_web_js_lexer_get_token(&lexer)), "x");
    lh_test_check_eq(test, lh_web_js_lexer_get_line(&lexer), 2U);
    lh_test_check_eq(test, lh_web_js_lexer_get_column(&lexer), 9U);
}

lh_void
js_lexer_counts_the_line_and_the_column(lh_test_t *test)
{
    const char *source = "a\nb";
    lh_web_js_lexer_t lexer;

    lh_web_js_lexer_init(&lexer, source, strlen(source));
    lh_test_require(test, lh_web_js_lexer_next(&lexer));
    lh_test_check_string_eq(test, lexer_text_of(lh_web_js_lexer_get_token(&lexer)), "a");
    lh_test_check_eq(test, lh_web_js_lexer_get_line(&lexer), 1U);
    lh_test_check_eq(test, lh_web_js_lexer_get_column(&lexer), 2U);

    lh_test_require(test, lh_web_js_lexer_next(&lexer));
    lh_test_check_eq(test, lh_web_js_token_get_kind(lh_web_js_lexer_get_token(&lexer)),
                     lh_web_js_token_kind_newline);
    lh_test_check_eq(test, lh_web_js_lexer_get_line(&lexer), 2U);
    lh_test_check_eq(test, lh_web_js_lexer_get_column(&lexer), 1U);

    lh_test_require(test, lh_web_js_lexer_next(&lexer));
    lh_test_check_string_eq(test, lexer_text_of(lh_web_js_lexer_get_token(&lexer)), "b");
    lh_test_check_eq(test, lh_web_js_lexer_get_line(&lexer), 2U);
    lh_test_check_eq(test, lh_web_js_lexer_get_column(&lexer), 2U);
}

lh_void
js_lexer_ends_at_the_end_of_the_text(lh_test_t *test)
{
    const char *source = "a";
    lh_str_ptr message = lh_null;
    lh_usize_t len = 0;

    lh_web_js_lexer_t lexer;
    lh_web_js_lexer_init(&lexer, source, strlen(source));
    lh_test_require(test, lh_web_js_lexer_next(&lexer));
    lh_test_check(test, !lh_web_js_lexer_next(&lexer));
    lh_test_check_eq(test, lh_web_js_token_get_kind(lh_web_js_lexer_get_token(&lexer)),
                     lh_web_js_token_kind_end_of_input);
    lh_test_check(test, !lh_web_js_lexer_get_error(&lexer, &message, &len));
}

lh_void
js_lexer_scans_the_operators_and_the_brackets(lh_test_t *test)
{
    const char *operators[] = {"+",  "-",  "*",  "/",  "%",   "**", "++",  "--", "=",   "+=",
                               "-=", "*=", "/=", "%=", "**=", "==", "===", "!=", "!==", "<",
                               "<=", ">",  ">=", "&&", "||",  "??", "?",   ":",  ",",   ";",
                               ".",  "(",  ")",  "[",  "]",   "{",  "}",   "=>", "...", "&",
                               "|",  "^",  "~",  "<<", ">>",  ">>>"};

    for (lh_usize_t i_op = 0; i_op < sizeof(operators) / sizeof(operators[0]); ++i_op)
    {
        const char *op = operators[i_op];

        check_single(test, op, lh_web_js_token_kind_punctuation);
    }
}

lh_void
js_lexer_scans_compound_assignments_and_logical_not(lh_test_t *test)
{
    const char *operators[] = {">>>=",
                               "<<=",
                               ">>=",
                               "&&=",
                               "||=",
                               "?"
                               "?=",
                               "&=",
                               "|=",
                               "^=",
                               "!"};

    for (lh_usize_t i_op = 0; i_op < sizeof(operators) / sizeof(operators[0]); ++i_op)
    {
        const char *op = operators[i_op];

        check_single(test, op, lh_web_js_token_kind_punctuation);
    }
}

lh_void
js_lexer_distinguishes_optional_chaining_from_conditional_decimal(lh_test_t *test)
{
    const struct tokens chain = scan("value?.name ?. ?.0");

    lh_test_require_eq(test, chain.count, 6U);
    lh_test_check_string_eq(test, chain.items[0].text, "value");
    lh_test_check_string_eq(test, chain.items[1].text, "?.");
    lh_test_check_string_eq(test, chain.items[2].text, "name");
    lh_test_check_string_eq(test, chain.items[3].text, "?.");
    lh_test_check_string_eq(test, chain.items[4].text, "?");
    lh_test_check_string_eq(test, chain.items[5].text, ".0");
    lh_test_check_eq(test, chain.items[5].kind, lh_web_js_token_kind_number);
}

lh_void
js_lexer_takes_the_longest_operator(lh_test_t *test)
{
    const struct tokens tokens_t = scan("===!==");

    lh_test_require_eq(test, tokens_t.count, 2U);
    lh_test_check_string_eq(test, tokens_t.items[0].text, "===");
    lh_test_check_string_eq(test, tokens_t.items[1].text, "!==");
}

lh_void
js_lexer_reports_an_unterminated_string(lh_test_t *test)
{
    lh_test_check_string_eq(test, failure_of("'abc"), "unterminated string");
    lh_test_check_string_eq(test, failure_of("\"abc\n"), "unterminated string");
}

lh_void
js_lexer_reports_an_unterminated_block_comment(lh_test_t *test)
{
    lh_test_check_string_eq(test, failure_of("/* abc"), "unterminated block comment");
}

lh_void
js_lexer_reports_a_bad_escape(lh_test_t *test)
{
    lh_test_check_string_eq(test, failure_of("'\\q'"), "bad escape");
    lh_test_check_string_eq(test, failure_of("'\\x4'"), "bad escape");
    lh_test_check_string_eq(test, failure_of("'\\u041'"), "bad escape");
    lh_test_check_string_eq(test, failure_of("'\\u{110000}'"), "bad escape");
}

lh_void
js_lexer_reports_a_bad_number(lh_test_t *test)
{
    lh_test_check_string_eq(test, failure_of("017"), "bad number");
    lh_test_check_string_eq(test, failure_of("1e"), "bad number");
    lh_test_check_string_eq(test, failure_of("0x"), "bad number");
    lh_test_check_string_eq(test, failure_of("0b"), "bad number");
    lh_test_check_string_eq(test, failure_of("0o"), "bad number");
}

lh_void
js_lexer_reports_a_character_that_starts_nothing(lh_test_t *test)
{
    lh_test_check_string_eq(test, failure_of("@"), "unexpected character");
    lh_test_check_string_eq(test, failure_of("a # b"), "unexpected character");
}

lh_void
js_lexer_forgets_the_last_failure(lh_test_t *test)
{
    const char *source = "@";
    lh_str_ptr message = lh_null;
    lh_usize_t len = 0;

    lh_web_js_lexer_t lexer;
    lh_web_js_lexer_init(&lexer, source, strlen(source));
    lh_test_check(test, !lh_web_js_lexer_next(&lexer));
    lh_test_check(test, lh_web_js_lexer_get_error(&lexer, &message, &len));
    lh_web_js_lexer_clear_error(&lexer);
    lh_test_check(test, !lh_web_js_lexer_get_error(&lexer, &message, &len));
}

lh_void
js_lexer_holds_where_the_failure_was(lh_test_t *test)
{
    const char *source = "a\n@";
    lh_web_js_lexer_t lexer;

    lh_web_js_lexer_init(&lexer, source, strlen(source));
    lh_test_require(test, lh_web_js_lexer_next(&lexer));
    lh_test_require(test, lh_web_js_lexer_next(&lexer));
    lh_test_check(test, !lh_web_js_lexer_next(&lexer));
    lh_test_check_eq(test, lh_web_js_lexer_get_error_line(&lexer), 2U);
    lh_test_check_eq(test, lh_web_js_lexer_get_error_column(&lexer), 1U);
}

lh_void
web_js_lexer_cursor_keeps_embedded_nul_distinct_from_end(lh_test_t *test)
{
    const char text[] = {'a', '\0', 'b'};
    lh_web_js_lexer_t lexer;
    lh_web_js_lexer_init(lh_addr_of(lexer), text, 3U);
    lh_web_js_lexer_set_pos(lh_addr_of(lexer), 1U);
    lh_test_check(test, !lh_str_cursor_is_end(lh_web_js_lexer_get_cursor(lh_addr_of(lexer))));
    lh_test_check_eq(test, lh_str_cursor_peek(lh_web_js_lexer_get_cursor(lh_addr_of(lexer)), 0U),
                     '\0');
    lh_web_js_lexer_set_pos(lh_addr_of(lexer), 3U);
    lh_test_check(test, lh_str_cursor_is_end(lh_web_js_lexer_get_cursor(lh_addr_of(lexer))));
    lh_test_check_eq(test, lh_str_cursor_peek(lh_web_js_lexer_get_cursor(lh_addr_of(lexer)), 0U),
                     '\0');
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(js_token, holds_its_kind_text_and_value),
    lh_test_entry_of(js_lexer, scans_names),
    lh_test_entry_of(js_lexer, scans_keywords),
    lh_test_entry_of(js_lexer, scans_every_number_form),
    lh_test_entry_of(js_lexer, keeps_the_text_of_a_number),
    lh_test_entry_of(js_lexer, scans_a_number_above_uint32),
    lh_test_entry_of(js_lexer, scans_strings_with_every_escape),
    lh_test_entry_of(js_lexer, scans_a_string_in_both_quotes),
    lh_test_entry_of(js_lexer, skips_a_line_comment),
    lh_test_entry_of(js_lexer, skips_a_block_comment),
    lh_test_entry_of(js_lexer, counts_the_line_inside_a_block_comment),
    lh_test_entry_of(js_lexer, counts_the_line_and_the_column),
    lh_test_entry_of(js_lexer, ends_at_the_end_of_the_text),
    lh_test_entry_of(js_lexer, scans_the_operators_and_the_brackets),
    lh_test_entry_of(js_lexer, scans_compound_assignments_and_logical_not),
    lh_test_entry_of(js_lexer, distinguishes_optional_chaining_from_conditional_decimal),
    lh_test_entry_of(js_lexer, takes_the_longest_operator),
    lh_test_entry_of(js_lexer, reports_an_unterminated_string),
    lh_test_entry_of(js_lexer, reports_an_unterminated_block_comment),
    lh_test_entry_of(js_lexer, reports_a_bad_escape),
    lh_test_entry_of(js_lexer, reports_a_bad_number),
    lh_test_entry_of(js_lexer, reports_a_character_that_starts_nothing),
    lh_test_entry_of(js_lexer, forgets_the_last_failure),
    lh_test_entry_of(js_lexer, holds_where_the_failure_was),
    lh_test_entry_of(web_js_lexer_cursor, keeps_embedded_nul_distinct_from_end),
};

const lh_test_list_t lh_core_web_js_lexer_tests = lh_test_list_initializer(entries);
