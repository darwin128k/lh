/**
 * @file fields.h
 * @brief Member fields of ::lh_xlsx_sheet_t.
 */

#ifndef LH_XLSX_SHEET_FIELDS_H
#define LH_XLSX_SHEET_FIELDS_H

/**
 * @def lh_xlsx_sheet_fields(node_type)
 * @brief The `<sheetData>` element and where the walk over its rows stands.
 *
 * `node` is the `<sheetData>` element the sheet was read from. `next` is the
 * child the walk looks at next, ::lh_null once the sheet is over; it is the
 * sheet's own cursor, and a caller that copies a sheet copies the place in the
 * walk with it.
 *
 * @param node_type Type of `node` and `next` (`const lh_web_xml_node_t *`).
 */
#define lh_xlsx_sheet_fields(node_type)                                                            \
    node_type node;                                                                                \
    node_type next

#endif /* LH_XLSX_SHEET_FIELDS_H */
