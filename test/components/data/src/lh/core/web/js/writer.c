/**
 * @file writer.c
 * @brief ::lh_web_js_writer_t: JavaScript text from a node tree - names checked,
 *        strings escaped, parentheses only where precedence needs them.
 */

#include <lh/core/web/js/writer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_web_js_node_t *
id(const char *name)
{
    lh_str_view_t view;

    lh_str_view_init(&view, name);
    return lh_web_js_node_create_ident(view);
}

lh_web_js_node_t *
num(lh_ullong_t value)
{
    return lh_web_js_node_create_number(value);
}

lh_web_js_node_t *
str(const char *value)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, value, lh_test_text_get_size(value));
    return lh_web_js_node_create_string(view);
}

lh_web_js_node_t *
bin(lh_web_js_op_t op, lh_web_js_node_t *left, lh_web_js_node_t *right)
{
    return lh_web_js_node_create_binary(op, left, right);
}

lh_web_js_node_t *
un(lh_web_js_op_t op, lh_web_js_node_t *operand)
{
    return lh_web_js_node_create_unary(op, operand);
}

/* Write @p node as a statement or program, report through @p ok, and free it. */
lh_test_string_t
writer_test_write(lh_test_t *test, lh_web_js_node_t *node, lh_bool_t *ok)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_js_writer_t writer;
    lh_web_js_writer_init(&writer, &out);
    const lh_bool_t written = lh_web_js_writer_try_write(&writer, node);
    if (ok != lh_null)
    {
        *ok = written;
    }
    else
    {
        lh_test_check(test, written);
    }
    lh_test_string_t text = lh_test_string_from_bytes(
        lh_str_get_data(&out) ? lh_str_get_data(&out) : "", lh_str_get_size(&out));
    lh_str_deinit(&out);
    lh_web_js_node_destroy(node);
    return text;
}

/* Write the expression @p node alone (no statement around it) and free it. */
lh_test_string_t
expr(lh_test_t *test, lh_web_js_node_t *node, lh_bool_t *ok)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_js_writer_t writer;
    lh_web_js_writer_init(&writer, &out);
    const lh_bool_t written =
        lh_web_js_writer_try_write_expression(&writer, node, lh_web_js_precedence_lowest);
    if (ok != lh_null)
    {
        *ok = written;
    }
    else
    {
        lh_test_check(test, written);
    }
    lh_test_string_t text = lh_test_string_from_bytes(
        lh_str_get_data(&out) ? lh_str_get_data(&out) : "", lh_str_get_size(&out));
    lh_str_deinit(&out);
    lh_web_js_node_destroy(node);
    return text;
}

/* Write @p node with one brick and report through @p ok; free it. */
lh_test_string_t
write_brick(lh_test_t *test, lh_bool_t (*brick)(lh_web_js_writer_t *, const lh_web_js_node_t *),
            lh_web_js_node_t *node, lh_bool_t *ok)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_js_writer_t writer;
    lh_web_js_writer_init(&writer, &out);
    const lh_bool_t written = brick(&writer, node);
    if (ok != lh_null)
    {
        *ok = written;
    }
    else
    {
        lh_test_check(test, written);
    }
    lh_test_string_t text = lh_test_string_from_bytes(
        lh_str_get_data(&out) ? lh_str_get_data(&out) : "", lh_str_get_size(&out));
    lh_str_deinit(&out);
    lh_web_js_node_destroy(node);
    return text;
}

lh_web_js_node_t *
object(const char *key, lh_web_js_node_t *value)
{
    lh_str_view_t view;

    lh_str_view_init(&view, key);
    return lh_web_js_node_push_back(lh_web_js_node_create_with_kind(lh_web_js_kind_object),
                                    lh_web_js_node_create_property(view, value));
}

/* ── strings and keys (ported from the old string DSL's tests) ───────────── */

