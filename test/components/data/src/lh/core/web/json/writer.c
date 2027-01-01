#include <string.h>

#include <lh/core/web/json.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_str_view_t
writer_view_of(const char *text)
{
    lh_str_view_t v;

    lh_str_view_init_by_size(&v, text, strlen(text));
    return v;
}

lh_test_string_t
write_node(const lh_web_json_node_t *node, lh_usize_t indent)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_json_writer_t writer;
    lh_web_json_writer_init(&writer, &out, indent);
    lh_web_json_writer_write(&writer, node);
    lh_test_string_t text = lh_test_string_from_bytes(
        lh_str_get_data(&out) ? lh_str_get_data(&out) : "", lh_str_get_size(&out));
    lh_str_deinit(&out);
    return text;
}

/* Read @p json and write it back with @p indent. */
lh_test_string_t
rewrite_with(lh_test_t *test, const char *json, lh_usize_t indent)
{
    lh_web_json_node_t root;

    lh_web_json_node_init(&root);
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(&reader, writer_view_of(json));
    lh_test_at(test, json);
    lh_test_check(test, lh_web_json_reader_read(&reader, &root));
    lh_test_string_t text = write_node(&root, indent);
    lh_web_json_node_deinit(&root);
    return text;
}

lh_void
json_writer_writes_compact_text(lh_test_t *test)
{
    lh_test_check_string_eq(
        test,
        rewrite_with(
            test, " { \"a\" : [ 1 , -2.5e3 , true , false , null ] , \"b\" : { } , \"c\" : [ ] } ",
            0U),
        "{\"a\":[1,-2.5e3,true,false,null],\"b\":{},\"c\":[]}");
}

lh_void
json_writer_numbers_come_back_with_the_same_digits(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, rewrite_with(test, "[0,-0,1.50,1E+400,123456789012345678901234567890]", 0U),
        "[0,-0,1.50,1E+400,123456789012345678901234567890]");
}

lh_void
json_writer_writes_pretty_text(lh_test_t *test)
{
    lh_test_check_string_eq(test,
                            rewrite_with(test, "{\"a\":[1,2],\"b\":{},\"c\":{\"d\":null}}", 2U),
                            "{\n"
                            "  \"a\": [\n"
                            "    1,\n"
                            "    2\n"
                            "  ],\n"
                            "  \"b\": {},\n"
                            "  \"c\": {\n"
                            "    \"d\": null\n"
                            "  }\n"
                            "}");
    lh_test_check_string_eq(test, rewrite_with(test, "[]", 4U), "[]");
    lh_test_check_string_eq(test, rewrite_with(test, "7", 4U), "7");
}

lh_void
json_writer_escapes_what_a_string_cannot_hold(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, rewrite_with(test, "\"q\\\" b\\\\ s/ \\b\\f\\n\\r\\t \\u0001\\u001f\"", 0U),
        "\"q\\\" b\\\\ s/ \\b\\f\\n\\r\\t \\u0001\\u001F\"");
}

lh_void
json_writer_writes_utf8_as_it_is(lh_test_t *test)
{
    lh_test_check_string_eq(test, rewrite_with(test, "\"\\u041a\\u20ac\\ud83d\\ude00\"", 0U),
                            "\"\xD0\x9A\xE2\x82\xAC\xF0\x9F\x98\x80\"");
}

lh_void
json_writer_escapes_keys_too(lh_test_t *test)
{
    lh_test_check_string_eq(test, rewrite_with(test, "{\"a\\nb\":1,\"\":2}", 0U),
                            "{\"a\\nb\":1,\"\":2}");
}

lh_void
json_writer_a_node_holding_nothing_is_null(lh_test_t *test)
{
    lh_web_json_node_t node;
    lh_web_json_node_init(&node);
    lh_test_check_string_eq(test, write_node(&node, 0U), "null");
    lh_web_json_node_deinit(&node);
}

