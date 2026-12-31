/**
 * @file fields.h
 * @brief Member fields of ::lh_xlsx_cell_t.
 */

#ifndef LH_XLSX_CELL_FIELDS_H
#define LH_XLSX_CELL_FIELDS_H

/**
 * @def lh_xlsx_cell_fields(ref_type, kind_type, value_type, node_type)
 * @brief What one `<c>` element holds, as views into the tree it was read from.
 *
 * `ref` is the text of the `r` attribute, empty when the cell has none (a cell
 * without a reference is placed by the order it is written in). `kind` is what
 * the `t` attribute says (::lh_xlsx_cell_kind_t). `value` is the text of the
 * `<v>` child, empty for an inline string and for a cell without a value.
 * `item` is the `<is>` element of an inline string, ::lh_null for every other
 * kind.
 *
 * @param ref_type   Type of `ref` (::lh_str_view_t).
 * @param kind_type  Type of `kind` (::lh_xlsx_cell_kind_t).
 * @param value_type Type of `value` (::lh_str_view_t).
 * @param node_type  Type of `item` (`const lh_web_xml_node_t *`).
 */
#define lh_xlsx_cell_fields(ref_type, kind_type, value_type, node_type)                            \
    ref_type ref;                                                                                  \
    kind_type kind;                                                                                \
    value_type value;                                                                              \
    node_type item

#endif /* LH_XLSX_CELL_FIELDS_H */