lh_void
web_js_writer_strings_escape_quotes_backslashes_and_controls(lh_test_t *test)
{
    lh_test_check_string_eq(test, expr(test, str("alpha'bravo\\charlie\n\r\tend"), lh_null),
                            "'alpha\\'bravo\\\\charlie\\n\\r\\tend'");
    lh_test_check_string_eq(test, expr(test, str(""), lh_null), "''");
    lh_test_check_string_eq(test, expr(test, str("'\\\n\t\r\xc3\xa9"), lh_null),
                            "'\\'\\\\\\n\\t\\r\xc3\xa9'");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_string(lh_str_view_lit("\x01\x1f\0")), lh_null),
        "'\\x01\\x1f\\x00'");
}

lh_void
web_js_writer_strings_cannot_close_the_script_element(lh_test_t *test)
{
    lh_test_check_string_eq(test, expr(test, str("</script><"), lh_null), "'\\x3c/script>\\x3c'");
}

lh_void
web_js_writer_object_keys_are_bare_names_or_computed_strings(lh_test_t *test)
{
    lh_web_js_node_t *keys = lh_web_js_node_create_with_kind(lh_web_js_kind_object);
    const char *names[] = {
        "x", "null", "$a_9", "__proto__", "1x", "\xc3\xa9", "space and 'quote'", "</script>"};

    for (lh_usize_t i_name = 0; i_name < sizeof(names) / sizeof(names[0]); ++i_name)
    {
        const char *name = names[i_name];

        lh_str_view_t view;

        lh_str_view_init(&view, name);
        lh_web_js_node_push_back(keys, lh_web_js_node_create_property(view, num(7U)));
    }
    lh_test_check_string_eq(test, expr(test, keys, lh_null),
                            "{x:7,null:7,$a_9:7,['__proto__']:7,['1x']:7,['\xc3\xa9']:7,"
                            "['space and \\'quote\\'']:7,['\\x3c/script>']:7}");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_with_kind(lh_web_js_kind_object), lh_null), "{}");
}

/* ── checks ──────────────────────────────────────────────────────────────── */

lh_void
web_js_writer_checks_names_numbers_and_regexes(lh_test_t *test)
{
    lh_test_check(test, lh_web_js_writer_is_name(lh_str_view_lit("_a$1")));
    lh_test_check(test, !lh_web_js_writer_is_name(lh_str_view_lit("1a")));
    lh_test_check(test, !lh_web_js_writer_is_name(lh_str_view_lit("a-b")));
    lh_test_check(test, lh_web_js_writer_is_number(lh_str_view_lit("120")));
    lh_test_check(test, !lh_web_js_writer_is_number(lh_str_view_lit("-1")));
    lh_test_check(test, !lh_web_js_writer_is_number(lh_str_view_lit("")));
    lh_test_check(test,
                  lh_web_js_writer_is_regex(lh_str_view_lit("scale=fit"), lh_str_view_lit("")));
    lh_test_check(test,
                  lh_web_js_writer_is_regex(lh_str_view_lit("a\\/b[x]"), lh_str_view_lit("gi")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit(""), lh_str_view_lit("")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit("*a"), lh_str_view_lit("")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit("a/b"), lh_str_view_lit("")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit("[/]"), lh_str_view_lit("")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit("a\\"), lh_str_view_lit("")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit("a<"), lh_str_view_lit("")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit("a\n"), lh_str_view_lit("")));
    lh_test_check(test, !lh_web_js_writer_is_regex(lh_str_view_lit("a"), lh_str_view_lit("x")));
    lh_test_check(test, lh_web_js_writer_needs_escape('<'));
    lh_test_check(test, lh_web_js_writer_needs_escape('\x1f'));
    lh_test_check(test, !lh_web_js_writer_needs_escape('"'));
}

