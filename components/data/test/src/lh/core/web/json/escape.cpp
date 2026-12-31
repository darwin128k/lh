/**
 * @file escape.cpp
 * @brief JSON escaping: which bytes a string cannot hold, and the plain run before the first one.
 */

#include <gtest/gtest.h>

#include <lh/core/web/json/escape.h>

#include <string>

namespace
{

/* The plain run of @p size bytes at @p data. */
lh_usize_t
plain_size(const char *data, std::size_t size)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, data, size);
    return lh_web_json_escape_get_plain_size(view);
}

} // namespace

TEST(web_json_escape, quote_backslash_and_control_characters_need_it)
{
    for (int byte = 0; byte < 256; ++byte)
    {
        const bool expected = byte < 0x20 || byte == '"' || byte == '\\';

        EXPECT_EQ(expected, lh_web_json_escape_is_needed(static_cast<lh_char_t>(byte)) != 0)
            << byte;
    }
}

TEST(web_json_escape, plain_size_of_empty_and_plain_text_is_the_whole_text)
{
    lh_str_view_t empty;

    lh_str_view_init_empty(&empty);
    EXPECT_EQ(0U, lh_web_json_escape_get_plain_size(empty));

    const std::string text(100, 'a');
    for (std::size_t size = 0; size <= text.size(); ++size)
    {
        EXPECT_EQ(size, plain_size(text.data(), size));
    }
}

TEST(web_json_escape, plain_size_agrees_with_the_byte_test_for_every_byte_and_place)
{
    /* Every byte value, at every place of a run longer than two words, from
       every alignment: the word test must neither miss a byte nor stop early. */
    std::string text(48, 'a');

    for (int byte = 0; byte < 256; ++byte)
    {
        const char ch = static_cast<char>(byte);
        const bool stops = lh_web_json_escape_is_needed(ch) != 0;

        for (std::size_t offset = 0; offset < 8; ++offset)
        {
            for (std::size_t at = 0; at < 24; ++at)
            {
                text[offset + at] = ch;
                EXPECT_EQ(stops ? at : 24U, plain_size(text.data() + offset, 24))
                    << "byte " << byte << " offset " << offset << " at " << at;
                text[offset + at] = 'a';
            }
        }
    }
}

TEST(web_json_escape, plain_size_stops_at_the_first_of_several)
{
    /* Neighbours of the stop bytes and bytes with the high bit set around them. */
    const std::string text = "\x21\x23\x5b\x5d\x7f\x80\xa2\xdc\xff\x20 plain \"\\\n";

    EXPECT_EQ(text.size() - 3U, plain_size(text.data(), text.size()));
    EXPECT_EQ(0U, plain_size("\"\\\"\\\"\\\"\\\"\\", 10));
}

TEST(web_json_escape, plain_size_does_not_look_past_the_end)
{
    const std::string text = "aaaaaaaaaaaaaaa\"";

    EXPECT_EQ(15U, plain_size(text.data(), 15));
    EXPECT_EQ(3U, plain_size(text.data() + 12, 3));
}
