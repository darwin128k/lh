#include <math.h>
#include <string.h>

#include <lh/core/numeric/limits.h>
#include <lh/core/web/json.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/near.h>
#include <lh/test/string.h>

lh_web_json_node_t *
make_number(const char *digits)
{
    lh_web_json_node_t *n = lh_web_json_node_create();
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, digits, strlen(digits));
    lh_web_json_node_set_kind(n, lh_web_json_kind_number);
    lh_str_assign_view(lh_web_json_node_get_text_mut(n), view);
    return n;
}

/* Read @p json into @p root, which the caller deinits. */
lh_void
read_json(lh_test_t *test, lh_web_json_node_t *root, lh_str_view_t json)
{
    lh_web_json_node_init(root);
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(&reader, json);
    lh_test_require(test, lh_web_json_reader_read(&reader, root));
}

lh_void
json_node_init_holds_nothing(lh_test_t *test)
{
    lh_web_json_node_t node;
    lh_web_json_node_init(&node);

    lh_test_check(test, lh_web_json_node_has_kind(&node, lh_web_json_kind_none));
    lh_test_check_eq(test, lh_web_json_node_get_size(&node), 0U);
    lh_test_check_eq(test, lh_web_json_node_get_first(&node), lh_null);
    lh_test_check(test, lh_str_is_empty(lh_web_json_node_get_key(&node)));
    lh_test_check(test, lh_str_is_empty(lh_web_json_node_get_text(&node)));
    lh_web_json_node_deinit(&node);
}

lh_void
json_node_push_back_keeps_order_and_deinit_frees_the_tree(lh_test_t *test)
{
    lh_web_json_node_t root;
    lh_web_json_node_init(&root);
    lh_web_json_node_set_kind(&root, lh_web_json_kind_array);

    lh_web_json_node_t *inner = lh_web_json_node_create();
    lh_web_json_node_set_kind(inner, lh_web_json_kind_array);
    lh_web_json_node_push_back(inner, make_number("3"));

    lh_web_json_node_push_back(&root, make_number("1"));
    lh_web_json_node_push_back(&root, make_number("2"));
    lh_web_json_node_push_back(&root, inner);

    lh_test_require_eq(test, lh_web_json_node_get_size(&root), 3U);
    lh_test_check_eq(test, lh_web_json_node_get_sint_or(lh_web_json_node_get_at(&root, 0), 0), 1);
    lh_test_check_eq(test, lh_web_json_node_get_sint_or(lh_web_json_node_get_at(&root, 1), 0), 2);
    lh_test_check_eq(test, lh_web_json_node_get_at(&root, 2), inner);
    lh_test_check_eq(test, lh_web_json_node_get_at(&root, 3), lh_null);
    lh_test_check_eq(test, lh_web_json_node_get_next(&root, inner), lh_null);
    lh_test_check_eq(test, lh_web_json_node_get_sint_or(lh_web_json_node_get_first(inner), 0), 3);
    lh_web_json_node_deinit(&root);
}

lh_void
json_node_get_member_finds_the_first_matching_key(lh_test_t *test)
{
    lh_web_json_node_t root;
    read_json(test, &root, lh_str_view_lit("{\"a\":1,\"b\":2,\"a\":3,\"A\":4}"));

    lh_test_check_eq(
        test,
        lh_web_json_node_get_sint_or(lh_web_json_node_get_member(&root, lh_str_view_lit("a")), 0),
        1);
    lh_test_check_eq(
        test,
        lh_web_json_node_get_sint_or(lh_web_json_node_get_member(&root, lh_str_view_lit("A")), 0),
        4);
    lh_test_check_eq(test, lh_web_json_node_get_member(&root, lh_str_view_lit("c")), lh_null);

    lh_web_json_node_t *b = lh_web_json_node_get_member_mut(&root, lh_str_view_lit("b"));
    lh_test_require_ne(test, b, lh_null);
    lh_web_json_node_set_kind(b, lh_web_json_kind_null);
    lh_test_check(
        test, lh_web_json_node_has_kind(lh_web_json_node_get_at(&root, 1), lh_web_json_kind_null));
    lh_web_json_node_deinit(&root);
}

