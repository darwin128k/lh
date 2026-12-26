/**
 * @file parser.c
 * @brief Implementation of `lh/core/web/js/parser.h`.
 */

#include <lh/core/web/js/parser.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/char/map.h>
#include <lh/core/util/return.h>

const lh_web_js_lexer_t *
lh_web_js_parser_get_lexer(const lh_web_js_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->lexer);
}

lh_web_js_lexer_t *
lh_web_js_parser_get_lexer_mut(lh_web_js_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->lexer);
}

const lh_web_js_token_t *
lh_web_js_parser_get_current(const lh_web_js_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->current);
}

lh_void
lh_web_js_parser_set_current(lh_web_js_parser_t *self, const lh_web_js_token_t *token)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(token);
    self->current = *token;
}

lh_bool_t
lh_web_js_parser_has_token(const lh_web_js_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return self->has_token;
}

lh_void
lh_web_js_parser_set_has_token(lh_web_js_parser_t *self, lh_bool_t has_token)
{
    lh_assert_runtime_ref(self);
    self->has_token = has_token;
}

lh_bool_t
lh_web_js_parser_had_newline(const lh_web_js_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return self->had_newline;
}

lh_void
lh_web_js_parser_set_had_newline(lh_web_js_parser_t *self, lh_bool_t had_newline)
{
    lh_assert_runtime_ref(self);
    self->had_newline = had_newline;
}

lh_void
lh_web_js_parser_init(lh_web_js_parser_t *self, const lh_str_ptr text, lh_usize_t len)
{
    lh_web_js_lexer_init(lh_web_js_parser_get_lexer_mut(self), text, len);
    lh_web_js_parser_set_has_token(self, lh_bool_false);
    lh_web_js_parser_set_had_newline(self, lh_bool_false);
    lh_cast_static(lh_void, lh_web_js_parser_try_advance(self));
}

lh_bool_t
lh_web_js_parser_get_error(const lh_web_js_parser_t *self, lh_str_ptr *message, lh_usize_t *len)
{
    return lh_web_js_lexer_get_error(lh_web_js_parser_get_lexer(self), message, len);
}

lh_void
lh_web_js_parser_set_error(lh_web_js_parser_t *self, const lh_str_ptr message, lh_usize_t len)
{
    lh_web_js_lexer_set_error(lh_web_js_parser_get_lexer_mut(self), message, len);
}

lh_bool_t
lh_web_js_parser_try_advance(lh_web_js_parser_t *self)
{
    lh_web_js_lexer_t *lexer = lh_web_js_parser_get_lexer_mut(self);
    lh_bool_t saw_newline = lh_bool_false;

    while (lh_bool_true)
    {
        if (!lh_web_js_lexer_next(lexer))
        {
            lh_str_ptr msg = lh_null;
            lh_usize_t len = 0U;
            if (lh_web_js_lexer_get_error(lexer, lh_addr_of(msg), lh_addr_of(len)))
            {
                lh_web_js_parser_set_has_token(self, lh_bool_false);
                return lh_bool_false;
            }
            lh_web_js_parser_set_current(self, lh_web_js_lexer_get_token(lexer));
            lh_web_js_parser_set_has_token(self, lh_bool_true);
            lh_web_js_parser_set_had_newline(self, saw_newline);
            return lh_bool_true;
        }

        const lh_web_js_token_t *tok = lh_web_js_lexer_get_token(lexer);
        if (lh_web_js_token_get_kind(tok) == lh_web_js_token_kind_newline)
        {
            saw_newline = lh_bool_true;
            continue;
        }

        lh_web_js_parser_set_current(self, tok);
        lh_web_js_parser_set_has_token(self, lh_bool_true);
        lh_web_js_parser_set_had_newline(self, saw_newline);
        return lh_bool_true;
    }
}

lh_bool_t
lh_web_js_parser_is_at_end(const lh_web_js_parser_t *self)
{
    lh_return_ifn(lh_web_js_parser_has_token(self), lh_bool_true);
    return lh_web_js_token_get_kind(lh_web_js_parser_get_current(self)) ==
           lh_web_js_token_kind_end_of_input;
}

lh_str_view_t
lh_web_js_parser_get_current_view(const lh_web_js_parser_t *self)
{
    const lh_web_js_token_t *tok = lh_web_js_parser_get_current(self);
    lh_str_view_t view;

    lh_str_view_init_by_size(lh_addr_of(view), lh_web_js_token_get_text(tok),
                             lh_web_js_token_get_text_len(tok));
    return view;
}

lh_bool_t
lh_web_js_parser_is_token(const lh_web_js_parser_t *self, lh_web_js_token_kind_t kind,
                          lh_str_view_t text)
{
    lh_return_ifn(lh_web_js_parser_has_token(self), lh_bool_false);
    const lh_web_js_token_t *tok = lh_web_js_parser_get_current(self);
    lh_return_if(lh_web_js_token_get_kind(tok) != kind, lh_bool_false);
    const lh_str_view_t current = lh_web_js_parser_get_current_view(self);
    return lh_str_view_equals(lh_addr_of(current), lh_addr_of(text), lh_bool_false);
}