lh_void
web_js_writer_rejects_what_it_cannot_write(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;

    expr(test, id("a b"), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    expr(test, lh_web_js_node_create_regex(lh_str_view_lit("a/b"), lh_str_view_lit("")), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    expr(test, lh_web_js_node_create_member_lit(id("a"), "-x"), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    writer_test_write(test, lh_web_js_node_create_with_kind(lh_web_js_kind_none), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    writer_test_write(test, lh_web_js_node_create_with_kind(lh_web_js_kind_var), &ok);
    lh_test_check(test, !ok);
}

/* ── expressions ─────────────────────────────────────────────────────────── */

lh_void
web_js_writer_parenthesizes_only_by_precedence(lh_test_t *test)
{
    lh_test_check_string_eq(
        test,
        expr(test, bin(lh_web_js_op_mul, bin(lh_web_js_op_add, id("a"), id("b")), id("c")),
             lh_null),
        "(a+b)*c");
    lh_test_check_string_eq(
        test,
        expr(test, bin(lh_web_js_op_add, id("a"), bin(lh_web_js_op_mul, id("b"), id("c"))),
             lh_null),
        "a+b*c");
    lh_test_check_string_eq(
        test,
        expr(test, bin(lh_web_js_op_sub, id("a"), bin(lh_web_js_op_sub, id("b"), id("c"))),
             lh_null),
        "a-(b-c)");
    lh_test_check_string_eq(
        test,
        expr(test, bin(lh_web_js_op_sub, bin(lh_web_js_op_sub, id("a"), id("b")), id("c")),
             lh_null),
        "a-b-c");
    lh_test_check_string_eq(
        test,
        expr(test, bin(lh_web_js_op_or, bin(lh_web_js_op_and, id("a"), id("b")), id("c")), lh_null),
        "a&&b||c");
    lh_test_check_string_eq(
        test,
        expr(test, bin(lh_web_js_op_and, bin(lh_web_js_op_or, id("a"), id("b")), id("c")), lh_null),
        "(a||b)&&c");
    lh_test_check_string_eq(
        test, expr(test, un(lh_web_js_op_not, bin(lh_web_js_op_add, id("a"), id("b"))), lh_null),
        "!(a+b)");
    lh_test_check_string_eq(
        test,
        expr(test, un(lh_web_js_op_typeof, lh_web_js_node_create_member_lit(id("op"), "m")),
             lh_null),
        "typeof op.m");
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_create_member_lit(bin(lh_web_js_op_add, id("a"), id("b")), "c"),
             lh_null),
        "(a+b).c");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_conditional(
                 lh_web_js_node_create_assign(lh_web_js_op_assign, id("a"), id("b")), id("c"),
                 lh_web_js_node_create_conditional(id("d"), id("e"), id("f"))),
             lh_null),
        "(a=b)?c:d?e:f");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_assign(
                 lh_web_js_op_assign, id("a"),
                 lh_web_js_node_create_assign(lh_web_js_op_add_assign, id("b"), num(1U))),
             lh_null),
        "a=b+=1");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_push_back(
                 lh_web_js_node_push_back(
                     lh_web_js_node_create_call(id("f")),
                     lh_web_js_node_push_back(
                         lh_web_js_node_push_back(
                             lh_web_js_node_create_with_kind(lh_web_js_kind_sequence), id("a")),
                         id("b"))),
                 id("c")),
             lh_null),
        "f((a,b),c)");
}

lh_void
web_js_writer_keeps_tokens_apart(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, expr(test, bin(lh_web_js_op_sub, id("a"), un(lh_web_js_op_minus, id("b"))), lh_null),
        "a-(-b)");
    lh_test_check_string_eq(test,
                            expr(test,
                                 bin(lh_web_js_op_add, id("a"),
                                     lh_web_js_node_create_prefix(lh_web_js_op_increment, id("b"))),
                                 lh_null),
                            "a+(++b)");
    lh_test_check_string_eq(
        test, expr(test, un(lh_web_js_op_minus, un(lh_web_js_op_minus, id("b"))), lh_null),
        "-(-b)");
    lh_test_check_string_eq(
        test,
        expr(test,
             bin(lh_web_js_op_div, id("a"),
                 lh_web_js_node_create_regex(lh_str_view_lit("x"), lh_str_view_lit(""))),
             lh_null),
        "a/(/x/)");
    lh_test_check_string_eq(
        test, expr(test, bin(lh_web_js_op_lt, id("a"), un(lh_web_js_op_not, id("b"))), lh_null),
        "a<(!b)");
    lh_test_check_string_eq(test, expr(test, bin(lh_web_js_op_in, id("a"), id("b")), lh_null),
                            "a in b");
    lh_test_check_string_eq(test, expr(test, un(lh_web_js_op_minus, num(1U)), lh_null), "-1");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_member_lit(num(1U), "x"), lh_null), "(1).x");
}

