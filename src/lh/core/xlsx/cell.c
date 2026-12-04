/**
 * @file cell.c
 * @brief Implementation of `lh/core/xlsx/cell.h`.
 */

#include <lh/core/xlsx/cell.h>
#include <lh/core/assert.h>
#include <lh/core/math/ops.h>
#include <lh/core/str/parse/ullong.h>
#include <lh/core/util/numeric.h>
#include <lh/core/xlsx/item.h>
#include <lh/core/xlsx/node.h>

/** The `t` values this part reads, in the order of the `lh_xlsx_cell_kind_*`
    constants: `n` a number, `s` a shared string, `inlineStr` an inline one,
    `str` a formula's string, `b` a boolean. */
static const lh_str_view_t m_xlsx_cell_types[] = {
    lh_str_view_initializer_lit("n"),
    lh_str_view_initializer_lit("s"),
    lh_str_view_initializer_lit("inlineStr"),
    lh_str_view_initializer_lit("str"),
    lh_str_view_initializer_lit("b"),
};

/* ── accessors ───────────────────────────────────────────────────────────── */
lh_str_view_t
lh_xlsx_cell_get_ref(const lh_xlsx_cell_t *self)
{
    lh_assert_runtime_ref(self);
    return self->ref;
}

lh_void
lh_xlsx_cell_set_ref(lh_xlsx_cell_t *self, lh_str_view_t ref)
{
    lh_assert_runtime_ref(self);
    self->ref = ref;
}

