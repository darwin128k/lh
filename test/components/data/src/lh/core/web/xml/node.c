/**
 * @file node.c
 * @brief ::lh_web_xml_node_t: kinds, owned children and attributes, attribute lookup.
 */

#include <lh/core/web/xml/node.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
node_text_of(const lh_str_t *text)
{
    return lh_test_string_from_bytes(lh_str_get_data(text) ? lh_str_get_data(text) : "",
                                     lh_str_get_size(text));
}

lh_void
web_xml_node_init_has_no_kind_and_nothing_inside(lh_test_t *test)
{
    lh_web_xml_node_t node;

    lh_web_xml_node_init(&node);
    lh_test_check(test, lh_web_xml_node_has_kind(&node, lh_web_xml_kind_none));
    lh_test_check_eq(test, lh_web_xml_node_get_first_child(&node), lh_null);
    lh_test_check_eq(test, lh_web_xml_node_get_first_attr(&node), lh_null);
    lh_web_xml_node_deinit(&node);
}

lh_void
web_xml_node_composites_set_kind_name_and_text(lh_test_t *test)
{
    lh_web_xml_node_t *doctype = lh_web_xml_node_create_doctype(lh_str_view_lit("html"));
    lh_web_xml_node_t *element = lh_web_xml_node_create_element(lh_str_view_lit("p"));
    lh_web_xml_node_t *empty = lh_web_xml_node_create_empty(lh_str_view_lit("br"));
    lh_web_xml_node_t *text = lh_web_xml_node_create_text(lh_str_view_lit("a<b"));
    lh_web_xml_node_t *raw = lh_web_xml_node_create_raw(lh_str_view_lit("<b>"));

    lh_test_check(test, lh_web_xml_node_has_kind(doctype, lh_web_xml_kind_doctype));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_text(doctype)), "html");
    lh_test_check(test, lh_web_xml_node_has_kind(element, lh_web_xml_kind_element));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_name(element)), "p");
    lh_test_check(test, lh_web_xml_node_has_kind(empty, lh_web_xml_kind_empty));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_name(empty)), "br");
    lh_test_check(test, lh_web_xml_node_has_kind(text, lh_web_xml_kind_text));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_text(text)), "a<b");
    lh_test_check(test, lh_web_xml_node_has_kind(raw, lh_web_xml_kind_raw));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_text(raw)), "<b>");
    lh_web_xml_node_destroy(raw);
    lh_web_xml_node_destroy(text);
    lh_web_xml_node_destroy(empty);
    lh_web_xml_node_destroy(element);
    lh_web_xml_node_destroy(doctype);
}

lh_void
web_xml_node_pushes_chain_and_keep_order(lh_test_t *test)
{
    lh_web_xml_node_t *body = lh_web_xml_node_create_element(lh_str_view_lit("body"));
    lh_web_xml_node_t *first = lh_web_xml_node_create_text(lh_str_view_lit("1"));
    lh_web_xml_node_t *second = lh_web_xml_node_create_empty(lh_str_view_lit("br"));

    lh_test_check_eq(
        test, lh_web_xml_node_push_child(lh_web_xml_node_push_child(body, first), second), body);
    lh_test_check_eq(
        test, lh_web_xml_node_add_attr(body, lh_str_view_lit("id"), lh_str_view_lit("b")), body);
    lh_test_check_eq(test, lh_web_xml_node_get_first_child(body), first);
    lh_test_check_eq(test, lh_web_xml_node_get_next_child(body, first), second);
    lh_test_check_eq(test, lh_web_xml_node_get_next_child(body, second), lh_null);
    const lh_web_xml_attr_t *attr = lh_web_xml_node_get_first_attr(body);
    lh_test_require_ne(test, attr, lh_null);
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_attr_get_name(attr)), "id");
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_attr_get_value(attr)), "b");
    lh_test_check_eq(test, lh_web_xml_node_get_next_attr(body, attr), lh_null);
    /* Destroying the parent frees the children and the attributes. */
    lh_web_xml_node_destroy(body);
}

