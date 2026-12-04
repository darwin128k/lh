/**
 * @file row.cpp
 * @brief ::lh_xlsx_row_*: the number a row carries, the walk over its cells,
 *        and what ends the walk.
 */

#include <gtest/gtest.h>

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/row.h>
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

std::string
text_of(const lh_str_view_t &view)
{
    const lh_usize_t size = lh_str_view_get_size(&view);

    return size == 0u ? std::string() : std::string(lh_str_view_get_data(&view), size);
}

} // namespace

TEST(xlsx_row, init_reads_the_number_of_the_row)
{
    Document document("<sheetData>"
                      "<row r=\"7\"><c r=\"A7\"/></row>"
                      "<row><c r=\"A8\"/></row>"
                      "<row r=\"x\"><c r=\"A9\"/></row>"
                      "<row r=\"007\"><c r=\"A10\"/></row>"
                      "<row r=\"\"><c r=\"A11\"/></row>"
                      "</sheetData>");
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_usize_t expected[] = {7U, 0U, 0U, 7U, 0U};
    const lh_usize_t expected_count = sizeof(expected) / sizeof(expected[0]);
    lh_usize_t count = 0U;

    ASSERT_NE(sheet_data, nullptr);
    for (const lh_web_xml_node_t *node = lh_web_xml_node_get_first_child(sheet_data);
         node != nullptr; node = lh_web_xml_node_get_next_child(sheet_data, node))
    {
        lh_xlsx_row_t row;

        ASSERT_LT(count, expected_count);
        lh_xlsx_row_init(&row, node);
        EXPECT_EQ(lh_xlsx_row_get_index(&row), expected[count]) << count;
        count = count + 1U;
    }
    EXPECT_EQ(count, expected_count);
}

TEST(xlsx_row, init_stands_the_walk_on_the_first_child)
{
    Document document("<sheetData><row r=\"3\"><c r=\"A3\"/></row></sheetData>");
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;

    ASSERT_NE(row_node, nullptr);
    lh_xlsx_row_init(&row, row_node);
    EXPECT_EQ(lh_xlsx_row_get_node(&row), row_node);
    EXPECT_EQ(lh_xlsx_row_get_next(&row), lh_web_xml_node_get_first_child(row_node));
    EXPECT_EQ(lh_xlsx_row_get_index(&row), 3U);
}

TEST(xlsx_row, next_cell_walks_the_cells_and_steps_over_what_is_not_one)
{
    Document document("<sheetData><row r=\"3\">text"
                      "<c r=\"A3\" t=\"s\"><v>0</v></c>"
                      "<!--c-->"
                      "<c r=\"B3\"/>"
                      "<other/>"
                      "<c r=\"C3\"><v>1</v></c>"
                      "</row></sheetData>");
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;

    ASSERT_NE(row_node, nullptr);
    lh_xlsx_row_init(&row, row_node);

    ASSERT_TRUE(lh_xlsx_row_next_cell(&row, &cell));
    EXPECT_EQ(text_of(lh_xlsx_cell_get_ref(&cell)), "A3");
    EXPECT_TRUE(lh_xlsx_cell_has_kind(&cell, lh_xlsx_cell_kind_shared));
    EXPECT_EQ(text_of(lh_xlsx_cell_get_value(&cell)), "0");

    ASSERT_TRUE(lh_xlsx_row_next_cell(&row, &cell));
    EXPECT_EQ(text_of(lh_xlsx_cell_get_ref(&cell)), "B3");
    EXPECT_FALSE(lh_xlsx_cell_has_value(&cell));

    ASSERT_TRUE(lh_xlsx_row_next_cell(&row, &cell));
    EXPECT_EQ(text_of(lh_xlsx_cell_get_ref(&cell)), "C3");
    EXPECT_EQ(text_of(lh_xlsx_cell_get_value(&cell)), "1");

    /* The end of the row: nothing is read, and the walk stays at the end. */
    EXPECT_FALSE(lh_xlsx_row_next_cell(&row, &cell));
    EXPECT_EQ(text_of(lh_xlsx_cell_get_ref(&cell)), "C3");
    EXPECT_EQ(lh_xlsx_row_get_next(&row), nullptr);
    EXPECT_FALSE(lh_xlsx_row_next_cell(&row, &cell));
}

