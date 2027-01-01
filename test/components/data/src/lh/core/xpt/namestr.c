/**
 * @file namestr.c
 * @brief Reading the length and the name out of one 140-byte NAMESTR record.
 */

#include <string.h>

#include <lh/core/xpt/namestr.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* One NAMESTR record: the length at byte 4, big-endian, and the name at byte
   8, eight bytes padded with spaces. Every other byte is left as a space. */
lh_test_block_t
record_of(const char *name, lh_usize_t length)
{
    lh_test_block_t record = lh_test_block_from_byte(' ', LH_XPT_NAMESTR_RECORD_SIZE);

    record.data[LH_XPT_NAMESTR_LENGTH_OFFSET] = (lh_byte_t)((length >> 8) & 0xFFU);
    record.data[LH_XPT_NAMESTR_LENGTH_OFFSET + 1U] = (lh_byte_t)(length & 0xFFU);
    memcpy(&record.data[LH_XPT_NAMESTR_NAME_OFFSET], name, strlen(name));
    return record;
}

lh_memory_view_t
namestr_view_of(const lh_test_block_t *bytes)
{
    lh_memory_view_t view;
    lh_memory_view_init(&view, bytes->data, bytes->size);
    return view;
}

lh_void
xpt_namestr_try_get_length_reads_the_field_at_offset_four(lh_test_t *test)
{
    const lh_test_block_t bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = namestr_view_of(&bytes);
    lh_usize_t length = 777U;

    lh_test_require(test, lh_xpt_namestr_try_get_length(&view, 0U, &length));
    lh_test_check_eq(test, length, 8U);
}

lh_void
xpt_namestr_try_get_length_covers_the_whole_16_bit_range(lh_test_t *test)
{
    const lh_usize_t lengths[] = {0U, 1U, 255U, 256U, 65535U};

    for (lh_usize_t i_expected = 0; i_expected < sizeof(lengths) / sizeof(lengths[0]); ++i_expected)
    {
        const lh_usize_t expected = lengths[i_expected];

        const lh_test_block_t bytes = record_of("N", expected);
        const lh_memory_view_t view = namestr_view_of(&bytes);
        lh_usize_t length = 777U;

        lh_test_require(test, lh_xpt_namestr_try_get_length(&view, 0U, &length));
        lh_test_check_eq(test, length, expected);
    }
}

lh_void
xpt_namestr_try_get_length_is_big_endian(lh_test_t *test)
{
    /* 0x01 0x00 is 256 the way the format writes it, and 1 the other way round. */
    lh_test_block_t bytes = record_of("AGE", 0U);
    bytes.data[LH_XPT_NAMESTR_LENGTH_OFFSET] = 0x01;
    bytes.data[LH_XPT_NAMESTR_LENGTH_OFFSET + 1U] = 0x00;
    const lh_memory_view_t view = namestr_view_of(&bytes);
    lh_usize_t length = 0U;

    lh_test_require(test, lh_xpt_namestr_try_get_length(&view, 0U, &length));
    lh_test_check_eq(test, length, 256U);
}

lh_void
xpt_namestr_get_length_is_the_checked_form(lh_test_t *test)
{
    const lh_test_block_t bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = namestr_view_of(&bytes);

    lh_test_check_eq(test, lh_xpt_namestr_get_length(&view, 0U), 8U);
}

lh_void
xpt_namestr_try_get_name_drops_the_padding_and_keeps_inner_spaces(lh_test_t *test)
{
    lh_str_view_t name;

    const lh_test_block_t short_name = record_of("AGE", 8U);
    const lh_memory_view_t short_view = namestr_view_of(&short_name);
    lh_test_require(test, lh_xpt_namestr_try_get_name(&short_view, 0U, &name));
    lh_test_check_string_eq(test, lh_test_string_from_view(name), "AGE");

    const lh_test_block_t inner = record_of("A B", 8U);
    const lh_memory_view_t inner_view = namestr_view_of(&inner);
    lh_test_require(test, lh_xpt_namestr_try_get_name(&inner_view, 0U, &name));
    lh_test_check_string_eq(test, lh_test_string_from_view(name), "A B");

    const lh_test_block_t full = record_of("ABCDEFGH", 8U);
    const lh_memory_view_t full_view = namestr_view_of(&full);
    lh_test_require(test, lh_xpt_namestr_try_get_name(&full_view, 0U, &name));
    lh_test_check_string_eq(test, lh_test_string_from_view(name), "ABCDEFGH");

    const lh_test_block_t blank = record_of("", 8U);
    const lh_memory_view_t blank_view = namestr_view_of(&blank);
    lh_test_require(test, lh_xpt_namestr_try_get_name(&blank_view, 0U, &name));
    lh_test_check_string_eq(test, lh_test_string_from_view(name), "");
}