lh_void
json_node_get_member_is_for_objects_only(lh_test_t *test)
{
    lh_web_json_node_t root;
    read_json(test, &root, lh_str_view_lit("[\"a\"]"));
    lh_test_check_eq(test, lh_web_json_node_get_member(&root, lh_str_view_lit("")), lh_null);
    lh_web_json_node_deinit(&root);
}

lh_void
json_node_integers_come_out_of_their_text(lh_test_t *test)
{
    lh_web_json_node_t root;
    read_json(test, &root,
              lh_str_view_lit("[9223372036854775807,-9223372036854775808,"
                              "18446744073709551615,-1,1.0,1e2,\"7\",true]"));
    lh_sllong_t s = 0;
    lh_ullong_t u = 0U;

    lh_test_check(test, lh_web_json_node_get_sint(lh_web_json_node_get_at(&root, 0), &s));
    lh_test_check(test, s == LH_SLLONG_T_MAX);
    lh_test_check(test, lh_web_json_node_get_sint(lh_web_json_node_get_at(&root, 1), &s));
    lh_test_check(test, s == LH_SLLONG_T_MIN);

    lh_test_check(test, !lh_web_json_node_get_sint(lh_web_json_node_get_at(&root, 2), &s));
    lh_test_check(test, lh_web_json_node_get_uint(lh_web_json_node_get_at(&root, 2), &u));
    lh_test_check_eq(test, u, LH_ULLONG_T_MAX);

    lh_test_check(test,
                  !lh_web_json_node_get_uint(lh_web_json_node_get_at(&root, 3), &u)); /* negative */
    lh_test_check(test,
                  !lh_web_json_node_get_sint(lh_web_json_node_get_at(&root, 4), &s)); /* 1.0 */
    lh_test_check(test,
                  !lh_web_json_node_get_sint(lh_web_json_node_get_at(&root, 5), &s)); /* 1e2 */
    lh_test_check(test,
                  !lh_web_json_node_get_sint(lh_web_json_node_get_at(&root, 6), &s)); /* a string */
    lh_test_check(test,
                  !lh_web_json_node_get_sint(lh_web_json_node_get_at(&root, 7), &s)); /* a bool */
    lh_web_json_node_deinit(&root);
}

lh_void
json_node_fallbacks_cover_a_missing_node_and_another_kind(lh_test_t *test)
{
    lh_web_json_node_t root;
    read_json(test, &root, lh_str_view_lit("{\"on\":true,\"name\":\"x\",\"n\":5}"));

    const lh_web_json_node_t *on = lh_web_json_node_get_member(&root, lh_str_view_lit("on"));
    const lh_web_json_node_t *name = lh_web_json_node_get_member(&root, lh_str_view_lit("name"));
    const lh_web_json_node_t *n = lh_web_json_node_get_member(&root, lh_str_view_lit("n"));

    lh_test_check(test, lh_web_json_node_get_bool(on));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_json_node_get_str(name)), "x");

    lh_test_check_eq(test, lh_web_json_node_get_bool_or(lh_null, lh_bool_true), lh_bool_true);
    lh_test_check_eq(test, lh_web_json_node_get_bool_or(name, lh_bool_false), lh_bool_false);
    lh_test_check_string_eq(
        test, lh_test_string_from_view(lh_web_json_node_get_str_or(n, lh_str_view_lit("none"))),
        "none");
    lh_test_check_string_eq(
        test,
        lh_test_string_from_view(lh_web_json_node_get_str_or(lh_null, lh_str_view_lit("none"))),
        "none");
    lh_test_check_eq(test, lh_web_json_node_get_sint_or(lh_null, -1), -1);
    lh_test_check_eq(test, lh_web_json_node_get_uint_or(name, 9U), 9U);
    lh_test_check_eq(test, lh_web_json_node_get_uint_or(n, 9U), 5U);
    lh_web_json_node_deinit(&root);
}

