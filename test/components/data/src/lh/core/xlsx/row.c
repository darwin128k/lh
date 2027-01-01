/**
 * @file row.c
 * @brief ::lh_xlsx_row_*: the number a row carries, the walk over its cells,
 *        and what ends the walk.
 */

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/row.h>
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
row_document_init(document_t *self, const lh_test_string_t text)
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
row_document_deinit(document_t *self)
{
    lh_web_xml_node_deinit(&self->node);
}

lh_void
xlsx_row_init_reads_the_number_of_the_row(lh_test_t *test)
{
    document_t document;

    row_document_init(&document, lh_test_string_from("<sheetData>"
                                                     "<row r=\"7\"><c r=\"A7\"/></row>"
                                                     "<row><c r=\"A8\"/></row>"
                                                     "<row r=\"x\"><c r=\"A9\"/></row>"
                                                     "<row r=\"007\"><c r=\"A10\"/></row>"
                                                     "<row r=\"\"><c r=\"A11\"/></row>"
                                                     "</sheetData>"));
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_usize_t expected[] = {7U, 0U, 0U, 7U, 0U};
    const lh_usize_t expected_count = sizeof(expected) / sizeof(expected[0]);
    lh_usize_t count = 0U;

    lh_test_require_ne(test, sheet_data, lh_null);
    for (const lh_web_xml_node_t *node = lh_web_xml_node_get_first_child(sheet_data);
         node != lh_null; node = lh_web_xml_node_get_next_child(sheet_data, node))
    {
        lh_xlsx_row_t row;

        lh_test_require_lt(test, count, expected_count);
        lh_xlsx_row_init(&row, node);
        lh_test_at(test, count);
        lh_test_check_eq(test, lh_xlsx_row_get_index(&row), expected[count]);
        count = count + 1U;
    }
    lh_test_check_eq(test, count, expected_count);
    row_document_deinit(&document);
}

lh_void
xlsx_row_init_stands_the_walk_on_the_first_child(lh_test_t *test)
{
    document_t document;

    row_document_init(
        &document, lh_test_string_from("<sheetData><row r=\"3\"><c r=\"A3\"/></row></sheetData>"));
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;

    lh_test_require_ne(test, row_node, lh_null);
    lh_xlsx_row_init(&row, row_node);
    lh_test_check_eq(test, lh_xlsx_row_get_node(&row), row_node);
    lh_test_check_eq(test, lh_xlsx_row_get_next(&row), lh_web_xml_node_get_first_child(row_node));
    lh_test_check_eq(test, lh_xlsx_row_get_index(&row), 3U);
    row_document_deinit(&document);
}

lh_void
xlsx_row_next_cell_walks_the_cells_and_steps_over_what_is_not_one(lh_test_t *test)
{
    document_t document;

    row_document_init(&document, lh_test_string_from("<sheetData><row r=\"3\">text"
                                                     "<c r=\"A3\" t=\"s\"><v>0</v></c>"
                                                     "<!--c-->"
                                                     "<c r=\"B3\"/>"
                                                     "<other/>"
                                                     "<c r=\"C3\"><v>1</v></c>"
                                                     "</row></sheetData>"));
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;

    lh_test_require_ne(test, row_node, lh_null);
    lh_xlsx_row_init(&row, row_node);

    lh_test_require(test, lh_xlsx_row_next_cell(&row, &cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "A3");
    lh_test_check(test, lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_shared));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_value(&cell)), "0");

    lh_test_require(test, lh_xlsx_row_next_cell(&row, &cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "B3");
    lh_test_check(test, !lh_xlsx_cell_has_value(&cell));

    lh_test_require(test, lh_xlsx_row_next_cell(&row, &cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "C3");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_value(&cell)), "1");

    /* The end of the row: nothing is read, and the walk stays at the end. */
    lh_test_check(test, !lh_xlsx_row_next_cell(&row, &cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "C3");
    lh_test_check_eq(test, lh_xlsx_row_get_next(&row), lh_null);
    lh_test_check(test, !lh_xlsx_row_next_cell(&row, &cell));
    row_document_deinit(&document);
}

