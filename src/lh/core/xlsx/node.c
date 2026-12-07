/**
 * @file node.c
 * @brief Implementation of `lh/core/xlsx/node.h`.
 */

#include <lh/core/xlsx/node.h>
#include <lh/core/assert.h>
#include <lh/core/math/ops.h>

/* ── elements ────────────────────────────────────────────────────────────── */
lh_bool_t
lh_xlsx_node_is_element(const lh_web_xml_node_t *node, lh_str_view_t name)
{
    lh_str_view_t own;

    lh_str_as_view(lh_web_xml_node_get_name(node), lh_addr_of(own));
    return lh_cast_static(lh_bool_t,
                          (lh_web_xml_node_has_kind(node, lh_web_xml_kind_element) ||
                           lh_web_xml_node_has_kind(node, lh_web_xml_kind_empty)) &&
                              lh_str_view_equals(lh_addr_of(own), lh_addr_of(name), lh_bool_false));
}

lh_bool_t
lh_xlsx_node_is_character_data(const lh_web_xml_node_t *node)
{
    return lh_cast_static(lh_bool_t, lh_web_xml_node_has_kind(node, lh_web_xml_kind_text) ||
                                            lh_web_xml_node_has_kind(node, lh_web_xml_kind_cdata));
}

const lh_web_xml_node_t *
lh_xlsx_node_find_child(const lh_web_xml_node_t *node, lh_str_view_t name)
{
    for (const lh_web_xml_node_t *child = lh_web_xml_node_get_first_child(node); lh_null_ne(child);
         child = lh_web_xml_node_get_next_child(node, child))
    {
        if (lh_xlsx_node_is_element(child, name))
        {
            return child;
        }
    }
    return lh_null;
}

/* ── text and attributes ─────────────────────────────────────────────────── */
lh_str_view_t
lh_xlsx_node_get_content(const lh_web_xml_node_t *node)
{
    for (const lh_web_xml_node_t *child = lh_web_xml_node_get_first_child(node); lh_null_ne(child);
         child = lh_web_xml_node_get_next_child(node, child))
    {
        if (lh_xlsx_node_is_character_data(child))
        {
            lh_str_view_t text;

            lh_str_as_view(lh_web_xml_node_get_text(child), lh_addr_of(text));
            return text;
        }
    }
    return lh_str_view_empty();
}

lh_str_view_t
lh_xlsx_node_find_child_content(const lh_web_xml_node_t *node, lh_str_view_t name)
{
    const lh_web_xml_node_t *const child = lh_xlsx_node_find_child(node, name);

    return lh_null_ne(child) ? lh_xlsx_node_get_content(child) : lh_str_view_empty();
}

lh_void
lh_xlsx_node_append_content(lh_str_t *out, const lh_web_xml_node_t *node)
{
    lh_assert_runtime_ref(out);

    for (const lh_web_xml_node_t *child = lh_web_xml_node_get_first_child(node); lh_null_ne(child);
         child = lh_web_xml_node_get_next_child(node, child))
    {
        if (lh_xlsx_node_is_character_data(child))
        {
            lh_str_view_t text;

            lh_str_as_view(lh_web_xml_node_get_text(child), lh_addr_of(text));
            lh_str_append_view(out, text);
        }
    }
}

lh_str_view_t
lh_xlsx_node_get_attr(const lh_web_xml_node_t *node, lh_str_view_t name)
{
    const lh_web_xml_attr_t *const attr = lh_web_xml_node_find_attr(node, name);

    if (lh_null_eq(attr))
    {
        return lh_str_view_empty();
    }

    lh_str_view_t value;

    lh_str_as_view(lh_web_xml_attr_get_value(attr), lh_addr_of(value));
    return value;
}