lh_bool_t
lh_web_js_parser_try_consume(lh_web_js_parser_t *self, lh_web_js_token_kind_t kind,
                             lh_str_view_t text)
{
    lh_return_ifn(lh_web_js_parser_is_token(self, kind, text), lh_bool_false);
    return lh_web_js_parser_try_advance(self);
}

lh_bool_t
lh_web_js_parser_try_expect(lh_web_js_parser_t *self, lh_web_js_token_kind_t kind,
                            lh_str_view_t text)
{
    if (lh_web_js_parser_is_token(self, kind, text))
    {
        return lh_web_js_parser_try_advance(self);
    }
    const lh_str_view_t msg = lh_str_view_lit("unexpected token");
    lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                               lh_str_view_get_size(lh_addr_of(msg)));
    return lh_bool_false;
}

lh_bool_t
lh_web_js_parser_try_expect_ident(lh_web_js_parser_t *self, lh_str_view_t *out)
{
    lh_assert_runtime_ref(out);
    if (lh_web_js_parser_has_token(self) &&
        lh_web_js_token_get_kind(lh_web_js_parser_get_current(self)) ==
            lh_web_js_token_kind_identifier)
    {
        *out = lh_web_js_parser_get_current_view(self);
        return lh_web_js_parser_try_advance(self);
    }
    const lh_str_view_t msg = lh_str_view_lit("expected identifier");
    lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                               lh_str_view_get_size(lh_addr_of(msg)));
    return lh_bool_false;
}

lh_bool_t
lh_web_js_parser_try_consume_semicolon(lh_web_js_parser_t *self)
{
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(";")))
    {
        return lh_bool_true;
    }
    if (lh_web_js_parser_is_at_end(self) || lh_web_js_parser_had_newline(self) ||
        lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("}")))
    {
        return lh_bool_true;
    }
    const lh_str_view_t msg = lh_str_view_lit("expected semicolon");
    lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                               lh_str_view_get_size(lh_addr_of(msg)));
    return lh_bool_false;
}

lh_web_js_op_t
lh_web_js_parser_match_op(const lh_web_js_parser_t *self, lh_web_js_op_t first,
                          lh_web_js_op_t last)
{
    lh_return_ifn(lh_web_js_parser_has_token(self), lh_web_js_op_none);
    const lh_web_js_token_kind_t kind =
        lh_web_js_token_get_kind(lh_web_js_parser_get_current(self));
    const lh_bool_t is_word = kind == lh_web_js_token_kind_keyword;
    lh_return_if(!is_word && kind != lh_web_js_token_kind_punctuation, lh_web_js_op_none);

    const lh_str_view_t current = lh_web_js_parser_get_current_view(self);
    for (lh_web_js_op_t op = first; op <= last; ++op)
    {
        if (lh_web_js_op_is_word(op) != is_word)
        {
            continue;
        }
        const lh_str_view_t text = lh_web_js_op_get_text(op);
        if (lh_str_view_equals(lh_addr_of(current), lh_addr_of(text), lh_bool_false))
        {
            return op;
        }
    }
    return lh_web_js_op_none;
}

lh_web_js_node_t *
lh_web_js_parser_create_string_from_token(lh_web_js_parser_t *self)
{
    const lh_str_view_t raw = lh_web_js_parser_get_current_view(self);
    const lh_usize_t raw_len = lh_str_view_get_size(lh_addr_of(raw));
    if (raw_len < 2U)
    {
        const lh_str_view_t msg = lh_str_view_lit("malformed string literal");
        lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                                   lh_str_view_get_size(lh_addr_of(msg)));
        return lh_null;
    }

    const lh_str_ptr begin = lh_ptr_add_by_offset(const lh_char_t, lh_str_view_get_begin(lh_addr_of(raw)), 1U);
    const lh_usize_t len = raw_len - 2U;
    lh_str_view_t inner;
    lh_str_view_init_by_size(lh_addr_of(inner), begin, len);

    if (!lh_str_ptr_contains_char(begin, len, lh_char_map_backslash))
    {
        lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
        return lh_web_js_node_create_string(inner);
    }

    lh_str_t unescaped;
    lh_str_init(lh_addr_of(unescaped));
    for (lh_usize_t i = 0U; i < len; ++i)
    {
        const lh_char_t ch = begin[i];
        if (ch != lh_char_map_backslash || i + 1U >= len)
        {
            lh_str_push_back(lh_addr_of(unescaped), ch);
            continue;
        }
        ++i;
        const lh_char_t esc = begin[i];
        switch (esc)
        {
        case lh_char_map_small_n:
            lh_str_push_back(lh_addr_of(unescaped), lh_char_map_lf);
            break;
        case lh_char_map_small_r:
            lh_str_push_back(lh_addr_of(unescaped), lh_char_map_cr);
            break;
        case lh_char_map_small_t:
            lh_str_push_back(lh_addr_of(unescaped), lh_char_map_ht);
            break;
        case lh_char_map_small_b:
            lh_str_push_back(lh_addr_of(unescaped), lh_char_map_bs);
            break;
        case lh_char_map_small_f:
            lh_str_push_back(lh_addr_of(unescaped), lh_char_map_ff);
            break;
        case lh_char_map_digit_0:
            lh_str_push_back(lh_addr_of(unescaped), lh_char_map_nul);
            break;
        default:
            lh_str_push_back(lh_addr_of(unescaped), esc);
            break;
        }
    }

    lh_str_view_t value;
    lh_str_as_view(lh_addr_of(unescaped), lh_addr_of(value));
    lh_web_js_node_t *node = lh_web_js_node_create_string(value);
    lh_str_deinit(lh_addr_of(unescaped));
    if (!lh_web_js_parser_try_advance(self))
    {
        lh_web_js_node_destroy(node);
        return lh_null;
    }
    return node;
}