lh_void
json_node_an_empty_string_is_a_string(lh_test_t *test)
{
    lh_web_json_node_t root;
    read_json(test, &root, lh_str_view_lit("\"\""));
    lh_test_check(test, lh_web_json_node_has_kind(&root, lh_web_json_kind_string));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_web_json_node_get_str(&root)), "");
    lh_web_json_node_deinit(&root);
}

lh_test_string_t
compact(const lh_web_json_node_t *node)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_json_writer_t writer;
    lh_web_json_writer_init(&writer, &out, 0U);
    lh_web_json_writer_write(&writer, node);
    lh_test_string_t s = lh_test_string_from_bytes(
        lh_str_get_data(&out) ? lh_str_get_data(&out) : "", lh_str_get_size(&out));
    lh_str_deinit(&out);
    return s;
}

lh_void
json_node_setters_replace_whatever_was_there(lh_test_t *test)
{
    lh_web_json_node_t node;
    read_json(test, &node, lh_str_view_lit("[1,[2],{\"a\":3}]"));

    lh_web_json_node_set_sint(&node, LH_SLLONG_T_MIN);
    lh_test_check_eq(test, lh_web_json_node_get_size(&node), 0U);
    lh_test_check_string_eq(test, compact(&node), "-9223372036854775808");

    lh_web_json_node_set_uint(&node, LH_ULLONG_T_MAX);
    lh_test_check_string_eq(test, compact(&node), "18446744073709551615");
    lh_web_json_node_set_str(&node, lh_str_view_lit("a\"b"));
    lh_test_check_string_eq(test, compact(&node), "\"a\\\"b\"");
    lh_web_json_node_set_bool(&node, lh_bool_false);
    lh_test_check_string_eq(test, compact(&node), "false");
    lh_web_json_node_set_null(&node);
    lh_test_check_string_eq(test, compact(&node), "null");
    lh_web_json_node_set_array(&node);
    lh_test_check_string_eq(test, compact(&node), "[]");
    lh_web_json_node_set_object(&node);
    lh_test_check_string_eq(test, compact(&node), "{}");
    lh_web_json_node_deinit(&node);
}

lh_void
json_node_set_number_takes_only_a_json_number(lh_test_t *test)
{
    lh_web_json_node_t node;
    lh_web_json_node_init(&node);

    lh_test_check(test, lh_web_json_node_set_number(&node, lh_str_view_lit("-3.25e-9")));
    lh_test_check_string_eq(test, compact(&node), "-3.25e-9");
    lh_test_check(test, !lh_web_json_node_set_number(&node, lh_str_view_lit("01")));
    lh_test_check(test, lh_web_json_node_has_kind(&node, lh_web_json_kind_none));
    lh_test_check(test, !lh_web_json_node_set_number(&node, lh_str_view_lit("1 ")));
    lh_test_check(test, !lh_web_json_node_set_number(&node, lh_str_view_lit("NaN")));
    lh_web_json_node_deinit(&node);
}

lh_void
json_node_builds_an_object_member_by_member(lh_test_t *test)
{
    lh_web_json_node_t root;
    lh_web_json_node_init(&root);
    lh_web_json_node_set_object(&root);

    lh_web_json_node_t *ip = lh_web_json_node_create();
    lh_web_json_node_set_str(ip, lh_str_view_lit("8.8.8.8"));
    lh_web_json_node_add_member(&root, lh_str_view_lit("ip"), ip);

    lh_web_json_node_t *ports = lh_web_json_node_create();
    lh_web_json_node_set_array(ports);
    const lh_sllong_t ps[] = {27015, 27016};

    for (lh_usize_t i_p = 0; i_p < sizeof(ps) / sizeof(ps[0]); ++i_p)
    {
        const lh_sllong_t p = ps[i_p];

        lh_web_json_node_t *port = lh_web_json_node_create();
        lh_web_json_node_set_sint(port, p);
        lh_web_json_node_push_back(ports, port);
    }
    lh_web_json_node_add_member(&root, lh_str_view_lit("ports"), ports);

    lh_test_check_string_eq(test, compact(&root), "{\"ip\":\"8.8.8.8\",\"ports\":[27015,27016]}");
    lh_web_json_node_deinit(&root);
}

