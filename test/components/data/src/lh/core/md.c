/**
 * @file md.c
 * @brief Tests for `lh/core/md.h` (`lh_md_block_next` and `lh_md_inline_next`).
 */

#include <lh/core/md.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
md_block_scanner_parses_headings_fences_lists_quotes_and_paragraphs(lh_test_t *test)
{
    const lh_str_view_t doc = lh_str_view_lit("# Title\n"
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

    lh_test_require(test, lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_heading);
    lh_test_check_eq(test, lh_md_block_get_level(&blk), 1U);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_block_get_content(&blk)), "Title");

    lh_test_require(test, lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_paragraph);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_block_get_content(&blk)),
                            "First line\nsecond line");

    lh_test_require(test, lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_thematic_break);

    lh_test_require(test, lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_blockquote);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_block_get_content(&blk)),
                            "quoted");

    lh_test_require(test, lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_list_item);
    lh_test_check(test, !lh_md_block_is_ordered(&blk));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_block_get_content(&blk)),
                            "item one");

    lh_test_require(test, lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_list_item);
    lh_test_check(test, lh_md_block_is_ordered(&blk));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_block_get_content(&blk)),
                            "ordered item");

    lh_test_require(test, lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_code_fence);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_block_get_info(&blk)), "c");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_block_get_content(&blk)),
                            "int x = 1;\n");

    lh_test_check(test, !lh_md_block_next(doc, &off, &blk));
    lh_test_check_eq(test, lh_md_block_get_kind(&blk), lh_md_block_kind_none);
}

lh_void
md_inline_scanner_parses_styles_code_links_and_images(lh_test_t *test)
{
    const lh_str_view_t line = lh_str_view_lit(
        "Hello **bold** *em* ***both*** `code` ~~del~~ [Satz](https://example.com) ![img](a.png)!");

    lh_usize_t off = 0U;
    lh_md_inline_t sp;

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)),
                            "Hello ");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_bold);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "bold");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), " ");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_italic);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "em");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_bold_italic);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "both");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_code);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "code");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_strikethrough);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "del");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_link);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "Satz");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_target(&sp)),
                            "https://example.com");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_image);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "img");
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_target(&sp)), "a.png");

    lh_test_require(test, lh_md_inline_next(line, &off, &sp));
    lh_test_check_eq(test, lh_md_inline_get_kind(&sp), lh_md_inline_kind_text);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_md_inline_get_content(&sp)), "!");

    lh_test_check(test, !lh_md_inline_next(line, &off, &sp));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(md, block_scanner_parses_headings_fences_lists_quotes_and_paragraphs),
    lh_test_entry_of(md, inline_scanner_parses_styles_code_links_and_images),
};

const lh_test_list_t lh_core_md_tests = lh_test_list_initializer(entries);
