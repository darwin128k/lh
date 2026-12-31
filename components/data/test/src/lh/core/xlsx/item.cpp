/**
 * @file item.cpp
 * @brief ::lh_xlsx_item_append_text: one run of text, rich-text runs, and what
 *        inside an item is not its text.
 */

#include <gtest/gtest.h>

#include <lh/core/web/xml.h>
#include <lh/core/xlsx/item.h>

#include <string>

namespace
{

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

/* The text of the first <si> of @p text. */
std::string
item_text(const std::string &text)
{
    Document document("<sst>" + text + "</sst>");
    const lh_web_xml_node_t *sst = lh_web_xml_node_get_first_child(&document.node);
    lh_str_t out;

    lh_str_init(&out);
    lh_xlsx_item_append_text(&out, lh_web_xml_node_get_first_child(sst));
    std::string result(lh_str_get_data(&out), lh_str_get_size(&out));
    lh_str_deinit(&out);
    return result;
}

} // namespace

TEST(xlsx_item, one_run_of_text)
{
    EXPECT_EQ(item_text("<si><t>plain</t></si>"), "plain");
    EXPECT_EQ(item_text("<si><t/></si>"), "");
    EXPECT_EQ(item_text("<si/>"), "");
}

TEST(xlsx_item, rich_text_runs_are_joined_in_order)
{
    EXPECT_EQ(item_text("<si><r><rPr><b/><sz val=\"11\"/></rPr><t>Е</t></r>"
                        "<r><t>гор</t></r></si>"),
              "Егор");
    /* A run's own <t> may be empty, and a direct <t> mixes with runs. */
    EXPECT_EQ(item_text("<si><t>a</t><r><t/></r><r><t>b</t></r></si>"), "ab");
}

TEST(xlsx_item, cdata_and_text_in_one_run_are_one_string)
{
    EXPECT_EQ(item_text("<si><t><![CDATA[cdata]]></t></si>"), "cdata");
    EXPECT_EQ(item_text("<si><t>a<![CDATA[b]]>c</t></si>"), "abc");
    EXPECT_EQ(item_text("<si><r><t><![CDATA[x]]></t></r><r><t>y</t></r></si>"), "xy");
    /* A CDATA section that is not inside a <t> is not the string. */
    EXPECT_EQ(item_text("<si><![CDATA[loose]]><t>t</t></si>"), "t");
}

TEST(xlsx_item, what_is_not_the_text_of_the_item_is_left_out)
{
    /* The phonetic guide Excel writes for East Asian text is not the string. */
    EXPECT_EQ(item_text("<si><t>Tokyo</t><rPh sb=\"0\" eb=\"1\"><t>TOKYO</t></rPh></si>"), "Tokyo");
    /* Neither are comments, nor a <t> nested deeper than a run. */
    EXPECT_EQ(item_text("<si><!--c--><t>a</t></si>"), "a");
    EXPECT_EQ(item_text("<si><r><x><t>deep</t></x></r></si>"), "");
}

TEST(xlsx_item, appends_to_what_the_string_already_holds)
{
    Document document("<sst><si><t>one</t></si><si><t>two</t></si></sst>");
    const lh_web_xml_node_t *sst = lh_web_xml_node_get_first_child(&document.node);
    const lh_web_xml_node_t *first = lh_web_xml_node_get_first_child(sst);
    const lh_web_xml_node_t *second = lh_web_xml_node_get_next_child(sst, first);
    lh_str_t out;

    lh_str_init(&out);
    lh_str_append_view(&out, lh_str_view_lit("zero "));
    lh_xlsx_item_append_text(&out, first);
    lh_xlsx_item_append_text(&out, second);
    EXPECT_EQ(std::string(lh_str_get_data(&out), lh_str_get_size(&out)), "zero onetwo");
    lh_str_deinit(&out);
}
