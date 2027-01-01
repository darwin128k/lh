#include <string.h>

#include <lh/core/web/json.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* Add to @p out the tree in a canonical form: no whitespace, strings as their raw
   bytes in quotes (escapes already decoded), numbers as written. */
lh_void
dump(lh_test_string_t *out, const lh_web_json_node_t *node)
{
    const lh_web_json_kind_t kind = lh_web_json_node_get_kind(node);
    const lh_str_t *text = lh_web_json_node_get_text(node);

    switch (kind)
    {
    case lh_web_json_kind_null:
        lh_test_string_append(out, "null");
        break;
    case lh_web_json_kind_bool:
        lh_test_string_append(out, lh_web_json_node_get_bool(node) ? "true" : "false");
        break;
    case lh_web_json_kind_number:
        lh_test_string_append_bytes(out, lh_str_get_data(text), lh_str_get_size(text));
        break;
    case lh_web_json_kind_string:
        lh_test_string_append(out, "\"");
        lh_test_string_append_bytes(out, lh_str_get_data(text), lh_str_get_size(text));
        lh_test_string_append(out, "\"");
        break;
    case lh_web_json_kind_array:
    case lh_web_json_kind_object:
        lh_test_string_append(out, kind == lh_web_json_kind_array ? "[" : "{");
        for (const lh_web_json_node_t *c = lh_web_json_node_get_first(node); c;
             c = lh_web_json_node_get_next(node, c))
        {
            const lh_str_t *key = lh_web_json_node_get_key(c);

            if (c != lh_web_json_node_get_first(node))
            {
                lh_test_string_append(out, ",");
            }
            if (kind == lh_web_json_kind_object)
            {
                lh_test_string_append(out, "\"");
                lh_test_string_append_bytes(out, lh_str_get_data(key), lh_str_get_size(key));
                lh_test_string_append(out, "\":");
            }
            dump(out, c);
        }
        lh_test_string_append(out, kind == lh_web_json_kind_array ? "]" : "}");
        break;
    default:
        lh_test_string_append(out, "<none>");
        break;
    }
}

struct parsed
{
    lh_bool_t ok;
    lh_test_string_t tree;
    lh_web_json_error_t error;
    lh_usize_t pos;
};

typedef struct parsed parsed_t;

struct parsed
parse_bytes(const char *json, lh_usize_t size)
{
    lh_str_view_t view;
    lh_str_view_init_by_size(&view, json, size);

    lh_web_json_node_t root;
    lh_web_json_node_init(&root);
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(&reader, view);

    struct parsed out;
    lh_test_string_clear(&out.tree);
    out.ok = lh_web_json_reader_read(&reader, &root);
    if (out.ok)
    {
        dump(&out.tree, &root);
    }
    out.error = lh_web_json_reader_get_error(&reader);
    out.pos = lh_web_json_reader_get_pos(&reader);
    lh_web_json_node_deinit(&root);
    return out;
}

struct parsed
reader_parse(const char *json)
{
    return parse_bytes(json, strlen(json));
}

/* @p json is read, and this is its tree. */
lh_void
check_tree(lh_test_t *test, const char *json, const char *tree)
{
    const struct parsed p = reader_parse(json);

    lh_test_at_text(test, json);
    lh_test_check_eq(test, p.error, lh_web_json_error_none);
    lh_test_check(test, p.ok);
    lh_test_check_string_eq(test, p.tree, tree);
}

/* @p json is refused, and this is why. */
lh_void
json_reader_check_error(lh_test_t *test, const char *json, lh_web_json_error_t error)
{
    const struct parsed p = reader_parse(json);

    lh_test_at_text(test, json);
    lh_test_check(test, !p.ok);
    lh_test_check_eq(test, p.error, error);
}

lh_void
json_reader_reads_every_scalar(lh_test_t *test)
{
    check_tree(test, "null", "null");
    check_tree(test, "true", "true");
    check_tree(test, "false", "false");
    check_tree(test, "42", "42");
    check_tree(test, "\"hi\"", "\"hi\"");
}

lh_void
json_reader_keeps_numbers_as_written(lh_test_t *test)
{
    check_tree(test, "0", "0");
    check_tree(test, "-0", "-0");
    check_tree(test, "-12.50", "-12.50");
    check_tree(test, "3.5e2", "3.5e2");
    check_tree(test, "1E+400", "1E+400");
    check_tree(test, "2e-3", "2e-3");
    check_tree(test, "123456789012345678901234567890", "123456789012345678901234567890");
}

