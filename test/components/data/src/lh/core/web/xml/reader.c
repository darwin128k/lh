/**
 * @file reader.c
 * @brief ::lh_web_xml_reader_t: documents read into trees, the steps on their
 *        own, every error with its position, and the writer's output read back.
 */

#include <string.h>

#include <lh/core/web/xml.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
xml_reader_text_of(const lh_str_t *s)
{
    return lh_test_string_from_bytes(lh_str_get_data(s) ? lh_str_get_data(s) : "",
                                     lh_str_get_size(s));
}

struct parsed
{
    lh_bool_t ok;
    lh_test_string_t written;
    lh_web_xml_error_t error;
    lh_usize_t pos;
};

typedef struct parsed parsed_t;

/* Read @p text and write the tree back. */
struct parsed
xml_reader_read_back(lh_test_t *test, const char *text)
{
    struct parsed result = {0};

    lh_str_view_t view;
    lh_str_view_init_by_size(&view, text, strlen(text));
    lh_web_xml_node_t doc;
    lh_web_xml_node_init(&doc);
    lh_web_xml_reader_t reader;
    lh_web_xml_reader_init(&reader, view);
    result.ok = lh_web_xml_reader_read(&reader, &doc);
    result.error = lh_web_xml_reader_get_error(&reader);
    result.pos = lh_str_cursor_get_pos(lh_web_xml_reader_get_cursor(&reader));
    if (result.ok)
    {
        lh_str_t out;
        lh_web_xml_writer_t writer;

        lh_str_init(&out);
        lh_web_xml_writer_init(&writer, &out);
        lh_test_check(test, lh_web_xml_writer_try_write(&writer, &doc));
        result.written = xml_reader_text_of(&out);
        lh_str_deinit(&out);
    }
    lh_web_xml_node_deinit(&doc);
    return result;
}

/* @p text is refused, and this is why. */
lh_void
xml_reader_check_error(lh_test_t *test, const char *text, lh_web_xml_error_t error)
{
    const struct parsed result = xml_reader_read_back(test, text);

    lh_test_at_text(test, text);
    lh_test_check(test, !result.ok);
    lh_test_check_eq(test, result.error, error);
}

/* @p text is read, and written back as @p written. */
lh_void
xml_reader_check_written(lh_test_t *test, const char *text, const char *written)
{
    const struct parsed result = xml_reader_read_back(test, text);

    lh_test_at_text(test, text);
    lh_test_check(test, result.ok);
    lh_test_check_string_eq(test, result.written, written);
}

lh_void
web_xml_reader_a_document_reads_into_a_tree(lh_test_t *test)
{
    lh_web_xml_node_t doc;

    lh_web_xml_node_init(&doc);
    lh_web_xml_reader_t reader;
    lh_web_xml_reader_init(&reader, lh_str_view_lit("<a x=\"1\" y='2'>b &amp; c<d/></a>"));
    lh_test_require(test, lh_web_xml_reader_read(&reader, &doc));
    lh_test_check(test, lh_web_xml_node_has_kind(&doc, lh_web_xml_kind_document));
    const lh_web_xml_node_t *a = lh_web_xml_node_get_first_child(&doc);
    lh_test_require_ne(test, a, lh_null);
    lh_test_check(test, lh_web_xml_node_has_kind(a, lh_web_xml_kind_element));
    lh_test_check_string_eq(test, xml_reader_text_of(lh_web_xml_node_get_name(a)), "a");
    const lh_web_xml_attr_t *y = lh_web_xml_node_find_attr(a, lh_str_view_lit("y"));
    lh_test_require_ne(test, y, lh_null);
    lh_test_check_string_eq(test, xml_reader_text_of(lh_web_xml_attr_get_value(y)), "2");
    const lh_web_xml_node_t *text = lh_web_xml_node_get_first_child(a);
    lh_test_require_ne(test, text, lh_null);
    lh_test_check(test, lh_web_xml_node_has_kind(text, lh_web_xml_kind_text));
    lh_test_check_string_eq(test, xml_reader_text_of(lh_web_xml_node_get_text(text)), "b & c");
    const lh_web_xml_node_t *d = lh_web_xml_node_get_next_child(a, text);
    lh_test_require_ne(test, d, lh_null);
    lh_test_check(test, lh_web_xml_node_has_kind(d, lh_web_xml_kind_empty));
    lh_test_check_eq(test, lh_web_xml_node_get_next_child(&doc, a), lh_null);
    lh_web_xml_node_deinit(&doc);
}