lh_void
web_js_writer_writes_calls_new_and_function_expressions(lh_test_t *test)
{
    lh_web_js_node_t *call = lh_web_js_node_create_call(lh_web_js_node_push_statement(
        lh_web_js_node_create_function_expression(), lh_web_js_node_create_return(num(1U))));
    lh_test_check_string_eq(
        test, writer_test_write(test, lh_web_js_node_create_expression(call), lh_null),
        "(function(){\nreturn 1;\n})();\n");
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_push_back(lh_web_js_node_create_new(id("WebSocket")), str("u")),
             lh_null),
        "new WebSocket('u')");
    lh_test_check_string_eq(test,
                            expr(test,
                                 lh_web_js_node_create_new(lh_web_js_node_create_member_lit(
                                     lh_web_js_node_create_call(id("f")), "C")),
                                 lh_null),
                            "new (f().C)()");
    lh_test_check_string_eq(
        test,
        writer_test_write(test, lh_web_js_node_create_expression(object("a", num(1U))), lh_null),
        "({a:1});\n");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_push_back(
                 lh_web_js_node_push_back(lh_web_js_node_create_with_kind(lh_web_js_kind_array),
                                          num(1U)),
                 lh_web_js_node_create_with_kind(lh_web_js_kind_null)),
             lh_null),
        "[1,null]");
}

/* ── statements ──────────────────────────────────────────────────────────── */

lh_void
web_js_writer_writes_one_statement_per_line(lh_test_t *test)
{
    lh_web_js_node_t *program = lh_web_js_node_create_with_kind(lh_web_js_kind_program);
    lh_web_js_node_t *function = lh_web_js_node_create_function_declaration(lh_str_view_lit("f"));

    lh_web_js_node_push_param(function, lh_str_view_lit("a"));
    lh_web_js_node_push_statement(function, lh_web_js_node_create_return(id("a")));
    lh_web_js_node_push_statement(
        program,
        lh_web_js_node_add_declarator(lh_web_js_node_create_var(lh_str_view_lit("x"), num(0U)),
                                      lh_str_view_lit("y"), lh_null));
    lh_web_js_node_push_statement(program, function);
    lh_web_js_node_push_statement(program, lh_web_js_node_create_with_kind(lh_web_js_kind_empty));
    lh_test_check_string_eq(test, writer_test_write(test, program, lh_null),
                            "var x=0,y;\nfunction f(a){\nreturn a;\n}\n;\n");
}

lh_void
web_js_writer_writes_if_else_and_guards_a_dangling_else(lh_test_t *test)
{
    lh_test_check_string_eq(
        test,
        writer_test_write(
            test,
            lh_web_js_node_create_if(
                id("a"), lh_web_js_node_create_expression(lh_web_js_node_create_call(id("f"))),
                lh_web_js_node_create_if(id("b"), lh_web_js_node_create_return(lh_null), lh_null)),
            lh_null),
        "if(a)f();\nelse if(b)return;\n");
    lh_test_check_string_eq(
        test,
        writer_test_write(
            test,
            lh_web_js_node_create_if(
                id("a"),
                lh_web_js_node_create_if(id("b"), lh_web_js_node_create_return(lh_null), lh_null),
                lh_web_js_node_create_with_kind(lh_web_js_kind_block)),
            lh_null),
        "if(a){\nif(b)return;\n}else{\n}\n");
}