lh_bool_t
lh_web_js_parser_try_parse_function_parts(lh_web_js_parser_t *self, lh_web_js_node_t *fn)
{
    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("(")),
        lh_bool_false);

    if (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(")")))
    {
        while (lh_bool_true)
        {
            lh_str_view_t param;
            lh_return_ifn(lh_web_js_parser_try_expect_ident(self, lh_addr_of(param)), lh_bool_false);
            lh_web_js_node_push_param(fn, param);
            if (!lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                              lh_str_view_lit(",")))
            {
                break;
            }
        }
    }

    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(")")),
        lh_bool_false);
    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("{")),
        lh_bool_false);

    while (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("}")))
    {
        if (lh_web_js_parser_is_at_end(self))
        {
            const lh_str_view_t msg = lh_str_view_lit("unterminated function body");
            lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                                       lh_str_view_get_size(lh_addr_of(msg)));
            return lh_bool_false;
        }
        lh_web_js_node_t *stmt = lh_web_js_parser_try_parse_statement(self);
        lh_return_if(lh_null_eq(stmt), lh_bool_false);
        lh_web_js_node_push_statement(fn, stmt);
    }

    return lh_web_js_parser_try_advance(self);
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_array(lh_web_js_parser_t *self)
{
    lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
    lh_web_js_node_t *arr = lh_web_js_node_create_with_kind(lh_web_js_kind_array);

    while (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("]")))
    {
        if (lh_web_js_parser_is_at_end(self))
        {
            lh_web_js_node_destroy(arr);
            const lh_str_view_t msg = lh_str_view_lit("unterminated array literal");
            lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                                       lh_str_view_get_size(lh_addr_of(msg)));
            return lh_null;
        }
        lh_web_js_node_t *elem = lh_web_js_parser_try_parse_assignment(self);
        if (lh_null_eq(elem))
        {
            lh_web_js_node_destroy(arr);
            return lh_null;
        }
        lh_web_js_node_push_back(arr, elem);
        if (!lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                          lh_str_view_lit(",")))
        {
            break;
        }
    }

    if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("]")))
    {
        lh_web_js_node_destroy(arr);
        return lh_null;
    }
    return arr;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_object(lh_web_js_parser_t *self)
{
    lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
    lh_web_js_node_t *obj = lh_web_js_node_create_with_kind(lh_web_js_kind_object);

    while (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("}")))
    {
        if (lh_web_js_parser_is_at_end(self))
        {
            lh_web_js_node_destroy(obj);
            const lh_str_view_t msg = lh_str_view_lit("unterminated object literal");
            lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                                       lh_str_view_get_size(lh_addr_of(msg)));
            return lh_null;
        }

        lh_str_view_t key;
        if (!lh_web_js_parser_try_expect_ident(self, lh_addr_of(key)))
        {
            lh_web_js_node_destroy(obj);
            return lh_null;
        }

        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(":")))
        {
            lh_web_js_node_destroy(obj);
            return lh_null;
        }

        lh_web_js_node_t *val = lh_web_js_parser_try_parse_assignment(self);
        if (lh_null_eq(val))
        {
            lh_web_js_node_destroy(obj);
            return lh_null;
        }

        lh_web_js_node_push_back(obj, lh_web_js_node_create_property(key, val));
        if (!lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                          lh_str_view_lit(",")))
        {
            break;
        }
    }

    if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("}")))
    {
        lh_web_js_node_destroy(obj);
        return lh_null;
    }
    return obj;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_primary(lh_web_js_parser_t *self)
{
    lh_return_ifn(lh_web_js_parser_has_token(self), lh_null);
    const lh_web_js_token_t *tok = lh_web_js_parser_get_current(self);
    const lh_web_js_token_kind_t kind = lh_web_js_token_get_kind(tok);

    if (kind == lh_web_js_token_kind_identifier)
    {
        const lh_str_view_t name = lh_web_js_parser_get_current_view(self);
        lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
        return lh_web_js_node_create_ident(name);
    }

    if (kind == lh_web_js_token_kind_number)
    {
        const lh_real_t num = lh_web_js_token_get_value(tok);
        const lh_ullong_t integer = lh_cast_static(lh_ullong_t, num);
        if (num < 0.0 || lh_cast_static(lh_real_t, integer) != num)
        {
            const lh_str_view_t msg = lh_str_view_lit("unsupported non-integer number");
            lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                                       lh_str_view_get_size(lh_addr_of(msg)));
            return lh_null;
        }
        lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
        return lh_web_js_node_create_number(integer);
    }

    if (kind == lh_web_js_token_kind_string)
    {
        return lh_web_js_parser_create_string_from_token(self);
    }

    if (kind == lh_web_js_token_kind_keyword)
    {
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("null")))
        {
            return lh_web_js_node_create_with_kind(lh_web_js_kind_null);
        }
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("this")))
        {
            return lh_web_js_node_create_with_kind(lh_web_js_kind_this);
        }
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("true")))
        {
            return lh_web_js_node_create_bool(lh_bool_true);
        }
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("false")))
        {
            return lh_web_js_node_create_bool(lh_bool_false);
        }
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("function")))
        {
            lh_web_js_node_t *fn = lh_null;
            if (lh_web_js_parser_has_token(self) &&
                lh_web_js_token_get_kind(lh_web_js_parser_get_current(self)) ==
                    lh_web_js_token_kind_identifier)
            {
                const lh_str_view_t name = lh_web_js_parser_get_current_view(self);
                lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
                fn = lh_web_js_node_create_named(lh_web_js_kind_function_expression, name);
                lh_web_js_node_push_back(fn, lh_web_js_node_create_with_kind(lh_web_js_kind_block));
            }
            else
            {
                fn = lh_web_js_node_create_with_kind(lh_web_js_kind_function_expression);
                lh_web_js_node_push_back(fn, lh_web_js_node_create_with_kind(lh_web_js_kind_block));
            }
            if (!lh_web_js_parser_try_parse_function_parts(self, fn))
            {
                lh_web_js_node_destroy(fn);
                return lh_null;
            }
            return fn;
        }
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("(")))
    {
        lh_web_js_node_t *expr = lh_web_js_parser_try_parse_expression(self);
        lh_return_if(lh_null_eq(expr), lh_null);
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(")")))
        {
            lh_web_js_node_destroy(expr);
            return lh_null;
        }
        return expr;
    }

    if (lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("[")))
    {
        return lh_web_js_parser_try_parse_array(self);
    }

    if (lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("{")))
    {
        return lh_web_js_parser_try_parse_object(self);
    }

    const lh_str_view_t msg = lh_str_view_lit("expected expression");
    lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                               lh_str_view_get_size(lh_addr_of(msg)));
    return lh_null;
}

