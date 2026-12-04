/**
 * @file fields.h
 * @brief Member fields of ::lh_csv_parser_t.
 */

#ifndef LH_CSV_PARSER_FIELDS_H
#define LH_CSV_PARSER_FIELDS_H

/**
 * @def lh_csv_parser_fields(reader_type, size_type)
 * @brief Where reading stands in a CSV text, and how many records it gave.
 *
 * `reader` walks the fields and holds the error that stopped the reading;
 * `number` is the 1-based number of the last record read.
 *
 * @param reader_type Type of `reader` (::lh_csv_reader_t).
 * @param size_type   Type of `number` (::lh_usize_t).
 */
#define lh_csv_parser_fields(reader_type, size_type)                                               \
    reader_type reader;                                                                            \
    size_type number

#endif /* LH_CSV_PARSER_FIELDS_H */