lh_void
json_reader_rejects_numbers_off_the_grammar(lh_test_t *test)
{
    json_reader_check_error(test, "01", lh_web_json_error_bad_number);
    json_reader_check_error(test, "-01", lh_web_json_error_bad_number);
    json_reader_check_error(test, "1.", lh_web_json_error_bad_number);
    json_reader_check_error(test, "1.e3", lh_web_json_error_bad_number);
    json_reader_check_error(test, "1e", lh_web_json_error_bad_number);
    json_reader_check_error(test, "1e+", lh_web_json_error_bad_number);
    json_reader_check_error(test, "-", lh_web_json_error_bad_number);
    json_reader_check_error(test, "-a", lh_web_json_error_bad_number);
    json_reader_check_error(test, ".5", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "+1", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "0x1F", lh_web_json_error_trailing);
}

lh_void
json_reader_reads_nested_arrays_and_objects(lh_test_t *test)
{
    check_tree(test, "[]", "[]");
    check_tree(test, "{}", "{}");
    check_tree(test, "[1,[2,[3]],{}]", "[1,[2,[3]],{}]");
    check_tree(test, " { \"a\" : [ true , null ] ,\n\t\"b\" : { \"c\" : \"d\" } } ",
               "{\"a\":[true,null],\"b\":{\"c\":\"d\"}}");
}

lh_void
json_reader_keeps_duplicate_keys_in_order(lh_test_t *test)
{
    check_tree(test, "{\"k\":1,\"k\":2}", "{\"k\":1,\"k\":2}");
}

lh_void
json_reader_decodes_escapes(lh_test_t *test)
{
    check_tree(test, "\"a\\\"b\\\\c\\/d\"", "\"a\"b\\c/d\"");
    check_tree(test, "\"\\b\\f\\n\\r\\t\"", "\"\b\f\n\r\t\"");
    check_tree(test, "\"\\u0041\\u00e9\\u20AC\"", "\"A\xC3\xA9\xE2\x82\xAC\"");
    /* A surrogate pair is one code point above U+FFFF: U+1F600. */
    check_tree(test, "\"\\uD83D\\uDE00\"", "\"\xF0\x9F\x98\x80\"");
    /* UTF-8 written as is goes through untouched. */
    check_tree(test, "\"\xD0\x9A\"", "\"\xD0\x9A\"");
}

lh_void
json_reader_rejects_bad_strings(lh_test_t *test)
{
    json_reader_check_error(test, "\"abc", lh_web_json_error_unexpected_end);
    json_reader_check_error(test, "\"a\nb\"", lh_web_json_error_bad_string);
    lh_test_check_eq(test, parse_bytes("\"a\0b\"", 5U).error, lh_web_json_error_bad_string);
    json_reader_check_error(test, "\"\\x\"", lh_web_json_error_bad_escape);
    json_reader_check_error(test, "\"\\", lh_web_json_error_unexpected_end);
    json_reader_check_error(test, "\"\\u12\"", lh_web_json_error_bad_unicode);
    json_reader_check_error(test, "\"\\u0000\"", lh_web_json_error_bad_unicode);
    json_reader_check_error(test, "\"\\uDE00\"", lh_web_json_error_bad_unicode);
    json_reader_check_error(test, "\"\\uD83D\"", lh_web_json_error_bad_unicode);
    json_reader_check_error(test, "\"\\uD83D\\u0041\"", lh_web_json_error_bad_unicode);
}

lh_void
json_reader_rejects_broken_structure(lh_test_t *test)
{
    json_reader_check_error(test, "", lh_web_json_error_unexpected_end);
    json_reader_check_error(test, "   ", lh_web_json_error_unexpected_end);
    json_reader_check_error(test, "[", lh_web_json_error_unexpected_end);
    json_reader_check_error(test, "[1", lh_web_json_error_unexpected_end);
    json_reader_check_error(test, "[1,]", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "[1 2]", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "{\"a\" 1}", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "{a:1}", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "{\"a\":1,}", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "nul", lh_web_json_error_bad_literal);
    json_reader_check_error(test, "True", lh_web_json_error_unexpected_char);
    json_reader_check_error(test, "[1] x", lh_web_json_error_trailing);
    json_reader_check_error(test, "1 2", lh_web_json_error_trailing);
}

lh_void
json_reader_reports_where_it_stopped(lh_test_t *test)
{
    const struct parsed p = reader_parse("{\"a\": [1, 2,, 3]}");
    lh_test_check_eq(test, p.error, lh_web_json_error_unexpected_char);
    lh_test_check_eq(test, p.pos, 12U); /* the second comma */
}

