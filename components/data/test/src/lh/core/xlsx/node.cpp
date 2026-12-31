/**
 * @file node.cpp
 * @brief ::lh_xlsx_node_*: what the workbook parts ask of an XML node.
 */

#include <gtest/gtest.h>

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/node.h>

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

/* Everything ::lh_xlsx_node_append_content appends for @p node. */
std::string
appended(const lh_web_xml_node_t *node)
{
    lh_str_t out;

    lh_str_init(&out);
    lh_xlsx_node_append_content(&out, node);
    std::string result(lh_str_get_data(&out), lh_str_get_size(&out));
    lh_str_deinit(&out);
    return result;
}

} // namespace

TEST(xlsx_node, is_element_takes_elements_and_empty_elements_of_that_name)
{
    Document document("<root><a/><a>x</a><b/><!--a--><![CDATA[a]]>text</root>");
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(root, nullptr);
    const lh_web_xml_node_t *first = lh_web_xml_node_get_first_child(root);
    ASSERT_NE(first, nullptr);
    EXPECT_TRUE(lh_xlsx_node_is_element(first, lh_str_view_lit("a")));

    const lh_web_xml_node_t *second = lh_web_xml_node_get_next_child(root, first);
    ASSERT_NE(second, nullptr);
    EXPECT_TRUE(lh_xlsx_node_is_element(second, lh_str_view_lit("a")));

    const lh_web_xml_node_t *third = lh_web_xml_node_get_next_child(root, second);
    ASSERT_NE(third, nullptr);
    EXPECT_TRUE(lh_xlsx_node_is_element(third, lh_str_view_lit("b")));
    EXPECT_FALSE(lh_xlsx_node_is_element(third, lh_str_view_lit("a")));

    /* A comment, a CDATA section and character data are not elements. */
    const lh_web_xml_node_t *comment = lh_web_xml_node_get_next_child(root, third);
    ASSERT_NE(comment, nullptr);
    EXPECT_FALSE(lh_xlsx_node_is_element(comment, lh_str_view_lit("a")));

    const lh_web_xml_node_t *cdata = lh_web_xml_node_get_next_child(root, comment);
    ASSERT_NE(cdata, nullptr);
    EXPECT_FALSE(lh_xlsx_node_is_element(cdata, lh_str_view_lit("a")));

    const lh_web_xml_node_t *text = lh_web_xml_node_get_next_child(root, cdata);
    ASSERT_NE(text, nullptr);
    EXPECT_FALSE(lh_xlsx_node_is_element(text, lh_str_view_lit("text")));
}

TEST(xlsx_node, find_child_takes_the_first_element_with_that_name)
{
    Document document("<root>text<a id=\"1\"/><!--a--><a id=\"2\"/></root>");
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(root, nullptr);
    const lh_web_xml_node_t *found = lh_xlsx_node_find_child(root, lh_str_view_lit("a"));

    ASSERT_NE(found, nullptr);
    EXPECT_EQ(text_of(lh_xlsx_node_get_attr(found, lh_str_view_lit("id"))), "1");
    EXPECT_EQ(lh_xlsx_node_find_child(root, lh_str_view_lit("b")), nullptr);
    EXPECT_EQ(lh_xlsx_node_find_child(found, lh_str_view_lit("a")), nullptr);
}

TEST(xlsx_node, is_character_data_takes_text_and_cdata_only)
{
    Document document("<root>text<a/><!--c--><![CDATA[cd]]><?pi x?></root>");
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(root, nullptr);
    const lh_web_xml_node_t *text = lh_web_xml_node_get_first_child(root);
    ASSERT_NE(text, nullptr);
    EXPECT_TRUE(lh_xlsx_node_is_character_data(text));

    const lh_web_xml_node_t *element = lh_web_xml_node_get_next_child(root, text);
    ASSERT_NE(element, nullptr);
    EXPECT_FALSE(lh_xlsx_node_is_character_data(element));

    const lh_web_xml_node_t *comment = lh_web_xml_node_get_next_child(root, element);
    ASSERT_NE(comment, nullptr);
    EXPECT_FALSE(lh_xlsx_node_is_character_data(comment));

    const lh_web_xml_node_t *cdata = lh_web_xml_node_get_next_child(root, comment);
    ASSERT_NE(cdata, nullptr);
    EXPECT_TRUE(lh_xlsx_node_is_character_data(cdata));

    const lh_web_xml_node_t *pi = lh_web_xml_node_get_next_child(root, cdata);
    ASSERT_NE(pi, nullptr);
    EXPECT_FALSE(lh_xlsx_node_is_character_data(pi));
}

