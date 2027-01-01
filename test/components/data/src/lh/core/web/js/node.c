/**
 * @file node.c
 * @brief ::lh_web_js_node_t: shapes, owned children, functions and statements.
 */

#include <lh/core/web/js/node.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
web_js_node_init_has_no_kind_and_no_children(lh_test_t *test)
{
    lh_web_js_node_t node;

    lh_web_js_node_init(&node);
    lh_test_check(test, lh_web_js_node_has_kind(&node, lh_web_js_kind_none));
    lh_test_check_eq(test, lh_web_js_node_get_op(&node), lh_web_js_op_none);
    lh_test_check(test, !lh_web_js_node_get_flag(&node));
    lh_test_check_eq(test, lh_web_js_node_get_first(&node), lh_null);
    lh_test_check_eq(test, lh_web_js_node_get_size(&node), 0U);
    lh_web_js_node_deinit(&node);
}

lh_void
web_js_node_literals_keep_their_value(lh_test_t *test)
{
    lh_web_js_node_t *ident = lh_web_js_node_create_ident_lit("window");
    lh_web_js_node_t *number = lh_web_js_node_create_number(LH_ULLONG_T_MAX);
    lh_web_js_node_t *string = lh_web_js_node_create_string_lit("it's");
    lh_web_js_node_t *regex =
        lh_web_js_node_create_regex(lh_str_view_lit("a+"), lh_str_view_lit("g"));
    lh_web_js_node_t *yes = lh_web_js_node_create_bool(lh_bool_true);

    lh_test_check(test, lh_web_js_node_has_kind(ident, lh_web_js_kind_ident));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_name_view(ident)),
                            "window");
    lh_test_check(test, lh_web_js_node_has_kind(number, lh_web_js_kind_number));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_text_view(number)),
                            "18446744073709551615");
    lh_test_check(test, lh_web_js_node_has_kind(string, lh_web_js_kind_string));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_text_view(string)),
                            "it's");
    lh_test_check(test, lh_web_js_node_has_kind(regex, lh_web_js_kind_regex));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_text_view(regex)),
                            "a+");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_name_view(regex)),
                            "g");
    lh_test_check(test, lh_web_js_node_has_kind(yes, lh_web_js_kind_bool));
    lh_test_check(test, lh_web_js_node_get_flag(yes));
    lh_web_js_node_destroy(yes);
    lh_web_js_node_destroy(regex);
    lh_web_js_node_destroy(string);
    lh_web_js_node_destroy(number);
    lh_web_js_node_destroy(ident);
}

lh_void
web_js_node_operators_own_their_operands(lh_test_t *test)
{
    lh_web_js_node_t *left = lh_web_js_node_create_ident_lit("a");
    lh_web_js_node_t *right = lh_web_js_node_create_number(1U);
    lh_web_js_node_t *sum = lh_web_js_node_create_binary(lh_web_js_op_add, left, right);
    lh_web_js_node_t *postfix =
        lh_web_js_node_create_postfix(lh_web_js_op_increment, lh_web_js_node_create_ident_lit("i"));
    lh_web_js_node_t *prefix =
        lh_web_js_node_create_prefix(lh_web_js_op_decrement, lh_web_js_node_create_ident_lit("i"));

    lh_test_check(test, lh_web_js_node_has_kind(sum, lh_web_js_kind_binary));
    lh_test_check_eq(test, lh_web_js_node_get_op(sum), lh_web_js_op_add);
    lh_test_check_eq(test, lh_web_js_node_get_first(sum), left);
    lh_test_check_eq(test, lh_web_js_node_get_next(sum, left), right);
    lh_test_check_eq(test, lh_web_js_node_get_last(sum), right);
    lh_test_check_eq(test, lh_web_js_node_get_size(sum), 2U);
    lh_test_check(test, !lh_web_js_node_get_flag(postfix));
    lh_test_check(test, lh_web_js_node_get_flag(prefix));
    lh_web_js_node_destroy(prefix);
    lh_web_js_node_destroy(postfix);
    lh_web_js_node_destroy(sum);
}

lh_void
web_js_node_members_and_calls(lh_test_t *test)
{
    lh_web_js_node_t *call = lh_web_js_node_create_call(
        lh_web_js_node_create_member_lit(lh_web_js_node_create_ident_lit("x"), "fill"));
    lh_web_js_node_t *argument = lh_web_js_node_create_number(0U);

    lh_test_check_eq(test, lh_web_js_node_push_back(call, argument), call);
    const lh_web_js_node_t *callee = lh_web_js_node_get_first(call);
    lh_test_require_ne(test, callee, lh_null);
    lh_test_check(test, lh_web_js_node_has_kind(callee, lh_web_js_kind_member));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_name_view(callee)),
                            "fill");
    lh_test_check_eq(test, lh_web_js_node_get_next(call, callee), argument);
    lh_web_js_node_destroy(call);
}

