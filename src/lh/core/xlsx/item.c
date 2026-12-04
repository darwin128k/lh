/**
 * @file item.c
 * @brief Implementation of `lh/core/xlsx/item.h`.
 */

#include <lh/core/xlsx/item.h>
#include <lh/core/assert.h>
#include <lh/core/math/ops.h>
#include <lh/core/xlsx/node.h>

lh_void
lh_xlsx_item_append_text(lh_str_t *out, const lh_web_xml_node_t *item)
{
    lh_assert_runtime_ref(out);

    for (const lh_web_xml_node_t *child = lh_web_xml_node_get_first_child(item); lh_null_ne(child);
         child = lh_web_xml_node_get_next_child(item, child))
    {
        if (lh_xlsx_node_is_element(child, lh_str_view_lit("t")))
        {
            lh_str_append_view(out, lh_xlsx_node_get_content(child));
        }
        else if (lh_xlsx_node_is_element(child, lh_str_view_lit("r")))
        {
            for (const lh_web_xml_node_t *part = lh_web_xml_node_get_first_child(child);
                 lh_null_ne(part); part = lh_web_xml_node_get_next_child(child, part))
            {
                if (lh_xlsx_node_is_element(part, lh_str_view_lit("t")))
                {
                    lh_str_append_view(out, lh_xlsx_node_get_content(part));
                }
            }
        }
    }
}
