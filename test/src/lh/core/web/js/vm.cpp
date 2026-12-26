/**
 * @file vm.cpp
 * @brief End-to-end tests for JS parser -> compiler -> ::lh_web_js_vm_t (on ::lh_vm_t).
 */

#include <gtest/gtest.h>

#include <lh/core/web/js/parser.h>
#include <lh/core/web/js/vm.h>
#include <lh/core/web/js/vm/compiler.h>
#include <lh/core/web/js/vm/gc.h>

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

TEST(web_js_vm, while_do_while_continue_and_try_finally)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    const char *while_src = "var i = 0; var sum = 0;"
                            "while (i < 6) { i += 1; if (i === 3) continue; sum += i; }"
                            "sum;";
    EXPECT_EQ(eval_js(while_src, &out), lh_vm_result_end);
    /* 1 + 2 + 4 + 5 + 6 = 18 */
    EXPECT_EQ(lh_web_js_value_get_number(&out), 18.0);

    const char *do_src = "var n = 10; var runs = 0;"
                         "do { runs += 1; n += 1; } while (n < 5);"
                         "runs * 100 + n;";
    EXPECT_EQ(eval_js(do_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 111.0);

    const char *for_cont_src = "var acc = 0;"
                               "for (var k = 0; k < 5; k += 1) { if (k === 2) continue; acc += k; }"
                               "acc;";
    EXPECT_EQ(eval_js(for_cont_src, &out), lh_vm_result_end);
    /* 0 + 1 + 3 + 4 = 8 */
    EXPECT_EQ(lh_web_js_value_get_number(&out), 8.0);

    const char *finally_ok_src = "var x = 1;"
                                 "try { x += 10; } finally { x *= 2; }"
                                 "x;";
    EXPECT_EQ(eval_js(finally_ok_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 22.0);

    const char *finally_err_src = "var y = 1;"
                                  "try {"
                                  "  try { throw 5; } finally { y = 99; }"
                                  "} catch (e) { y += e; }"
                                  "y;";
    EXPECT_EQ(eval_js(finally_err_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 104.0);

    const char *tcf_src = "var z = 0;"
                          "try { z = 1; throw 20; } catch (e) { z += e; } finally { z += 100; }"
                          "z;";
    EXPECT_EQ(eval_js(tcf_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 121.0);

    lh_web_js_value_deinit(&out);
}

TEST(web_js_vm, this_methods_and_array_string_builtins)
{
    lh_web_js_value_t out;
    lh_web_js_value_init(&out);

    const char *this_src = "var obj = { val: 10, add: function(x) { this.val += x; return this.val; } };"
                           "var a = obj.add(5);"
                           "var m = 'add';"
                           "var b = obj[m](7);"
                           "a * 100 + b;";
    EXPECT_EQ(eval_js(this_src, &out), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(&out), 1522.0);

    const char *arr_src = "var a = [1, 2];"
                          "var len = a.push(3, 4);"
                          "var popped = a.pop();"
                          "var sub = a.slice(1, 3);"
                          "var idx = a.indexOf(2);"
                          "len * 1000 + popped * 100 + sub.length * 10 + idx;";
    EXPECT_EQ(eval_js(arr_src, &out), lh_vm_result_end);
    /* len=4, popped=4, sub=[2,3] (len 2), idx=1 -> 4421 */
    EXPECT_EQ(lh_web_js_value_get_number(&out), 4421.0);

    const char *join_src = "var a = ['x', 'y', 'z']; a.join('-');";
    EXPECT_EQ(eval_js(join_src, &out), lh_vm_result_end);
    lh_str_view_t jv;
    lh_str_as_view(lh_web_js_value_get_string(&out), &jv);
    const lh_str_view_t exp_join = lh_str_view_lit("x-y-z");
    EXPECT_TRUE(lh_str_view_equals(&jv, &exp_join, lh_bool_false));

    const char *str_src = "var s = 'hello';"
                          "s.charAt(1) + ':' + s.slice(1, 4) + ':' + s.indexOf('ll') + ':' + s.charCodeAt(0);";
    EXPECT_EQ(eval_js(str_src, &out), lh_vm_result_end);
    lh_str_as_view(lh_web_js_value_get_string(&out), &jv);
    const lh_str_view_t exp_str = lh_str_view_lit("e:ell:2:104");
    EXPECT_TRUE(lh_str_view_equals(&jv, &exp_str, lh_bool_false));

    lh_web_js_value_deinit(&out);
}

TEST(web_js_vm, mark_and_sweep_gc_collects_unreachable_and_cyclic_objects)
{
    const char *src = "var keep = { v: 7 };"
                      "function make_holder() { var h = { n: 99 }; return function() { return h.n; }; }"
                      "var getter = make_holder();"
                      "for (var i = 0; i < 40; i += 1) {"
                      "  var a = { x: i }; var b = { y: a }; a.self = b;"
                      "}"
                      "a = 0; b = 0; keep.v + getter();";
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
    lh_web_js_vm_set_gc_threshold(&vm, 16U);
    ASSERT_EQ(lh_web_js_vm_run(&vm, 50000U), lh_vm_result_end);
    EXPECT_EQ(lh_web_js_value_get_number(lh_web_js_vm_get_result(&vm)), 106.0);

    const lh_usize_t freed = lh_web_js_vm_gc(&vm);
    EXPECT_GT(freed, 0U);
    /* Only `keep` and `h` (captured by `getter`) + last loop `a`/`b` if still in globals remain. */
    EXPECT_LT(lh_array_get_size(lh_web_js_vm_get_objects(&vm)), 10U);

    lh_web_js_vm_deinit(&vm);
    lh_web_js_vm_program_deinit(&program);
}
