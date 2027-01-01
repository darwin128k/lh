/**
 * @file sheet.c
 * @brief ::lh_xlsx_sheet_*: finding the sheet data of a worksheet, the walk over
 *        its rows, and the rows and cells of a whole sheet.
 */

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/node.h>
#include <lh/core/xlsx/sheet.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* A parsed document that stays where it was initialized: a node must not move. */
struct document
{
    lh_web_xml_node_t node;
};

typedef struct document document_t;

lh_void
sheet_document_init(document_t *self, const lh_test_string_t text)
{
    const document_t zero = {0};

    *self = zero;

    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text.data, text.size);
    lh_web_xml_node_init(&self->node);
    lh_web_xml_reader_t reader;
    lh_web_xml_reader_init(&reader, view);
    lh_web_xml_reader_read(&reader, &self->node);
}

lh_void
sheet_document_deinit(document_t *self)
{
    lh_web_xml_node_deinit(&self->node);
}

/* The reader fills the document node: the root element is its first child. */
const lh_web_xml_node_t *
sheet_root_of(const document_t *document)
{
    return lh_web_xml_node_get_first_child(&document->node);
}

lh_test_string_t
sheet_string_of(const lh_str_t *string)
{
    return lh_test_string_from_bytes(lh_str_get_data(string), lh_str_get_size(string));
}

lh_void
xlsx_sheet_init_by_worksheet_finds_the_sheet_data(lh_test_t *test)
{
    document_t document;

    sheet_document_init(
        &document,
        lh_test_string_from("<worksheet><sheetPr/><dimension ref=\"A1:B2\"/>"
                            "<sheetData><row r=\"1\"><c r=\"A1\"><v>1</v></c></row></sheetData>"
                            "<pageMargins/></worksheet>"));
    const lh_web_xml_node_t *worksheet = sheet_root_of(&document);
    lh_xlsx_sheet_t sheet;

    lh_test_require_ne(test, worksheet, lh_null);
    const lh_web_xml_node_t *sheet_data =
        lh_xlsx_node_find_child(worksheet, lh_str_view_lit("sheetData"));

    lh_test_require_ne(test, sheet_data, lh_null);
    lh_test_require(test, lh_xlsx_sheet_try_init_by_worksheet(&sheet, worksheet));
    lh_test_check_eq(test, lh_xlsx_sheet_get_node(&sheet), sheet_data);
    lh_test_check_eq(test, lh_xlsx_sheet_get_next(&sheet),
                     lh_web_xml_node_get_first_child(sheet_data));
    sheet_document_deinit(&document);
}

lh_void
xlsx_sheet_a_worksheet_without_sheet_data_is_reported_and_leaves_the_sheet_alone(lh_test_t *test)
{
    document_t without;

    sheet_document_init(&without,
                        lh_test_string_from("<worksheet><sheetPr/><pageMargins/></worksheet>"));
    document_t other;

    sheet_document_init(&other, lh_test_string_from("<sheetData><row r=\"5\"/></sheetData>"));
    const lh_web_xml_node_t *without_worksheet = sheet_root_of(&without);
    const lh_web_xml_node_t *other_data = sheet_root_of(&other);
    lh_xlsx_sheet_t sheet;

    lh_test_require_ne(test, without_worksheet, lh_null);
    lh_test_require_ne(test, other_data, lh_null);
    lh_xlsx_sheet_init(&sheet, other_data);
    lh_test_check(test, !lh_xlsx_sheet_try_init_by_worksheet(&sheet, without_worksheet));
    lh_test_check_eq(test, lh_xlsx_sheet_get_node(&sheet), other_data);
    sheet_document_deinit(&without);
    sheet_document_deinit(&other);
}

lh_void
xlsx_sheet_next_row_walks_the_rows_and_steps_over_what_is_not_one(lh_test_t *test)
{
    document_t document;

    sheet_document_init(&document, lh_test_string_from("<worksheet><sheetData>"
                                                       "<row r=\"1\"><c r=\"A1\"><v>1</v></c></row>"
                                                       "text<!--row-->"
                                                       "<row r=\"3\"><c r=\"A3\"/></row>"
                                                       "<other/>"
                                                       "<row/>"
                                                       "</sheetData></worksheet>"));
    const lh_web_xml_node_t *worksheet = sheet_root_of(&document);
    lh_xlsx_sheet_t sheet;
    lh_xlsx_row_t row;
    const lh_web_xml_node_t *last = lh_null;

    lh_test_require_ne(test, worksheet, lh_null);
    lh_test_require(test, lh_xlsx_sheet_try_init_by_worksheet(&sheet, worksheet));

    lh_test_require(test, lh_xlsx_sheet_next_row(&sheet, &row));
    lh_test_check_eq(test, lh_xlsx_row_get_index(&row), 1U);

    lh_test_require(test, lh_xlsx_sheet_next_row(&sheet, &row));
    lh_test_check_eq(test, lh_xlsx_row_get_index(&row), 3U);

    lh_test_require(test, lh_xlsx_sheet_next_row(&sheet, &row));
    lh_test_check_eq(test, lh_xlsx_row_get_index(&row), 0U);
    last = lh_xlsx_row_get_node(&row);

    /* The end of the sheet: nothing is read, and the walk stays at the end. */
    lh_test_check(test, !lh_xlsx_sheet_next_row(&sheet, &row));
    lh_test_check_eq(test, lh_xlsx_row_get_node(&row), last);
    lh_test_check_eq(test, lh_xlsx_sheet_get_next(&sheet), lh_null);
    lh_test_check(test, !lh_xlsx_sheet_next_row(&sheet, &row));
    sheet_document_deinit(&document);
}

