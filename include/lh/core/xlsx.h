/**
 * @file xlsx.h
 * @brief The XML parts of an Excel workbook (OOXML `.xlsx`): the shared
 *        strings table, the rows and cells of a worksheet, and cell reference
 *        arithmetic.
 *
 * An `.xlsx` file is a ZIP container, and inside it the workbook is plain XML:
 * `xl/sharedStrings.xml` holds the strings that cells refer to by index, and
 * `xl/worksheets/sheetN.xml` holds the rows and cells of one sheet. This part
 * of LH reads those **XML parts from memory**: hand it the bytes of a part as
 * an ::lh_str_view_t (or the tree ::lh_web_xml_reader_read built from them) and
 * it answers with cells, rows and strings. The reading itself is
 * `lh/core/web/xml` — the reader, the node tree, the entity decoding — and
 * nothing here re-implements it.
 *
 * **The container is not this brick's business.** Nothing here opens an
 * `.xlsx` file, knows what a ZIP is, or inflates anything: `lh/core/zip` and
 * `lh/core/compress/deflate` are separate bricks, and putting a part's bytes
 * together with this reader is the caller's composition. A host that already
 * has the part in memory (a download, a blob in a database, a part written out
 * by a build script) uses this without ever touching the container.
 *
 * Everything here is data: no files, no operating system, no threads, no
 * clocks. A view handed back by any of these bricks points into the tree it
 * was read from, so that tree must outlive it; the shared strings table is the
 * one thing that copies (it owns its strings, through an
 * ::lh_memory_allocator_t the caller names).
 *
 * The bricks, from the smallest to the largest:
 *
 * - `lh/core/xlsx/ref.h` — a cell reference (`A1`, `AB12`) to a column index
 *   and a row number, and back.
 * - `lh/core/xlsx/node.h` — the questions every part reader asks of an XML node.
 * - `lh/core/xlsx/item.h` — the text of a shared-string item (`<si>`, `<is>`),
 *   plain or split into rich-text runs.
 * - `lh/core/xlsx/cell.h` — one `<c>` element and its value.
 * - `lh/core/xlsx/strings.h` — the shared strings table.
 * - `lh/core/xlsx/row.h` — the cells of one `<row>`.
 * - `lh/core/xlsx/sheet.h` — the rows of one worksheet.
 *
 * Example usage:
 * @code{.c}
 * lh_xlsx_strings_t strings;
 * lh_web_xml_node_t sheet;
 * lh_web_xml_reader_t reader;
 * lh_xlsx_sheet_t rows;
 * lh_xlsx_row_t row;
 * lh_xlsx_cell_t cell;
 *
 * lh_xlsx_strings_init(&strings, allocator);
 * lh_xlsx_strings_read_text(&strings, shared_strings_part);   // xl/sharedStrings.xml
 *
 * lh_web_xml_node_init(&sheet);
 * lh_web_xml_reader_init(&reader, sheet_part);                // xl/worksheets/sheet1.xml
 * lh_web_xml_reader_read(&reader, &sheet);
 * // the reader fills the document node: <worksheet> is its first child
 * const lh_web_xml_node_t *worksheet = lh_web_xml_node_get_first_child(&sheet);
 * lh_xlsx_sheet_init_by_worksheet(&rows, worksheet);
 *
 * while (lh_xlsx_sheet_next_row(&rows, &row)) {
 *     while (lh_xlsx_row_next_cell(&row, &cell)) {
 *         lh_str_t text;
 *         lh_str_init(&text);
 *         // "Егор" for <c t="s"><v>0</v></c>
 *         lh_xlsx_cell_append_resolved(&cell, &strings, &text);
 *         lh_str_deinit(&text);
 *     }
 * }
 *
 * lh_web_xml_node_deinit(&sheet);
 * lh_xlsx_strings_deinit(&strings);
 * @endcode
 *
 * @see lh/core/web/xml/reader.h
 */

#ifndef LH_XLSX_H
#define LH_XLSX_H

#include <lh/core/xlsx/cell.h>
#include <lh/core/xlsx/item.h>
#include <lh/core/xlsx/node.h>
#include <lh/core/xlsx/ref.h>
#include <lh/core/xlsx/row.h>
#include <lh/core/xlsx/sheet.h>
#include <lh/core/xlsx/strings.h>

#endif /* LH_XLSX_H */
