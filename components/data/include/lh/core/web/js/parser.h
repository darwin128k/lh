/**
 * @file parser.h
 * @brief The JavaScript parser: source text in, ::lh_web_js_node_t tree out.
 *
 * The parser reads tokens from an ::lh_web_js_lexer_t and builds an owned
 * ::lh_web_js_node_t AST matching the shapes of `lh/core/web/js/kind.h`.
 * Source text is borrowed by the lexer; the returned AST is owned by the
 * caller and freed with ::lh_web_js_node_destroy.
 *
 * Operator precedence follows `lh/core/web/js/precedence.h`, and automatic
 * semicolon insertion (ASI) uses newline tokens emitted by the lexer.
 * Parse errors are recorded on the underlying lexer so one error slot covers
 * both lexical and syntactic failures.
 */

#ifndef LH_WEB_JS_PARSER_H
#define LH_WEB_JS_PARSER_H

#include <lh/core/web/js/lexer.h>
#include <lh/core/web/js/node.h>
#include <lh/core/web/js/parser/fields.h>

/**
 * @struct lh_web_js_parser
 * @brief Recursive-descent JavaScript parser. Fields via ::lh_web_js_parser_fields.
 */
struct lh_web_js_parser
{
    /** Members: ::lh_web_js_parser_fields. */
    lh_web_js_parser_fields(lh_web_js_lexer_t, lh_web_js_token_t, lh_bool_t);
};

/** @copybrief lh_web_js_parser */
typedef struct lh_web_js_parser lh_web_js_parser_t;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Borrow the parser's underlying lexer (level 1). */
const lh_web_js_lexer_t *
lh_web_js_parser_get_lexer(const lh_web_js_parser_t *self);

/** @brief Access the parser's mutable lexer (level 1). */
lh_web_js_lexer_t *
lh_web_js_parser_get_lexer_mut(lh_web_js_parser_t *self);

/** @brief Borrow the current lookahead token (level 1). */
const lh_web_js_token_t *
lh_web_js_parser_get_current(const lh_web_js_parser_t *self);

/** @brief Store the current lookahead token (level 1). */
lh_void
lh_web_js_parser_set_current(lh_web_js_parser_t *self, const lh_web_js_token_t *token);

/** @brief True when @p self holds a valid lookahead token (level 1). */
lh_bool_t
lh_web_js_parser_has_token(const lh_web_js_parser_t *self);

/** @brief Set whether @p self holds a valid lookahead token (level 1). */
lh_void
lh_web_js_parser_set_has_token(lh_web_js_parser_t *self, lh_bool_t has_token);

/** @brief True if a line terminator preceded the current token (level 1). */
lh_bool_t
lh_web_js_parser_had_newline(const lh_web_js_parser_t *self);

/** @brief Set whether a line terminator preceded the current token (level 1). */
lh_void
lh_web_js_parser_set_had_newline(lh_web_js_parser_t *self, lh_bool_t had_newline);

/**
 * @brief Initialize @p self over @p len bytes of borrowed @p text (level 2).
 *
 * Primes the first non-newline lookahead token. If priming fails lexically,
 * the failure is recorded on the lexer.
 */
lh_void
lh_web_js_parser_init(lh_web_js_parser_t *self, const lh_str_ptr text, lh_usize_t len);

/**
 * @brief Read the last lexical or syntactic error (level 2).
 *
 * @return ::lh_bool_true when an error is present, ::lh_bool_false otherwise.
 */
lh_bool_t
lh_web_js_parser_get_error(const lh_web_js_parser_t *self, lh_str_ptr *message, lh_usize_t *len);

/** @brief Record a syntax error at the current lexer position (level 2). */
lh_void
lh_web_js_parser_set_error(lh_web_js_parser_t *self, const lh_str_ptr message, lh_usize_t len);

/**
 * @brief Advance to the next non-newline token, updating `had_newline` (level 3).
 *
 * @return ::lh_bool_true on success (including end of input), ::lh_bool_false on
 *         a lexer error.
 */
lh_bool_t
lh_web_js_parser_try_advance(lh_web_js_parser_t *self);

/** @brief True when the current token is ::lh_web_js_token_kind_end_of_input (level 3). */
lh_bool_t
lh_web_js_parser_is_at_end(const lh_web_js_parser_t *self);

/** @brief View of the current token's source text (level 3). */
lh_str_view_t
lh_web_js_parser_get_current_view(const lh_web_js_parser_t *self);