TEST(xlsx_row, a_row_without_cells_is_over_at_once)
{
    Document document("<sheetData><row r=\"1\"/><row r=\"2\"></row></sheetData>");
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    lh_xlsx_cell_t cell;
    lh_usize_t count = 0U;

    ASSERT_NE(sheet_data, nullptr);
    for (const lh_web_xml_node_t *node = lh_web_xml_node_get_first_child(sheet_data);
         node != nullptr; node = lh_web_xml_node_get_next_child(sheet_data, node))
    {
        lh_xlsx_row_t row;

        lh_xlsx_row_init(&row, node);
        EXPECT_FALSE(lh_xlsx_row_next_cell(&row, &cell));
        EXPECT_EQ(lh_xlsx_row_get_next(&row), nullptr);
        count = count + 1U;
    }
    EXPECT_EQ(count, 2u);
}

TEST(xlsx_row, reading_the_row_again_starts_the_walk_over)
{
    Document document("<sheetData><row r=\"1\"><c r=\"A1\"/><c r=\"B1\"/></row></sheetData>");
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;

    ASSERT_NE(row_node, nullptr);
    lh_xlsx_row_init(&row, row_node);
    ASSERT_TRUE(lh_xlsx_row_next_cell(&row, &cell));
    ASSERT_TRUE(lh_xlsx_row_next_cell(&row, &cell));
    EXPECT_FALSE(lh_xlsx_row_next_cell(&row, &cell));

    lh_xlsx_row_init(&row, row_node);
    ASSERT_TRUE(lh_xlsx_row_next_cell(&row, &cell));
    EXPECT_EQ(text_of(lh_xlsx_cell_get_ref(&cell)), "A1");
}

TEST(xlsx_row, the_accessors_set_what_they_are_given)
{
    Document document("<sheetData><row r=\"1\"><c r=\"A1\"/></row></sheetData>");
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    const lh_web_xml_node_t *cell_node = lh_web_xml_node_get_first_child(row_node);
    lh_xlsx_row_t row;

    ASSERT_NE(row_node, nullptr);
    ASSERT_NE(cell_node, nullptr);
    lh_xlsx_row_init(&row, row_node);

    lh_xlsx_row_set_node(&row, sheet_data);
    lh_xlsx_row_set_next(&row, cell_node);
    lh_xlsx_row_set_index(&row, 42U);
    EXPECT_EQ(lh_xlsx_row_get_node(&row), sheet_data);
    EXPECT_EQ(lh_xlsx_row_get_next(&row), cell_node);
    EXPECT_EQ(lh_xlsx_row_get_index(&row), 42U);
}

TEST(xlsx_row, a_null_pointer_breaks_the_contract)
{
    Document document("<sheetData><row r=\"1\"><c r=\"A1\"/></row></sheetData>");
    const lh_web_xml_node_t *sheet_data = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *row_node = lh_web_xml_node_get_first_child(sheet_data);
    lh_xlsx_row_t row;
    lh_xlsx_cell_t cell;

    ASSERT_NE(row_node, nullptr);
    lh_xlsx_row_init(&row, row_node);

    LH_EXPECT_DEATH(lh_xlsx_row_init(nullptr, row_node));
    LH_EXPECT_DEATH(lh_xlsx_row_next_cell(&row, nullptr));
    LH_EXPECT_DEATH(lh_xlsx_row_next_cell(nullptr, &cell));
    LH_EXPECT_DEATH(lh_xlsx_row_get_index(nullptr));
    LH_EXPECT_DEATH(lh_xlsx_row_set_index(nullptr, 1U));
}