lh_void
xlsx_row_a_row_without_cells_is_over_at_once(lh_test_t *test)
{
    document_t document;

    row_document_init(
        &document, lh_test_string_from("<sheetData><row r=\"1\"/><row r=\"2\"></row></sheetData>"));
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    lh_xlsx_cell_t cell;
    lh_usize_t count = 0U;

    lh_test_require_ne(test, sheet_data, lh_null);
    for (const lh_web_xml_node_t *node = lh_web_xml_node_get_first_child(sheet_data);
         node != lh_null; node = lh_web_xml_node_get_next_child(sheet_data, node))
    {
        lh_xlsx_row_t row;

        lh_xlsx_row_init(&row, node);
        lh_test_check(test, !lh_xlsx_row_next_cell(&row, &cell));
        lh_test_check_eq(test, lh_xlsx_row_get_next(&row), lh_null);
        count = count + 1U;
    }
    lh_test_check_eq(test, count, 2u);
    row_document_deinit(&document);
}

lh_void
xlsx_row_reading_the_row_again_starts_the_walk_over(lh_test_t *test)
{
    document_t document;

    row_document_init(&document,
                      lh_test_string_from(
                          "<sheetData><row r=\"1\"><c r=\"A1\"/><c r=\"B1\"/></row></sheetData>"));
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;

    lh_test_require_ne(test, row_node, lh_null);
    lh_xlsx_row_init(&row, row_node);
    lh_test_require(test, lh_xlsx_row_next_cell(&row, &cell));
    lh_test_require(test, lh_xlsx_row_next_cell(&row, &cell));
    lh_test_check(test, !lh_xlsx_row_next_cell(&row, &cell));

    lh_xlsx_row_init(&row, row_node);
    lh_test_require(test, lh_xlsx_row_next_cell(&row, &cell));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xlsx_cell_get_ref(&cell)), "A1");
    row_document_deinit(&document);
}

lh_void
xlsx_row_the_accessors_set_what_they_are_given(lh_test_t *test)
{
    document_t document;

    row_document_init(
        &document, lh_test_string_from("<sheetData><row r=\"1\"><c r=\"A1\"/></row></sheetData>"));
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    const lh_web_xml_node_t *cell_node = lh_web_xml_node_get_first_child(row_node);
    lh_xlsx_row_t row;

    lh_test_require_ne(test, row_node, lh_null);
    lh_test_require_ne(test, cell_node, lh_null);
    lh_xlsx_row_init(&row, row_node);

    lh_xlsx_row_set_node(&row, sheet_data);
    lh_xlsx_row_set_next(&row, cell_node);
    lh_xlsx_row_set_index(&row, 42U);
    lh_test_check_eq(test, lh_xlsx_row_get_node(&row), sheet_data);
    lh_test_check_eq(test, lh_xlsx_row_get_next(&row), cell_node);
    lh_test_check_eq(test, lh_xlsx_row_get_index(&row), 42U);
    row_document_deinit(&document);
}

lh_void
xlsx_row_a_null_pointer_breaks_the_contract(lh_test_t *test)
{
    document_t document;

    row_document_init(
        &document, lh_test_string_from("<sheetData><row r=\"1\"><c r=\"A1\"/></row></sheetData>"));
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;

    lh_test_require_ne(test, row_node, lh_null);
    lh_xlsx_row_init(&row, row_node);

    lh_test_check_death_of_assert(test, lh_xlsx_row_init(lh_null, row_node));
    lh_test_check_death_of_assert(test, lh_xlsx_row_next_cell(&row, lh_null));
    lh_test_check_death_of_assert(test, lh_xlsx_row_next_cell(lh_null, &cell));
    lh_test_check_death_of_assert(test, lh_xlsx_row_get_index(lh_null));
    lh_test_check_death_of_assert(test, lh_xlsx_row_set_index(lh_null, 1U));
    row_document_deinit(&document);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xlsx_row, init_reads_the_number_of_the_row),
    lh_test_entry_of(xlsx_row, init_stands_the_walk_on_the_first_child),
    lh_test_entry_of(xlsx_row, next_cell_walks_the_cells_and_steps_over_what_is_not_one),
    lh_test_entry_of(xlsx_row, a_row_without_cells_is_over_at_once),
    lh_test_entry_of(xlsx_row, reading_the_row_again_starts_the_walk_over),
    lh_test_entry_of(xlsx_row, the_accessors_set_what_they_are_given),
    lh_test_entry_of(xlsx_row, a_null_pointer_breaks_the_contract),
};

const lh_test_list_t lh_core_xlsx_row_tests = lh_test_list_initializer(entries);
