/**
 * @file fields.h
 * @brief Member fields of ::lh_csv_reader_t.
 */

#ifndef LH_CSV_READER_FIELDS_H
#define LH_CSV_READER_FIELDS_H

/**
 * @def lh_csv_reader_fields(cursor_type, error_type, flag_type)
 * @brief Where reading stands in a CSV text, what stopped it, and whether a
 *        field is still owed.
 *
 * `cursor` is the text and the offset of the next character to read; `error`
 * is the syntax error that stopped the reading, or ::lh_csv_error_none;
 * `pending` says that a comma ended the last field, so one more field — an
 * empty one, if the text is over — is still to be read.
 *
 * @param cursor_type Type of `cursor` (::lh_str_cursor_t).
 * @param error_type  Type of `error` (::lh_csv_error_t).
 * @param flag_type   Type of `pending` (::lh_bool_t).
 */
#define lh_csv_reader_fields(cursor_type, error_type, flag_type)                                   \
    cursor_type cursor;                                                                            \
    error_type error;                                                                              \
    flag_type pending

#endif /* LH_CSV_READER_FIELDS_H */