lh_void
json_node_insert_detach_remove_and_replace(lh_test_t *test)
{
    lh_web_json_node_t root;
    read_json(test, &root, lh_str_view_lit("{\"a\":1,\"b\":2,\"c\":3}"));

    lh_web_json_node_t *b = lh_web_json_node_get_member_mut(&root, lh_str_view_lit("b"));
    lh_web_json_node_t *z = lh_web_json_node_create();
    lh_web_json_node_set_key(z, lh_str_view_lit("z"));
    lh_web_json_node_set_null(z);
    lh_web_json_node_insert_before(b, z);
    lh_test_check_string_eq(test, compact(&root), "{\"a\":1,\"z\":null,\"b\":2,\"c\":3}");

    lh_web_json_node_detach(b);
    lh_test_check_string_eq(test, compact(&root), "{\"a\":1,\"z\":null,\"c\":3}");
    lh_web_json_node_push_back(&root, b);
    lh_test_check_string_eq(test, compact(&root), "{\"a\":1,\"z\":null,\"c\":3,\"b\":2}");

    lh_test_check(test, lh_web_json_node_remove_member(&root, lh_str_view_lit("z")));
    lh_test_check(test, !lh_web_json_node_remove_member(&root, lh_str_view_lit("z")));
    lh_test_check_string_eq(test, compact(&root), "{\"a\":1,\"c\":3,\"b\":2}");

    lh_web_json_node_t *with = lh_web_json_node_create();
    lh_web_json_node_set_str(with, lh_str_view_lit("three"));
    lh_web_json_node_replace(lh_web_json_node_get_member_mut(&root, lh_str_view_lit("c")), with);
    lh_test_check_string_eq(test, compact(&root), "{\"a\":1,\"c\":\"three\",\"b\":2}");

    /* Destroying a child takes it out of its parent first. */
    lh_web_json_node_destroy(lh_web_json_node_get_first_mut(&root));
    lh_test_check_string_eq(test, compact(&root), "{\"c\":\"three\",\"b\":2}");
    lh_web_json_node_deinit(&root);
}

lh_void
json_node_assign_is_a_deep_copy_that_keeps_its_own_key(lh_test_t *test)
{
    lh_web_json_node_t src;
    read_json(test, &src, lh_str_view_lit("{\"a\":[1,{\"b\":\"x\"}],\"c\":true}"));
    lh_web_json_node_t dst;
    lh_web_json_node_init(&dst);
    lh_web_json_node_set_key(&dst, lh_str_view_lit("mine"));

    lh_web_json_node_assign(&dst, &src);
    lh_test_check(test, lh_web_json_node_equals(&dst, &src));
    lh_test_check(test, lh_web_json_node_has_key(&dst, lh_str_view_lit("mine")));

    /* Changing the copy leaves the source alone. */
    lh_web_json_node_set_null(lh_web_json_node_get_member_mut(&dst, lh_str_view_lit("c")));
    lh_test_check(test, !lh_web_json_node_equals(&dst, &src));
    lh_test_check_string_eq(test, compact(&src), "{\"a\":[1,{\"b\":\"x\"}],\"c\":true}");
    lh_web_json_node_deinit(&dst);
    lh_web_json_node_deinit(&src);
}

