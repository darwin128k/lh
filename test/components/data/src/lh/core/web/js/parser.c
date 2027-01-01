/**
 * @file parser.c
 * @brief Tests for ::lh_web_js_parser_t: expressions, statements, ASI, round-trip, and errors.
 */

#include <string.h>

#include <lh/core/web/js/parser.h>
#include <lh/core/web/js/writer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
parse_and_write(const char *source)
{
    lh_web_js_parser_t parser;
    lh_web_js_parser_init(&parser, source, strlen(source));

    lh_web_js_node_t *program = lh_web_js_parser_try_parse(&parser);
    if (!program)
    {
        lh_str_ptr msg = lh_null;
        lh_usize_t len = 0U;
        if (lh_web_js_parser_get_error(&parser, &msg, &len))
        {
            lh_test_string_t joined = {0};

            lh_test_string_append(&joined, "ERROR: ");
            lh_test_string_append_bytes(&joined, msg, len);
            return joined;
        }
        return lh_test_string_from("ERROR: unknown");
    }

    lh_str_t out;
    lh_str_init(&out);
    lh_web_js_writer_t writer;
    lh_web_js_writer_init(&writer, &out);
    const lh_bool_t ok = lh_web_js_writer_try_write(&writer, program);
    lh_test_string_t result = {0};
    if (ok)
    {
        lh_str_view_t view;
        lh_str_as_view(&out, &view);
        result =
            lh_test_string_from_bytes(lh_str_view_get_begin(&view), lh_str_view_get_size(&view));
    }
    else
    {
        result = lh_test_string_from("WRITE_ERROR");
    }

    lh_str_deinit(&out);
    lh_web_js_node_destroy(program);
    return result;
}

lh_void
web_js_parser_arithmetic_precedence_and_associativity(lh_test_t *test)
{
    lh_test_check_string_eq(test, parse_and_write("1 + 2 * 3;"), "1+2*3;\n");
    lh_test_check_string_eq(test, parse_and_write("(1 + 2) * 3;"), "(1+2)*3;\n");
    lh_test_check_string_eq(test, parse_and_write("a = b = 5;"), "a=b=5;\n");
    lh_test_check_string_eq(test, parse_and_write("a ? b : c ? d : e;"), "a?b:c?d:e;\n");
    lh_test_check_string_eq(test, parse_and_write("a, b, c;"), "a,b,c;\n");
}

lh_void
web_js_parser_literals_escapes_arrays_objects_and_calls(lh_test_t *test)
{
    lh_test_check_string_eq(test, parse_and_write("var x = [1, 'hi\\n', true, false, null];"),
                            "var x=[1,'hi\\n',true,false,null];\n");
    lh_test_check_string_eq(test, parse_and_write("var o = {a: 1, b: obj.prop[0](2, 3)};"),
                            "var o={a:1,b:obj.prop[0](2,3)};\n");
    lh_test_check_string_eq(test, parse_and_write("var p = new Foo(1, 2);"),
                            "var p=new Foo(1,2);\n");
    lh_test_check_string_eq(test, parse_and_write("var n = 0x1f;"), "var n=31;\n");
}

lh_void
web_js_parser_unary_prefix_postfix_and_asi(lh_test_t *test)
{
    lh_test_check_string_eq(test, parse_and_write("++a; b--; !c; typeof x;"),
                            "++a;\nb--;\n!c;\ntypeof x;\n");
    lh_test_check_string_eq(test, parse_and_write("var a = 1\nvar b = 2\nreturn\n3"),
                            "var a=1;\nvar b=2;\nreturn;\n3;\n");
    lh_test_check_string_eq(test, parse_and_write("a\n++b"), "a;\n++b;\n");
}

lh_void
web_js_parser_statements_functions_control_flow_and_try(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, parse_and_write("function hexv(c) { return c < 58 ? c - 48 : (c | 32) - 87; }"),
        "function hexv(c){\nreturn c<58?c-48:(c|32)-87;\n}\n");
    lh_test_check_string_eq(
        test,
        parse_and_write("if (a) { b(); } else c(); for (var i = 0; i < 10; ++i) { sum += i; }"),
        "if(a){\nb();\n}else c();\nfor(var i=0;i<10;++i){\nsum+=i;\n}\n");
    lh_test_check_string_eq(test, parse_and_write("for (;;) break;"), "for(;;)break;\n");
    lh_test_check_string_eq(test,
                            parse_and_write("switch (x) { case 1: a(); break; default: b(); }"),
                            "switch(x){\ncase 1:\na();\nbreak;\ndefault:\nb();\n}\n");
    lh_test_check_string_eq(test, parse_and_write("try { f(); } catch (e) { g(e); }"),
                            "try{\nf();\n}catch(e){\ng(e);\n}\n");
    lh_test_check_string_eq(test, parse_and_write("throw 42;"), "throw 42;\n");
    lh_test_check_string_eq(test, parse_and_write("while (x > 0) { x--; continue; }"),
                            "while(x>0){\nx--;\ncontinue;\n}\n");
    lh_test_check_string_eq(test, parse_and_write("do { x++; } while (x < 3);"),
                            "do{\nx++;\n}while(x<3);\n");
    lh_test_check_string_eq(test, parse_and_write("try { a(); } finally { b(); }"),
                            "try{\na();\n}finally{\nb();\n}\n");
    lh_test_check_string_eq(test,
                            parse_and_write("try { a(); } catch (e) { b(); } finally { c(); }"),
                            "try{\na();\n}catch(e){\nb();\n}finally{\nc();\n}\n");
    lh_test_check_string_eq(test, parse_and_write("this.x = 1;"), "this.x=1;\n");
}

lh_void
web_js_parser_syntax_and_lexer_errors_are_reported(lh_test_t *test)
{
    lh_web_js_parser_t parser;
    const char *bad_cases[] = {"var ;", "(1 + 2", "function f(a,) {}", "{ a: 1",
                               "var s = 'unterminated"};
    for (lh_usize_t i_src = 0; i_src < sizeof(bad_cases) / sizeof(bad_cases[0]); ++i_src)
    {
        const char *src = bad_cases[i_src];

        lh_web_js_parser_init(&parser, src, strlen(src));
        lh_web_js_node_t *program = lh_web_js_parser_try_parse(&parser);
        lh_test_at(test, src);
        lh_test_check_eq(test, program, lh_null);
        lh_str_ptr msg = lh_null;
        lh_usize_t len = 0U;
        lh_test_check(test, lh_web_js_parser_get_error(&parser, &msg, &len));
        lh_test_check_gt(test, len, 0U);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_js_parser, arithmetic_precedence_and_associativity),
    lh_test_entry_of(web_js_parser, literals_escapes_arrays_objects_and_calls),
    lh_test_entry_of(web_js_parser, unary_prefix_postfix_and_asi),
    lh_test_entry_of(web_js_parser, statements_functions_control_flow_and_try),
    lh_test_entry_of(web_js_parser, syntax_and_lexer_errors_are_reported),
};

const lh_test_list_t lh_core_web_js_parser_tests = lh_test_list_initializer(entries);