lh_void
xpt_namestr_get_name_is_the_checked_form(lh_test_t *test)
{
    const lh_test_block_t bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = namestr_view_of(&bytes);

    lh_test_check_string_eq(test, lh_test_string_from_view(lh_xpt_namestr_get_name(&view, 0U)),
                            "AGE");
}

lh_void
xpt_namestr_try_get_reads_the_record_at_the_given_offset(lh_test_t *test)
{
    lh_test_block_t bytes = record_of("FIRST", 2U);
    const lh_test_block_t second = record_of("SECOND", 4U);
    lh_test_block_append(&bytes, second.data, second.size);
    const lh_memory_view_t view = namestr_view_of(&bytes);
    lh_str_view_t name;
    lh_usize_t length = 0U;

    lh_test_require(test, lh_xpt_namestr_try_get_name(&view, LH_XPT_NAMESTR_RECORD_SIZE, &name));
    lh_test_check_string_eq(test, lh_test_string_from_view(name), "SECOND");

    lh_test_require(test,
                    lh_xpt_namestr_try_get_length(&view, LH_XPT_NAMESTR_RECORD_SIZE, &length));
    lh_test_check_eq(test, length, 4U);
}

lh_void
xpt_namestr_try_get_refuses_a_record_that_runs_past_the_end(lh_test_t *test)
{
    const lh_test_block_t bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = namestr_view_of(&bytes);
    lh_usize_t length = 777U;
    lh_str_view_t name = lh_str_view_lit("untouched");

    /* The name field ends 16 bytes into the record, the length field 6. */
    lh_test_check(test, !lh_xpt_namestr_try_get_name(&view, 125U, &name));
    lh_test_check_string_eq(test, lh_test_string_from_view(name), "untouched");
    lh_test_check(test, !lh_xpt_namestr_try_get_length(&view, 135U, &length));
    lh_test_check_eq(test, length, 777U);

    lh_test_check(test, lh_xpt_namestr_try_get_name(&view, 124U, &name));
    lh_test_check(test, lh_xpt_namestr_try_get_length(&view, 134U, &length));
}

lh_void
xpt_namestr_get_dies_on_a_record_that_runs_past_the_end(lh_test_t *test)
{
    const lh_test_block_t bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = namestr_view_of(&bytes);

    lh_test_check_death(test, lh_xpt_namestr_get_length(&view, 135U));
    lh_test_check_death(test, lh_xpt_namestr_get_name(&view, 125U));
}

lh_void
xpt_namestr_refuses_a_null_view(lh_test_t *test)
{
    lh_usize_t length = 0U;
    lh_str_view_t name;

    lh_test_check_death_of_assert(test, lh_xpt_namestr_try_get_length(lh_null, 0U, &length));
    lh_test_check_death_of_assert(test, lh_xpt_namestr_try_get_name(lh_null, 0U, &name));
    lh_test_check_death_of_assert(test, lh_xpt_namestr_get_length(lh_null, 0U));
    lh_test_check_death_of_assert(test, lh_xpt_namestr_get_name(lh_null, 0U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xpt_namestr_try_get_length, reads_the_field_at_offset_four),
    lh_test_entry_of(xpt_namestr_try_get_length, covers_the_whole_16_bit_range),
    lh_test_entry_of(xpt_namestr_try_get_length, is_big_endian),
    lh_test_entry_of(xpt_namestr_get_length, is_the_checked_form),
    lh_test_entry_of(xpt_namestr_try_get_name, drops_the_padding_and_keeps_inner_spaces),
    lh_test_entry_of(xpt_namestr_get_name, is_the_checked_form),
    lh_test_entry_of(xpt_namestr_try_get, reads_the_record_at_the_given_offset),
    lh_test_entry_of(xpt_namestr_try_get, refuses_a_record_that_runs_past_the_end),
    lh_test_entry_of(xpt_namestr_get, dies_on_a_record_that_runs_past_the_end),
    lh_test_entry_of(xpt_namestr, refuses_a_null_view),
};

const lh_test_list_t lh_core_xpt_namestr_tests = lh_test_list_initializer(entries);