lh_void
json_reader_skips_a_byte_order_mark(lh_test_t *test)
{
    check_tree(test, "\xEF\xBB\xBF[1]", "[1]");
}

lh_void
json_reader_only_four_characters_are_whitespace(lh_test_t *test)
{
    check_tree(test, " \t\r\n1 \t\r\n", "1");
    json_reader_check_error(test, "\f1", lh_web_json_error_unexpected_char);
}

lh_void
json_reader_limits_the_nesting_depth(lh_test_t *test)
{
    lh_test_block_t deep = lh_test_block_from_byte('[', LH_WEB_JSON_READER_DEPTH_MAX);
    const lh_test_block_t close = lh_test_block_from_byte(']', LH_WEB_JSON_READER_DEPTH_MAX);
    lh_test_block_append(&deep, close.data, close.size);
    lh_test_require(test, !deep.cut);

    lh_web_json_node_t root;
    lh_web_json_node_init(&root);
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(&reader, lh_test_block_get_view(&deep));
    lh_test_check(test, lh_web_json_reader_read(&reader, &root));
    lh_web_json_node_deinit(&root);

    deep = lh_test_block_from_byte('[', LH_WEB_JSON_READER_DEPTH_MAX + 1U);
    lh_test_check_eq(test, parse_bytes((const char *)deep.data, deep.size).error,
                     lh_web_json_error_too_deep);
}

lh_void
json_reader_a_failed_read_stays_failed(lh_test_t *test)
{
    lh_str_view_t view = lh_str_view_lit("[1,]");

    lh_web_json_node_t root;
    lh_web_json_node_init(&root);
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(&reader, view);
    lh_test_check(test, !lh_web_json_reader_read(&reader, &root));
    lh_test_check(test, lh_web_json_reader_has_error(&reader));
    lh_test_check(test, !lh_web_json_reader_read(&reader, &root));
    /* What was read before the error is in the tree, and deinit frees it. */
    lh_test_check_eq(test, lh_web_json_node_get_size(&root), 2U);
    lh_web_json_node_deinit(&root);
}

lh_void
json_reader_reads_an_api_reply(lh_test_t *test)
{
    lh_str_view_t view =
        lh_str_view_lit("{\"ip\":\"8.8.8.8\",\"countryCode\":\"US\",\"asn\":15169,\"block\":0}");

    lh_web_json_node_t root;
    lh_web_json_node_init(&root);
    lh_web_json_reader_t reader;
    lh_web_json_reader_init(&reader, view);
    lh_test_require(test, lh_web_json_reader_read(&reader, &root));

    lh_str_view_t code = lh_web_json_node_get_str_or(
        lh_web_json_node_get_member(&root, lh_str_view_lit("countryCode")), lh_str_view_lit("??"));
    lh_test_check_chars_eq(test, lh_str_view_get_data(&code), lh_str_view_get_size(&code), "US");
    lh_test_check_eq(
        test,
        lh_web_json_node_get_sint_or(lh_web_json_node_get_member(&root, lh_str_view_lit("asn")), 0),
        15169);
    lh_test_check_eq(test,
                     lh_web_json_node_get_sint_or(
                         lh_web_json_node_get_member(&root, lh_str_view_lit("missing")), -1),
                     -1);
    lh_web_json_node_deinit(&root);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(json_reader, reads_every_scalar),
    lh_test_entry_of(json_reader, keeps_numbers_as_written),
    lh_test_entry_of(json_reader, rejects_numbers_off_the_grammar),
    lh_test_entry_of(json_reader, reads_nested_arrays_and_objects),
    lh_test_entry_of(json_reader, keeps_duplicate_keys_in_order),
    lh_test_entry_of(json_reader, decodes_escapes),
    lh_test_entry_of(json_reader, rejects_bad_strings),
    lh_test_entry_of(json_reader, rejects_broken_structure),
    lh_test_entry_of(json_reader, reports_where_it_stopped),
    lh_test_entry_of(json_reader, skips_a_byte_order_mark),
    lh_test_entry_of(json_reader, only_four_characters_are_whitespace),
    lh_test_entry_of(json_reader, limits_the_nesting_depth),
    lh_test_entry_of(json_reader, a_failed_read_stays_failed),
    lh_test_entry_of(json_reader, reads_an_api_reply),
};

const lh_test_list_t lh_core_web_json_reader_tests = lh_test_list_initializer(entries);
