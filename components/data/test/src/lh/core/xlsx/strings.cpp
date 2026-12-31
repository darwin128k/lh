/**
 * @file strings.cpp
 * @brief ::lh_xlsx_strings_*: the table of shared strings — what it appends and
 *        owns, how a part is read into it, and the checked forms.
 */

#include <gtest/gtest.h>

#include <lh/core/runtime/allocator.h>
#include <lh/core/web/xml.h>
#include <lh/core/xlsx/strings.h>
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

lh_str_view_t
view_of(const std::string &text)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text.data(), text.size());
    return view;
}

std::string
text_of(const lh_str_t *string)
{
    return std::string(lh_str_get_data(string), lh_str_get_size(string));
}

} // namespace

TEST(xlsx_strings, an_initialized_table_is_empty_and_keeps_its_allocator)
{
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    EXPECT_EQ(lh_xlsx_strings_get_size(&strings), 0u);
    EXPECT_EQ(lh_xlsx_strings_get_allocator_mut(&strings), lh_runtime_allocator_get_mut());
    EXPECT_NE(lh_xlsx_strings_get_table(&strings), nullptr);
    EXPECT_NE(lh_xlsx_strings_get_table_mut(&strings), nullptr);
    EXPECT_EQ(lh_xlsx_strings_try_get(&strings, 0U), nullptr);
    lh_xlsx_strings_deinit(&strings);
}

TEST(xlsx_strings, appends_copies_of_the_text_in_order)
{
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_xlsx_strings_append(&strings, lh_str_view_lit("one"));
    lh_xlsx_strings_append(&strings, lh_str_view_lit(""));
    lh_xlsx_strings_append(&strings, lh_str_view_lit("three"));

    EXPECT_EQ(lh_xlsx_strings_get_size(&strings), 3u);
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 0U)), "one");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 1U)), "");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 2U)), "three");
    EXPECT_EQ(lh_xlsx_strings_try_get(&strings, 3U), nullptr);
    lh_xlsx_strings_deinit(&strings);
}

TEST(xlsx_strings, appends_the_text_of_an_item)
{
    Document document("<sst><si><t>plain</t></si>"
                      "<si><r><rPr><b/></rPr><t>Е</t></r><r><t>гор</t></r></si>"
                      "<si/></sst>");
    const lh_web_xml_node_t *sst = lh_web_xml_node_get_first_child(&document.node);
    lh_xlsx_strings_t strings;

    ASSERT_NE(sst, nullptr);
    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    for (const lh_web_xml_node_t *item = lh_web_xml_node_get_first_child(sst); item != nullptr;
         item = lh_web_xml_node_get_next_child(sst, item))
    {
        lh_xlsx_strings_append_item(&strings, item);
    }

    EXPECT_EQ(lh_xlsx_strings_get_size(&strings), 3u);
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 0U)), "plain");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 1U)), "Егор");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 2U)), "");
    lh_xlsx_strings_deinit(&strings);
}

TEST(xlsx_strings, reads_the_si_elements_of_a_document)
{
    Document document("<?xml version=\"1.0\" encoding=\"UTF-8\"?>"
                      "<sst xmlns=\"x\" count=\"3\" uniqueCount=\"3\">"
                      "<!--c-->"
                      "<si><t>one</t></si>"
                      "<si><t>two</t><rPh sb=\"0\" eb=\"1\"><t>TWO</t></rPh></si>"
                      "<si><r><t>th</t></r><r><t>ree</t></r></si>"
                      "<other/>"
                      "</sst>");
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    EXPECT_TRUE(lh_xlsx_strings_try_read(&strings, &document.node));
    EXPECT_EQ(lh_xlsx_strings_get_size(&strings), 3u);
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 0U)), "one");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 1U)), "two");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 2U)), "three");
    lh_xlsx_strings_deinit(&strings);
}

TEST(xlsx_strings, reading_appends_to_what_the_table_already_holds)
{
    const std::string first = "<sst><si><t>a</t></si><si><t>b</t></si></sst>";
    const std::string second = "<sst><si><t>c</t></si></sst>";
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_xlsx_strings_append(&strings, lh_str_view_lit("zero"));
    EXPECT_TRUE(lh_xlsx_strings_try_read_text(&strings, view_of(first)));
    EXPECT_TRUE(lh_xlsx_strings_try_read_text(&strings, view_of(second)));

    EXPECT_EQ(lh_xlsx_strings_get_size(&strings), 4u);
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 0U)), "zero");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 1U)), "a");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 2U)), "b");
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 3U)), "c");
    lh_xlsx_strings_deinit(&strings);
}

TEST(xlsx_strings, the_table_owns_its_strings)
{
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    {
        Document document("<sst><si><t>owned</t></si></sst>");

        ASSERT_TRUE(lh_xlsx_strings_try_read(&strings, &document.node));
    }

    EXPECT_EQ(lh_xlsx_strings_get_size(&strings), 1u);
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 0U)), "owned");
    lh_xlsx_strings_deinit(&strings);
}

TEST(xlsx_strings, what_is_not_a_shared_strings_part_is_reported_and_keeps_the_table)
{
    const std::string no_sst = "<workbook><sheets><sheet name=\"one\"/></sheets></workbook>";
    const std::string broken = "<sst><si><t>text</t></si>";
    const std::string empty;
    Document document("<workbook><sheets/></workbook>");
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());
    lh_xlsx_strings_append(&strings, lh_str_view_lit("kept"));

    EXPECT_FALSE(lh_xlsx_strings_try_read(&strings, &document.node));
    EXPECT_FALSE(lh_xlsx_strings_try_read_text(&strings, view_of(no_sst)));
    EXPECT_FALSE(lh_xlsx_strings_try_read_text(&strings, view_of(broken)));
    EXPECT_FALSE(lh_xlsx_strings_try_read_text(&strings, view_of(empty)));

    EXPECT_EQ(lh_xlsx_strings_get_size(&strings), 1u);
    EXPECT_EQ(text_of(lh_xlsx_strings_get(&strings, 0U)), "kept");
    lh_xlsx_strings_deinit(&strings);
}

TEST(xlsx_strings, checked_forms_fail_on_what_they_are_not_given)
{
    const std::string broken = "<sst><si><t>text</t></si>";
    Document no_sst("<workbook><sheets/></workbook>");
    lh_xlsx_strings_t strings;

    lh_xlsx_strings_init(&strings, lh_runtime_allocator_get_mut());

    LH_EXPECT_CHECK_DEATH(lh_xlsx_strings_get(&strings, 0U));
    LH_EXPECT_CHECK_DEATH(lh_xlsx_strings_read(&strings, &no_sst.node));
    LH_EXPECT_CHECK_DEATH(lh_xlsx_strings_read_text(&strings, view_of(broken)));
    LH_EXPECT_DEATH(lh_xlsx_strings_init(nullptr, lh_runtime_allocator_get_mut()));
    LH_EXPECT_DEATH(lh_xlsx_strings_try_read(nullptr, &no_sst.node));

    lh_xlsx_strings_deinit(&strings);
}