lh_void
web_js_writer_writes_for_switch_and_try(lh_test_t *test)
{
    lh_web_js_node_t *loop = lh_web_js_node_create_for(
        lh_web_js_node_create_assign(lh_web_js_op_assign, id("i"), num(0U)),
        bin(lh_web_js_op_lt, id("i"), id("n")),
        lh_web_js_node_create_postfix(lh_web_js_op_increment, id("i")),
        lh_web_js_node_create_with_kind(lh_web_js_kind_block));
    lh_test_check_string_eq(test, writer_test_write(test, loop, lh_null), "for(i=0;i<n;i++){\n}\n");
    lh_test_check_string_eq(
        test,
        writer_test_write(
            test,
            lh_web_js_node_create_for(lh_null, lh_null, lh_null,
                                      lh_web_js_node_create_with_kind(lh_web_js_kind_break)),
            lh_null),
        "for(;;)break;\n");

    lh_web_js_node_t *choice = lh_web_js_node_create_switch(id("k"));
    lh_web_js_node_push_back(choice, lh_web_js_node_push_statement(
                                         lh_web_js_node_create_case(str("a")),
                                         lh_web_js_node_create_with_kind(lh_web_js_kind_break)));
    lh_web_js_node_push_back(choice, lh_web_js_node_push_statement(
                                         lh_web_js_node_create_with_kind(lh_web_js_kind_default),
                                         lh_web_js_node_create_return(num(0U))));
    lh_test_check_string_eq(test, writer_test_write(test, choice, lh_null),
                            "switch(k){\ncase 'a':\nbreak;\ndefault:\nreturn 0;\n}\n");

    lh_test_check_string_eq(
        test,
        writer_test_write(
            test,
            lh_web_js_node_create_try(
                lh_web_js_node_push_statement(
                    lh_web_js_node_create_with_kind(lh_web_js_kind_block),
                    lh_web_js_node_create_expression(lh_web_js_node_create_call(id("f")))),
                lh_str_view_lit("e"), lh_web_js_node_create_with_kind(lh_web_js_kind_block)),
            lh_null),
        "try{\nf();\n}catch(e){\n}\n");
}

lh_void
web_js_writer_needs_braces_only_for_if_and_for(lh_test_t *test)
{
    lh_web_js_node_t *condition = lh_web_js_node_create_with_kind(lh_web_js_kind_if);
    lh_web_js_node_t *loop = lh_web_js_node_create_with_kind(lh_web_js_kind_for);
    lh_web_js_node_t *statement = lh_web_js_node_create_return(lh_null);

    lh_test_check(test, lh_web_js_writer_needs_braces(condition));
    lh_test_check(test, lh_web_js_writer_needs_braces(loop));
    lh_test_check(test, !lh_web_js_writer_needs_braces(statement));
    lh_web_js_node_destroy(statement);
    lh_web_js_node_destroy(loop);
    lh_web_js_node_destroy(condition);
}

lh_void
web_js_writer_write_checks_the_result(lh_test_t *test)
{
    lh_web_js_node_t *bad = lh_web_js_node_create_expression(id("1a"));
    lh_str_t out;

    lh_str_init(&out);
    lh_web_js_writer_t writer;
    lh_web_js_writer_init(&writer, &out);
    lh_test_check_death(test, lh_web_js_writer_write(&writer, bad));
    lh_str_deinit(&out);
    lh_web_js_node_destroy(bad);
}

/* ── expression bricks ──────────────────────────────────────────────────── */

lh_void
web_js_writer_writes_literals(lh_test_t *test)
{
    lh_test_check_string_eq(test, expr(test, id("a"), lh_null), "a");
    lh_test_check_string_eq(test, expr(test, num(120U), lh_null), "120");
    lh_test_check_string_eq(test, expr(test, str("it's"), lh_null), "'it\\'s'");
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_create_regex(lh_str_view_lit("a.b"), lh_str_view_lit("gi")),
             lh_null),
        "/a.b/gi");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_with_kind(lh_web_js_kind_null), lh_null), "null");
    lh_test_check_string_eq(test, expr(test, lh_web_js_node_create_bool(lh_bool_true), lh_null),
                            "true");
    lh_test_check_string_eq(test, expr(test, lh_web_js_node_create_bool(lh_bool_false), lh_null),
                            "false");
}

