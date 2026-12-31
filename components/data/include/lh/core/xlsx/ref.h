/**
 * @file ref.h
 * @brief A cell reference of a worksheet (`A1`, `AB12`) as a column index and
 *        a row number, and back (::lh_xlsx_ref_*).
 *
 * A worksheet names a cell by the letters of its column and the number of its
 * row: `A1` is the first cell, `AB12` the twelfth row of the twenty-eighth
 * column. The letters are bijective base 26 — `A` is 1 and `Z` is 26, so after
 * `Z` comes `AA` and not `BA` — and a workbook never writes more than three of
 * them (`XFD` is the last column of the format). The row number starts at 1.
 *
 * The functions here work on the text of a reference and know nothing of XML:
 * `r="AB12"` of a `<c>` element, a name in a formula, a range's start. They
 * hand back the column as a zero-based index (`A` is 0, `AA` is 26), which is
 * what a caller indexes an array of cells with, and the row as the number it is
 * written with.
 *
 * Everything that can fail comes in two forms: `try_` reports a reference that
 * is not one as ::lh_bool_false and leaves the decision to the caller, the form
 * without the prefix fails the runtime check
 * (::lh_runtime_error_code_invalid_argument).
 *
 * @see lh/core/xlsx/cell.h
 */

#ifndef LH_XLSX_REF_H
#define LH_XLSX_REF_H

#include <lh/core/str.h>

/**
 * @def LH_XLSX_REF_LETTERS_MAX
 * @brief How many letters a reference's column may have (3: `XFD` is the last
 *        column a workbook writes). A longer run of letters is not a reference.
 */
#define LH_XLSX_REF_LETTERS_MAX 3U

/**
 * @def LH_XLSX_REF_RADIX
 * @brief Base of the column letters (26: `A`-`Z`).
 */
#define LH_XLSX_REF_RADIX 26U

/**
 * @def LH_XLSX_REF_COLUMN_MAX
 * @brief The largest column index ::lh_xlsx_ref_try_append_column can write:
 *        18277, which is `ZZZ`.
 */
#define LH_XLSX_REF_COLUMN_MAX 18277U

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Parse @p ref into a zero-based column index and a row number.
 *
 * The whole of @p ref must be the reference: one to ::LH_XLSX_REF_LETTERS_MAX
 * capital letters, then one or more decimal digits. `A1`, `AB12` and `XFD1048576`
 * parse; `` (empty), `1A`, `a1`, `A0`, `A`, `AAAA1` and `A1B` do not. The digits
 * must fit ::lh_usize_t.
 *
 * @param ref    Text of the reference; borrowed, nothing is kept.
 * @param column Receives the zero-based column index (`A` is 0, `AA` is 26);
 *               must not be ::lh_null. Untouched on failure.
 * @param row    Receives the row number as written, 1 and up; must not be
 *               ::lh_null. Untouched on failure.
 * @return ::lh_bool_true when @p ref is a reference and both were written,
 *         ::lh_bool_false otherwise.
 */
lh_bool_t
lh_xlsx_ref_try_parse(lh_str_view_t ref, lh_usize_t *column, lh_usize_t *row);

/**
 * @brief True when @p ref is a cell reference (::lh_xlsx_ref_try_parse).
 *
 * @param ref Text of the reference; borrowed.
 * @return ::lh_bool_true for `A1`, `AB12`; ::lh_bool_false for anything else.
 */
lh_bool_t
lh_xlsx_ref_is_valid(lh_str_view_t ref);

/**
 * @brief The zero-based column index of @p ref, or ::lh_bool_false.
 *
 * @param ref Text of the reference; borrowed.
 * @param out Receives the column index (`A` is 0); must not be ::lh_null.
 *            Untouched when @p ref is not a reference.
 * @return ::lh_bool_true when @p ref is a reference, ::lh_bool_false otherwise.
 */
lh_bool_t
lh_xlsx_ref_try_get_column(lh_str_view_t ref, lh_usize_t *out);

/**
 * @brief The row number of @p ref, or ::lh_bool_false.
 *
 * @param ref Text of the reference; borrowed.
 * @param out Receives the row number as written, 1 and up; must not be
 *            ::lh_null. Untouched when @p ref is not a reference.
 * @return ::lh_bool_true when @p ref is a reference, ::lh_bool_false otherwise.
 */
lh_bool_t
lh_xlsx_ref_try_get_row(lh_str_view_t ref, lh_usize_t *out);

/**
 * @brief The zero-based column index of @p ref.
 *
 * ::lh_xlsx_ref_try_get_column followed by a runtime check: a @p ref that is
 * not a reference fails the program (::lh_runtime_error_code_invalid_argument)
 * instead of returning.
 *
 * @param ref Text of the reference; borrowed.
 * @return The column index (`A` is 0, `AA` is 26).
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p ref is not a cell reference.
 */
lh_usize_t
lh_xlsx_ref_get_column(lh_str_view_t ref);

/**
 * @brief The row number of @p ref.
 *
 * ::lh_xlsx_ref_try_get_row followed by a runtime check, like
 * ::lh_xlsx_ref_get_column.
 *
 * @param ref Text of the reference; borrowed.
 * @return The row number as written, 1 and up.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p ref is not a cell reference.
 */
lh_usize_t
lh_xlsx_ref_get_row(lh_str_view_t ref);

/**
 * @brief Append the letters of the zero-based column @p column to @p out.
 *
 * The inverse of ::lh_xlsx_ref_try_get_column for the column part: 0 appends
 * `A`, 26 appends `AA`, 18277 appends `ZZZ`. Appends, so a caller that wants a
 * whole reference appends the row number after it (::lh_str_append_uint).
 *
 * @param column Zero-based column index; at most ::LH_XLSX_REF_COLUMN_MAX.
 * @param out    String to append to; must not be ::lh_null and must be
 *               initialized. Untouched when @p column is too large.
 * @return ::lh_bool_true when the letters were appended, ::lh_bool_false when
 *         @p column is past ::LH_XLSX_REF_COLUMN_MAX.
 */
lh_bool_t
lh_xlsx_ref_try_append_column(lh_usize_t column, lh_str_t *out);

/**
 * @brief Append the letters of the zero-based column @p column to @p out.
 *
 * ::lh_xlsx_ref_try_append_column followed by a runtime check.
 *
 * @param column Zero-based column index; at most ::LH_XLSX_REF_COLUMN_MAX.
 * @param out    String to append to; must not be ::lh_null.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p column is past ::LH_XLSX_REF_COLUMN_MAX.
 */
lh_void
lh_xlsx_ref_append_column(lh_usize_t column, lh_str_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XLSX_REF_H */