lh_void
web_xml_reader_what_the_writer_writes_reads_back_the_same(lh_test_t *test)
{
    const char *const texts[] = {
        "<a/>",
        "<a></a>",
        "<?xml version=\"1.0\" encoding=\"utf-8\"?><!DOCTYPE note SYSTEM \"n.dtd\"><note "
        "id=\"1\"><to>T&amp;J</to><!-- c --><![CDATA[<raw & stuff>]]><?pi data?></note><!--end-->",
        "<r a=\"&lt;&amp;&quot;&#9;&#10;&#13;\">x&#13;y&lt;z&gt;</r>",
        "<\xd0\xb8\xd0\xbc\xd1\x8f \xd0\xb0=\"\xd0\xb1\">\xd0\xb2</\xd0\xb8\xd0\xbc\xd1\x8f>",
        "<a>\n  <b>  </b>\n</a>",
        "<!DOCTYPE r [<!ENTITY e \"a>b\">]><r/>",
    };

    for (lh_usize_t i_text = 0; i_text < sizeof(texts) / sizeof(texts[0]); ++i_text)
    {
        const char *text = texts[i_text];

        xml_reader_check_written(test, text, text);
    }
}

lh_void
web_xml_reader_writing_normalizes_quotes_references_and_line_ends(lh_test_t *test)
{
    xml_reader_check_written(test, "<a x='\"'/>", "<a x=\"&quot;\"/>");
    xml_reader_check_written(test, "<a>&#65;&#x42;&apos;&#x416;&#x1F600;</a>",
                             "<a>AB'\xd0\x96\xf0\x9f\x98\x80</a>");
    xml_reader_check_written(test, "<a x=\"1\r\n2\t3\">a\r\nb\rc</a>",
                             "<a x=\"1 2 3\">a\nb\nc</a>");
    lh_test_check(test, !(xml_reader_read_back(test, "\xef\xbb\xbf  <a / >").ok));
    xml_reader_check_written(test, "\xef\xbb\xbf  <a />\n", "<a/>");
    xml_reader_check_written(test, "<a ></a >", "<a></a>");
}

lh_void
web_xml_reader_errors_say_what_and_where(lh_test_t *test)
{
    xml_reader_check_error(test, "", lh_web_xml_error_no_root);
    xml_reader_check_error(test, "<!-- only -->", lh_web_xml_error_no_root);
    xml_reader_check_error(test, "text", lh_web_xml_error_trailing);
    xml_reader_check_error(test, "<a/><b/>", lh_web_xml_error_trailing);
    xml_reader_check_error(test, "<a/>x", lh_web_xml_error_trailing);
    xml_reader_check_error(test, "<a/><!DOCTYPE a>", lh_web_xml_error_trailing);
    xml_reader_check_error(test, "<a>", lh_web_xml_error_unexpected_end);
    xml_reader_check_error(test, "<a", lh_web_xml_error_unexpected_end);
    xml_reader_check_error(test, "<a x=\"1></a>", lh_web_xml_error_unexpected_char);
    xml_reader_check_error(test, "<a x=1/>", lh_web_xml_error_unexpected_char);
    xml_reader_check_error(test, "<a x/>", lh_web_xml_error_unexpected_char);
    xml_reader_check_error(test, "<a x=\"1\"y=\"2\"/>", lh_web_xml_error_unexpected_char);
    xml_reader_check_error(test, "<1/>", lh_web_xml_error_bad_name);
    xml_reader_check_error(test, "< a/>", lh_web_xml_error_bad_name);
    xml_reader_check_error(test, "<a>&nbsp;</a>", lh_web_xml_error_bad_reference);
    xml_reader_check_error(test, "<a>&amp</a>", lh_web_xml_error_bad_reference);
    xml_reader_check_error(test, "<a>& b</a>", lh_web_xml_error_bad_reference);
    xml_reader_check_error(test, "<a>&#;</a>", lh_web_xml_error_bad_reference);
    xml_reader_check_error(test, "<a>&#0;</a>", lh_web_xml_error_bad_reference);
    xml_reader_check_error(test, "<a>&#xD800;</a>", lh_web_xml_error_bad_reference);
    xml_reader_check_error(test, "<a>&#99999999999999999999;</a>", lh_web_xml_error_bad_reference);
    xml_reader_check_error(test, "<a><!-- a -- b --></a>", lh_web_xml_error_bad_comment);
    xml_reader_check_error(test, "<a><!-- open", lh_web_xml_error_unexpected_end);
    xml_reader_check_error(test, "<a><![CDATA[x</a>", lh_web_xml_error_unexpected_end);
    xml_reader_check_error(test, "<a></b>", lh_web_xml_error_mismatched_tag);
    xml_reader_check_error(test, "<a></ab>", lh_web_xml_error_mismatched_tag);
    xml_reader_check_error(test, "<a x=\"1\" x=\"2\"/>", lh_web_xml_error_duplicate_attr);
    xml_reader_check_error(test, "<?pi", lh_web_xml_error_unexpected_end);
    xml_reader_check_error(test, "<?pi\"x?><a/>", lh_web_xml_error_unexpected_char);
    lh_test_check_eq(test, xml_reader_read_back(test, "<a></b>").pos, 5U);
    lh_test_check_eq(test, xml_reader_read_back(test, "<a>&nbsp;</a>").pos, 8U);
}

