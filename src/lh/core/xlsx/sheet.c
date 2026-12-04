/**
 * @file sheet.c
 * @brief Implementation of `lh/core/xlsx/sheet.h`.
 */

#include <lh/core/xlsx/sheet.h>
#include <lh/core/assert.h>
#include <lh/core/math/ops.h>
#include <lh/core/xlsx/node.h>

/* ── accessors ───────────────────────────────────────────────────────────── */
const lh_web_xml_node_t *
lh_xlsx_sheet_get_node(const lh_xlsx_sheet_t *self)
{
    lh_assert_runtime_ref(self);
    return self->node;
}

lh_void
lh_xlsx_sheet_set_node(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *node)
{
    lh_assert_runtime_ref(self);
    self->node = node;
}

const lh_web_xml_node_t *
lh_xlsx_sheet_get_next(const lh_xlsx_sheet_t *self)
{
    lh_assert_runtime_ref(self);
    return self->next;
}

lh_void
lh_xlsx_sheet_set_next(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *next)
{
    lh_assert_runtime_ref(self);
    self->next = next;
}

/* ── reading ─────────────────────────────────────────────────────────────── */
lh_void
lh_xlsx_sheet_init(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *sheet_data)
{
    lh_assert_runtime_ref(self);
    lh_xlsx_sheet_set_node(self, sheet_data);
    lh_xlsx_sheet_set_next(self, lh_web_xml_node_get_first_child(sheet_data));
}

lh_bool_t
lh_xlsx_sheet_try_init_by_worksheet(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *worksheet)
{
    lh_assert_runtime_ref(self);

    const lh_web_xml_node_t *const sheet_data =
        lh_xlsx_node_find_child(worksheet, lh_str_view_lit("sheetData"));

    if (lh_null_eq(sheet_data))
    {
        return lh_bool_false;
    }
    lh_xlsx_sheet_init(self, sheet_data);
    return lh_bool_true;
}

lh_void
lh_xlsx_sheet_init_by_worksheet(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *worksheet)
{
    lh_runtime_check_ifn(lh_xlsx_sheet_try_init_by_worksheet(self, worksheet),
                         lh_runtime_error_code_invalid_argument);
}

lh_bool_t
lh_xlsx_sheet_next_row(lh_xlsx_sheet_t *self, lh_xlsx_row_t *out)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(out);

    const lh_web_xml_node_t *const parent = lh_xlsx_sheet_get_node(self);
    const lh_web_xml_node_t *child = lh_xlsx_sheet_get_next(self);

    while (lh_null_ne(child))
    {
        const lh_web_xml_node_t *const after = lh_web_xml_node_get_next_child(parent, child);

        if (lh_xlsx_node_is_element(child, lh_str_view_lit("row")))
        {
            lh_xlsx_sheet_set_next(self, after);
            lh_xlsx_row_init(out, child);
            return lh_bool_true;
        }
        child = after;
    }
    lh_xlsx_sheet_set_next(self, lh_null);
    return lh_bool_false;
}