/** @brief True when the current token has @p kind and exact @p text (level 3). */
lh_bool_t
lh_web_js_parser_is_token(const lh_web_js_parser_t *self, lh_web_js_token_kind_t kind,
                          lh_str_view_t text);

/** @brief If the current token matches @p kind and @p text, advance and return true (level 3). */
lh_bool_t
lh_web_js_parser_try_consume(lh_web_js_parser_t *self, lh_web_js_token_kind_t kind,
                             lh_str_view_t text);

/** @brief Consume a token matching @p kind and @p text, or record an error and return false (level 3). */
lh_bool_t
lh_web_js_parser_try_expect(lh_web_js_parser_t *self, lh_web_js_token_kind_t kind,
                            lh_str_view_t text);

/** @brief Consume an identifier token and write its view into @p out; false on mismatch (level 3). */
lh_bool_t
lh_web_js_parser_try_expect_ident(lh_web_js_parser_t *self, lh_str_view_t *out);

/** @brief Consume a statement terminator (`;`, `}`, EOF, or preceding newline); false on failure (level 3). */
lh_bool_t
lh_web_js_parser_try_consume_semicolon(lh_web_js_parser_t *self);

/** @brief Match the current token against operators in [@p first, @p last]; ::lh_web_js_op_none if none (level 3). */
lh_web_js_op_t
lh_web_js_parser_match_op(const lh_web_js_parser_t *self, lh_web_js_op_t first,
                          lh_web_js_op_t last);

/** @brief Decode the current string literal token into an ::lh_web_js_kind_string node (level 4). */
lh_web_js_node_t *
lh_web_js_parser_create_string_from_token(lh_web_js_parser_t *self);

/** @brief Parse `(params){body}` into an existing function node @p fn (level 4). */
lh_bool_t
lh_web_js_parser_try_parse_function_parts(lh_web_js_parser_t *self, lh_web_js_node_t *fn);

/** @brief Parse `[a, b]` array literal (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_array(lh_web_js_parser_t *self);

/** @brief Parse `{k: v}` object literal (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_object(lh_web_js_parser_t *self);

/** @brief Parse `(a, b)` call/new argument list into @p call_or_new (level 4). */
lh_bool_t
lh_web_js_parser_try_parse_arguments(lh_web_js_parser_t *self, lh_web_js_node_t *call_or_new);

/** @brief Parse member/index/call/new chain; @p allow_call disables call consumption inside `new` callee (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_member_chain(lh_web_js_parser_t *self, lh_bool_t allow_call);

/** @brief Parse `a=1, b` declarator list after `var` (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_var_list(lh_web_js_parser_t *self);

/** @brief Parse `if (test) consequent [else alternate]` after `if` (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_if(lh_web_js_parser_t *self);

/** @brief Parse `for (init; test; update) body` after `for` (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_for(lh_web_js_parser_t *self);

/** @brief Parse `switch (discriminant) { cases }` after `switch` (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_switch(lh_web_js_parser_t *self);

/** @brief Parse `try { ... } catch (name) { ... }` after `try` (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_try(lh_web_js_parser_t *self);

/** @brief Parse a primary expression (literal, identifier, array, object, function, `(expr)`) (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_primary(lh_web_js_parser_t *self);

/** @brief Parse member, index, call, `new`, and postfix `++`/`--` expressions (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_postfix(lh_web_js_parser_t *self);

/** @brief Parse unary and prefix `++`/`--` expressions (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_unary(lh_web_js_parser_t *self);

/** @brief Parse binary expressions at or above @p min_prec (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_binary(lh_web_js_parser_t *self, lh_web_js_precedence_t min_prec);

/** @brief Parse conditional (`?:`) and assignment expressions (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_assignment(lh_web_js_parser_t *self);

/** @brief Parse a full expression, including comma sequences (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_expression(lh_web_js_parser_t *self);

/** @brief Parse a `{ ... }` block statement (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_block(lh_web_js_parser_t *self);

/** @brief Parse one statement or declaration (level 4). */
lh_web_js_node_t *
lh_web_js_parser_try_parse_statement(lh_web_js_parser_t *self);

/**
 * @brief Parse an entire JavaScript program into an ::lh_web_js_kind_program node (level 5).
 *
 * @return Owned program node on success; ::lh_null on syntax/lexer error (see
 *         ::lh_web_js_parser_get_error).
 */
lh_web_js_node_t *
lh_web_js_parser_try_parse(lh_web_js_parser_t *self);

LH_COMPILER_EXTERN_C_END

#endif /* LH_WEB_JS_PARSER_H */