lh_void
web_xml_reader_depth_is_limited(lh_test_t *test)
{
    lh_test_block_t deep = {0};

    for (unsigned i = 0; i <= LH_WEB_XML_READER_DEPTH_MAX; ++i)
    {
        lh_test_block_append(&deep, "<a>", 3U);
    }
    lh_test_block_append_byte(&deep, 0U);
    lh_test_require(test, !deep.cut);
    xml_reader_check_error(test, (const char *)deep.data, lh_web_xml_error_too_deep);
}

lh_void
web_xml_reader_steps_work_on_their_own(lh_test_t *test)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_xml_reader_t reader;
    lh_web_xml_reader_init(&reader, lh_str_view_lit("ab:c-1 rest"));
    lh_test_check(test, lh_web_xml_reader_read_name_into(&reader, &out));
    lh_test_check_string_eq(test, xml_reader_text_of(&out), "ab:c-1");
    lh_str_clear(&out);
    lh_web_xml_reader_init(&reader, lh_str_view_lit("&#x41;&lt;"));
    lh_test_check(test, lh_web_xml_reader_read_reference(&reader, &out));
    lh_test_check(test, lh_web_xml_reader_read_reference(&reader, &out));
    lh_test_check_string_eq(test, xml_reader_text_of(&out), "A<");
    lh_str_clear(&out);
    lh_web_xml_reader_init(&reader, lh_str_view_lit("'a&amp;b'"));
    lh_test_check(test, lh_web_xml_reader_read_attr_value_into(&reader, &out));
    lh_test_check_string_eq(test, xml_reader_text_of(&out), "a&b");
    lh_web_xml_reader_init(&reader, lh_str_view_lit("\r\nx"));
    lh_test_check(test, lh_web_xml_reader_skip_newline(&reader));
    lh_test_check(test, !lh_web_xml_reader_skip_newline(&reader));
    lh_test_check_text_eq(test, lh_web_xml_error_get_message(lh_web_xml_error_mismatched_tag),
                          "end tag does not match the open element");
    lh_test_check_text_eq(test, lh_web_xml_error_get_message(200U), "unknown error");
    lh_str_deinit(&out);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_reader, a_document_reads_into_a_tree),
    lh_test_entry_of(web_xml_reader, what_the_writer_writes_reads_back_the_same),
    lh_test_entry_of(web_xml_reader, writing_normalizes_quotes_references_and_line_ends),
    lh_test_entry_of(web_xml_reader, errors_say_what_and_where),
    lh_test_entry_of(web_xml_reader, depth_is_limited),
    lh_test_entry_of(web_xml_reader, steps_work_on_their_own),
};

const lh_test_list_t lh_core_web_xml_reader_tests = lh_test_list_initializer(entries);
