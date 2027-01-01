#include <lh/core/str/utf8.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

#define K_CYRILLIC 0x041AU

lh_void
str_utf8_a_code_that_is_not_encodable_is_refused(lh_test_t *test)
{
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0), 0U);       /* the terminator */
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0xD800U), 0U); /* a surrogate half */
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0xDFFFU), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0x110000U), 0U); /* above the last one */
    lh_char_t out[4];
    lh_test_check_eq(test, lh_str_utf8_encode(out, 4U, 0xD800U), 0U);
    /* A code point that does not fit is refused whole, never half of one. */
    lh_test_check_eq(test, lh_str_utf8_encode(out, 1U, K_CYRILLIC), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(K_CYRILLIC), 2U);
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0x41U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0x800U), 3U);
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0x10000U), 4U);
}

lh_void
str_utf8_the_size_of_a_character_is_read_off_its_lead_byte_and_not_off_its_code(lh_test_t *test)
{
    /* The two questions, side by side, because answering one with the other is the
       bug: `0xD0` and `0xE0` are the lead bytes of a two-byte and a three-byte
       character, and **as code points both are below 0x800**, so the wrong function
       says 2 for both. It is right about the Cyrillic one and wrong about the euro. */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0x41U), 1U); /* 'A' */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0x7FU), 1U); /* DEL, still one byte */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xD0U), 2U); /* U+041A */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xE0U), 3U); /* U+20AC */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xEDU), 3U); /* U+D000 range, still three */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xF0U), 4U); /* U+1F600 */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xF4U), 4U);

    /* A continuation byte, a stray byte above the range and a zero are one byte:
       the walk is one byte at a time over these, and skipping more would step over a
       character somebody can see. */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0x80U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xBFU), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xF8U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0x00U), 1U);

    /* And the honest disagreement, spelled out: what the two functions say about the
       three bytes that are not ASCII. */
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0xD0U), 2U); /* agrees by coincidence */
    lh_test_check_eq(test, lh_str_utf8_get_encoded_size(0xE0U), 2U); /* **wrong**, and the reason */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size(0xE0U), 3U);    /* the answer */
}

lh_void
str_utf8_a_character_is_measured_back_from_where_it_ends(lh_test_t *test)
{
    /* "A", Zhe (two bytes), an em dash (three), a grinning face (four). */
    const lh_char_t text[] = "A\xD0\x96\xE2\x80\x94\xF0\x9F\x98\x80";

    lh_test_check_eq(test, lh_str_utf8_get_prev_size(text, 1U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_prev_size(text, 3U), 2U);
    lh_test_check_eq(test, lh_str_utf8_get_prev_size(text, 6U), 3U);
    lh_test_check_eq(test, lh_str_utf8_get_prev_size(text, 10U), 4U);
    lh_test_check(test, lh_str_utf8_is_continuation(0x96U));
    lh_test_check(test, !lh_str_utf8_is_continuation(0xD0U));
    lh_test_check(test, !lh_str_utf8_is_continuation(0x41U));
    /* Continuation bytes with no lead in front: a byte at a time. */
    const lh_char_t broken[] = "\x80\x80";

    lh_test_check_eq(test, lh_str_utf8_get_prev_size(broken, 2U), 1U);
}

lh_void
str_utf8_lead_size_v_refuses_a_byte_no_character_starts_with(lh_test_t *test)
{
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0x41U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0x00U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xC2U), 2U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xE2U), 3U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xF0U), 4U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xF4U), 4U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0x80U), 0U); /* a continuation */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xC0U), 0U); /* only overlong ASCII */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xC1U), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xF5U), 0U); /* past 0x10FFFF */
    lh_test_check_eq(test, lh_str_utf8_get_lead_size_v(0xFFU), 0U);
}