lh_void
web_js_writer_rejects_literals_that_cannot_be_written(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;

    expr(test, lh_web_js_node_create_regex(lh_str_view_lit("a/b"), lh_str_view_lit("")), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    expr(test, id("a b"), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    write_brick(test, lh_web_js_writer_try_write_literal,
                lh_web_js_node_create_binary(lh_web_js_op_add, id("a"), id("b")), &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_arrays(lh_test_t *test)
{
    lh_web_js_node_t *array = lh_web_js_node_create_with_kind(lh_web_js_kind_array);

    lh_web_js_node_push_back(array, id("a"));
    lh_web_js_node_push_back(array, num(1U));
    lh_test_check_string_eq(test, expr(test, array, lh_null), "[a,1]");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_with_kind(lh_web_js_kind_array), lh_null), "[]");
}

lh_void
web_js_writer_rejects_array_elements_that_cannot_be_written(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *array = lh_web_js_node_create_with_kind(lh_web_js_kind_array);

    lh_web_js_node_push_back(array, id("a"));
    lh_web_js_node_push_back(array, lh_web_js_node_create_with_kind(lh_web_js_kind_none));
    write_brick(test, lh_web_js_writer_try_write_array, array, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_objects(lh_test_t *test)
{
    lh_test_check_string_eq(test, expr(test, object("a", num(1U)), lh_null), "{a:1}");
    lh_test_check_string_eq(test, expr(test, object("__proto__", str("x")), lh_null),
                            "{['__proto__']:'x'}");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_with_kind(lh_web_js_kind_object), lh_null), "{}");
}

lh_void
web_js_writer_rejects_object_children_that_are_not_properties(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *node = lh_web_js_node_create_with_kind(lh_web_js_kind_object);

    lh_web_js_node_push_back(node, lh_web_js_node_create_property(lh_str_view_lit("a"), num(1U)));
    lh_web_js_node_push_back(node, id("b"));
    write_brick(test, lh_web_js_writer_try_write_object, node, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_members(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_member_lit(id("a"), "b"), lh_null), "a.b");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_member_lit(num(1U), "x"), lh_null), "(1).x");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_member_lit(lh_web_js_node_create_member_lit(id("a"), "b"), "c"),
             lh_null),
        "a.b.c");
}

lh_void
web_js_writer_rejects_members_with_a_name_that_is_not_an_identifier(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    write_brick(test, lh_web_js_writer_try_write_member,
                lh_web_js_node_create_member_lit(id("a"), "b c"), &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_indexes(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_index(id("a"), num(1U)), lh_null), "a[1]");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_index(id("a"), str("k")), lh_null), "a['k']");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_index(
                 id("a"), lh_web_js_node_create_binary(lh_web_js_op_add, id("b"), id("c"))),
             lh_null),
        "a[b+c]");
}

lh_void
web_js_writer_rejects_indexes_without_an_index(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *index = lh_web_js_node_create_with_kind(lh_web_js_kind_index);

    lh_web_js_node_push_back(index, id("a"));
    write_brick(test, lh_web_js_writer_try_write_index, index, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_calls_and_new(lh_test_t *test)
{
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_push_back(lh_web_js_node_create_call(id("f")), num(1U)), lh_null),
        "f(1)");
    lh_test_check_string_eq(test, expr(test, lh_web_js_node_create_new(id("C")), lh_null),
                            "new C()");
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_create_new(lh_web_js_node_create_member_lit(id("f"), "C")),
             lh_null),
        "new f.C()");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_new(lh_web_js_node_create_call(id("f"))), lh_null),
        "new (f())()");
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_create_new(lh_web_js_node_create_function_expression()), lh_null),
        "new (function(){\n})()");
}