lh_bool_t
lh_web_js_parser_try_parse_arguments(lh_web_js_parser_t *self, lh_web_js_node_t *call_or_new)
{
    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("(")),
        lh_bool_false);

    if (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(")")))
    {
        while (lh_bool_true)
        {
            lh_web_js_node_t *arg = lh_web_js_parser_try_parse_assignment(self);
            lh_return_if(lh_null_eq(arg), lh_bool_false);
            lh_web_js_node_push_back(call_or_new, arg);
            if (!lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                              lh_str_view_lit(",")))
            {
                break;
            }
        }
    }

    return lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                       lh_str_view_lit(")"));
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_member_chain(lh_web_js_parser_t *self, lh_bool_t allow_call)
{
    lh_web_js_node_t *expr = lh_null;
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("new")))
    {
        lh_web_js_node_t *callee = lh_web_js_parser_try_parse_member_chain(self, lh_bool_false);
        lh_return_if(lh_null_eq(callee), lh_null);
        expr = lh_web_js_node_create_new(callee);
        if (lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("(")))
        {
            if (!lh_web_js_parser_try_parse_arguments(self, expr))
            {
                lh_web_js_node_destroy(expr);
                return lh_null;
            }
        }
    }
    else
    {
        expr = lh_web_js_parser_try_parse_primary(self);
        lh_return_if(lh_null_eq(expr), lh_null);
    }

    while (lh_bool_true)
    {
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(".")))
        {
            lh_str_view_t prop;
            if (!lh_web_js_parser_try_expect_ident(self, lh_addr_of(prop)))
            {
                lh_web_js_node_destroy(expr);
                return lh_null;
            }
            expr = lh_web_js_node_create_member(expr, prop);
            continue;
        }

        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit("[")))
        {
            lh_web_js_node_t *index = lh_web_js_parser_try_parse_expression(self);
            if (lh_null_eq(index))
            {
                lh_web_js_node_destroy(expr);
                return lh_null;
            }
            if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                             lh_str_view_lit("]")))
            {
                lh_web_js_node_destroy(index);
                lh_web_js_node_destroy(expr);
                return lh_null;
            }
            expr = lh_web_js_node_create_index(expr, index);
            continue;
        }

        if (allow_call && lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation,
                                                    lh_str_view_lit("(")))
        {
            lh_web_js_node_t *call = lh_web_js_node_create_call(expr);
            if (!lh_web_js_parser_try_parse_arguments(self, call))
            {
                lh_web_js_node_destroy(call);
                return lh_null;
            }
            expr = call;
            continue;
        }

        break;
    }

    return expr;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_postfix(lh_web_js_parser_t *self)
{
    lh_web_js_node_t *expr = lh_web_js_parser_try_parse_member_chain(self, lh_bool_true);
    lh_return_if(lh_null_eq(expr), lh_null);

    if (!lh_web_js_parser_had_newline(self))
    {
        const lh_web_js_op_t op = lh_web_js_parser_match_op(self, lh_web_js_op_increment,
                                                             lh_web_js_op_decrement);
        if (op != lh_web_js_op_none)
        {
            if (!lh_web_js_parser_try_advance(self))
            {
                lh_web_js_node_destroy(expr);
                return lh_null;
            }
            return lh_web_js_node_create_postfix(op, expr);
        }
    }

    return expr;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_unary(lh_web_js_parser_t *self)
{
    const lh_web_js_op_t prefix_op = lh_web_js_parser_match_op(self, lh_web_js_op_increment,
                                                                lh_web_js_op_decrement);
    if (prefix_op != lh_web_js_op_none)
    {
        lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
        lh_web_js_node_t *operand = lh_web_js_parser_try_parse_unary(self);
        lh_return_if(lh_null_eq(operand), lh_null);
        return lh_web_js_node_create_prefix(prefix_op, operand);
    }

    const lh_web_js_op_t unary_op = lh_web_js_parser_match_op(self, lh_web_js_op_not,
                                                               lh_web_js_op_delete);
    if (unary_op != lh_web_js_op_none)
    {
        lh_return_ifn(lh_web_js_parser_try_advance(self), lh_null);
        lh_web_js_node_t *operand = lh_web_js_parser_try_parse_unary(self);
        lh_return_if(lh_null_eq(operand), lh_null);
        return lh_web_js_node_create_unary(unary_op, operand);
    }

    return lh_web_js_parser_try_parse_postfix(self);
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_binary(lh_web_js_parser_t *self, lh_web_js_precedence_t min_prec)
{
    lh_web_js_node_t *left = lh_web_js_parser_try_parse_unary(self);
    lh_return_if(lh_null_eq(left), lh_null);

    while (lh_bool_true)
    {
        const lh_web_js_op_t op = lh_web_js_parser_match_op(self, lh_web_js_op_add,
                                                             lh_web_js_op_or);
        if (op == lh_web_js_op_none)
        {
            break;
        }
        const lh_web_js_precedence_t prec = lh_web_js_op_get_precedence(op);
        if (prec < min_prec)
        {
            break;
        }
        if (!lh_web_js_parser_try_advance(self))
        {
            lh_web_js_node_destroy(left);
            return lh_null;
        }
        lh_web_js_node_t *right = lh_web_js_parser_try_parse_binary(self, prec + 1U);
        if (lh_null_eq(right))
        {
            lh_web_js_node_destroy(left);
            return lh_null;
        }
        left = lh_web_js_node_create_binary(op, left, right);
    }

    return left;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_assignment(lh_web_js_parser_t *self)
{
    lh_web_js_node_t *expr = lh_web_js_parser_try_parse_binary(self, lh_web_js_precedence_or);
    lh_return_if(lh_null_eq(expr), lh_null);

    const lh_web_js_op_t assign_op = lh_web_js_parser_match_op(self, lh_web_js_op_assign,
                                                                lh_web_js_op_bit_or_assign);
    if (assign_op != lh_web_js_op_none)
    {
        if (!lh_web_js_parser_try_advance(self))
        {
            lh_web_js_node_destroy(expr);
            return lh_null;
        }
        lh_web_js_node_t *value = lh_web_js_parser_try_parse_assignment(self);
        if (lh_null_eq(value))
        {
            lh_web_js_node_destroy(expr);
            return lh_null;
        }
        return lh_web_js_node_create_assign(assign_op, expr, value);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("?")))
    {
        lh_web_js_node_t *consequent = lh_web_js_parser_try_parse_assignment(self);
        if (lh_null_eq(consequent))
        {
            lh_web_js_node_destroy(expr);
            return lh_null;
        }
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(":")))
        {
            lh_web_js_node_destroy(consequent);
            lh_web_js_node_destroy(expr);
            return lh_null;
        }
        lh_web_js_node_t *alternate = lh_web_js_parser_try_parse_assignment(self);
        if (lh_null_eq(alternate))
        {
            lh_web_js_node_destroy(consequent);
            lh_web_js_node_destroy(expr);
            return lh_null;
        }
        return lh_web_js_node_create_conditional(expr, consequent, alternate);
    }

    return expr;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_expression(lh_web_js_parser_t *self)
{
    lh_web_js_node_t *first = lh_web_js_parser_try_parse_assignment(self);
    lh_return_if(lh_null_eq(first), lh_null);

    if (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(",")))
    {
        return first;
    }

    lh_web_js_node_t *seq = lh_web_js_node_create_with_kind(lh_web_js_kind_sequence);
    lh_web_js_node_push_back(seq, first);

    while (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                        lh_str_view_lit(",")))
    {
        lh_web_js_node_t *next = lh_web_js_parser_try_parse_assignment(self);
        if (lh_null_eq(next))
        {
            lh_web_js_node_destroy(seq);
            return lh_null;
        }
        lh_web_js_node_push_back(seq, next);
    }

    return seq;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_block(lh_web_js_parser_t *self)
{
    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("{")),
        lh_null);
    lh_web_js_node_t *block = lh_web_js_node_create_with_kind(lh_web_js_kind_block);

    while (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("}")))
    {
        if (lh_web_js_parser_is_at_end(self))
        {
            lh_web_js_node_destroy(block);
            const lh_str_view_t msg = lh_str_view_lit("unterminated block");
            lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                                       lh_str_view_get_size(lh_addr_of(msg)));
            return lh_null;
        }
        lh_web_js_node_t *stmt = lh_web_js_parser_try_parse_statement(self);
        if (lh_null_eq(stmt))
        {
            lh_web_js_node_destroy(block);
            return lh_null;
        }
        lh_web_js_node_push_back(block, stmt);
    }

    if (!lh_web_js_parser_try_advance(self))
    {
        lh_web_js_node_destroy(block);
        return lh_null;
    }
    return block;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_var_list(lh_web_js_parser_t *self)
{
    lh_web_js_node_t *var_node = lh_web_js_node_create_with_kind(lh_web_js_kind_var);

    while (lh_bool_true)
    {
        lh_str_view_t name;
        if (!lh_web_js_parser_try_expect_ident(self, lh_addr_of(name)))
        {
            lh_web_js_node_destroy(var_node);
            return lh_null;
        }
        lh_web_js_node_t *init = lh_null;
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit("=")))
        {
            init = lh_web_js_parser_try_parse_assignment(self);
            if (lh_null_eq(init))
            {
                lh_web_js_node_destroy(var_node);
                return lh_null;
            }
        }
        lh_web_js_node_add_declarator(var_node, name, init);
        if (!lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation,
                                          lh_str_view_lit(",")))
        {
            break;
        }
    }

    return var_node;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_if(lh_web_js_parser_t *self)
{
    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("(")),
        lh_null);
    lh_web_js_node_t *test = lh_web_js_parser_try_parse_expression(self);
    lh_return_if(lh_null_eq(test), lh_null);

    if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(")")))
    {
        lh_web_js_node_destroy(test);
        return lh_null;
    }

    lh_web_js_node_t *consequent = lh_web_js_parser_try_parse_statement(self);
    if (lh_null_eq(consequent))
    {
        lh_web_js_node_destroy(test);
        return lh_null;
    }

    lh_web_js_node_t *alternate = lh_null;
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("else")))
    {
        alternate = lh_web_js_parser_try_parse_statement(self);
        if (lh_null_eq(alternate))
        {
            lh_web_js_node_destroy(consequent);
            lh_web_js_node_destroy(test);
            return lh_null;
        }
    }

    return lh_web_js_node_create_if(test, consequent, alternate);
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_for(lh_web_js_parser_t *self)
{
    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("(")),
        lh_null);

    lh_web_js_node_t *init = lh_null;
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(";")))
    {
        init = lh_web_js_node_create_with_kind(lh_web_js_kind_empty);
    }
    else
    {
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("var")))
        {
            init = lh_web_js_parser_try_parse_var_list(self);
        }
        else
        {
            init = lh_web_js_parser_try_parse_expression(self);
        }
        lh_return_if(lh_null_eq(init), lh_null);
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(";")))
        {
            lh_web_js_node_destroy(init);
            return lh_null;
        }
    }

    lh_web_js_node_t *test = lh_null;
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(";")))
    {
        test = lh_web_js_node_create_with_kind(lh_web_js_kind_empty);
    }
    else
    {
        test = lh_web_js_parser_try_parse_expression(self);
        if (lh_null_eq(test))
        {
            lh_web_js_node_destroy(init);
            return lh_null;
        }
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(";")))
        {
            lh_web_js_node_destroy(test);
            lh_web_js_node_destroy(init);
            return lh_null;
        }
    }

    lh_web_js_node_t *update = lh_null;
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(")")))
    {
        update = lh_web_js_node_create_with_kind(lh_web_js_kind_empty);
    }
    else
    {
        update = lh_web_js_parser_try_parse_expression(self);
        if (lh_null_eq(update))
        {
            lh_web_js_node_destroy(test);
            lh_web_js_node_destroy(init);
            return lh_null;
        }
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(")")))
        {
            lh_web_js_node_destroy(update);
            lh_web_js_node_destroy(test);
            lh_web_js_node_destroy(init);
            return lh_null;
        }
    }

    lh_web_js_node_t *body = lh_web_js_parser_try_parse_statement(self);
    if (lh_null_eq(body))
    {
        lh_web_js_node_destroy(update);
        lh_web_js_node_destroy(test);
        lh_web_js_node_destroy(init);
        return lh_null;
    }

    return lh_web_js_node_create_for(init, test, update, body);
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_switch(lh_web_js_parser_t *self)
{
    lh_return_ifn(
        lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("(")),
        lh_null);
    lh_web_js_node_t *discriminant = lh_web_js_parser_try_parse_expression(self);
    lh_return_if(lh_null_eq(discriminant), lh_null);

    if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(")")))
    {
        lh_web_js_node_destroy(discriminant);
        return lh_null;
    }
    if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("{")))
    {
        lh_web_js_node_destroy(discriminant);
        return lh_null;
    }

    lh_web_js_node_t *sw = lh_web_js_node_create_switch(discriminant);
    while (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("}")))
    {
        lh_web_js_node_t *clause = lh_null;
        if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("case")))
        {
            lh_web_js_node_t *test = lh_web_js_parser_try_parse_expression(self);
            if (lh_null_eq(test))
            {
                lh_web_js_node_destroy(sw);
                return lh_null;
            }
            clause = lh_web_js_node_create_case(test);
        }
        else if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                              lh_str_view_lit("default")))
        {
            clause = lh_web_js_node_create_with_kind(lh_web_js_kind_default);
        }
        else
        {
            lh_web_js_node_destroy(sw);
            const lh_str_view_t msg = lh_str_view_lit("expected case or default");
            lh_web_js_parser_set_error(self, lh_str_view_get_begin(lh_addr_of(msg)),
                                       lh_str_view_get_size(lh_addr_of(msg)));
            return lh_null;
        }

        lh_web_js_node_push_back(sw, clause);
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(":")))
        {
            lh_web_js_node_destroy(sw);
            return lh_null;
        }

        while (!lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation,
                                          lh_str_view_lit("}")) &&
               !lh_web_js_parser_is_token(self, lh_web_js_token_kind_keyword,
                                          lh_str_view_lit("case")) &&
               !lh_web_js_parser_is_token(self, lh_web_js_token_kind_keyword,
                                          lh_str_view_lit("default")) &&
               !lh_web_js_parser_is_at_end(self))
        {
            lh_web_js_node_t *stmt = lh_web_js_parser_try_parse_statement(self);
            if (lh_null_eq(stmt))
            {
                lh_web_js_node_destroy(sw);
                return lh_null;
            }
            lh_web_js_node_push_statement(clause, stmt);
        }
    }

    if (!lh_web_js_parser_try_advance(self))
    {
        lh_web_js_node_destroy(sw);
        return lh_null;
    }
    return sw;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_try(lh_web_js_parser_t *self)
{
    lh_web_js_node_t *block = lh_web_js_parser_try_parse_block(self);
    lh_return_if(lh_null_eq(block), lh_null);

    lh_web_js_node_t *catch_node = lh_null;
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("catch")))
    {
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit("(")))
        {
            lh_web_js_node_destroy(block);
            return lh_null;
        }

        lh_str_view_t name;
        if (!lh_web_js_parser_try_expect_ident(self, lh_addr_of(name)))
        {
            lh_web_js_node_destroy(block);
            return lh_null;
        }
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(")")))
        {
            lh_web_js_node_destroy(block);
            return lh_null;
        }

        lh_web_js_node_t *handler = lh_web_js_parser_try_parse_block(self);
        if (lh_null_eq(handler))
        {
            lh_web_js_node_destroy(block);
            return lh_null;
        }
        catch_node = lh_web_js_node_create_named(lh_web_js_kind_catch, name);
        lh_web_js_node_push_back(catch_node, handler);
    }

    lh_web_js_node_t *finally_block = lh_null;
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                     lh_str_view_lit("finally")))
    {
        finally_block = lh_web_js_parser_try_parse_block(self);
        if (lh_null_eq(finally_block))
        {
            if (lh_null_ne(catch_node))
            {
                lh_web_js_node_destroy(catch_node);
            }
            lh_web_js_node_destroy(block);
            return lh_null;
        }
    }

    if (lh_null_eq(catch_node) && lh_null_eq(finally_block))
    {
        lh_web_js_node_destroy(block);
        return lh_null;
    }

    lh_web_js_node_t *node = lh_web_js_node_create_with_kind(lh_web_js_kind_try);
    lh_web_js_node_push_back(node, block);
    if (lh_null_ne(catch_node))
    {
        lh_web_js_node_push_back(node, catch_node);
    }
    if (lh_null_ne(finally_block))
    {
        lh_web_js_node_push_back(node, finally_block);
    }
    return node;
}