lh_void
web_xml_node_clear_drops_children_and_kind(lh_test_t *test)
{
    lh_web_xml_node_t node;

    lh_web_xml_node_init(&node);
    lh_web_xml_node_set_element(&node, lh_str_view_lit("div"));
    lh_web_xml_node_push_child(&node, lh_web_xml_node_create_text(lh_str_view_lit("x")));
    lh_web_xml_node_add_attr(&node, lh_str_view_lit("id"), lh_str_view_lit("y"));
    lh_web_xml_node_clear(&node);
    lh_test_check(test, lh_web_xml_node_has_kind(&node, lh_web_xml_kind_none));
    lh_test_check_eq(test, lh_web_xml_node_get_first_child(&node), lh_null);
    lh_test_check_eq(test, lh_web_xml_node_get_first_attr(&node), lh_null);
    lh_test_check(test, lh_str_is_empty(lh_web_xml_node_get_name(&node)));
    lh_web_xml_node_deinit(&node);
}

lh_void
web_xml_node_the_other_kinds_keep_their_text(lh_test_t *test)
{
    lh_web_xml_node_t *document = lh_web_xml_node_create_document();
    lh_web_xml_node_t *comment = lh_web_xml_node_create_comment(lh_str_view_lit(" c "));
    lh_web_xml_node_t *cdata = lh_web_xml_node_create_cdata(lh_str_view_lit("<x>"));
    lh_web_xml_node_t *pi =
        lh_web_xml_node_create_pi(lh_str_view_lit("xml"), lh_str_view_lit("version=\"1.0\""));

    lh_test_check(test, lh_web_xml_node_has_kind(document, lh_web_xml_kind_document));
    lh_test_check(test, lh_web_xml_node_has_kind(comment, lh_web_xml_kind_comment));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_text(comment)), " c ");
    lh_test_check(test, lh_web_xml_node_has_kind(cdata, lh_web_xml_kind_cdata));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_text(cdata)), "<x>");
    lh_test_check(test, lh_web_xml_node_has_kind(pi, lh_web_xml_kind_pi));
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_name(pi)), "xml");
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_node_get_text(pi)), "version=\"1.0\"");
    lh_web_xml_node_push_child(document, pi);
    lh_web_xml_node_push_child(document, comment);
    lh_web_xml_node_push_child(document, cdata);
    lh_test_check_eq(test, lh_web_xml_node_get_first_child(document), pi);
    lh_web_xml_node_destroy(document);
}

lh_void
web_xml_node_find_attr_matches_the_whole_name(lh_test_t *test)
{
    lh_web_xml_node_t *node = lh_web_xml_node_create_element(lh_str_view_lit("a"));

    lh_web_xml_node_add_attr(node, lh_str_view_lit("id"), lh_str_view_lit("1"));
    lh_web_xml_node_add_attr(node, lh_str_view_lit("idx"), lh_str_view_lit("2"));
    const lh_web_xml_attr_t *found = lh_web_xml_node_find_attr(node, lh_str_view_lit("idx"));
    lh_test_require_ne(test, found, lh_null);
    lh_test_check_string_eq(test, node_text_of(lh_web_xml_attr_get_value(found)), "2");
    lh_test_check_eq(test, lh_web_xml_node_find_attr(node, lh_str_view_lit("i")), lh_null);
    lh_test_check_eq(test, lh_web_xml_node_find_attr(node, lh_str_view_lit("ID")), lh_null);
    lh_web_xml_node_destroy(node);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_xml_node, init_has_no_kind_and_nothing_inside),
    lh_test_entry_of(web_xml_node, composites_set_kind_name_and_text),
    lh_test_entry_of(web_xml_node, pushes_chain_and_keep_order),
    lh_test_entry_of(web_xml_node, clear_drops_children_and_kind),
    lh_test_entry_of(web_xml_node, the_other_kinds_keep_their_text),
    lh_test_entry_of(web_xml_node, find_attr_matches_the_whole_name),
};

const lh_test_list_t lh_core_web_xml_node_tests = lh_test_list_initializer(entries);