lh_void
str_utf8_try_decode_reads_one_character_by_length(lh_test_t *test)
{
    const lh_char_t text[] = {'A', (lh_char_t)0xE2, (lh_char_t)0x82, (lh_char_t)0xAC, 0};
    lh_u32_t code = 0U;
    lh_u32_t size = 0U;

    lh_test_require(test, lh_str_utf8_try_decode(text, sizeof(text), 0U, &code, &size));
    lh_test_check_eq(test, code, (lh_u32_t)'A');
    lh_test_check_eq(test, size, 1U);
    lh_test_require(test, lh_str_utf8_try_decode(text, sizeof(text), 1U, &code, &size));
    lh_test_check_eq(test, code, 0x20ACU);
    lh_test_check_eq(test, size, 3U);
    /* By length, a zero byte is a character like any other. */
    lh_test_require(test, lh_str_utf8_try_decode(text, sizeof(text), 4U, &code, &size));
    lh_test_check_eq(test, code, 0U);
    lh_test_check_eq(test, size, 1U);
}

lh_void
str_utf8_try_decode_refuses_what_utf8_forbids_and_leaves_the_outputs(lh_test_t *test)
{
    const lh_char_t overlong[] = {(lh_char_t)0xE0, (lh_char_t)0x80, (lh_char_t)0xAF};
    const lh_char_t surrogate[] = {(lh_char_t)0xED, (lh_char_t)0xA0, (lh_char_t)0x80};
    const lh_char_t too_large[] = {(lh_char_t)0xF4, (lh_char_t)0x90, (lh_char_t)0x80,
                                   (lh_char_t)0x80};
    const lh_char_t truncated[] = {(lh_char_t)0xE2, (lh_char_t)0x82};
    const lh_char_t bad_continuation[] = {(lh_char_t)0xE2, 'A', (lh_char_t)0xAC};
    const lh_char_t continuation[] = {(lh_char_t)0x82};
    lh_u32_t code = 7U;
    lh_u32_t size = 7U;

    lh_test_check(test, !lh_str_utf8_try_decode(overlong, sizeof(overlong), 0U, &code, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(surrogate, sizeof(surrogate), 0U, &code, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(too_large, sizeof(too_large), 0U, &code, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(truncated, sizeof(truncated), 0U, &code, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(bad_continuation, sizeof(bad_continuation), 0U,
                                                &code, &size));
    lh_test_check(test,
                  !lh_str_utf8_try_decode(continuation, sizeof(continuation), 0U, &code, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(truncated, sizeof(truncated), 2U, &code, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(lh_null, 1U, 0U, &code, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(truncated, sizeof(truncated), 0U, lh_null, &size));
    lh_test_check(test, !lh_str_utf8_try_decode(truncated, sizeof(truncated), 0U, &code, lh_null));
    lh_test_check_eq(test, code, 7U);
    lh_test_check_eq(test, size, 7U);
}

lh_void
str_utf8_is_valid_reads_the_text_from_first_to_last(lh_test_t *test)
{
    const lh_char_t text[] = {'A',
                              (lh_char_t)0xD0,
                              (lh_char_t)0x9A,
                              (lh_char_t)0xF0,
                              (lh_char_t)0x9F,
                              (lh_char_t)0x99,
                              (lh_char_t)0x82};
    const lh_char_t overlong[] = {(lh_char_t)0xC0, (lh_char_t)0xAF};
    const lh_char_t truncated[] = {'A', (lh_char_t)0xE2, (lh_char_t)0x82};

    lh_test_check(test, lh_str_utf8_is_valid(text, sizeof(text)));
    lh_test_check(test, !lh_str_utf8_is_valid(overlong, sizeof(overlong)));
    lh_test_check(test, !lh_str_utf8_is_valid(truncated, sizeof(truncated)));
    lh_test_check(test, lh_str_utf8_is_valid(truncated, 1U)); /* only the 'A' */
    lh_test_check(test, !lh_str_utf8_is_valid(lh_null, 1U));
    lh_test_check(test, lh_str_utf8_is_valid(lh_null, 0U));
}

lh_void
str_utf8_is_boundary_is_where_a_cursor_may_stand(lh_test_t *test)
{
    const lh_char_t text[] = {'A', (lh_char_t)0xE2, (lh_char_t)0x82, (lh_char_t)0xAC, 'x'};

    lh_test_check(test, lh_str_utf8_is_boundary(text, sizeof(text), 0U));
    lh_test_check(test, lh_str_utf8_is_boundary(text, sizeof(text), 1U));
    lh_test_check(test, !lh_str_utf8_is_boundary(text, sizeof(text), 2U));
    lh_test_check(test, !lh_str_utf8_is_boundary(text, sizeof(text), 3U));
    lh_test_check(test, lh_str_utf8_is_boundary(text, sizeof(text), 4U));
    lh_test_check(test, lh_str_utf8_is_boundary(text, sizeof(text), 5U));
    lh_test_check(test, !lh_str_utf8_is_boundary(text, sizeof(text), 6U));
}

lh_void
str_utf8_prev_boundary_is_the_start_of_the_character_before(lh_test_t *test)
{
    const lh_char_t text[] = {'A', (lh_char_t)0xE2, (lh_char_t)0x82, (lh_char_t)0xAC, 'x'};

    lh_test_check_eq(test, lh_str_utf8_get_prev_boundary(text, 5U), 4U);
    lh_test_check_eq(test, lh_str_utf8_get_prev_boundary(text, 4U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_prev_boundary(text, 2U), 1U); /* inside a character */
    lh_test_check_eq(test, lh_str_utf8_get_prev_boundary(text, 1U), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_prev_boundary(text, 0U), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_prev_boundary(lh_null, 3U), 0U);
}

lh_void
str_utf8_next_boundary_is_the_end_of_the_character_at_the_offset(lh_test_t *test)
{
    const lh_char_t text[] = {'A', (lh_char_t)0xE2, (lh_char_t)0x82, (lh_char_t)0xAC, 'x'};
    const lh_char_t cut[] = {'A', (lh_char_t)0xE2, (lh_char_t)0x82};

    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(text, sizeof(text), 0U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(text, sizeof(text), 1U), 4U);
    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(text, sizeof(text), 2U), 4U); /* inside */
    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(text, sizeof(text), 3U), 4U);
    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(text, sizeof(text), 4U), 5U);
    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(text, sizeof(text), 5U), 5U);
    /* A character cut short by the length ends the text. */
    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(cut, sizeof(cut), 1U), 3U);
    lh_test_check_eq(test, lh_str_utf8_get_next_boundary(lh_null, 4U, 0U), 4U);
}

lh_void
str_utf8_the_unfinished_end_of_a_piece_is_what_its_lead_byte_still_misses(lh_test_t *test)
{
    const lh_char_t *text = "x\xF0\x9F\x98\x80"; /* an x and a character of four bytes */

    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size(text, 0U), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size(text, 1U), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size(text, 2U), 1U);
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size(text, 3U), 2U);
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size(text, 4U), 3U);
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size(text, 5U), 0U);
    /* Nothing that comes later makes these a character, so they do not wait. */
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size("\x80\x80\x80\x80", 4U), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size("x\xFF", 2U), 0U);
    lh_test_check_eq(test, lh_str_utf8_get_unfinished_size("\xD0\x9F\x80", 3U), 0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_utf8, a_code_that_is_not_encodable_is_refused),
    lh_test_entry_of(str_utf8,
                     the_size_of_a_character_is_read_off_its_lead_byte_and_not_off_its_code),
    lh_test_entry_of(str_utf8, a_character_is_measured_back_from_where_it_ends),
    lh_test_entry_of(str_utf8, lead_size_v_refuses_a_byte_no_character_starts_with),
    lh_test_entry_of(str_utf8, try_decode_reads_one_character_by_length),
    lh_test_entry_of(str_utf8, try_decode_refuses_what_utf8_forbids_and_leaves_the_outputs),
    lh_test_entry_of(str_utf8, is_valid_reads_the_text_from_first_to_last),
    lh_test_entry_of(str_utf8, is_boundary_is_where_a_cursor_may_stand),
    lh_test_entry_of(str_utf8, prev_boundary_is_the_start_of_the_character_before),
    lh_test_entry_of(str_utf8, next_boundary_is_the_end_of_the_character_at_the_offset),
    lh_test_entry_of(str_utf8, the_unfinished_end_of_a_piece_is_what_its_lead_byte_still_misses),
};

const lh_test_list_t lh_core_str_utf8_tests = lh_test_list_initializer(entries);