lh_web_js_node_t *
lh_web_js_parser_try_parse_statement(lh_web_js_parser_t *self)
{
    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_punctuation, lh_str_view_lit(";")))
    {
        return lh_web_js_node_create_with_kind(lh_web_js_kind_empty);
    }

    if (lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation, lh_str_view_lit("{")))
    {
        return lh_web_js_parser_try_parse_block(self);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("var")))
    {
        lh_web_js_node_t *var_node = lh_web_js_parser_try_parse_var_list(self);
        lh_return_if(lh_null_eq(var_node), lh_null);
        if (!lh_web_js_parser_try_consume_semicolon(self))
        {
            lh_web_js_node_destroy(var_node);
            return lh_null;
        }
        return var_node;
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                     lh_str_view_lit("function")))
    {
        lh_str_view_t name;
        lh_return_ifn(lh_web_js_parser_try_expect_ident(self, lh_addr_of(name)), lh_null);
        lh_web_js_node_t *fn = lh_web_js_node_create_function_declaration(name);
        if (!lh_web_js_parser_try_parse_function_parts(self, fn))
        {
            lh_web_js_node_destroy(fn);
            return lh_null;
        }
        return fn;
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("if")))
    {
        return lh_web_js_parser_try_parse_if(self);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("for")))
    {
        return lh_web_js_parser_try_parse_for(self);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("while")))
    {
        lh_return_ifn(lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                                  lh_str_view_lit("(")),
                      lh_null);
        lh_web_js_node_t *test = lh_web_js_parser_try_parse_expression(self);
        lh_return_if(lh_null_eq(test), lh_null);
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(")")))
        {
            lh_web_js_node_destroy(test);
            return lh_null;
        }
        lh_web_js_node_t *body = lh_web_js_parser_try_parse_statement(self);
        if (lh_null_eq(body))
        {
            lh_web_js_node_destroy(test);
            return lh_null;
        }
        return lh_web_js_node_create_while(test, body);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("do")))
    {
        lh_web_js_node_t *body = lh_web_js_parser_try_parse_statement(self);
        lh_return_if(lh_null_eq(body), lh_null);
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_keyword,
                                         lh_str_view_lit("while")) ||
            !lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit("(")))
        {
            lh_web_js_node_destroy(body);
            return lh_null;
        }
        lh_web_js_node_t *test = lh_web_js_parser_try_parse_expression(self);
        if (lh_null_eq(test))
        {
            lh_web_js_node_destroy(body);
            return lh_null;
        }
        if (!lh_web_js_parser_try_expect(self, lh_web_js_token_kind_punctuation,
                                         lh_str_view_lit(")")) ||
            !lh_web_js_parser_try_consume_semicolon(self))
        {
            lh_web_js_node_destroy(test);
            lh_web_js_node_destroy(body);
            return lh_null;
        }
        return lh_web_js_node_create_do_while(body, test);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("return")))
    {
        lh_web_js_node_t *arg = lh_null;
        if (!lh_web_js_parser_had_newline(self) &&
            !lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation,
                                       lh_str_view_lit(";")) &&
            !lh_web_js_parser_is_token(self, lh_web_js_token_kind_punctuation,
                                       lh_str_view_lit("}")) &&
            !lh_web_js_parser_is_at_end(self))
        {
            arg = lh_web_js_parser_try_parse_expression(self);
            lh_return_if(lh_null_eq(arg), lh_null);
        }
        if (!lh_web_js_parser_try_consume_semicolon(self))
        {
            if (lh_null_ne(arg))
            {
                lh_web_js_node_destroy(arg);
            }
            return lh_null;
        }
        return lh_web_js_node_create_return(arg);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("break")))
    {
        lh_return_ifn(lh_web_js_parser_try_consume_semicolon(self), lh_null);
        return lh_web_js_node_create_with_kind(lh_web_js_kind_break);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword,
                                     lh_str_view_lit("continue")))
    {
        lh_return_ifn(lh_web_js_parser_try_consume_semicolon(self), lh_null);
        return lh_web_js_node_create_with_kind(lh_web_js_kind_continue);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("switch")))
    {
        return lh_web_js_parser_try_parse_switch(self);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("try")))
    {
        return lh_web_js_parser_try_parse_try(self);
    }

    if (lh_web_js_parser_try_consume(self, lh_web_js_token_kind_keyword, lh_str_view_lit("throw")))
    {
        lh_return_if(lh_web_js_parser_had_newline(self), lh_null);
        lh_web_js_node_t *arg = lh_web_js_parser_try_parse_expression(self);
        lh_return_if(lh_null_eq(arg), lh_null);
        if (!lh_web_js_parser_try_consume_semicolon(self))
        {
            lh_web_js_node_destroy(arg);
            return lh_null;
        }
        return lh_web_js_node_create_throw(arg);
    }

    lh_web_js_node_t *expr = lh_web_js_parser_try_parse_expression(self);
    lh_return_if(lh_null_eq(expr), lh_null);
    if (!lh_web_js_parser_try_consume_semicolon(self))
    {
        lh_web_js_node_destroy(expr);
        return lh_null;
    }
    return lh_web_js_node_create_expression(expr);
}

lh_web_js_node_t *
lh_web_js_parser_try_parse(lh_web_js_parser_t *self)
{
    lh_web_js_node_t *program = lh_web_js_node_create_with_kind(lh_web_js_kind_program);

    while (!lh_web_js_parser_is_at_end(self))
    {
        lh_web_js_node_t *stmt = lh_web_js_parser_try_parse_statement(self);
        if (lh_null_eq(stmt))
        {
            lh_web_js_node_destroy(program);
            return lh_null;
        }
        lh_web_js_node_push_statement(program, stmt);
    }

    lh_str_ptr msg = lh_null;
    lh_usize_t len = 0U;
    if (lh_web_js_parser_get_error(self, lh_addr_of(msg), lh_addr_of(len)))
    {
        lh_web_js_node_destroy(program);
        return lh_null;
    }

    return program;
}