lh_void
web_js_node_functions_keep_parameters_before_the_body(lh_test_t *test)
{
    lh_web_js_node_t *function = lh_web_js_node_create_function_declaration(lh_str_view_lit("f"));
    lh_web_js_node_t *statement = lh_web_js_node_create_return(lh_null);

    lh_test_check(test, lh_web_js_node_is_function(function));
    lh_test_check_eq(test, lh_web_js_node_push_param(function, lh_str_view_lit("a")), function);
    lh_web_js_node_push_param(function, lh_str_view_lit("b"));
    lh_test_check_eq(test, lh_web_js_node_push_statement(function, statement), function);
    lh_test_require_eq(test, lh_web_js_node_get_size(function), 3U);
    const lh_web_js_node_t *a = lh_web_js_node_get_first(function);
    const lh_web_js_node_t *b = lh_web_js_node_get_next(function, a);
    const lh_web_js_node_t *body = lh_web_js_node_get_last(function);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_name_view(a)), "a");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_name_view(b)), "b");
    lh_test_check(test, lh_web_js_node_has_kind(body, lh_web_js_kind_block));
    lh_test_check_eq(test, lh_web_js_node_get_first(body), statement);
    lh_web_js_node_destroy(function);

    lh_web_js_node_t *expression = lh_web_js_node_create_function_expression();
    lh_test_check(test, lh_web_js_node_is_function(expression));
    lh_test_check(
        test, lh_web_js_node_has_kind(lh_web_js_node_get_last(expression), lh_web_js_kind_block));
    lh_web_js_node_destroy(expression);
}

lh_void
web_js_node_statements_have_their_shape(lh_test_t *test)
{
    lh_web_js_node_t *var =
        lh_web_js_node_create_var(lh_str_view_lit("a"), lh_web_js_node_create_number(1U));
    lh_web_js_node_t *loop = lh_web_js_node_create_for(
        lh_null, lh_null, lh_null, lh_web_js_node_create_with_kind(lh_web_js_kind_block));
    lh_web_js_node_t *attempt = lh_web_js_node_create_try(
        lh_web_js_node_create_with_kind(lh_web_js_kind_block), lh_str_view_lit("e"),
        lh_web_js_node_create_with_kind(lh_web_js_kind_block));

    lh_test_check_eq(test, lh_web_js_node_add_declarator(var, lh_str_view_lit("b"), lh_null), var);
    lh_test_check_eq(test, lh_web_js_node_get_size(var), 2U);
    lh_test_check_eq(test, lh_web_js_node_get_first(lh_web_js_node_get_last(var)), lh_null);
    /* Missing clauses become empty nodes, so a loop always has four children. */
    lh_test_require_eq(test, lh_web_js_node_get_size(loop), 4U);
    lh_test_check(test,
                  lh_web_js_node_has_kind(lh_web_js_node_get_first(loop), lh_web_js_kind_empty));
    const lh_web_js_node_t *handler = lh_web_js_node_get_last(attempt);
    lh_test_check(test, lh_web_js_node_has_kind(handler, lh_web_js_kind_catch));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_js_node_get_name_view(handler)),
                            "e");
    lh_web_js_node_destroy(attempt);
    lh_web_js_node_destroy(loop);
    lh_web_js_node_destroy(var);
}

lh_void
web_js_node_clear_drops_children_and_text(lh_test_t *test)
{
    lh_web_js_node_t node;

    lh_web_js_node_init(&node);
    lh_web_js_node_set_string(&node, lh_str_view_lit("x"));
    lh_web_js_node_push_back(&node, lh_web_js_node_create_ident_lit("a"));
    lh_web_js_node_clear(&node);
    lh_test_check(test, lh_web_js_node_has_kind(&node, lh_web_js_kind_none));
    lh_test_check_eq(test, lh_web_js_node_get_size(&node), 0U);
    lh_test_check(test, lh_str_is_empty(lh_web_js_node_get_text(&node)));
    lh_web_js_node_deinit(&node);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_js_node, init_has_no_kind_and_no_children),
    lh_test_entry_of(web_js_node, literals_keep_their_value),
    lh_test_entry_of(web_js_node, operators_own_their_operands),
    lh_test_entry_of(web_js_node, members_and_calls),
    lh_test_entry_of(web_js_node, functions_keep_parameters_before_the_body),
    lh_test_entry_of(web_js_node, statements_have_their_shape),
    lh_test_entry_of(web_js_node, clear_drops_children_and_text),
};

const lh_test_list_t lh_core_web_js_node_tests = lh_test_list_initializer(entries);
