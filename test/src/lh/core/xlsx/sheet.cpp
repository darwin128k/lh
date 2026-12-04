/**
 * @file sheet.cpp
 * @brief ::lh_xlsx_sheet_*: finding the sheet data of a worksheet, the walk over
 *        its rows, and the rows and cells of a whole sheet.
 */

#include <gtest/gtest.h>

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/node.h>
#include <lh/core/xlsx/sheet.h>
#include <lh/expect/death.h>

#include <string>

namespace
{

/* A parsed document that stays where it was initialized: a node must not move. */
struct Document
{
    lh_web_xml_node_t node{};

    explicit Document(const std::string &text)
    {
        lh_str_view_t view;

        lh_str_view_init_by_size(&view, text.data(), text.size());
        lh_web_xml_node_init(&node);
        lh_web_xml_reader_t reader;
        lh_web_xml_reader_init(&reader, view);
        lh_web_xml_reader_read(&reader, &node);
    }

    ~Document()
    {
        lh_web_xml_node_deinit(&node);
    }

    Document(const Document &) = delete;
    Document &operator=(const Document &) = delete;
};

/* The reader fills the document node: the root element is its first child. */
const lh_web_xml_node_t *
root_of(const Document &document)
{
    return lh_web_xml_node_get_first_child(&document.node);
}

std::string
string_of(const lh_str_t *string)
{
    return std::string(lh_str_get_data(string), lh_str_get_size(string));
}

} // namespace

TEST(xlsx_sheet, init_by_worksheet_finds_the_sheet_data)
{
    Document document("<worksheet><sheetPr/><dimension ref=\"A1:B2\"/>"
                      "<sheetData><row r=\"1\"><c r=\"A1\"><v>1</v></c></row></sheetData>"
                      "<pageMargins/></worksheet>");
    const lh_web_xml_node_t *worksheet = root_of(document);
    lh_xlsx_sheet_t sheet;

    ASSERT_NE(worksheet, nullptr);
    const lh_web_xml_node_t *sheet_data =
        lh_xlsx_node_find_child(worksheet, lh_str_view_lit("sheetData"));

    ASSERT_NE(sheet_data, nullptr);
    ASSERT_TRUE(lh_xlsx_sheet_try_init_by_worksheet(&sheet, worksheet));
    EXPECT_EQ(lh_xlsx_sheet_get_node(&sheet), sheet_data);
    EXPECT_EQ(lh_xlsx_sheet_get_next(&sheet), lh_web_xml_node_get_first_child(sheet_data));
}

TEST(xlsx_sheet, a_worksheet_without_sheet_data_is_reported_and_leaves_the_sheet_alone)
{
    Document without("<worksheet><sheetPr/><pageMargins/></worksheet>");
    Document other("<sheetData><row r=\"5\"/></sheetData>");
    const lh_web_xml_node_t *without_worksheet = root_of(without);
    const lh_web_xml_node_t *other_data = root_of(other);
    lh_xlsx_sheet_t sheet;

    ASSERT_NE(without_worksheet, nullptr);
    ASSERT_NE(other_data, nullptr);
    lh_xlsx_sheet_init(&sheet, other_data);
    EXPECT_FALSE(lh_xlsx_sheet_try_init_by_worksheet(&sheet, without_worksheet));
    EXPECT_EQ(lh_xlsx_sheet_get_node(&sheet), other_data);
}

TEST(xlsx_sheet, next_row_walks_the_rows_and_steps_over_what_is_not_one)
{
    Document document("<worksheet><sheetData>"
                      "<row r=\"1\"><c r=\"A1\"><v>1</v></c></row>"
                      "text<!--row-->"
                      "<row r=\"3\"><c r=\"A3\"/></row>"
                      "<other/>"
                      "<row/>"
                      "</sheetData></worksheet>");
    const lh_web_xml_node_t *worksheet = root_of(document);
    lh_xlsx_sheet_t sheet;
    lh_xlsx_row_t row;
    const lh_web_xml_node_t *last = nullptr;

    ASSERT_NE(worksheet, nullptr);
    ASSERT_TRUE(lh_xlsx_sheet_try_init_by_worksheet(&sheet, worksheet));

    ASSERT_TRUE(lh_xlsx_sheet_next_row(&sheet, &row));
    EXPECT_EQ(lh_xlsx_row_get_index(&row), 1U);

    ASSERT_TRUE(lh_xlsx_sheet_next_row(&sheet, &row));
    EXPECT_EQ(lh_xlsx_row_get_index(&row), 3U);

    ASSERT_TRUE(lh_xlsx_sheet_next_row(&sheet, &row));
    EXPECT_EQ(lh_xlsx_row_get_index(&row), 0U);
    last = lh_xlsx_row_get_node(&row);

    /* The end of the sheet: nothing is read, and the walk stays at the end. */
    EXPECT_FALSE(lh_xlsx_sheet_next_row(&sheet, &row));
    EXPECT_EQ(lh_xlsx_row_get_node(&row), last);
    EXPECT_EQ(lh_xlsx_sheet_get_next(&sheet), nullptr);
    EXPECT_FALSE(lh_xlsx_sheet_next_row(&sheet, &row));
}

