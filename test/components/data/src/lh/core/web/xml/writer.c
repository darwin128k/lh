/**
 * @file writer.c
 * @brief ::lh_web_xml_writer_t: markup from a node tree, escaped and validated.
 */

#include <lh/core/web/xml/writer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* Write @p node, report through @p ok, and free it. */
lh_test_string_t
xml_writer_test_write(lh_test_t *test, lh_web_xml_node_t *node, lh_bool_t *ok)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_xml_writer_t writer;
    lh_web_xml_writer_init(&writer, &out);
    const lh_bool_t written = lh_web_xml_writer_try_write(&writer, node);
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
    lh_web_xml_node_destroy(node);
    return text;
}

/* Whether @p node can be written; frees it. */
lh_bool_t
writes(lh_test_t *test, lh_web_xml_node_t *node)
{
    lh_bool_t ok = lh_bool_false;

    xml_writer_test_write(test, node, &ok);
    return ok;
}

lh_void
web_xml_writer_writes_a_document_as_its_children(lh_test_t *test)
{
    lh_web_xml_node_t *doc = lh_web_xml_node_create_document();

    lh_web_xml_node_push_child(
        doc, lh_web_xml_node_create_pi(lh_str_view_lit("xml"), lh_str_view_lit("version=\"1.0\"")));
    lh_web_xml_node_push_child(doc, lh_web_xml_node_create_doctype(lh_str_view_lit("note")));
    lh_web_xml_node_push_child(doc, lh_web_xml_node_create_empty(lh_str_view_lit("note")));
    lh_web_xml_node_push_child(doc, lh_web_xml_node_create_comment(lh_str_view_lit(" end ")));
    lh_test_check_string_eq(test, xml_writer_test_write(test, doc, lh_null),
                            "<?xml version=\"1.0\"?><!DOCTYPE note><note/><!-- end -->");
}

lh_void
web_xml_writer_writes_elements_attributes_and_children_without_spacing(lh_test_t *test)
{
    lh_web_xml_node_t *root = lh_web_xml_node_create_element(lh_str_view_lit("root"));
    lh_web_xml_node_t *item = lh_web_xml_node_create_empty(lh_str_view_lit("item"));

    lh_web_xml_node_add_attr(root, lh_str_view_lit("xml:lang"), lh_str_view_lit("ru"));
    lh_web_xml_node_add_attr(item, lh_str_view_lit("id"), lh_str_view_lit("1"));
    lh_web_xml_node_push_child(root, item);
    lh_web_xml_node_push_child(
        root, lh_web_xml_node_push_child(lh_web_xml_node_create_element(lh_str_view_lit("p")),
                                         lh_web_xml_node_create_text(lh_str_view_lit("hi"))));
    lh_test_check_string_eq(test, xml_writer_test_write(test, root, lh_null),
                            "<root xml:lang=\"ru\"><item id=\"1\"/><p>hi</p></root>");
}

lh_void
web_xml_writer_escapes_text_and_values_but_not_raw_or_cdata(lh_test_t *test)
{
    lh_web_xml_node_t *p = lh_web_xml_node_create_element(lh_str_view_lit("p"));

    lh_web_xml_node_add_attr(p, lh_str_view_lit("title"), lh_str_view_lit("\"a\"<b>&\n"));
    lh_web_xml_node_push_child(p, lh_web_xml_node_create_text(lh_str_view_lit("1<2 & 3>2")));
    lh_web_xml_node_push_child(p, lh_web_xml_node_create_raw(lh_str_view_lit("<i>x</i>")));
    lh_web_xml_node_push_child(p, lh_web_xml_node_create_cdata(lh_str_view_lit("<&>")));
    lh_test_check_string_eq(test, xml_writer_test_write(test, p, lh_null),
                            "<p title=\"&quot;a&quot;&lt;b>&amp;&#10;\">1&lt;2 &amp; 3&gt;2<i>x</i>"
                            "<![CDATA[<&>]]></p>");
}

