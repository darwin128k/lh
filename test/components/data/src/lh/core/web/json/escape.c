/**
 * @file escape.c
 * @brief JSON escaping: which bytes a string cannot hold, and the plain run before the first one.
 */

#include <lh/core/web/json/escape.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* The plain run of @p size bytes at @p data. */
lh_usize_t
plain_size(const char *data, lh_usize_t size)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, data, size);
    return lh_web_json_escape_get_plain_size(view);
}

lh_void
web_json_escape_quote_backslash_and_control_characters_need_it(lh_test_t *test)
{
    for (int byte = 0; byte < 256; ++byte)
    {
        const lh_bool_t expected = byte < 0x20 || byte == '"' || byte == '\\';

        lh_test_at(test, byte);
        lh_test_check_eq(test, expected, lh_web_json_escape_is_needed((lh_char_t)byte) != 0);
    }
}

lh_void
web_json_escape_plain_size_of_empty_and_plain_text_is_the_whole_text(lh_test_t *test)
{
    lh_str_view_t empty;

    lh_str_view_init_empty(&empty);
    lh_test_check_eq(test, 0U, lh_web_json_escape_get_plain_size(empty));

    const lh_test_string_t text = lh_test_string_from_char('a', 100);
    for (lh_usize_t size = 0; size <= text.size; ++size)
    {
        lh_test_check_eq(test, size, plain_size(text.data, size));
    }
}

lh_void
web_json_escape_plain_size_agrees_with_the_byte_test_for_every_byte_and_place(lh_test_t *test)
{
    /* Every byte value, at every place of a run longer than two words, from
       every alignment: the word test must neither miss a byte nor stop early. */
    lh_test_string_t text = lh_test_string_from_char('a', 48);

    for (int byte = 0; byte < 256; ++byte)
    {
        const char ch = (char)byte;
        const lh_bool_t stops = lh_web_json_escape_is_needed(ch) != 0;

        for (lh_usize_t offset = 0; offset < 8; ++offset)
        {
            for (lh_usize_t at = 0; at < 24; ++at)
            {
                text.data[offset + at] = ch;
                lh_test_at(test, byte);
                lh_test_at(test, offset);
                lh_test_at(test, at);
                lh_test_check_eq(test, stops ? at : 24U, plain_size(text.data + offset, 24));
                text.data[offset + at] = 'a';
            }
        }
    }
}

lh_void
web_json_escape_plain_size_stops_at_the_first_of_several(lh_test_t *test)
{
    /* Neighbours of the stop bytes and bytes with the high bit set around them. */
    const char *const text = "\x21\x23\x5b\x5d\x7f\x80\xa2\xdc\xff\x20 plain \"\\\n";

    lh_test_check_eq(test, lh_test_text_get_size(text) - 3U,
                     plain_size(text, lh_test_text_get_size(text)));
    lh_test_check_eq(test, 0U, plain_size("\"\\\"\\\"\\\"\\\"\\", 10));
}

lh_void
web_json_escape_plain_size_does_not_look_past_the_end(lh_test_t *test)
{
    const char *const text = "aaaaaaaaaaaaaaa\"";

    lh_test_check_eq(test, 15U, plain_size(text, 15));
    lh_test_check_eq(test, 3U, plain_size(text + 12, 3));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_json_escape, quote_backslash_and_control_characters_need_it),
    lh_test_entry_of(web_json_escape, plain_size_of_empty_and_plain_text_is_the_whole_text),
    lh_test_entry_of(web_json_escape,
                     plain_size_agrees_with_the_byte_test_for_every_byte_and_place),
    lh_test_entry_of(web_json_escape, plain_size_stops_at_the_first_of_several),
    lh_test_entry_of(web_json_escape, plain_size_does_not_look_past_the_end),
};

const lh_test_list_t lh_core_web_json_escape_tests = lh_test_list_initializer(entries);
