/**
 * @file error.h
 * @brief Why a CSV text could not be read (::lh_csv_error_t).
 *
 * Reading CSV stops when the text breaks the grammar of RFC 4180, and the
 * reader that stopped keeps the reason: ::lh_csv_reader_get_error says what was
 * wrong, so a caller can tell a malformed text from a well-formed one that
 * simply ended. The values are plain numbers and stay stable across builds;
 * ::lh_csv_error_get_message turns one into a line for a log.
 *
 * An error is a value, not an object: nothing is owned and nothing is freed.
 */

#ifndef LH_CSV_ERROR_H
#define LH_CSV_ERROR_H

#include <lh/core/compiler/extern/c.h>
#include <lh/core/str/ptr.h>

/**
 * @typedef lh_csv_error_t
 * @brief Syntax error found while reading CSV. Alias for ::lh_u8_t; values are
 *        the `lh_csv_error_*` constants below.
 */
typedef lh_u8_t lh_csv_error_t;

/**
 * @def lh_csv_error_none
 * @brief No error.
 */
#define lh_csv_error_none 0U

/**
 * @def lh_csv_error_expected_quote
 * @brief The text at the reading position does not open a quoted field: there
 *        is no `"` where one was required.
 */
#define lh_csv_error_expected_quote 1U

/**
 * @def lh_csv_error_unterminated_quote
 * @brief A quoted field is never closed: the text ends before its closing `"`.
 */
#define lh_csv_error_unterminated_quote 2U

/**
 * @def lh_csv_error_text_after_quote
 * @brief Characters stand between the closing quote of a field and what may
 *        follow a field — a comma, a record end or the end of the text.
 */
#define lh_csv_error_text_after_quote 3U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief A short English description of @p error, for a log line.
 *
 * @param error Error to describe.
 *
 * @return A NUL-terminated static string; `"unknown error"` for a value that
 *         is not one of the constants above. The caller does not own it.
 */
const lh_str_ptr
lh_csv_error_get_message(lh_csv_error_t error);

LH_COMPILER_EXTERN_C_END

#endif /* LH_CSV_ERROR_H */
