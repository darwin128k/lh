#include <lh/test/cpp.h>

#include <lh/core/str/utf8.h>

namespace
{

constexpr lh_u32_t k_cyrillic = 0x041AU;

} // namespace

TEST(str_utf8, a_code_that_is_not_encodable_is_refused)
{
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0), 0U);       /* the terminator */
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0xD800U), 0U); /* a surrogate half */
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0xDFFFU), 0U);
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0x110000U), 0U); /* above the last one */
    lh_char_t out[4];
    EXPECT_EQ(lh_str_utf8_encode(out, 4U, 0xD800U), 0U);
    /* A code point that does not fit is refused whole, never half of one. */
    EXPECT_EQ(lh_str_utf8_encode(out, 1U, k_cyrillic), 0U);
    EXPECT_EQ(lh_str_utf8_get_encoded_size(k_cyrillic), 2U);
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0x41U), 1U);
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0x800U), 3U);
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0x10000U), 4U);
}

TEST(str_utf8, the_size_of_a_character_is_read_off_its_lead_byte_and_not_off_its_code)
{
    /* The two questions, side by side, because answering one with the other is the
       bug: `0xD0` and `0xE0` are the lead bytes of a two-byte and a three-byte
       character, and **as code points both are below 0x800**, so the wrong function
       says 2 for both. It is right about the Cyrillic one and wrong about the euro. */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0x41U), 1U); /* 'A' */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0x7FU), 1U); /* DEL, still one byte */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xD0U), 2U); /* U+041A */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xE0U), 3U); /* U+20AC */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xEDU), 3U); /* U+D000 range, still three */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xF0U), 4U); /* U+1F600 */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xF4U), 4U);

    /* A continuation byte, a stray byte above the range and a zero are one byte:
       the walk is one byte at a time over these, and skipping more would step over a
       character somebody can see. */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0x80U), 1U);
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xBFU), 1U);
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xF8U), 1U);
    EXPECT_EQ(lh_str_utf8_get_lead_size(0x00U), 1U);

    /* And the honest disagreement, spelled out: what the two functions say about the
       three bytes that are not ASCII. */
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0xD0U), 2U); /* agrees by coincidence */
    EXPECT_EQ(lh_str_utf8_get_encoded_size(0xE0U), 2U); /* **wrong**, and the reason */
    EXPECT_EQ(lh_str_utf8_get_lead_size(0xE0U), 3U);    /* the answer */
}

TEST(str_utf8, a_character_is_measured_back_from_where_it_ends)
{
    /* "A", Zhe (two bytes), an em dash (three), a grinning face (four). */
    const lh_char_t text[] = "A\xD0\x96\xE2\x80\x94\xF0\x9F\x98\x80";

    EXPECT_EQ(lh_str_utf8_get_prev_size(text, 1U), 1U);
    EXPECT_EQ(lh_str_utf8_get_prev_size(text, 3U), 2U);
    EXPECT_EQ(lh_str_utf8_get_prev_size(text, 6U), 3U);
    EXPECT_EQ(lh_str_utf8_get_prev_size(text, 10U), 4U);
    EXPECT_TRUE(lh_str_utf8_is_continuation(0x96U));
    EXPECT_FALSE(lh_str_utf8_is_continuation(0xD0U));
    EXPECT_FALSE(lh_str_utf8_is_continuation(0x41U));
    /* Continuation bytes with no lead in front: a byte at a time. */
    const lh_char_t broken[] = "\x80\x80";

    EXPECT_EQ(lh_str_utf8_get_prev_size(broken, 2U), 1U);
}

TEST(str_utf8, lead_size_v_refuses_a_byte_no_character_starts_with)
{
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0x41U), 1U);
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0x00U), 1U);
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xC2U), 2U);
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xE2U), 3U);
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xF0U), 4U);
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xF4U), 4U);
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0x80U), 0U); /* a continuation */
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xC0U), 0U); /* only overlong ASCII */
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xC1U), 0U);
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xF5U), 0U); /* past 0x10FFFF */
    EXPECT_EQ(lh_str_utf8_get_lead_size_v(0xFFU), 0U);
}

