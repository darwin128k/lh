/**
 * @file vm.cpp
 * @brief End-to-end tests for JS parser -> compiler -> ::lh_web_js_vm_t (on ::lh_vm_t).
 */

#include <gtest/gtest.h>

#include <lh/core/web/js/parser.h>
#include <lh/core/web/js/vm.h>
#include <lh/core/web/js/vm/compiler.h>

#include <cstring>
#include <string>

namespace
{
lh_vm_result_t
eval_js(const char *source, lh_web_js_value_t *out, lh_usize_t budget = 10000U)
{
    lh_web_js_parser_t parser;
    lh_web_js_parser_init(&parser, source, std::strlen(source));
    lh_web_js_node_t *ast = lh_web_js_parser_try_parse(&parser);
    if (!ast)
    {
        return lh_vm_result_fault;
    }

    lh_web_js_vm_program_t program;
    lh_web_js_vm_program_init(&program);
    const lh_bool_t compiled = lh_web_js_vm_try_compile(&program, ast);
    lh_web_js_node_destroy(ast);
    if (!compiled)
    {
        lh_web_js_vm_program_deinit(&program);
        return lh_vm_result_fault;
    }

    lh_web_js_vm_t vm;
    lh_web_js_vm_init(&vm, &program);
    const lh_vm_result_t res = lh_web_js_vm_run(&vm, budget);
    lh_web_js_value_assign(out, lh_web_js_vm_get_result(&vm));
    lh_web_js_vm_deinit(&vm);
    lh_web_js_vm_program_deinit(&program);
    return res;
}
} // namespace

TEST(web_js_vm, arithmetic_strings_and_comparisons)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    EXPECT_EQ(eval_js("1 + 2 * 3;", &out), lh_vm_result_end);
    EXPECT_TRUE(lh_web_js_value_has_kind(&out, lh_web_js_value_kind_number));
    EXPECT_EQ(lh_web_js_value_get_number(&out), 7.0);

    EXPECT_EQ(eval_js("'hello ' + 42;", &out), lh_vm_result_end);
    EXPECT_TRUE(lh_web_js_value_has_kind(&out, lh_web_js_value_kind_string));
    lh_str_view_t sv;
    lh_str_as_view(lh_web_js_value_get_string(&out), &sv);
    EXPECT_EQ(std::string(lh_str_view_get_begin(&sv), lh_str_view_get_size(&sv)), "hello 42");

    EXPECT_EQ(eval_js("5 == '5' && !(5 === '5');", &out), lh_vm_result_end);
    EXPECT_TRUE(lh_web_js_value_has_kind(&out, lh_web_js_value_kind_bool));
    EXPECT_TRUE(lh_web_js_value_get_bool(&out));

    lh_web_js_value_deinit(&out);
}

TEST(web_js_vm, variables_loops_conditionals_and_return)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    const char *sum_loop = "var sum = 0;"
                           "for (var i = 1; i <= 10; ++i) {"
                           "  if (i % 2 == 0) sum += i;"
                           "}"
                           "sum;";
    EXPECT_EQ(eval_js(sum_loop, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 30.0);

    const char *early_ret = "var x = 3; return x < 5 ? x * 10 : 0; x = 99;";
    EXPECT_EQ(eval_js(early_ret, &out), lh_vm_result_halt);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 30.0);

    const char *postfix = "var a = 5; var b = a++; a * 10 + b;";
    EXPECT_EQ(eval_js(postfix, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 65.0);

    lh_web_js_value_deinit(&out);
}

TEST(web_js_vm, bounded_budget_pause_and_resume)
{
    const char *src = "var s = 0; for (var i = 0; i < 10; ++i) s += i; s;";
    lh_web_js_parser_t parser;
    lh_web_js_parser_init(&parser, src, std::strlen(src));
    lh_web_js_node_t *ast = lh_web_js_parser_try_parse(&parser);
    ASSERT_NE(ast, nullptr);

    lh_web_js_vm_program_t program;
    lh_web_js_vm_program_init(&program);
    ASSERT_TRUE(lh_web_js_vm_try_compile(&program, ast));
    lh_web_js_node_destroy(ast);

    lh_web_js_vm_t vm;
    lh_web_js_vm_init(&vm, &program);

    EXPECT_EQ(lh_web_js_vm_run(&vm, 5U), lh_vm_result_budget);
    lh_vm_result_t res = lh_vm_result_budget;
    for (int step = 0; step < 100 && res == lh_vm_result_budget; ++step)
    {
        res = lh_web_js_vm_run(&vm, 10U);
    }
    EXPECT_EQ(res, lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(lh_web_js_vm_get_result(&vm)), 45.0);

    lh_web_js_vm_deinit(&vm);
    lh_web_js_vm_program_deinit(&program);
}

TEST(web_js_vm, infinite_loop_cannot_exceed_budget)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    EXPECT_EQ(eval_js("for (;;) {}", &out, 50U), lh_vm_result_budget);

    lh_web_js_value_deinit(&out);
}

TEST(web_js_vm, functions_locals_recursion_and_typeof)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    const char *add_src = "function add(a, b) { var c = a + b; return c; } add(17, 25);";
    EXPECT_EQ(eval_js(add_src, &out), lh_vm_result_end);
    EXPECT_TRUE(lh_web_js_value_has_kind(&out, lh_web_js_value_kind_number));
    EXPECT_EQ(lh_web_js_value_get_number(&out), 42.0);

    const char *fact_src = "function fact(n) {"
                           "  if (n <= 1) return 1;"
                           "  return n * fact(n - 1);"
                           "}"
                           "fact(6);";
    EXPECT_EQ(eval_js(fact_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 720.0);

    const char *expr_fn_src = "var mul = function(x, y) { return x * y; };"
                              "typeof mul + ':' + mul(6, 7);";
    EXPECT_EQ(eval_js(expr_fn_src, &out), lh_vm_result_end);
    EXPECT_TRUE(lh_web_js_value_has_kind(&out, lh_web_js_value_kind_string));
    lh_str_view_t sv;
    lh_str_as_view(lh_web_js_value_get_string(&out), &sv);
    EXPECT_EQ(std::string(lh_str_view_get_begin(&sv), lh_str_view_get_size(&sv)), "function:42");

    lh_web_js_value_deinit(&out);
}