lh_void
web_js_writer_rejects_calls_without_a_callee(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;

    write_brick(test, lh_web_js_writer_try_write_call,
                lh_web_js_node_create_with_kind(lh_web_js_kind_call), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    write_brick(test, lh_web_js_writer_try_write_call,
                lh_web_js_node_create_with_kind(lh_web_js_kind_new), &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_unary(lh_test_t *test)
{
    lh_test_check_string_eq(test, expr(test, un(lh_web_js_op_not, id("a")), lh_null), "!a");
    lh_test_check_string_eq(test, expr(test, un(lh_web_js_op_typeof, id("a")), lh_null),
                            "typeof a");
    lh_test_check_string_eq(
        test, expr(test, un(lh_web_js_op_minus, un(lh_web_js_op_minus, id("b"))), lh_null),
        "-(-b)");
    lh_test_check_string_eq(test, expr(test, un(lh_web_js_op_plus, num(1U)), lh_null), "+1");
}

lh_void
web_js_writer_rejects_unary_without_an_operand(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *unary =
        lh_web_js_node_create_with_operator(lh_web_js_kind_unary, lh_web_js_op_not);

    write_brick(test, lh_web_js_writer_try_write_unary, unary, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_update(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_prefix(lh_web_js_op_increment, id("i")), lh_null),
        "++i");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_postfix(lh_web_js_op_increment, id("i")), lh_null),
        "i++");
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_prefix(lh_web_js_op_decrement, id("i")), lh_null),
        "--i");
}

lh_void
web_js_writer_rejects_update_without_an_operand(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *update =
        lh_web_js_node_create_with_operator(lh_web_js_kind_update, lh_web_js_op_increment);

    lh_web_js_node_set_flag(update, lh_bool_true);
    write_brick(test, lh_web_js_writer_try_write_update, update, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_binary(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_binary(lh_web_js_op_add, id("a"), id("b")), lh_null),
        "a+b");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_binary(
                 lh_web_js_op_mul, lh_web_js_node_create_binary(lh_web_js_op_add, id("a"), id("b")),
                 id("c")),
             lh_null),
        "(a+b)*c");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_binary(lh_web_js_op_sub, id("a"),
                                          lh_web_js_node_create_unary(lh_web_js_op_minus, id("b"))),
             lh_null),
        "a-(-b)");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_binary(
                 lh_web_js_op_div, id("a"),
                 lh_web_js_node_create_regex(lh_str_view_lit("x"), lh_str_view_lit(""))),
             lh_null),
        "a/(/x/)");
}

lh_void
web_js_writer_rejects_binary_without_a_right_operand(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *binary =
        lh_web_js_node_create_with_operator(lh_web_js_kind_binary, lh_web_js_op_add);

    lh_web_js_node_push_back(binary, id("a"));
    write_brick(test, lh_web_js_writer_try_write_binary, binary, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_assign(lh_test_t *test)
{
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_create_assign(lh_web_js_op_assign, id("a"), id("b")), lh_null),
        "a=b");
    lh_test_check_string_eq(
        test,
        expr(test, lh_web_js_node_create_assign(lh_web_js_op_add_assign, id("a"), num(1U)),
             lh_null),
        "a+=1");
}

