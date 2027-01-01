/**
 * @file reader.c
 * @brief ::lh_web_html_reader_t: HTML read into an XML tree with HTML's rules,
 *        and written back byte for byte in the HTML dialect.
 */

#include <string.h>

#include <lh/core/web/html.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
reader_text_of(const lh_str_t *s)
{
    return lh_test_string_from_bytes(lh_str_get_data(s) ? lh_str_get_data(s) : "",
                                     lh_str_get_size(s));
}

struct parsed
{
    lh_bool_t ok;
    lh_test_string_t written;
    lh_web_xml_error_t error;
};

typedef struct parsed parsed_t;

/* Read @p text as HTML and write the tree back in the HTML dialect. */
struct parsed
reader_read_back(lh_test_t *test, const char *text)
{
    struct parsed result = {0};

    lh_str_view_t view;
    lh_str_view_init_by_size(&view, text, strlen(text));
    lh_web_xml_node_t doc;
    lh_web_xml_node_init(&doc);
    lh_web_html_reader_t reader;
    lh_web_html_reader_init(&reader, view);
    result.ok = lh_web_html_reader_read(&reader, &doc);
    result.error = lh_web_html_reader_get_error(&reader);
    if (result.ok)
    {
        lh_str_t out;
        lh_web_xml_writer_t writer;

        lh_str_init(&out);
        lh_web_xml_writer_init(&writer, &out);
        lh_web_xml_writer_set_dialect(&writer, lh_web_xml_dialect_html);
        lh_test_check(test, lh_web_xml_writer_try_write(&writer, &doc));
        result.written = reader_text_of(&out);
        lh_str_deinit(&out);
    }
    lh_web_xml_node_deinit(&doc);
    return result;
}

/* @p text is refused, and this is why. */
lh_void
reader_check_error(lh_test_t *test, const char *text, lh_web_xml_error_t error)
{
    const struct parsed result = reader_read_back(test, text);

    lh_test_at_text(test, text);
    lh_test_check(test, !result.ok);
    lh_test_check_eq(test, result.error, error);
}

/* @p text is read, and written back as @p written. */
lh_void
reader_check_written(lh_test_t *test, const char *text, const char *written)
{
    const struct parsed result = reader_read_back(test, text);

    lh_test_at_text(test, text);
    lh_test_check(test, result.ok);
    lh_test_check_string_eq(test, result.written, written);
}

lh_void
web_html_reader_a_page_reads_into_an_xml_tree(lh_test_t *test)
{
    lh_web_xml_node_t doc;

    lh_web_xml_node_init(&doc);
    lh_web_html_reader_t reader;
    lh_web_html_reader_init(&reader,
                            lh_str_view_lit("<!DOCTYPE html><p class=x hidden>a<br>b</P>"));
    lh_test_require(test, lh_web_html_reader_read(&reader, &doc));
    const lh_web_xml_node_t *doctype = lh_web_xml_node_get_first_child(&doc);
    lh_test_require_ne(test, doctype, lh_null);
    lh_test_check(test, lh_web_xml_node_has_kind(doctype, lh_web_xml_kind_doctype));
    lh_test_check_string_eq(test, reader_text_of(lh_web_xml_node_get_text(doctype)), "html");
    const lh_web_xml_node_t *p = lh_web_xml_node_get_next_child(&doc, doctype);
    lh_test_require_ne(test, p, lh_null);
    const lh_web_xml_attr_t *cls = lh_web_xml_node_get_first_attr(p);
    lh_test_require_ne(test, cls, lh_null);
    lh_test_check_string_eq(test, reader_text_of(lh_web_xml_attr_get_value(cls)), "x");
    const lh_web_xml_attr_t *hidden = lh_web_xml_node_get_next_attr(p, cls);
    lh_test_require_ne(test, hidden, lh_null);
    lh_test_check(test, lh_web_xml_attr_get_bare(hidden));
    const lh_web_xml_node_t *a = lh_web_xml_node_get_first_child(p);
    const lh_web_xml_node_t *br = lh_web_xml_node_get_next_child(p, a);
    lh_test_require_ne(test, br, lh_null);
    lh_test_check(test, lh_web_xml_node_has_kind(br, lh_web_xml_kind_empty));
    lh_web_xml_node_deinit(&doc);
}

lh_void
web_html_reader_what_the_writer_writes_reads_back_the_same(lh_test_t *test)
{
    const char *const texts[] = {
        "<!doctype html><html lang=\"ru\"><head><meta charset=\"utf-8\"><title>t</title>"
        "<style>a>b{c:d}</style></head><body><canvas id=\"c\" tabindex=\"0\"></canvas>"
        "<script>\nif(a<b&&c)f(\"</p>\");\n</script></body></html>",
        "<p hidden title=\"&quot;a&quot;&lt;b>&amp;\">1&lt;2 &amp; 3&gt;2<!-- c --></p>",
        "<p>a</p><p>b</p>",
        "<script></script>",
        "",
    };

    for (lh_usize_t i_text = 0; i_text < sizeof(texts) / sizeof(texts[0]); ++i_text)
    {
        const char *text = texts[i_text];

        reader_check_written(test, text, text);
    }
}

lh_void
web_html_reader_html_spellings_are_normalized_on_the_way_out(lh_test_t *test)
{
    reader_check_written(test, "<!DOCTYPE html>\n<BR/>", "<!doctype html><BR>");
    reader_check_written(test, "<a href=x&amp;y w='1'>z</A >", "<a href=\"x&amp;y\" w=\"1\">z</a>");
    reader_check_written(test, "<input disabled  value = 2 >", "<input disabled value=\"2\">");
}

lh_void
web_html_reader_errors_are_xml_errors(lh_test_t *test)
{
    reader_check_error(test, "text", lh_web_xml_error_trailing);
    reader_check_error(test, "<p>a", lh_web_xml_error_unexpected_end);
    reader_check_error(test, "<p>a<p>b</p>", lh_web_xml_error_unexpected_end);
    reader_check_error(test, "<p></div>", lh_web_xml_error_mismatched_tag);
    reader_check_error(test, "<p>&nbsp;</p>", lh_web_xml_error_bad_reference);
    reader_check_error(test, "<p a=1 a=2></p>", lh_web_xml_error_duplicate_attr);
    reader_check_error(test, "<p a=></p>", lh_web_xml_error_unexpected_char);
    reader_check_error(test, "<script>x", lh_web_xml_error_unexpected_end);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_html_reader, a_page_reads_into_an_xml_tree),
    lh_test_entry_of(web_html_reader, what_the_writer_writes_reads_back_the_same),
    lh_test_entry_of(web_html_reader, html_spellings_are_normalized_on_the_way_out),
    lh_test_entry_of(web_html_reader, errors_are_xml_errors),
};

const lh_test_list_t lh_core_web_html_reader_tests = lh_test_list_initializer(entries);
