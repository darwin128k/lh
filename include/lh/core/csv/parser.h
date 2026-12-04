/**
 * @file parser.h
 * @brief Read a CSV text one record at a time (::lh_csv_parser_t).
 *
 * A pull parser over ::lh_csv_reader_t: each ::lh_csv_parser_next hands back
 * the next record as an ::lh_csv_record_t whose text points into the CSV text.
 * Nothing is allocated, nothing is stored, and what a field means — a number, a
 * country name, a missing value — is the caller's business. Reading the fields
 * of a record is ::lh_csv_record_t's.
 *
 * A record ends at CRLF, LF or CR, and the last record of a text may have no
 * line break at all. A line that holds nothing — a blank line, the empty last
 * line of a text that ends with a line break — is not a record: it is stepped
 * over, and so is a record written as one empty unquoted field. A record that
 * is one empty quoted field (`""`) is a record.
 *
 * A malformed text stops the parser: ::lh_csv_parser_next returns
 * ::lh_bool_false from then on, and ::lh_csv_parser_get_reader says what was
 * wrong and where. A lenient reader that wants to go past a bad field clears
 * the error there (::lh_csv_reader_set_error with ::lh_csv_error_none) and
 * calls ::lh_csv_parser_next again.
 *
 * Example usage:
 * @code{.c}
 * lh_csv_parser_t parser;
 * lh_csv_record_t record;
 *
 * lh_csv_parser_init(&parser, text);
 * while (lh_csv_parser_next(&parser, &record)) {
 *     // lh_csv_parser_get_number(&parser) is this record's number
 * }
 * if (lh_csv_parser_has_error(&parser)) {
 *     // lh_csv_reader_get_error(lh_csv_parser_get_reader(&parser))
 * }
 * @endcode
 */

#ifndef LH_CSV_PARSER_H
#define LH_CSV_PARSER_H

#include <lh/core/csv/parser/fields.h>
#include <lh/core/csv/reader.h>
#include <lh/core/csv/record.h>

/**
 * @struct lh_csv_parser
 * @brief A CSV reader plus the record count. Fields via
 *        ::lh_csv_parser_fields.
 */
struct lh_csv_parser
{
    /** Members: ::lh_csv_parser_fields. */
    lh_csv_parser_fields(lh_csv_reader_t, lh_usize_t);
};
/** @copybrief lh_csv_parser */
typedef struct lh_csv_parser lh_csv_parser_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief The reader under @p self.
 *
 * @param self Parser to read.
 * @return The reader; borrowed from @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
const lh_csv_reader_t *
lh_csv_parser_get_reader(const lh_csv_parser_t *self);

/**
 * @brief The reader under @p self, to change.
 *
 * What a lenient reader moves to go past a bad field.
 *
 * @param self Parser to update.
 * @return The reader; borrowed from @p self.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_csv_reader_t *
lh_csv_parser_get_reader_mut(lh_csv_parser_t *self);

/**
 * @brief The 1-based number of the last record read; `0` before the first.
 *
 * @param self Parser to read.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_usize_t
lh_csv_parser_get_number(const lh_csv_parser_t *self);

/**
 * @brief Make @p number the number of the last record read.
 *
 * @param self   Parser to update.
 * @param number New number.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_parser_set_number(lh_csv_parser_t *self, lh_usize_t number);

/**
 * @brief True when a syntax error stopped the parsing.
 *
 * @param self Parser to inspect.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_bool_t
lh_csv_parser_has_error(const lh_csv_parser_t *self);

/* ── init ────────────────────────────────────────────────────────────────── */

/**
 * @brief Start reading @p text from its first record, with no error.
 *
 * The parser owns nothing; @p text must outlive it and every record it
 * returns.
 *
 * @param self Parser to initialize.
 * @param text CSV text to read; borrowed.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self is ::lh_null.
 */
lh_void
lh_csv_parser_init(lh_csv_parser_t *self, lh_str_view_t text);

/* ── records ─────────────────────────────────────────────────────────────── */

/**
 * @brief Read the next record of @p self into @p out.
 *
 * The record is handed over without its line break, and the line break is
 * stepped over. Blank lines are stepped over too, so a text that ends with one
 * does not yield a record for it.
 *
 * @param self Parser to read from.
 * @param out  Receives the record; a view into the text of @p self.
 *
 * @return ::lh_bool_true if @p out was filled; ::lh_bool_false at the end of
 *         the text or on a syntax error (then and on every later call; see
 *         ::lh_csv_parser_has_error). @p out is untouched on false.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p self or @p out is ::lh_null.
 */
lh_bool_t
lh_csv_parser_next(lh_csv_parser_t *self, lh_csv_record_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_CSV_PARSER_H */
