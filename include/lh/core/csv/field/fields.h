/**
 * @file fields.h
 * @brief Member fields of ::lh_csv_field_t.
 */

#ifndef LH_CSV_FIELD_FIELDS_H
#define LH_CSV_FIELD_FIELDS_H

/**
 * @def lh_csv_field_fields(text_type, flag_type)
 * @brief The text of one CSV field as written, and whether it was quoted.
 *
 * `text` is the field's characters inside the CSV text it was read from: for a
 * field that was not quoted, the field itself; for a quoted field, what stands
 * between the quotes, with a doubled quote (`""`) still doubled. `quoted` says
 * which of the two it is.
 *
 * @param text_type Type of `text` (::lh_str_view_t).
 * @param flag_type Type of `quoted` (::lh_bool_t).
 */
#define lh_csv_field_fields(text_type, flag_type)                                                  \
    text_type text;                                                                                \
    flag_type quoted

#endif /* LH_CSV_FIELD_FIELDS_H */