lh_void
web_xml_writer_an_empty_element_kind_differs_from_an_element_without_children(lh_test_t *test)
{
    lh_test_check_string_eq(
        test,
        xml_writer_test_write(test, lh_web_xml_node_create_element(lh_str_view_lit("a")), lh_null),
        "<a></a>");
    lh_test_check_string_eq(
        test,
        xml_writer_test_write(test, lh_web_xml_node_create_empty(lh_str_view_lit("a")), lh_null),
        "<a/>");
    lh_test_check_string_eq(
        test,
        xml_writer_test_write(
            test, lh_web_xml_node_create_pi(lh_str_view_lit("go"), lh_str_view_lit("")), lh_null),
        "<?go?>");
}

lh_void
web_xml_writer_refuses_what_would_break_the_markup(lh_test_t *test)
{
    lh_web_xml_node_t *p = lh_web_xml_node_create_element(lh_str_view_lit("p"));
    lh_web_xml_attr_t *bare = lh_web_xml_attr_create();

    lh_test_check(test, !writes(test, lh_web_xml_node_create_element(lh_str_view_lit("a b"))));
    lh_test_check(test, !writes(test, lh_web_xml_node_add_attr(
                                          lh_web_xml_node_create_element(lh_str_view_lit("p")),
                                          lh_str_view_lit("x=y"), lh_str_view_lit("1"))));
    lh_web_xml_attr_set_name(bare, lh_str_view_lit("hidden"));
    lh_web_xml_attr_set_bare(bare, lh_bool_true);
    lh_test_check(test, !writes(test, lh_web_xml_node_push_attr(p, bare)));
    lh_test_check(test, !writes(test, lh_web_xml_node_push_child(
                                          lh_web_xml_node_create_empty(lh_str_view_lit("br")),
                                          lh_web_xml_node_create_text(lh_str_view_lit("x")))));
    lh_test_check(test, !writes(test, lh_web_xml_node_create_comment(lh_str_view_lit("a--b"))));
    lh_test_check(test, !writes(test, lh_web_xml_node_create_comment(lh_str_view_lit("a-"))));
    lh_test_check(test, !writes(test, lh_web_xml_node_create_cdata(lh_str_view_lit("a]]>b"))));
    lh_test_check(test, !writes(test, lh_web_xml_node_create_pi(lh_str_view_lit("go"),
                                                                lh_str_view_lit("a?>"))));
    lh_test_check(
        test, !writes(test, lh_web_xml_node_create_pi(lh_str_view_lit("1"), lh_str_view_lit("a"))));
    lh_test_check(test, !writes(test, lh_web_xml_node_create()));
}

lh_void
web_xml_writer_write_checks_the_result(lh_test_t *test)
{
    lh_web_xml_node_t *bad = lh_web_xml_node_create_element(lh_str_view_lit("1"));
    lh_str_t out;

    lh_str_init(&out);
    lh_web_xml_writer_t writer;
    lh_web_xml_writer_init(&writer, &out);
    lh_test_check_death(test, lh_web_xml_writer_write(&writer, bad));
    lh_str_deinit(&out);
    lh_web_xml_node_destroy(bad);
}

/* Write @p node in the HTML dialect, report through @p ok, and free it. */
lh_test_string_t
write_html(lh_test_t *test, lh_web_xml_node_t *node, lh_bool_t *ok)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_xml_writer_t writer;
    lh_web_xml_writer_init(&writer, &out);
    lh_web_xml_writer_set_dialect(&writer, lh_web_xml_dialect_html);
    lh_test_check(test, lh_web_xml_writer_is_html(&writer));
    const lh_bool_t written = lh_web_xml_writer_try_write(&writer, node);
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
    lh_web_xml_node_destroy(node);
    return text;
}

lh_void
web_xml_writer_init_writes_xml(lh_test_t *test)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_web_xml_writer_t writer;
    lh_web_xml_writer_init(&writer, &out);
    lh_test_check_eq(test, lh_web_xml_writer_get_dialect(&writer), lh_web_xml_dialect_xml);
    lh_test_check(test, !lh_web_xml_writer_is_html(&writer));
    lh_str_deinit(&out);
}

lh_void
web_xml_writer_html_writes_the_doctype_in_lower_case(lh_test_t *test)
{
    lh_test_check_string_eq(
        test, write_html(test, lh_web_xml_node_create_doctype(lh_str_view_lit("html")), lh_null),
        "<!doctype html>");
}