TEST(xlsx_node, get_content_is_the_first_character_data_child)
{
    Document document("<root><v>12</v><w/><x></x><y><!--c-->tail</y><z>a<e/>b</z>"
                      "<c><![CDATA[cd]]></c><d>a<![CDATA[b]]>c</d></root>");
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(root, nullptr);
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("v"))), "12");
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("w"))), "");
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("x"))), "");
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("y"))), "tail");
    /* Only the first character-data child: what follows an element is not
       joined in. */
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("z"))), "a");
    /* A CDATA section is character data like text is. */
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("c"))), "cd");
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("d"))), "a");
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("none"))), "");
}

TEST(xlsx_node, append_content_joins_every_character_data_child)
{
    Document document("<root><d>a<![CDATA[b]]>c</d><e><!--c-->x<e2/>y</e><f/></root>");
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(root, nullptr);
    const lh_web_xml_node_t *joined = lh_xlsx_node_find_child(root, lh_str_view_lit("d"));
    const lh_web_xml_node_t *mixed = lh_xlsx_node_find_child(root, lh_str_view_lit("e"));
    const lh_web_xml_node_t *empty = lh_xlsx_node_find_child(root, lh_str_view_lit("f"));

    ASSERT_NE(joined, nullptr);
    ASSERT_NE(mixed, nullptr);
    ASSERT_NE(empty, nullptr);
    EXPECT_EQ(appended(joined), "abc");
    /* An element and a comment between two texts do not break the join. */
    EXPECT_EQ(appended(mixed), "xy");
    EXPECT_EQ(appended(empty), "");
}

TEST(xlsx_node, append_content_appends_to_what_the_string_already_holds)
{
    Document document("<root><t>two</t></root>");
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(root, nullptr);
    lh_str_t out;

    lh_str_init(&out);
    lh_str_append_view(&out, lh_str_view_lit("one "));
    lh_xlsx_node_append_content(&out, lh_xlsx_node_find_child(root, lh_str_view_lit("t")));
    EXPECT_EQ(std::string(lh_str_get_data(&out), lh_str_get_size(&out)), "one two");
    lh_str_deinit(&out);
}

TEST(xlsx_node, get_content_decodes_what_the_reader_decoded)
{
    Document document("<root><t>a &amp; b &#105;</t></root>");
    const lh_web_xml_node_t *root = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(root, nullptr);
    EXPECT_EQ(text_of(lh_xlsx_node_find_child_content(root, lh_str_view_lit("t"))), "a & b i");
}

TEST(xlsx_node, get_attr_is_the_value_or_nothing)
{
    Document document("<c r=\"A1\" t=\"s\" quoted=\"a &lt; b\"/>");
    const lh_web_xml_node_t *cell = lh_web_xml_node_get_first_child(&document.node);

    ASSERT_NE(cell, nullptr);
    EXPECT_EQ(text_of(lh_xlsx_node_get_attr(cell, lh_str_view_lit("r"))), "A1");
    EXPECT_EQ(text_of(lh_xlsx_node_get_attr(cell, lh_str_view_lit("t"))), "s");
    EXPECT_EQ(text_of(lh_xlsx_node_get_attr(cell, lh_str_view_lit("quoted"))), "a < b");
    EXPECT_EQ(text_of(lh_xlsx_node_get_attr(cell, lh_str_view_lit("s"))), "");
}