lh_void
xlsx_sheet_rows_and_cells_of_a_whole_sheet(lh_test_t *test)
{
    document_t document;

    sheet_document_init(
        &document,
        lh_test_string_from("<worksheet><sheetData>"
                            "<row r=\"1\"><c r=\"A1\"><v>1</v></c>"
                            "<c r=\"B1\" t=\"str\"><v>two</v></c></row>"
                            "<row r=\"2\"><c r=\"A2\" t=\"b\"><v>1</v></c><c r=\"B2\"/></row>"
                            "</sheetData></worksheet>"));
    const lh_web_xml_node_t *worksheet = sheet_root_of(&document);
    lh_xlsx_sheet_t sheet;
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;
    lh_str_t out;

    lh_test_require_ne(test, worksheet, lh_null);
    lh_str_init(&out);
    lh_test_require(test, lh_xlsx_sheet_try_init_by_worksheet(&sheet, worksheet));
    while (lh_xlsx_sheet_next_row(&sheet, &row))
    {
        lh_str_append_view(&out, lh_str_view_lit("["));
        while (lh_xlsx_row_next_cell(&row, &cell))
        {
            lh_str_append_view(&out, lh_xlsx_cell_get_ref(&cell));
            lh_str_append_view(&out, lh_str_view_lit("="));
            lh_xlsx_cell_try_append_value(&cell, &out);
            lh_str_append_view(&out, lh_str_view_lit(" "));
        }
        lh_str_append_view(&out, lh_str_view_lit("]"));
    }

    lh_test_check_string_eq(test, sheet_string_of(&out), "[A1=1 B1=two ][A2=1 B2= ]");
    lh_str_deinit(&out);
    sheet_document_deinit(&document);
}

lh_void
xlsx_sheet_the_accessors_set_what_they_are_given(lh_test_t *test)
{
    document_t document;

    sheet_document_init(
        &document,
        lh_test_string_from("<worksheet><sheetData><row r=\"1\"/></sheetData></worksheet>"));
    const lh_web_xml_node_t *worksheet = sheet_root_of(&document);
    lh_xlsx_sheet_t sheet;

    lh_test_require_ne(test, worksheet, lh_null);
    const lh_web_xml_node_t *sheet_data =
        lh_xlsx_node_find_child(worksheet, lh_str_view_lit("sheetData"));

    lh_test_require_ne(test, sheet_data, lh_null);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);

    lh_test_require_ne(test, row_node, lh_null);
    lh_xlsx_sheet_init(&sheet, sheet_data);
    lh_test_check_eq(test, lh_xlsx_sheet_get_node(&sheet), sheet_data);
    lh_test_check_eq(test, lh_xlsx_sheet_get_next(&sheet), row_node);

    lh_xlsx_sheet_set_node(&sheet, row_node);
    lh_xlsx_sheet_set_next(&sheet, sheet_data);
    lh_test_check_eq(test, lh_xlsx_sheet_get_node(&sheet), row_node);
    lh_test_check_eq(test, lh_xlsx_sheet_get_next(&sheet), sheet_data);
    sheet_document_deinit(&document);
}

lh_void
xlsx_sheet_the_checked_form_fails_on_a_worksheet_without_sheet_data(lh_test_t *test)
{
    document_t without;

    sheet_document_init(&without, lh_test_string_from("<worksheet><sheetPr/></worksheet>"));
    document_t with;

    sheet_document_init(&with, lh_test_string_from("<worksheet><sheetData/></worksheet>"));
    const lh_web_xml_node_t *without_worksheet = sheet_root_of(&without);
    const lh_web_xml_node_t *with_worksheet = sheet_root_of(&with);
    lh_xlsx_sheet_t sheet;
    lh_xlsx_row_t row;

    lh_test_require_ne(test, without_worksheet, lh_null);
    lh_test_require_ne(test, with_worksheet, lh_null);

    lh_test_check_death(test, lh_xlsx_sheet_init_by_worksheet(&sheet, without_worksheet));

    lh_test_require(test, lh_xlsx_sheet_try_init_by_worksheet(&sheet, with_worksheet));
    lh_test_check_death_of_assert(test,
                                  lh_xlsx_sheet_init(lh_null, lh_xlsx_sheet_get_node(&sheet)));
    lh_test_check_death_of_assert(test, lh_xlsx_sheet_next_row(&sheet, lh_null));
    lh_test_check_death_of_assert(test, lh_xlsx_sheet_next_row(lh_null, &row));
    lh_test_check_death_of_assert(test, lh_xlsx_sheet_get_next(lh_null));
    sheet_document_deinit(&without);
    sheet_document_deinit(&with);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xlsx_sheet, init_by_worksheet_finds_the_sheet_data),
    lh_test_entry_of(xlsx_sheet,
                     a_worksheet_without_sheet_data_is_reported_and_leaves_the_sheet_alone),
    lh_test_entry_of(xlsx_sheet, next_row_walks_the_rows_and_steps_over_what_is_not_one),
    lh_test_entry_of(xlsx_sheet, rows_and_cells_of_a_whole_sheet),
    lh_test_entry_of(xlsx_sheet, the_accessors_set_what_they_are_given),
    lh_test_entry_of(xlsx_sheet, the_checked_form_fails_on_a_worksheet_without_sheet_data),
};

const lh_test_list_t lh_core_xlsx_sheet_tests = lh_test_list_initializer(entries);