lh_xlsx_cell_kind_t
lh_xlsx_cell_get_kind(const lh_xlsx_cell_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_void
lh_xlsx_cell_set_kind(lh_xlsx_cell_t *self, lh_xlsx_cell_kind_t kind)
{
    lh_assert_runtime_ref(self);
    self->kind = kind;
}

lh_str_view_t
lh_xlsx_cell_get_value(const lh_xlsx_cell_t *self)
{
    lh_assert_runtime_ref(self);
    return self->value;
}

lh_void
lh_xlsx_cell_set_value(lh_xlsx_cell_t *self, lh_str_view_t value)
{
    lh_assert_runtime_ref(self);
    self->value = value;
}

const lh_web_xml_node_t *
lh_xlsx_cell_get_item(const lh_xlsx_cell_t *self)
{
    lh_assert_runtime_ref(self);
    return self->item;
}

lh_void
lh_xlsx_cell_set_item(lh_xlsx_cell_t *self, const lh_web_xml_node_t *item)
{
    lh_assert_runtime_ref(self);
    self->item = item;
}

/* ── state ───────────────────────────────────────────────────────────────── */
lh_void
lh_xlsx_cell_init(lh_xlsx_cell_t *self)
{
    lh_assert_runtime_ref(self);
    lh_xlsx_cell_set_ref(self, lh_str_view_empty());
    lh_xlsx_cell_set_kind(self, lh_xlsx_cell_kind_number);
    lh_xlsx_cell_set_value(self, lh_str_view_empty());
    lh_xlsx_cell_set_item(self, lh_null);
}

lh_bool_t
lh_xlsx_cell_has_ref(const lh_xlsx_cell_t *self)
{
    const lh_str_view_t ref = lh_xlsx_cell_get_ref(self);

    return lh_cast_static(lh_bool_t, !lh_str_view_is_empty(lh_addr_of(ref)));
}

lh_bool_t
lh_xlsx_cell_has_value(const lh_xlsx_cell_t *self)
{
    const lh_str_view_t value = lh_xlsx_cell_get_value(self);

    return lh_cast_static(lh_bool_t, !lh_str_view_is_empty(lh_addr_of(value)) ||
                                            lh_null_ne(lh_xlsx_cell_get_item(self)));
}

lh_bool_t
lh_xlsx_cell_has_kind(const lh_xlsx_cell_t *self, lh_xlsx_cell_kind_t kind)
{
    return lh_cast_static(lh_bool_t, lh_math_eq(lh_xlsx_cell_get_kind(self), kind));
}

lh_xlsx_cell_kind_t
lh_xlsx_cell_kind_from_type(lh_str_view_t type)
{
    if (lh_str_view_is_empty(lh_addr_of(type)))
    {
        return lh_xlsx_cell_kind_number;
    }

    const lh_usize_t index = lh_str_view_find_in(lh_addr_of(type), m_xlsx_cell_types,
                                                 lh_array_ptr_get_size(m_xlsx_cell_types),
                                                 lh_bool_false);

    return lh_math_eq(index, LH_STR_VIEW_INVALID)
               ? lh_xlsx_cell_kind_unknown
               : lh_cast_static(lh_xlsx_cell_kind_t, index);
}

/* ── reading ─────────────────────────────────────────────────────────────── */
lh_bool_t
lh_xlsx_cell_try_read(lh_xlsx_cell_t *self, const lh_web_xml_node_t *node)
{
    lh_xlsx_cell_init(self);
    if (!lh_xlsx_node_is_element(node, lh_str_view_lit("c")))
    {
        return lh_bool_false;
    }
    lh_xlsx_cell_set_ref(self, lh_xlsx_node_get_attr(node, lh_str_view_lit("r")));
    lh_xlsx_cell_set_kind(self,
                          lh_xlsx_cell_kind_from_type(lh_xlsx_node_get_attr(node,
                                                                            lh_str_view_lit("t"))));
    lh_xlsx_cell_set_value(self, lh_xlsx_node_find_child_content(node, lh_str_view_lit("v")));
    lh_xlsx_cell_set_item(self, lh_xlsx_node_find_child(node, lh_str_view_lit("is")));
    return lh_bool_true;
}

lh_void
lh_xlsx_cell_read(lh_xlsx_cell_t *self, const lh_web_xml_node_t *node)
{
    lh_runtime_check_ifn(lh_xlsx_cell_try_read(self, node), lh_runtime_error_code_invalid_argument);
}

/* ── values ──────────────────────────────────────────────────────────────── */
lh_bool_t
lh_xlsx_cell_try_append_value(const lh_xlsx_cell_t *self, lh_str_t *out)
{
    const lh_web_xml_node_t *const item = lh_xlsx_cell_get_item(self);

    if (lh_null_ne(item))
    {
        lh_xlsx_item_append_text(out, item);
        return lh_bool_true;
    }

    const lh_str_view_t value = lh_xlsx_cell_get_value(self);

    if (lh_str_view_is_empty(lh_addr_of(value)))
    {
        return lh_bool_false;
    }
    lh_str_append_view(out, value);
    return lh_bool_true;
}

lh_void
lh_xlsx_cell_append_value(const lh_xlsx_cell_t *self, lh_str_t *out)
{
    lh_runtime_check_ifn(lh_xlsx_cell_try_append_value(self, out),
                         lh_runtime_error_code_out_of_range);
}

lh_bool_t
lh_xlsx_cell_try_append_resolved(const lh_xlsx_cell_t *self, const lh_xlsx_strings_t *strings,
                                 lh_str_t *out)
{
    lh_assert_runtime_ref(strings);
    if (!lh_xlsx_cell_has_kind(self, lh_xlsx_cell_kind_shared))
    {
        return lh_xlsx_cell_try_append_value(self, out);
    }

    const lh_str_view_t value = lh_xlsx_cell_get_value(self);

    if (lh_str_view_is_empty(lh_addr_of(value)))
    {
        return lh_bool_false;
    }

    lh_ullong_t parsed = 0U;

    if (!lh_str_ptr_parse_ullong_digits(lh_str_view_get_data(lh_addr_of(value)),
                                        lh_str_view_get_size(lh_addr_of(value)),
                                        lh_numeric_limit_max(lh_usize_t), lh_addr_of(parsed)))
    {
        return lh_bool_false;
    }

    const lh_str_t *const entry =
        lh_xlsx_strings_try_get(strings, lh_cast_static(lh_usize_t, parsed));

    if (lh_null_eq(entry))
    {
        return lh_bool_false;
    }

    lh_str_view_t text;

    lh_str_as_view(entry, lh_addr_of(text));
    lh_str_append_view(out, text);
    return lh_bool_true;
}

lh_void
lh_xlsx_cell_append_resolved(const lh_xlsx_cell_t *self, const lh_xlsx_strings_t *strings,
                             lh_str_t *out)
{
    lh_runtime_check_ifn(lh_xlsx_cell_try_append_resolved(self, strings, out),
                         lh_runtime_error_code_out_of_range);
}