namespace
{
lh_bool_t
native_host_add(lh_ptr context, const lh_web_js_value_t *args, lh_usize_t argc,
                lh_web_js_value_t *ret)
{
    auto *calls = static_cast<int *>(context);
    ++(*calls);
    lh_real_t sum = 0.0;
    for (lh_usize_t i = 0U; i < argc; ++i)
    {
        sum += lh_web_js_value_to_number(&args[i]);
    }
    lh_web_js_value_make_number(ret, sum);
    return lh_bool_true;
}
} // namespace

TEST(web_js_vm, objects_arrays_switch_break_and_native_calls)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    const char *obj_arr_src = "var a = [10, 20, 30];"
                              "a[1] = 25;"
                              "var o = {x: a[0], y: a.length};"
                              "o.z = o.x + a[1] + o.y;"
                              "o.z;";
    EXPECT_EQ(eval_js(obj_arr_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 38.0);

    const char *switch_src = "var r = 0;"
                             "for (var i = 0; i < 5; ++i) {"
                             "  switch (i) {"
                             "  case 1: r += 10; break;"
                             "  case 3: r += 100; break;"
                             "  default: r += 1;"
                             "  }"
                             "  if (i == 3) break;"
                             "}"
                             "r;";
    EXPECT_EQ(eval_js(switch_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 112.0);

    const char *host_src = "host_add(10, 20, 12);";
    lh_web_js_parser_t parser;
    lh_web_js_parser_init(&parser, host_src, std::strlen(host_src));
    lh_web_js_node_t *ast = lh_web_js_parser_try_parse(&parser);
    ASSERT_NE(ast, nullptr);

    lh_web_js_vm_program_t program;
    lh_web_js_vm_program_init(&program);
    ASSERT_TRUE(lh_web_js_vm_try_compile(&program, ast));
    lh_web_js_node_destroy(ast);

    int host_calls = 0;
    lh_web_js_vm_t vm;
    lh_web_js_vm_init(&vm, &program);
    ASSERT_TRUE(lh_web_js_vm_try_bind_native(&vm, lh_str_view_lit("host_add"), native_host_add,
                                             &host_calls));
    EXPECT_EQ(lh_web_js_vm_run(&vm, 100U), lh_vm_result_end);
    EXPECT_EQ(host_calls, 1);
    EXPECT_EQ(lh_web_js_value_get_number(lh_web_js_vm_get_result(&vm)), 42.0);

    lh_web_js_vm_deinit(&vm);
    lh_web_js_vm_program_deinit(&program);
    lh_web_js_value_deinit(&out);
}

TEST(web_js_vm, closures_capture_and_mutate_outer_locals)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    const char *counter_src = "function make_counter(start) {"
                              "  var n = start;"
                              "  return function() { n += 1; return n; };"
                              "}"
                              "var c1 = make_counter(10);"
                              "var c2 = make_counter(100);"
                              "c1() + c1() * 10 + c2();";
    EXPECT_EQ(eval_js(counter_src, &out), lh_vm_result_end);
    /* c1()=11, c1()=12, c2()=101 -> 11 + 120 + 101 = 232 */
    EXPECT_EQ(lh_web_js_value_get_number(&out), 232.0);

    const char *nested_src = "function outer(a) {"
                             "  return function(b) {"
                             "    return function(c) { return a + b + c; };"
                             "  };"
                             "}"
                             "outer(100)(20)(3);";
    EXPECT_EQ(eval_js(nested_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 123.0);

    lh_web_js_value_deinit(&out);
}

TEST(web_js_vm, try_catch_and_throw_unwind_frames_and_bind_error)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    const char *basic_src = "var res = 0;"
                            "try { res = 10; throw 32; res = 999; } catch (e) { res += e; }"
                            "res;";
    EXPECT_EQ(eval_js(basic_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 42.0);

    const char *unwind_src = "function boom(x) { if (x > 0) { throw x * 2; } return 1; }"
                             "function mid(x) { return boom(x) + 100; }"
                             "function run() {"
                             "  var total = 0;"
                             "  try { total += mid(0); total += mid(7); } catch (err) { total += err; }"
                             "  return total;"
                             "}"
                             "run();";
    EXPECT_EQ(eval_js(unwind_src, &out), lh_vm_result_end);
    /* mid(0)=101, mid(7) throws 14 -> 101 + 14 = 115 */
    EXPECT_EQ(lh_web_js_value_get_number(&out), 115.0);

    const char *nested_src = "var log = 0;"
                             "try {"
                             "  try { throw 5; } catch (e) { log += e; throw e + 10; }"
                             "} catch (outer) { log += outer; }"
                             "log;";
    EXPECT_EQ(eval_js(nested_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 20.0);

    const char *closure_catch_src = "function f() {"
                                    "  var fn = 0;"
                                    "  try { throw 9; } catch (e) { fn = function() { return e + 1; }; }"
                                    "  return fn();"
                                    "}"
                                    "f();";
    EXPECT_EQ(eval_js(closure_catch_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 10.0);

    EXPECT_EQ(eval_js("throw 77;", &out), lh_vm_result_fault);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 77.0);

    lh_web_js_value_deinit(&out);
}
