/**
 * @file kind.h
 * @brief What the `t` attribute of a cell says its value is
 *        (::lh_xlsx_cell_kind_t).
 *
 * A `<c>` element of a worksheet names the kind of its value in the `t`
 * attribute, and what the element holds follows from it: `<v>` is a number for
 * `n` (and for a cell without `t` at all), an index into the shared strings
 * table for `s`, the text itself for `str`, `0` or `1` for `b`, and for
 * `inlineStr` there is no `<v>` — the text is in the cell's `<is>` element.
 *
 * A workbook also writes kinds this part of LH does not read — `e` for an
 * error value, `d` for a date written as text — and one it may add later.
 * They all read as ::lh_xlsx_cell_kind_unknown, so a caller sees that the cell
 * is not one of the kinds it knows instead of mistaking it for a number.
 *
 * @see lh/core/xlsx/cell.h
 */

#ifndef LH_XLSX_CELL_KIND_H
#define LH_XLSX_CELL_KIND_H

#include <lh/core/numeric/fixed/types.h>

/**
 * @typedef lh_xlsx_cell_kind_t
 * @brief Kind of a cell's value. Alias for ::lh_u8_t; values are the
 *        `lh_xlsx_cell_kind_*` constants below.
 */
typedef lh_u8_t lh_xlsx_cell_kind_t;

/**
 * @def lh_xlsx_cell_kind_number
 * @brief A number: `t="n"`, or no `t` at all. The text of `<v>` is the number
 *        as the workbook wrote it; this brick does not parse it.
 */
#define lh_xlsx_cell_kind_number 0U

/**
 * @def lh_xlsx_cell_kind_shared
 * @brief A shared string: `t="s"`. The text of `<v>` is a decimal index into
 *        the workbook's shared strings table.
 */
#define lh_xlsx_cell_kind_shared 1U

/**
 * @def lh_xlsx_cell_kind_inline
 * @brief An inline string: `t="inlineStr"`. There is no `<v>`; the text is in
 *        the cell's `<is>` element, plain or split into runs.
 */
#define lh_xlsx_cell_kind_inline 2U

/**
 * @def lh_xlsx_cell_kind_string
 * @brief A string that is not in the shared table: `t="str"`, what a formula
 *        evaluates to. The text of `<v>` is the string.
 */
#define lh_xlsx_cell_kind_string 3U

/**
 * @def lh_xlsx_cell_kind_bool
 * @brief A boolean: `t="b"`. The text of `<v>` is `0` or `1`.
 */
#define lh_xlsx_cell_kind_bool 4U

/**
 * @def lh_xlsx_cell_kind_unknown
 * @brief A `t` this part of LH does not read (`e`, `d`, anything new). The
 *        text of `<v>` is kept as it is written.
 */
#define lh_xlsx_cell_kind_unknown 5U

#endif /* LH_XLSX_CELL_KIND_H */
