/**
 * @file fields.h
 * @brief Member fields of ::lh_xlsx_row_t.
 */

#ifndef LH_XLSX_ROW_FIELDS_H
#define LH_XLSX_ROW_FIELDS_H

/**
 * @def lh_xlsx_row_fields(node_type, index_type)
 * @brief The `<row>` element, where the walk over its cells stands, and its
 *        number.
 *
 * `node` is the `<row>` element the row was read from. `next` is the child the
 * walk looks at next, ::lh_null once the row is over; it is the row's own
 * cursor, and a caller that copies a row copies the place in the walk with it.
 * `index` is the number the `r` attribute gives, 0 when the row has none.
 *
 * @param node_type  Type of `node` and `next` (`const lh_web_xml_node_t *`).
 * @param index_type Type of `index` (::lh_usize_t).
 */
#define lh_xlsx_row_fields(node_type, index_type)                                                  \
    node_type node;                                                                                \
    node_type next;                                                                                \
    index_type index

#endif /* LH_XLSX_ROW_FIELDS_H */