lh_void
json_writer_appends_and_never_clears(lh_test_t *test)
{
    lh_web_json_node_t node;

    lh_web_json_node_init(&node);
    lh_web_json_node_set_bool(&node, lh_bool_true);
    lh_str_t out;
    lh_str_init(&out);
    lh_str_append_view(&out, lh_str_view_lit("x="));
    lh_web_json_writer_t writer;
    lh_web_json_writer_init(&writer, &out, 0U);
    lh_web_json_writer_write(&writer, &node);
    lh_test_check_chars_eq(test, lh_str_get_data(&out), lh_str_get_size(&out), "x=true");
    lh_str_deinit(&out);
    lh_web_json_node_deinit(&node);
}

lh_void
json_writer_puts_numbers_and_hex_without_a_tree(lh_test_t *test)
{
    const unsigned char bytes[] = {0x00U, 0x7fU, 0xa5U, 0xffU};
    unsigned char many[200];

    for (unsigned i = 0U; i < sizeof(many); ++i)
    {
        many[i] = (unsigned char)i;
    }
    lh_str_t out;
    lh_str_init(&out);
    lh_web_json_writer_t writer;
    lh_web_json_writer_init(&writer, &out, 0U);
    lh_web_json_writer_put_sint(&writer, -42);
    lh_web_json_writer_put_char(&writer, ',');
    lh_web_json_writer_put_uint(&writer, 0xFF0000FFU);
    lh_web_json_writer_put_char(&writer, ',');
    lh_web_json_writer_put_hex(&writer, bytes, sizeof(bytes));
    lh_web_json_writer_put_hex(&writer, lh_null, 0U);
    lh_test_check_chars_eq(test, lh_str_get_data(&out), lh_str_get_size(&out),
                           "-42,4278190335,007fa5ff");
    lh_str_deinit(&out);

    /* More bytes than the stack buffer holds at once: written in chunks, all of them. */
    lh_str_init(&out);
    lh_web_json_writer_init(&writer, &out, 0U);
    lh_web_json_writer_put_hex(&writer, many, sizeof(many));
    lh_test_require_eq(test, lh_str_get_size(&out), 2U * sizeof(many));
    lh_test_check_chars_eq(test, lh_str_get_data(&out), 4U, "0001");
    lh_test_check_chars_eq(test, lh_str_get_data(&out) + 2U * 199U, 2U, "c7");
    lh_str_deinit(&out);
}

lh_void
json_writer_what_it_writes_reads_back_to_an_equal_tree(lh_test_t *test)
{
    const char *json =
        "{\"name\":\"a \\\"b\\\" \\u00e9\",\"list\":[1,[2,{\"x\":null}],-3.5e-7],\"on\":false}";

    const lh_usize_t indents[] = {0U, 1U, 4U};

    for (lh_usize_t i_indent = 0; i_indent < sizeof(indents) / sizeof(indents[0]); ++i_indent)
    {
        const lh_usize_t indent = indents[i_indent];

        lh_web_json_reader_t reader;
        lh_web_json_node_t first;
        lh_web_json_node_t second;

        lh_web_json_node_init(&first);
        lh_web_json_node_init(&second);
        lh_web_json_reader_init(&reader, writer_view_of(json));
        lh_test_require(test, lh_web_json_reader_read(&reader, &first));

        const lh_test_string_t text = write_node(&first, indent);
        lh_web_json_reader_init(&reader, writer_view_of(text.data));
        lh_test_require(test, lh_web_json_reader_read(&reader, &second));
        lh_test_check(test, lh_web_json_node_equals(&first, &second));

        lh_web_json_node_deinit(&first);
        lh_web_json_node_deinit(&second);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(json_writer, writes_compact_text),
    lh_test_entry_of(json_writer, numbers_come_back_with_the_same_digits),
    lh_test_entry_of(json_writer, writes_pretty_text),
    lh_test_entry_of(json_writer, escapes_what_a_string_cannot_hold),
    lh_test_entry_of(json_writer, writes_utf8_as_it_is),
    lh_test_entry_of(json_writer, escapes_keys_too),
    lh_test_entry_of(json_writer, a_node_holding_nothing_is_null),
    lh_test_entry_of(json_writer, appends_and_never_clears),
    lh_test_entry_of(json_writer, puts_numbers_and_hex_without_a_tree),
    lh_test_entry_of(json_writer, what_it_writes_reads_back_to_an_equal_tree),
};

const lh_test_list_t lh_core_web_json_writer_tests = lh_test_list_initializer(entries);
