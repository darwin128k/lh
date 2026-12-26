/**
 * @file fields.h
 * @brief Members of the JavaScript parser: ::lh_web_js_parser_t.
 */

#ifndef LH_WEB_JS_PARSER_FIELDS_H
#define LH_WEB_JS_PARSER_FIELDS_H

/**
 * @def lh_web_js_parser_fields
 * @brief Lexer, current lookahead token, and newline/token flags for ::lh_web_js_parser_t.
 */
#define lh_web_js_parser_fields(lexer_type, token_type, bool_type)                                 \
    lexer_type lexer;                                                                              \
    token_type current;                                                                            \
    bool_type has_token;                                                                           \
    bool_type had_newline

#endif /* LH_WEB_JS_PARSER_FIELDS_H */