lh_void
web_xml_writer_html_writes_void_elements_and_bare_attributes(lh_test_t *test)
{
    lh_web_xml_node_t *html = lh_web_xml_node_create_element(lh_str_view_lit("html"));
    lh_web_xml_node_t *meta = lh_web_xml_node_create_empty(lh_str_view_lit("meta"));
    lh_web_xml_attr_t *bare = lh_web_xml_attr_create();

    lh_web_xml_attr_set_name(bare, lh_str_view_lit("hidden"));
    lh_web_xml_attr_set_bare(bare, lh_bool_true);
    lh_web_xml_node_add_attr(html, lh_str_view_lit("lang"), lh_str_view_lit("ru"));
    lh_web_xml_node_push_attr(html, bare);
    lh_web_xml_node_add_attr(meta, lh_str_view_lit("charset"), lh_str_view_lit("utf-8"));
    lh_web_xml_node_push_child(html, meta);
    lh_web_xml_node_push_child(
        html, lh_web_xml_node_push_child(lh_web_xml_node_create_element(lh_str_view_lit("p")),
                                         lh_web_xml_node_create_text(lh_str_view_lit("hi"))));
    lh_test_check_string_eq(test, write_html(test, html, lh_null),
                            "<html lang=\"ru\" hidden><meta charset=\"utf-8\"><p>hi</p></html>");
}

lh_void
web_xml_writer_html_escapes_like_xml_and_keeps_raw_and_comments(lh_test_t *test)
{
    lh_web_xml_node_t *p = lh_web_xml_node_create_element(lh_str_view_lit("p"));

    lh_web_xml_node_add_attr(p, lh_str_view_lit("title"), lh_str_view_lit("\"a\"<b>&"));
    lh_web_xml_node_push_child(p, lh_web_xml_node_create_text(lh_str_view_lit("1<2 & 3>2")));
    lh_web_xml_node_push_child(p, lh_web_xml_node_create_raw(lh_str_view_lit("<i>x</i>")));
    lh_web_xml_node_push_child(p, lh_web_xml_node_create_comment(lh_str_view_lit(" c ")));
    lh_test_check_string_eq(
        test, write_html(test, p, lh_null),
        "<p title=\"&quot;a&quot;&lt;b>&amp;\">1&lt;2 &amp; 3&gt;2<i>x</i><!-- c --></p>");
}

lh_void
web_xml_writer_html_refuses_cdata_and_processing_instructions(lh_test_t *test)
{
    lh_bool_t ok = lh_bool_true;

    write_html(test, lh_web_xml_node_create_cdata(lh_str_view_lit("x")), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    write_html(test, lh_web_xml_node_create_pi(lh_str_view_lit("x"), lh_str_view_lit("y")), &ok);
    lh_test_check(test, !ok);
    ok = lh_bool_true;
    write_html(test,
               lh_web_xml_node_push_child(lh_web_xml_node_create_empty(lh_str_view_lit("br")),
                                          lh_web_xml_node_create_text(lh_str_view_lit("x"))),
               &ok);
    lh_test_check(test, !ok);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_writer, writes_a_document_as_its_children),
    lh_test_entry_of(web_xml_writer, writes_elements_attributes_and_children_without_spacing),
    lh_test_entry_of(web_xml_writer, escapes_text_and_values_but_not_raw_or_cdata),
    lh_test_entry_of(web_xml_writer,
                     an_empty_element_kind_differs_from_an_element_without_children),
    lh_test_entry_of(web_xml_writer, refuses_what_would_break_the_markup),
    lh_test_entry_of(web_xml_writer, write_checks_the_result),
    lh_test_entry_of(web_xml_writer, init_writes_xml),
    lh_test_entry_of(web_xml_writer, html_writes_the_doctype_in_lower_case),
    lh_test_entry_of(web_xml_writer, html_writes_void_elements_and_bare_attributes),
    lh_test_entry_of(web_xml_writer, html_escapes_like_xml_and_keeps_raw_and_comments),
    lh_test_entry_of(web_xml_writer, html_refuses_cdata_and_processing_instructions),
};

const lh_test_list_t lh_core_web_xml_writer_tests = lh_test_list_initializer(entries);
