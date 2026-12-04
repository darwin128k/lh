/**
 * @file strings.c
 * @brief Implementation of `lh/core/xlsx/strings.h`.
 */

#include <lh/core/xlsx/strings.h>
#include <lh/core/assert.h>
#include <lh/core/math/ops.h>
#include <lh/core/xlsx/item.h>
#include <lh/core/xlsx/node.h>

/* ── accessors ───────────────────────────────────────────────────────────── */
lh_array_t *
lh_xlsx_strings_get_table_mut(lh_xlsx_strings_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->table);
}

const lh_array_t *
lh_xlsx_strings_get_table(const lh_xlsx_strings_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->table);
}

lh_memory_allocator_t *
lh_xlsx_strings_get_allocator_mut(const lh_xlsx_strings_t *self)
{
    return lh_array_get_allocator_mut(lh_xlsx_strings_get_table(self));
}

lh_usize_t
lh_xlsx_strings_get_size(const lh_xlsx_strings_t *self)
{
    return lh_array_get_size(lh_xlsx_strings_get_table(self));
}

/* ── lifetime ────────────────────────────────────────────────────────────── */
lh_void
lh_xlsx_strings_init(lh_xlsx_strings_t *self, lh_memory_allocator_t *allocator)
{
    lh_assert_runtime_ref(self);
    lh_array_init_by(lh_xlsx_strings_get_table_mut(self), sizeof(lh_str_t), allocator);
}

lh_void
lh_xlsx_strings_deinit(lh_xlsx_strings_t *self)
{
    lh_array_t *const table = lh_xlsx_strings_get_table_mut(self);

    for (lh_usize_t i = 0U; lh_math_lt(i, lh_array_get_size(table)); i = lh_math_add_one(i))
    {
        lh_str_deinit(lh_ptr_cast(lh_str_t, lh_array_get_ptr(table, i)));
    }
    lh_array_deinit(table);
}

/* ── strings ─────────────────────────────────────────────────────────────── */
lh_void
lh_xlsx_strings_append(lh_xlsx_strings_t *self, lh_str_view_t text)
{
    lh_str_t entry;

    /* lh_str_init would take the runtime allocator; the table's own allocator
       makes every block here. */
    lh_array_init_by(lh_addr_of(entry), sizeof(lh_char_t),
                     lh_xlsx_strings_get_allocator_mut(self));
    lh_str_append_view(lh_addr_of(entry), text);
    lh_array_push_back_of(lh_xlsx_strings_get_table_mut(self), lh_addr_of(entry), 1U);
}

lh_void
lh_xlsx_strings_append_item(lh_xlsx_strings_t *self, const lh_web_xml_node_t *item)
{
    lh_str_t text;
    lh_str_view_t view;

    lh_array_init_by(lh_addr_of(text), sizeof(lh_char_t),
                     lh_xlsx_strings_get_allocator_mut(self));
    lh_xlsx_item_append_text(lh_addr_of(text), item);
    lh_str_as_view(lh_addr_of(text), lh_addr_of(view));
    lh_xlsx_strings_append(self, view);
    lh_str_deinit(lh_addr_of(text));
}

const lh_str_t *
lh_xlsx_strings_try_get(const lh_xlsx_strings_t *self, lh_usize_t index)
{
    const lh_array_t *const table = lh_xlsx_strings_get_table(self);

    if (!lh_array_is_valid_index(table, index))
    {
        return lh_null;
    }
    return lh_ptr_ccast(lh_str_t, lh_array_get_ptr(table, index));
}

const lh_str_t *
lh_xlsx_strings_get(const lh_xlsx_strings_t *self, lh_usize_t index)
{
    const lh_str_t *const entry = lh_xlsx_strings_try_get(self, index);

    lh_runtime_check_ifn(lh_null_ne(entry), lh_runtime_error_code_out_of_range);
    return entry;
}

/* ── reading ─────────────────────────────────────────────────────────────── */
lh_bool_t
lh_xlsx_strings_try_read(lh_xlsx_strings_t *self, const lh_web_xml_node_t *document)
{
    lh_assert_runtime_ref(self);

    const lh_web_xml_node_t *const sst = lh_xlsx_node_find_child(document, lh_str_view_lit("sst"));

    if (lh_null_eq(sst))
    {
        return lh_bool_false;
    }
    for (const lh_web_xml_node_t *child = lh_web_xml_node_get_first_child(sst); lh_null_ne(child);
         child = lh_web_xml_node_get_next_child(sst, child))
    {
        if (lh_xlsx_node_is_element(child, lh_str_view_lit("si")))
        {
            lh_xlsx_strings_append_item(self, child);
        }
    }
    return lh_bool_true;
}

lh_void
lh_xlsx_strings_read(lh_xlsx_strings_t *self, const lh_web_xml_node_t *document)
{
    lh_runtime_check_ifn(lh_xlsx_strings_try_read(self, document),
                         lh_runtime_error_code_invalid_argument);
}

lh_bool_t
lh_xlsx_strings_try_read_text(lh_xlsx_strings_t *self, lh_str_view_t xml)
{
    lh_assert_runtime_ref(self);

    lh_web_xml_reader_t reader;

    lh_web_xml_reader_init(lh_addr_of(reader), xml);

    lh_web_xml_node_t document;

    lh_web_xml_node_init(lh_addr_of(document));

    const lh_bool_t read = lh_web_xml_reader_read(lh_addr_of(reader), lh_addr_of(document)) &&
                           lh_xlsx_strings_try_read(self, lh_addr_of(document));

    lh_web_xml_node_deinit(lh_addr_of(document));
    return read;
}

lh_void
lh_xlsx_strings_read_text(lh_xlsx_strings_t *self, lh_str_view_t xml)
{
    lh_runtime_check_ifn(lh_xlsx_strings_try_read_text(self, xml),
                         lh_runtime_error_code_invalid_argument);
}