#if LH_REAL_ENABLED
lh_void
json_node_reals_come_out_of_their_text_and_go_back_shortest(lh_test_t *test)
{
    lh_web_json_node_t root;
    read_json(test, &root, lh_str_view_lit("[3.25,-1e-3,7,1e400,\"2.5\"]"));
    lh_real_t r = 0;

    lh_test_check(test, lh_web_json_node_get_real(lh_web_json_node_get_at(&root, 0), &r));
    lh_test_check_real_eq(test, r, (lh_real_t)3.25);
    lh_test_check_real_eq(test, lh_web_json_node_get_real_or(lh_web_json_node_get_at(&root, 1), 0),
                          (lh_real_t)-1e-3);
    lh_test_check_real_eq(test, lh_web_json_node_get_real_or(lh_web_json_node_get_at(&root, 2), 0),
                          7);
    lh_test_check(test,
                  !lh_web_json_node_get_real(lh_web_json_node_get_at(&root, 3), &r)); /* too big */
    lh_test_check(test,
                  !lh_web_json_node_get_real(lh_web_json_node_get_at(&root, 4), &r)); /* a string */
    lh_test_check_real_eq(test, lh_web_json_node_get_real_or(lh_null, 9), 9);
    lh_web_json_node_deinit(&root);

    lh_web_json_node_t node;
    lh_web_json_node_init(&node);
    lh_test_check(test, lh_web_json_node_set_real(&node, (lh_real_t)0.1));
    lh_test_check_string_eq(test, compact(&node), "0.1");
    lh_test_check(test, lh_web_json_node_set_real(&node, (lh_real_t)-2.5));
    lh_test_check_string_eq(test, compact(&node), "-2.5");
    lh_test_check(test, !lh_web_json_node_set_real(&node, INFINITY));
    lh_test_check(test, lh_web_json_node_has_kind(&node, lh_web_json_kind_none));
    lh_test_check(test, !lh_web_json_node_set_real(&node, NAN));
    lh_web_json_node_deinit(&node);
}
#endif

/* The values @p a and @p b spell are equal. */
lh_bool_t
same(lh_test_t *test, const char *a, const char *b)
{
    lh_web_json_node_t x;
    lh_web_json_node_t y;
    lh_str_view_t va;
    lh_str_view_t vb;

    lh_str_view_init_by_size(&va, a, strlen(a));
    lh_str_view_init_by_size(&vb, b, strlen(b));
    read_json(test, &x, va);
    read_json(test, &y, vb);
    const lh_bool_t eq = lh_web_json_node_equals(&x, &y);
    lh_web_json_node_deinit(&x);
    lh_web_json_node_deinit(&y);
    return eq;
}

lh_void
json_node_equals_compares_values(lh_test_t *test)
{
    lh_test_check(test, same(test, "{\"a\":1,\"b\":[true,null]}", "{\"b\":[true,null],\"a\":1}"));
    lh_test_check(test, !same(test, "[1,2]", "[2,1]"));
    lh_test_check(test, !same(test, "[1,2]", "[1,2,3]"));
    lh_test_check(test, !same(test, "{\"a\":1}", "{\"a\":1,\"b\":2}"));
    lh_test_check(test, !same(test, "{\"a\":1}", "{\"b\":1}"));
    lh_test_check(test, !same(test, "1", "1.0"));
    lh_test_check(test, !same(test, "\"1\"", "1"));
    lh_test_check(test, same(test, "\"\\u00e9\"", "\"\xC3\xA9\""));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(json_node, init_holds_nothing),
    lh_test_entry_of(json_node, push_back_keeps_order_and_deinit_frees_the_tree),
    lh_test_entry_of(json_node, get_member_finds_the_first_matching_key),
    lh_test_entry_of(json_node, get_member_is_for_objects_only),
    lh_test_entry_of(json_node, integers_come_out_of_their_text),
    lh_test_entry_of(json_node, fallbacks_cover_a_missing_node_and_another_kind),
    lh_test_entry_of(json_node, an_empty_string_is_a_string),
    lh_test_entry_of(json_node, setters_replace_whatever_was_there),
    lh_test_entry_of(json_node, set_number_takes_only_a_json_number),
    lh_test_entry_of(json_node, builds_an_object_member_by_member),
    lh_test_entry_of(json_node, insert_detach_remove_and_replace),
    lh_test_entry_of(json_node, assign_is_a_deep_copy_that_keeps_its_own_key),
#if LH_REAL_ENABLED
    lh_test_entry_of(json_node, reals_come_out_of_their_text_and_go_back_shortest),
#endif /* LH_REAL_ENABLED */
    lh_test_entry_of(json_node, equals_compares_values),
};

const lh_test_list_t lh_core_web_json_node_tests = lh_test_list_initializer(entries);