TEST(xlsx_sheet, rows_and_cells_of_a_whole_sheet)
{
    Document document("<worksheet><sheetData>"
                      "<row r=\"1\"><c r=\"A1\"><v>1</v></c>"
                      "<c r=\"B1\" t=\"str\"><v>two</v></c></row>"
                      "<row r=\"2\"><c r=\"A2\" t=\"b\"><v>1</v></c><c r=\"B2\"/></row>"
                      "</sheetData></worksheet>");
    const lh_web_xml_node_t *worksheet = root_of(document);
    lh_xlsx_sheet_t sheet;
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;
    lh_str_t out;

    ASSERT_NE(worksheet, nullptr);
    lh_str_init(&out);
    ASSERT_TRUE(lh_xlsx_sheet_try_init_by_worksheet(&sheet, worksheet));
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

    EXPECT_EQ(string_of(&out), "[A1=1 B1=two ][A2=1 B2= ]");
    lh_str_deinit(&out);
}

TEST(xlsx_sheet, the_accessors_set_what_they_are_given)
{
    Document document("<worksheet><sheetData><row r=\"1\"/></sheetData></worksheet>");
    const lh_web_xml_node_t *worksheet = root_of(document);
    lh_xlsx_sheet_t sheet;

    ASSERT_NE(worksheet, nullptr);
    const lh_web_xml_node_t *sheet_data =
        lh_xlsx_node_find_child(worksheet, lh_str_view_lit("sheetData"));

    ASSERT_NE(sheet_data, nullptr);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);

    ASSERT_NE(row_node, nullptr);
    lh_xlsx_sheet_init(&sheet, sheet_data);
    EXPECT_EQ(lh_xlsx_sheet_get_node(&sheet), sheet_data);
    EXPECT_EQ(lh_xlsx_sheet_get_next(&sheet), row_node);

    lh_xlsx_sheet_set_node(&sheet, row_node);
    lh_xlsx_sheet_set_next(&sheet, sheet_data);
    EXPECT_EQ(lh_xlsx_sheet_get_node(&sheet), row_node);
    EXPECT_EQ(lh_xlsx_sheet_get_next(&sheet), sheet_data);
}

TEST(xlsx_sheet, the_checked_form_fails_on_a_worksheet_without_sheet_data)
{
    Document without("<worksheet><sheetPr/></worksheet>");
    Document with("<worksheet><sheetData/></worksheet>");
    const lh_web_xml_node_t *without_worksheet = root_of(without);
    const lh_web_xml_node_t *with_worksheet = root_of(with);
    lh_xlsx_sheet_t sheet;
    lh_xlsx_row_t row;

    ASSERT_NE(without_worksheet, nullptr);
    ASSERT_NE(with_worksheet, nullptr);

    LH_EXPECT_CHECK_DEATH(lh_xlsx_sheet_init_by_worksheet(&sheet, without_worksheet));

    ASSERT_TRUE(lh_xlsx_sheet_try_init_by_worksheet(&sheet, with_worksheet));
    LH_EXPECT_DEATH(lh_xlsx_sheet_init(nullptr, lh_xlsx_sheet_get_node(&sheet)));
    LH_EXPECT_DEATH(lh_xlsx_sheet_next_row(&sheet, nullptr));
    LH_EXPECT_DEATH(lh_xlsx_sheet_next_row(nullptr, &row));
    LH_EXPECT_DEATH(lh_xlsx_sheet_get_next(nullptr));
}
