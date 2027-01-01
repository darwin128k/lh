#include <string.h>

#include <lh/core/web/json.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* @p text without what JSON does not need. */
lh_test_string_t
minify(const char *text)
{
    lh_test_string_t out = lh_test_string_from(text);

    out.size = lh_web_json_minify(out.data, out.size);
    out.data[out.size] = '\0';
    return out;
}

lh_void
json_minify_drops_whitespace_outside_strings(lh_test_t *test)
{
    lh_test_check_string_eq(test, minify(" {\n\t\"a b\" : [ 1 ,\r\n 2 ] } "), "{\"a b\":[1,2]}");
}

lh_void
json_minify_drops_comments(lh_test_t *test)
{
    lh_test_check_string_eq(test,
                            minify("{ // the port\n \"port\": 27015, /* default */ \"on\": true }"),
                            "{\"port\":27015,\"on\":true}");
}

lh_void
json_minify_keeps_strings_exactly(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, minify("[\"a // not a comment\", \" /* nor this */ \", \"q\\\" \\\\\" , 1]"),
        "[\"a // not a comment\",\" /* nor this */ \",\"q\\\" \\\\\",1]");
}

lh_void
json_minify_an_unterminated_string_or_comment_runs_to_the_end(lh_test_t *test)
{
    lh_test_check_string_eq(test, minify("[1, \"a b"), "[1,\"a b");
    lh_test_check_string_eq(test, minify("[1 /* open"), "[1");
    lh_test_check_string_eq(test, minify("[1 // tail"), "[1");
    lh_test_check_string_eq(test, minify("\"ends in a backslash\\"), "\"ends in a backslash\\");
}

lh_void
json_minify_an_empty_text_stays_empty(lh_test_t *test)
{
    lh_test_check_eq(test, lh_web_json_minify(lh_null, 0U), 0U);
    lh_test_check_string_eq(test, minify(" \n\t "), "");
}

lh_void
json_minify_its_output_reads_like_the_input(lh_test_t *test)
{
    const lh_test_string_t text =
        minify("/* config */ {\n  \"a\": [1, 2], // two\n  \"b\": \"x y\"\n}\n");

    lh_str_view_t view;
    lh_str_view_init_by_size(&view, text.data, text.size);
    lh_web_json_node_t root;
    lh_web_json_node_init(&root);
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(&reader, view);
    lh_test_check(test, lh_web_json_reader_read(&reader, &root));
    lh_test_check_eq(test, lh_web_json_node_get_size(&root), 2U);
    lh_web_json_node_deinit(&root);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(json_minify, drops_whitespace_outside_strings),
    lh_test_entry_of(json_minify, drops_comments),
    lh_test_entry_of(json_minify, keeps_strings_exactly),
    lh_test_entry_of(json_minify, an_unterminated_string_or_comment_runs_to_the_end),
    lh_test_entry_of(json_minify, an_empty_text_stays_empty),
    lh_test_entry_of(json_minify, its_output_reads_like_the_input),
};

const lh_test_list_t lh_core_web_json_minify_tests = lh_test_list_initializer(entries);
