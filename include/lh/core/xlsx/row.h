/**
 * @file row.h
 * @brief The cells of one row of a worksheet (`<row r="7">`, ::lh_xlsx_row_t).
 *
 * A row is a walk over the `<c>` elements of one `<row>` element, read from a
 * tree built by ::lh_web_xml_reader_read: ::lh_xlsx_row_next_cell hands back the
 * next cell and stops at the end of the row. Nothing is allocated and nothing is
 * copied — a cell's views point into the tree, which must outlive the row and
 * every cell read from it.
 *
 * A row carries the number its `r` attribute gives, 1 and up; a row without the
 * attribute has 0, which is how a caller tells "not written" from "the first
 * row". A workbook may leave rows out altogether, so a caller's own numbering
 * and the `r` attribute are two different things.
 *
 * A row must not be moved or copied while it is being walked: it keeps its place
 * in the walk. Reading it twice means initializing it again from the `<row>`
 * element (::lh_xlsx_row_init).
 *
 * Example usage:
 * @code{.c}
 * lh_xlsx_row_t row;
 * lh_xlsx_cell_t cell;
 *
 * lh_xlsx_row_init(&row, row_element);
 * while (lh_xlsx_row_next_cell(&row, &cell)) {
 *     // cell: the next <c> of the row
 * }
 * @endcode
 *
 * @see lh/core/xlsx/cell.h
 * @see lh/core/xlsx/sheet.h
 */

#ifndef LH_XLSX_ROW_H
#define LH_XLSX_ROW_H

#include <lh/core/xlsx/cell.h>
#include <lh/core/xlsx/row/fields.h>

/**
 * @struct lh_xlsx_row
 * @brief One `<row>` element and the place in the walk over its cells. Fields
 *        via ::lh_xlsx_row_fields.
 */
struct lh_xlsx_row
{
    /** Members: ::lh_xlsx_row_fields. */
    lh_xlsx_row_fields(const lh_web_xml_node_t *, lh_usize_t);
};
/** @copybrief lh_xlsx_row */
typedef struct lh_xlsx_row lh_xlsx_row_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/** The `<row>` element @p self walks. */
const lh_web_xml_node_t *
lh_xlsx_row_get_node(const lh_xlsx_row_t *self);

/** Make @p node the element @p self walks; it must outlive @p self. */
lh_void
lh_xlsx_row_set_node(lh_xlsx_row_t *self, const lh_web_xml_node_t *node);

/** The child ::lh_xlsx_row_next_cell looks at next; ::lh_null at the end. */
const lh_web_xml_node_t *
lh_xlsx_row_get_next(const lh_xlsx_row_t *self);

/** Make @p next the child ::lh_xlsx_row_next_cell looks at next. */
lh_void
lh_xlsx_row_set_next(lh_xlsx_row_t *self, const lh_web_xml_node_t *next);

/** The number the `r` attribute of @p self gives; 0 when it has none. */
lh_usize_t
lh_xlsx_row_get_index(const lh_xlsx_row_t *self);

/** Make @p index the number of @p self, touching nothing else. */
lh_void
lh_xlsx_row_set_index(lh_xlsx_row_t *self, lh_usize_t index);

/* ── reading ─────────────────────────────────────────────────────────────── */

/**
 * @brief Start walking the cells of @p row.
 *
 * Reads the number from the `r` attribute (0 without it, or when it is not a
 * decimal number) and stands the walk on the first child of @p row.
 *
 * @param self Row to initialize; must not be ::lh_null.
 * @param row  The `<row>` element; must not be ::lh_null. Borrowed: it must
 *             outlive @p self and every cell read from it.
 */
lh_void
lh_xlsx_row_init(lh_xlsx_row_t *self, const lh_web_xml_node_t *row);

/**
 * @brief Read the next `<c>` child of @p self into @p out.
 *
 * Children that are not `<c>` elements — text between the cells, comments — are
 * stepped over. @p out is initialized and filled on true and untouched on false.
 *
 * @param self Row being walked; must not be ::lh_null.
 * @param out  Cell to fill; must not be ::lh_null. Its views point into the
 *             tree @p self walks, which must outlive it.
 * @return ::lh_bool_true when @p out was filled, ::lh_bool_false when @p self
 *         has no cell left. Once false, @p self stays at the end.
 */
lh_bool_t
lh_xlsx_row_next_cell(lh_xlsx_row_t *self, lh_xlsx_cell_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XLSX_ROW_H */