TEST(str_utf8, try_decode_reads_one_character_by_length)
{
    const lh_char_t text[] = {'A', static_cast<lh_char_t>(0xE2), static_cast<lh_char_t>(0x82),
                              static_cast<lh_char_t>(0xAC), 0};
    lh_u32_t code = 0U;
    lh_u32_t size = 0U;

    ASSERT_TRUE(lh_str_utf8_try_decode(text, sizeof(text), 0U, &code, &size));
    EXPECT_EQ(code, static_cast<lh_u32_t>('A'));
    EXPECT_EQ(size, 1U);
    ASSERT_TRUE(lh_str_utf8_try_decode(text, sizeof(text), 1U, &code, &size));
    EXPECT_EQ(code, 0x20ACU);
    EXPECT_EQ(size, 3U);
    /* By length, a zero byte is a character like any other. */
    ASSERT_TRUE(lh_str_utf8_try_decode(text, sizeof(text), 4U, &code, &size));
    EXPECT_EQ(code, 0U);
    EXPECT_EQ(size, 1U);
}

TEST(str_utf8, try_decode_refuses_what_utf8_forbids_and_leaves_the_outputs)
{
    const lh_char_t overlong[] = {static_cast<lh_char_t>(0xE0), static_cast<lh_char_t>(0x80),
                                  static_cast<lh_char_t>(0xAF)};
    const lh_char_t surrogate[] = {static_cast<lh_char_t>(0xED), static_cast<lh_char_t>(0xA0),
                                   static_cast<lh_char_t>(0x80)};
    const lh_char_t too_large[] = {static_cast<lh_char_t>(0xF4), static_cast<lh_char_t>(0x90),
                                   static_cast<lh_char_t>(0x80), static_cast<lh_char_t>(0x80)};
    const lh_char_t truncated[] = {static_cast<lh_char_t>(0xE2), static_cast<lh_char_t>(0x82)};
    const lh_char_t bad_continuation[] = {static_cast<lh_char_t>(0xE2), 'A',
                                          static_cast<lh_char_t>(0xAC)};
    const lh_char_t continuation[] = {static_cast<lh_char_t>(0x82)};
    lh_u32_t code = 7U;
    lh_u32_t size = 7U;

    EXPECT_FALSE(lh_str_utf8_try_decode(overlong, sizeof(overlong), 0U, &code, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(surrogate, sizeof(surrogate), 0U, &code, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(too_large, sizeof(too_large), 0U, &code, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(truncated, sizeof(truncated), 0U, &code, &size));
    EXPECT_FALSE(
        lh_str_utf8_try_decode(bad_continuation, sizeof(bad_continuation), 0U, &code, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(continuation, sizeof(continuation), 0U, &code, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(truncated, sizeof(truncated), 2U, &code, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(lh_null, 1U, 0U, &code, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(truncated, sizeof(truncated), 0U, lh_null, &size));
    EXPECT_FALSE(lh_str_utf8_try_decode(truncated, sizeof(truncated), 0U, &code, lh_null));
    EXPECT_EQ(code, 7U);
    EXPECT_EQ(size, 7U);
}

TEST(str_utf8, is_valid_reads_the_text_from_first_to_last)
{
    const lh_char_t text[] = {'A',
                              static_cast<lh_char_t>(0xD0),
                              static_cast<lh_char_t>(0x9A),
                              static_cast<lh_char_t>(0xF0),
                              static_cast<lh_char_t>(0x9F),
                              static_cast<lh_char_t>(0x99),
                              static_cast<lh_char_t>(0x82)};
    const lh_char_t overlong[] = {static_cast<lh_char_t>(0xC0), static_cast<lh_char_t>(0xAF)};
    const lh_char_t truncated[] = {'A', static_cast<lh_char_t>(0xE2), static_cast<lh_char_t>(0x82)};

    EXPECT_TRUE(lh_str_utf8_is_valid(text, sizeof(text)));
    EXPECT_FALSE(lh_str_utf8_is_valid(overlong, sizeof(overlong)));
    EXPECT_FALSE(lh_str_utf8_is_valid(truncated, sizeof(truncated)));
    EXPECT_TRUE(lh_str_utf8_is_valid(truncated, 1U)); /* only the 'A' */
    EXPECT_FALSE(lh_str_utf8_is_valid(lh_null, 1U));
    EXPECT_TRUE(lh_str_utf8_is_valid(lh_null, 0U));
}

TEST(str_utf8, is_boundary_is_where_a_cursor_may_stand)
{
    const lh_char_t text[] = {'A', static_cast<lh_char_t>(0xE2), static_cast<lh_char_t>(0x82),
                              static_cast<lh_char_t>(0xAC), 'x'};

    EXPECT_TRUE(lh_str_utf8_is_boundary(text, sizeof(text), 0U));
    EXPECT_TRUE(lh_str_utf8_is_boundary(text, sizeof(text), 1U));
    EXPECT_FALSE(lh_str_utf8_is_boundary(text, sizeof(text), 2U));
    EXPECT_FALSE(lh_str_utf8_is_boundary(text, sizeof(text), 3U));
    EXPECT_TRUE(lh_str_utf8_is_boundary(text, sizeof(text), 4U));
    EXPECT_TRUE(lh_str_utf8_is_boundary(text, sizeof(text), 5U));
    EXPECT_FALSE(lh_str_utf8_is_boundary(text, sizeof(text), 6U));
}

TEST(str_utf8, prev_boundary_is_the_start_of_the_character_before)
{
    const lh_char_t text[] = {'A', static_cast<lh_char_t>(0xE2), static_cast<lh_char_t>(0x82),
                              static_cast<lh_char_t>(0xAC), 'x'};

    EXPECT_EQ(lh_str_utf8_get_prev_boundary(text, 5U), 4U);
    EXPECT_EQ(lh_str_utf8_get_prev_boundary(text, 4U), 1U);
    EXPECT_EQ(lh_str_utf8_get_prev_boundary(text, 2U), 1U); /* inside a character */
    EXPECT_EQ(lh_str_utf8_get_prev_boundary(text, 1U), 0U);
    EXPECT_EQ(lh_str_utf8_get_prev_boundary(text, 0U), 0U);
    EXPECT_EQ(lh_str_utf8_get_prev_boundary(lh_null, 3U), 0U);
}

TEST(str_utf8, next_boundary_is_the_end_of_the_character_at_the_offset)
{
    const lh_char_t text[] = {'A', static_cast<lh_char_t>(0xE2), static_cast<lh_char_t>(0x82),
                              static_cast<lh_char_t>(0xAC), 'x'};
    const lh_char_t cut[] = {'A', static_cast<lh_char_t>(0xE2), static_cast<lh_char_t>(0x82)};

    EXPECT_EQ(lh_str_utf8_get_next_boundary(text, sizeof(text), 0U), 1U);
    EXPECT_EQ(lh_str_utf8_get_next_boundary(text, sizeof(text), 1U), 4U);
    EXPECT_EQ(lh_str_utf8_get_next_boundary(text, sizeof(text), 2U), 4U); /* inside */
    EXPECT_EQ(lh_str_utf8_get_next_boundary(text, sizeof(text), 3U), 4U);
    EXPECT_EQ(lh_str_utf8_get_next_boundary(text, sizeof(text), 4U), 5U);
    EXPECT_EQ(lh_str_utf8_get_next_boundary(text, sizeof(text), 5U), 5U);
    /* A character cut short by the length ends the text. */
    EXPECT_EQ(lh_str_utf8_get_next_boundary(cut, sizeof(cut), 1U), 3U);
    EXPECT_EQ(lh_str_utf8_get_next_boundary(lh_null, 4U, 0U), 4U);
}

TEST(str_utf8, the_unfinished_end_of_a_piece_is_what_its_lead_byte_still_misses)
{
    const lh_char_t *text = "x\xF0\x9F\x98\x80"; /* an x and a character of four bytes */

    EXPECT_EQ(lh_str_utf8_get_unfinished_size(text, 0U), 0U);
    EXPECT_EQ(lh_str_utf8_get_unfinished_size(text, 1U), 0U);
    EXPECT_EQ(lh_str_utf8_get_unfinished_size(text, 2U), 1U);
    EXPECT_EQ(lh_str_utf8_get_unfinished_size(text, 3U), 2U);
    EXPECT_EQ(lh_str_utf8_get_unfinished_size(text, 4U), 3U);
    EXPECT_EQ(lh_str_utf8_get_unfinished_size(text, 5U), 0U);
    /* Nothing that comes later makes these a character, so they do not wait. */
    EXPECT_EQ(lh_str_utf8_get_unfinished_size("\x80\x80\x80\x80", 4U), 0U);
    EXPECT_EQ(lh_str_utf8_get_unfinished_size("x\xFF", 2U), 0U);
    EXPECT_EQ(lh_str_utf8_get_unfinished_size("\xD0\x9F\x80", 3U), 0U);
}
