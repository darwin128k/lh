/**
 * @file fields.h
 * @brief Member fields of ::lh_xlsx_strings_t.
 */

#ifndef LH_XLSX_STRINGS_FIELDS_H
#define LH_XLSX_STRINGS_FIELDS_H

/**
 * @def lh_xlsx_strings_fields(array_type)
 * @brief The owned table of strings.
 *
 * `table` is an array whose elements are ::lh_str_t, in the order the `<si>`
 * elements are written in `xl/sharedStrings.xml`; a cell's shared index is an
 * index into it. It grows and frees through the allocator
 * ::lh_xlsx_strings_init was given, which must outlive the table.
 *
 * @param array_type Type of `table` (::lh_array_t).
 */
#define lh_xlsx_strings_fields(array_type) array_type table

#endif /* LH_XLSX_STRINGS_FIELDS_H */
