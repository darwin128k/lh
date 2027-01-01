/**
 * @file op.c
 * @brief ::lh_web_js_op_t: each operator's text and precedence.
 */

#include <lh/core/web/js/op.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
op_text(lh_web_js_op_t op)
{
    lh_str_view_t view = lh_web_js_op_get_text(op);

    return lh_test_string_from_bytes(lh_str_view_get_data(&view) ? lh_str_view_get_data(&view) : "",
                                     lh_str_view_get_size(&view));
}

lh_void
web_js_op_spells_every_operator(lh_test_t *test)
{
    lh_test_check_string_eq(test, op_text(lh_web_js_op_none), "");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_not), "!");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_typeof), "typeof");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_increment), "++");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_add), "+");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_ushr), ">>>");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_instanceof), "instanceof");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_strict_ne), "!==");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_or), "||");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_assign), "=");
    lh_test_check_string_eq(test, op_text(lh_web_js_op_bit_or_assign), "|=");
    lh_test_check_string_eq(test, op_text(LH_WEB_JS_OP_COUNT), "");
}

lh_void
web_js_op_ranks_operators_by_precedence(lh_test_t *test)
{
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_mul),
                     lh_web_js_precedence_multiplicative);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_add),
                     lh_web_js_precedence_additive);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_shl),
                     lh_web_js_precedence_shift);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_in),
                     lh_web_js_precedence_relational);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_strict_eq),
                     lh_web_js_precedence_equality);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_bit_and),
                     lh_web_js_precedence_bit_and);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_and), lh_web_js_precedence_and);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_or), lh_web_js_precedence_or);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_add_assign),
                     lh_web_js_precedence_assign);
    lh_test_check_eq(test, lh_web_js_op_get_precedence(lh_web_js_op_not),
                     lh_web_js_precedence_unary);
    lh_test_check_lt(test, lh_web_js_op_get_precedence(lh_web_js_op_add),
                     lh_web_js_op_get_precedence(lh_web_js_op_mul));
}

lh_void
web_js_op_words_need_spaces(lh_test_t *test)
{
    lh_test_check(test, lh_web_js_op_is_word(lh_web_js_op_typeof));
    lh_test_check(test, lh_web_js_op_is_word(lh_web_js_op_in));
    lh_test_check(test, lh_web_js_op_is_word(lh_web_js_op_instanceof));
    lh_test_check(test, !lh_web_js_op_is_word(lh_web_js_op_add));
    lh_test_check(test, !lh_web_js_op_is_word(lh_web_js_op_none));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_js_op, spells_every_operator),
    lh_test_entry_of(web_js_op, ranks_operators_by_precedence),
    lh_test_entry_of(web_js_op, words_need_spaces),
};

const lh_test_list_t lh_core_web_js_op_tests = lh_test_list_initializer(entries);
