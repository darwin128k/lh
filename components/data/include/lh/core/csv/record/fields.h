/**
 * @file fields.h
 * @brief Member fields of ::lh_csv_record_t.
 */

#ifndef LH_CSV_RECORD_FIELDS_H
#define LH_CSV_RECORD_FIELDS_H

/**
 * @def lh_csv_record_fields(text_type)
 * @brief The text of one CSV record.
 *
 * `text` is the record as written in the CSV text it was read from, without
 * the CRLF, LF or CR that ended it.
 *
 * @param text_type Type of `text` (::lh_str_view_t).
 */
#define lh_csv_record_fields(text_type) text_type text

#endif /* LH_CSV_RECORD_FIELDS_H */
