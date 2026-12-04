/**
 * @file sheet.h
 * @brief The rows of one worksheet (`<sheetData>`, ::lh_xlsx_sheet_t).
 *
 * A sheet is a walk over the `<row>` elements of the `<sheetData>` element of
 * `xl/worksheets/sheetN.xml`, read from a tree built by
 * ::lh_web_xml_reader_read: ::lh_xlsx_sheet_next_row hands back the next row
 * and stops at the end of the sheet. Nothing is allocated and nothing is
 * copied — a row and its cells point into the tree, which must outlive them.
 *
 * The tree is the caller's: ::lh_xlsx_sheet_try_init_by_worksheet finds the
 * `<sheetData>` element inside a parsed worksheet, and the caller keeps the
 * document alive for as long as it walks the sheet. Reading the part's bytes
 * into a tree is ::lh_web_xml_reader_read's work, and this brick does not do it
 * — a sheet hands out views into the tree, so it cannot own one.
 *
 * A sheet must not be moved or copied while it is being walked: it keeps its
 * place in the walk. Reading it twice means initializing it again.
 *
 * Example usage:
 * @code{.c}
 * lh_web_xml_node_t document;
 * lh_web_xml_reader_t reader;
 * lh_xlsx_sheet_t sheet;
 * lh_xlsx_row_t row;
 *
 * lh_web_xml_node_init(&document);
 * lh_web_xml_reader_init(&reader, sheet_part);
 * lh_web_xml_reader_read(&reader, &document);
 * // the reader fills the document node: <worksheet> is its first child
 * const lh_web_xml_node_t *worksheet = lh_web_xml_node_get_first_child(&document);
 * lh_xlsx_sheet_init_by_worksheet(&sheet, worksheet);
 *
 * while (lh_xlsx_sheet_next_row(&sheet, &row)) {
 *     // row: the next <row> of the sheet
 * }
 * lh_web_xml_node_deinit(&document);   // after the last cell was read
 * @endcode
 *
 * @see lh/core/xlsx/row.h
 * @see lh/core/web/xml/reader.h
 */

#ifndef LH_XLSX_SHEET_H
#define LH_XLSX_SHEET_H

#include <lh/core/xlsx/row.h>
#include <lh/core/xlsx/sheet/fields.h>

/**
 * @struct lh_xlsx_sheet
 * @brief One `<sheetData>` element and the place in the walk over its rows.
 *        Fields via ::lh_xlsx_sheet_fields.
 */
struct lh_xlsx_sheet
{
    /** Members: ::lh_xlsx_sheet_fields. */
    lh_xlsx_sheet_fields(const lh_web_xml_node_t *);
};
/** @copybrief lh_xlsx_sheet */
typedef struct lh_xlsx_sheet lh_xlsx_sheet_t;

/* ── accessors ───────────────────────────────────────────────────────────── */

LH_COMPILER_EXTERN_C_BEGIN

/** The `<sheetData>` element @p self walks. */
const lh_web_xml_node_t *
lh_xlsx_sheet_get_node(const lh_xlsx_sheet_t *self);

/** Make @p node the element @p self walks; it must outlive @p self. */
lh_void
lh_xlsx_sheet_set_node(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *node);

/** The child ::lh_xlsx_sheet_next_row looks at next; ::lh_null at the end. */
const lh_web_xml_node_t *
lh_xlsx_sheet_get_next(const lh_xlsx_sheet_t *self);

/** Make @p next the child ::lh_xlsx_sheet_next_row looks at next. */
lh_void
lh_xlsx_sheet_set_next(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *next);

/* ── reading ─────────────────────────────────────────────────────────────── */

/**
 * @brief Start walking the rows of @p sheet_data.
 *
 * The fast form: it takes the `<sheetData>` element itself and checks nothing.
 *
 * @param self        Sheet to initialize; must not be ::lh_null.
 * @param sheet_data  The `<sheetData>` element; must not be ::lh_null.
 *                    Borrowed: it must outlive @p self, every row read from it
 *                    and every cell of those rows.
 */
lh_void
lh_xlsx_sheet_init(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *sheet_data);

/**
 * @brief Start walking the rows of the worksheet @p worksheet.
 *
 * Finds the `<sheetData>` child of @p worksheet and hands it to
 * ::lh_xlsx_sheet_init.
 *
 * @param self      Sheet to initialize; must not be ::lh_null.
 * @param worksheet The parsed worksheet part (`<worksheet>`); must not be
 *                  ::lh_null. Borrowed, like the element it finds.
 * @return ::lh_bool_true when @p self was initialized, ::lh_bool_false when
 *         @p worksheet has no `<sheetData>` element (@p self is then left
 *         untouched).
 */
lh_bool_t
lh_xlsx_sheet_try_init_by_worksheet(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *worksheet);

/**
 * @brief ::lh_xlsx_sheet_try_init_by_worksheet followed by a runtime check.
 *
 * @param self      Sheet to initialize; must not be ::lh_null.
 * @param worksheet The parsed worksheet part; must not be ::lh_null.
 *
 * @fails ::lh_runtime_error_code_invalid_argument
 *        @p worksheet has no `<sheetData>` element.
 */
lh_void
lh_xlsx_sheet_init_by_worksheet(lh_xlsx_sheet_t *self, const lh_web_xml_node_t *worksheet);

/**
 * @brief Read the next `<row>` child of @p self into @p out.
 *
 * Children that are not `<row>` elements are stepped over. @p out is
 * initialized on true and untouched on false.
 *
 * @param self Sheet being walked; must not be ::lh_null.
 * @param out  Row to fill; must not be ::lh_null. It walks the tree @p self
 *             walks, which must outlive it.
 * @return ::lh_bool_true when @p out was filled, ::lh_bool_false when @p self
 *         has no row left. Once false, @p self stays at the end.
 */
lh_bool_t
lh_xlsx_sheet_next_row(lh_xlsx_sheet_t *self, lh_xlsx_row_t *out);

LH_COMPILER_EXTERN_C_END

#endif /* LH_XLSX_SHEET_H */