lh_void
web_js_writer_rejects_assign_without_a_value(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *assign =
        lh_web_js_node_create_with_operator(lh_web_js_kind_assign, lh_web_js_op_assign);

    lh_web_js_node_push_back(assign, id("a"));
    write_brick(test, lh_web_js_writer_try_write_assign, assign, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_conditional(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, expr(test, lh_web_js_node_create_conditional(id("a"), id("b"), id("c")), lh_null),
        "a?b:c");
    lh_test_check_string_eq(
        test,
        expr(test,
             lh_web_js_node_create_conditional(
                 id("a"), id("b"), lh_web_js_node_create_conditional(id("c"), id("d"), id("e"))),
             lh_null),
        "a?b:c?d:e");
}

lh_void
web_js_writer_rejects_conditional_without_an_alternate(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    lh_web_js_node_t *conditional = lh_web_js_node_create_with_kind(lh_web_js_kind_conditional);

    lh_web_js_node_push_back(conditional, id("a"));
    lh_web_js_node_push_back(conditional, id("b"));
    write_brick(test, lh_web_js_writer_try_write_conditional, conditional, &ok);
    lh_test_check(test, !ok);
}

lh_void
web_js_writer_writes_sequences(lh_test_t *test)
{
    lh_web_js_node_t *sequence = lh_web_js_node_create_with_kind(lh_web_js_kind_sequence);

    lh_web_js_node_push_back(sequence, id("a"));
    lh_web_js_node_push_back(sequence, id("b"));
    lh_test_check_string_eq(test, expr(test, sequence, lh_null), "a,b");
}

lh_void
web_js_writer_rejects_sequences_without_items(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;
    write_brick(test, lh_web_js_writer_try_write_sequence,
                lh_web_js_node_create_with_kind(lh_web_js_kind_sequence), &ok);
    lh_test_check(test, !ok);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_js_writer, strings_escape_quotes_backslashes_and_controls),
    lh_test_entry_of(web_js_writer, strings_cannot_close_the_script_element),
    lh_test_entry_of(web_js_writer, object_keys_are_bare_names_or_computed_strings),
    lh_test_entry_of(web_js_writer, checks_names_numbers_and_regexes),
    lh_test_entry_of(web_js_writer, rejects_what_it_cannot_write),
    lh_test_entry_of(web_js_writer, parenthesizes_only_by_precedence),
    lh_test_entry_of(web_js_writer, keeps_tokens_apart),
    lh_test_entry_of(web_js_writer, writes_calls_new_and_function_expressions),
    lh_test_entry_of(web_js_writer, writes_one_statement_per_line),
    lh_test_entry_of(web_js_writer, writes_if_else_and_guards_a_dangling_else),
    lh_test_entry_of(web_js_writer, writes_for_switch_and_try),
    lh_test_entry_of(web_js_writer, needs_braces_only_for_if_and_for),
    lh_test_entry_of(web_js_writer, write_checks_the_result),
    lh_test_entry_of(web_js_writer, writes_literals),
    lh_test_entry_of(web_js_writer, rejects_literals_that_cannot_be_written),
    lh_test_entry_of(web_js_writer, writes_arrays),
    lh_test_entry_of(web_js_writer, rejects_array_elements_that_cannot_be_written),
    lh_test_entry_of(web_js_writer, writes_objects),
    lh_test_entry_of(web_js_writer, rejects_object_children_that_are_not_properties),
    lh_test_entry_of(web_js_writer, writes_members),
    lh_test_entry_of(web_js_writer, rejects_members_with_a_name_that_is_not_an_identifier),
    lh_test_entry_of(web_js_writer, writes_indexes),
    lh_test_entry_of(web_js_writer, rejects_indexes_without_an_index),
    lh_test_entry_of(web_js_writer, writes_calls_and_new),
    lh_test_entry_of(web_js_writer, rejects_calls_without_a_callee),
    lh_test_entry_of(web_js_writer, writes_unary),
    lh_test_entry_of(web_js_writer, rejects_unary_without_an_operand),
    lh_test_entry_of(web_js_writer, writes_update),
    lh_test_entry_of(web_js_writer, rejects_update_without_an_operand),
    lh_test_entry_of(web_js_writer, writes_binary),
    lh_test_entry_of(web_js_writer, rejects_binary_without_a_right_operand),
    lh_test_entry_of(web_js_writer, writes_assign),
    lh_test_entry_of(web_js_writer, rejects_assign_without_a_value),
    lh_test_entry_of(web_js_writer, writes_conditional),
    lh_test_entry_of(web_js_writer, rejects_conditional_without_an_alternate),
    lh_test_entry_of(web_js_writer, writes_sequences),
    lh_test_entry_of(web_js_writer, rejects_sequences_without_items),
};

const lh_test_list_t lh_core_web_js_writer_tests = lh_test_list_initializer(entries);
