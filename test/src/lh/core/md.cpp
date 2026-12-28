/**
 * @file md.cpp
 * @brief Tests for `lh/core/md.h` (`lh_md_block_next` and `lh_md_inline_next`).
 */

#include <gtest/gtest.h>

#include <lh/core/md.h>
#include <string>

static std::string
as_string(lh_str_view_t v)
{
    return std::string(lh_str_view_get_data(&v), lh_str_view_get_size(&v));
}

TEST(md, block_scanner_parses_headings_fences_lists_quotes_and_paragraphs)
{
    const lh_str_view_t doc = lh_str_view_lit(
        "# Title\n"
        "\n"
        "First line\n"
        "second line\n"
        "\n"
        "--- \n"
        "> quoted\n"
        "- item one\n"
        "1. ordered item\n"
        "```c\n"
        "int x = 1;\n"
        "```\n");

    lh_usize_t off = 0U;
    lh_md_block_t blk;

    ASSERT_TRUE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_heading);
    EXPECT_EQ(lh_md_block_get_level(&blk), 1U);
    EXPECT_EQ(as_string(lh_md_block_get_content(&blk)), "Title");

    ASSERT_TRUE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_paragraph);
    EXPECT_EQ(as_string(lh_md_block_get_content(&blk)), "First line\nsecond line");

    ASSERT_TRUE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_thematic_break);

    ASSERT_TRUE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_blockquote);
    EXPECT_EQ(as_string(lh_md_block_get_content(&blk)), "quoted");

    ASSERT_TRUE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_list_item);
    EXPECT_FALSE(lh_md_block_is_ordered(&blk));
    EXPECT_EQ(as_string(lh_md_block_get_content(&blk)), "item one");

    ASSERT_TRUE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_list_item);
    EXPECT_TRUE(lh_md_block_is_ordered(&blk));
    EXPECT_EQ(as_string(lh_md_block_get_content(&blk)), "ordered item");

    ASSERT_TRUE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_code_fence);
    EXPECT_EQ(as_string(lh_md_block_get_info(&blk)), "c");
    EXPECT_EQ(as_string(lh_md_block_get_content(&blk)), "int x = 1;\n");

    EXPECT_FALSE(lh_md_block_next(doc, &off, &blk));
    EXPECT_EQ(lh_md_block_get_kind(&blk), lh_md_block_kind_none);
}

TEST(md, inline_scanner_parses_styles_code_links_and_images)
{
    const lh_str_view_t line = lh_str_view_lit(
        "Hello **bold** *em* ***both*** `code` ~~del~~ [Satz](https://example.com) ![img](a.png)!");

    lh_usize_t off = 0U;
    lh_md_inline_t sp;

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "Hello ");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_bold);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "bold");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), " ");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_italic);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "em");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_bold_italic);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "both");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_code);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "code");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_strikethrough);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "del");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_link);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "Satz");
    EXPECT_EQ(as_string(lh_md_inline_get_target(&sp)), "https://example.com");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_image);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "img");
    EXPECT_EQ(as_string(lh_md_inline_get_target(&sp)), "a.png");

    ASSERT_TRUE(lh_md_inline_next(line, &off, &sp));
    EXPECT_EQ(lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);
    EXPECT_EQ(as_string(lh_md_inline_get_content(&sp)), "!");

    EXPECT_FALSE(lh_md_inline_next(line, &off, &sp));
}
