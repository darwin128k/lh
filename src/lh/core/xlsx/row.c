/**
 * @file row.c
 * @brief Implementation of `lh/core/xlsx/row.h`.
 */

#include <lh/core/xlsx/row.h>
#include <lh/core/assert.h>
#include <lh/core/math/ops.h>
#include <lh/core/str/parse/ullong.h>
#include <lh/core/util/numeric.h>
#include <lh/core/xlsx/node.h>

/* ── accessors ───────────────────────────────────────────────────────────── */
const lh_web_xml_node_t *
lh_xlsx_row_get_node(const lh_xlsx_row_t *self)
{
    lh_assert_runtime_ref(self);
    return self->node;
}

lh_void
lh_xlsx_row_set_node(lh_xlsx_row_t *self, const lh_web_xml_node_t *node)
{
    lh_assert_runtime_ref(self);
    self->node = node;
}

const lh_web_xml_node_t *
lh_xlsx_row_get_next(const lh_xlsx_row_t *self)
{
    lh_assert_runtime_ref(self);
    return self->next;
}

lh_void
lh_xlsx_row_set_next(lh_xlsx_row_t *self, const lh_web_xml_node_t *next)
{
    lh_assert_runtime_ref(self);
    self->next = next;
}

lh_usize_t
lh_xlsx_row_get_index(const lh_xlsx_row_t *self)
{
    lh_assert_runtime_ref(self);
    return self->index;
}

lh_void
lh_xlsx_row_set_index(lh_xlsx_row_t *self, lh_usize_t index)
{
    lh_assert_runtime_ref(self);
    self->index = index;
}

/* ── reading ─────────────────────────────────────────────────────────────── */
lh_void
lh_xlsx_row_init(lh_xlsx_row_t *self, const lh_web_xml_node_t *row)
{
    lh_assert_runtime_ref(self);
    lh_xlsx_row_set_node(self, row);
    lh_xlsx_row_set_next(self, lh_web_xml_node_get_first_child(row));

    const lh_str_view_t number = lh_xlsx_node_get_attr(row, lh_str_view_lit("r"));
    lh_ullong_t parsed = 0U;
    const lh_bool_t has_number = lh_cast_static(
        lh_bool_t, !lh_str_view_is_empty(lh_addr_of(number)) &&
                       lh_str_ptr_parse_ullong_digits(lh_str_view_get_data(lh_addr_of(number)),
                                                      lh_str_view_get_size(lh_addr_of(number)),
                                                      lh_numeric_limit_max(lh_usize_t),
                                                      lh_addr_of(parsed)));

    /* A row that writes no `r`, or one that is not a number, has no number. */
    lh_xlsx_row_set_index(self, has_number ? lh_cast_static(lh_usize_t, parsed) : 0U);
}

lh_bool_t
lh_xlsx_row_next_cell(lh_xlsx_row_t *self, lh_xlsx_cell_t *out)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(out);

    const lh_web_xml_node_t *const parent = lh_xlsx_row_get_node(self);
    const lh_web_xml_node_t *child = lh_xlsx_row_get_next(self);

    while (lh_null_ne(child))
    {
        const lh_web_xml_node_t *const after = lh_web_xml_node_get_next_child(parent, child);

        if (lh_xlsx_node_is_element(child, lh_str_view_lit("c")))
        {
            lh_xlsx_row_set_next(self, after);
            lh_xlsx_cell_read(out, child);
            return lh_bool_true;
        }
        child = after;
    }
    lh_xlsx_row_set_next(self, lh_null);
    return lh_bool_false;
}
