/**
 * @file inflate.c
 * @brief Decompressing one member of a ZIP archive into caller-owned bytes.
 */

#include <string.h>

#include <lh/core/zip/inflate.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/core/zip/archive.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

static const char payload[] = "123456789";

/* A raw DEFLATE stream of one stored block: the block header, LEN, NLEN, payload. */
lh_test_block_t
stored_deflate(const char *text)
{
    const lh_usize_t size = strlen(text);
    lh_test_block_t out = {0};

    lh_test_block_append_byte(&out, 0x01U);
    lh_test_zip_put16(&out, (lh_u16_t)size);
    lh_test_zip_put16(&out, (lh_u16_t)(~(lh_u32_t)size & 0xFFFFU));
    lh_test_block_append(&out, text, size);
    return out;
}

/* A data descriptor with its signature in front of it. */
lh_test_block_t
signed_descriptor(lh_u32_t crc, lh_u32_t compressed_size, lh_u32_t uncompressed_size)
{
    lh_test_block_t out = {0};

    lh_test_zip_put32(&out, 0x08074B50U);
    lh_test_zip_put32(&out, crc);
    lh_test_zip_put32(&out, compressed_size);
    lh_test_zip_put32(&out, uncompressed_size);
    return out;
}

lh_zip_entry_t
make_entry(const lh_test_block_t *bytes, lh_u16_t method, lh_u32_t crc, lh_usize_t compressed_size,
           lh_usize_t uncompressed_size, lh_bool_t needs_descriptor)
{
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), method, crc, compressed_size,
                     uncompressed_size, 0U, lh_test_block_get_view(bytes), needs_descriptor);
    return entry;
}

lh_void
zip_inflate_copies_a_stored_member(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t entry = make_entry(&raw, 0U, LH_TEST_ZIP_FIRST_CRC, 9U, 9U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    lh_test_require(test, lh_zip_inflate_try_data(&entry, out, sizeof(out), &consumed, &written));
    lh_test_check_eq(test, consumed, 9U);
    lh_test_check_eq(test, written, 9U);
    lh_test_check_chars_eq(test, (const char *)out, written, payload);
}

lh_void
zip_inflate_refuses_a_stored_member_that_does_not_fit(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t entry = make_entry(&raw, 0U, LH_TEST_ZIP_FIRST_CRC, 9U, 9U, lh_bool_false);
    lh_byte_t out[4] = {0U};
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    lh_test_check(test, !lh_zip_inflate_try_data(&entry, out, sizeof(out), &consumed, &written));
    lh_test_check_eq(test, consumed, 99U);
    lh_test_check_eq(test, written, 99U);
}

lh_void
zip_inflate_decodes_a_deflated_member(lh_test_t *test)
{
    const lh_test_block_t stream = stored_deflate(payload);
    const lh_zip_entry_t entry =
        make_entry(&stream, 8U, LH_TEST_ZIP_FIRST_CRC, stream.size, 9U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    lh_test_require(test, lh_zip_inflate_try_data(&entry, out, sizeof(out), &consumed, &written));
    lh_test_check_eq(test, consumed, stream.size);
    lh_test_check_eq(test, written, 9U);
    lh_test_check_chars_eq(test, (const char *)out, written, payload);
}

lh_void
zip_inflate_refuses_a_method_it_does_not_know(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t entry =
        make_entry(&raw, 12U, LH_TEST_ZIP_FIRST_CRC, 9U, 9U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    lh_test_check(test, !lh_zip_inflate_try_data(&entry, out, sizeof(out), &consumed, &written));
}

lh_void
zip_inflate_refuses_a_stored_member_whose_extent_is_unknown(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t entry = make_entry(&raw, 0U, LH_TEST_ZIP_FIRST_CRC, 0U, 0U, lh_bool_true);
    lh_byte_t out[16] = {0U};
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    lh_test_check(test, !lh_zip_inflate_try_data(&entry, out, sizeof(out), &consumed, &written));
}

lh_void
zip_inflate_verifies_a_stored_member_against_the_record(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t entry = make_entry(&raw, 0U, LH_TEST_ZIP_FIRST_CRC, 9U, 9U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t written = 99U;

    lh_test_require(test, lh_zip_inflate_try_entry(&entry, out, sizeof(out), &written));
    lh_test_check_eq(test, written, 9U);
    lh_test_check_chars_eq(test, (const char *)out, written, payload);
}

lh_void
zip_inflate_verifies_a_deflated_member_against_the_record(lh_test_t *test)
{
    const lh_test_block_t stream = stored_deflate(payload);
    const lh_zip_entry_t entry =
        make_entry(&stream, 8U, LH_TEST_ZIP_FIRST_CRC, stream.size, 9U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t written = 99U;

    lh_test_require(test, lh_zip_inflate_try_entry(&entry, out, sizeof(out), &written));
    lh_test_check_eq(test, written, 9U);
    lh_test_check_chars_eq(test, (const char *)out, written, payload);
}

lh_void
zip_inflate_refuses_a_member_whose_crc_does_not_match(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t entry =
        make_entry(&raw, 0U, LH_TEST_ZIP_FIRST_CRC + 1U, 9U, 9U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t written = 99U;

    lh_test_check(test, !lh_zip_inflate_try_entry(&entry, out, sizeof(out), &written));
    lh_test_check_eq(test, written, 99U);
}

lh_void
zip_inflate_refuses_a_member_whose_size_does_not_match(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t entry =
        make_entry(&raw, 0U, LH_TEST_ZIP_FIRST_CRC, 9U, 10U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t written = 99U;

    lh_test_check(test, !lh_zip_inflate_try_entry(&entry, out, sizeof(out), &written));
    lh_test_check_eq(test, written, 99U);
}

lh_void
zip_inflate_verifies_a_member_against_its_data_descriptor(lh_test_t *test)
{
    lh_test_block_t bytes = stored_deflate(payload);
    const lh_usize_t compressed_size = bytes.size;
    const lh_test_block_t record =
        signed_descriptor(LH_TEST_ZIP_FIRST_CRC, (lh_u32_t)compressed_size, 9U);
    lh_test_block_append(&bytes, record.data, record.size);

    /* The record has no sizes of its own: the descriptor after the data has them. */
    const lh_zip_entry_t entry = make_entry(&bytes, 8U, 0U, 0U, 0U, lh_bool_true);
    lh_byte_t out[16] = {0U};
    lh_usize_t written = 99U;

    lh_test_require(test, lh_zip_inflate_try_entry(&entry, out, sizeof(out), &written));
    lh_test_check_eq(test, written, 9U);
    lh_test_check_chars_eq(test, (const char *)out, written, payload);
}

lh_void
zip_inflate_refuses_a_member_without_the_data_descriptor_it_needs(lh_test_t *test)
{
    const lh_test_block_t stream = stored_deflate(payload);
    const lh_zip_entry_t entry = make_entry(&stream, 8U, 0U, 0U, 0U, lh_bool_true);
    lh_byte_t out[16] = {0U};
    lh_usize_t written = 99U;

    lh_test_check(test, !lh_zip_inflate_try_entry(&entry, out, sizeof(out), &written));
    lh_test_check_eq(test, written, 99U);
}

lh_void
zip_inflate_checked_forms_die_on_a_member_they_cannot_read(lh_test_t *test)
{
    const lh_test_block_t raw = lh_test_block_from(payload, strlen(payload));
    const lh_zip_entry_t unknown =
        make_entry(&raw, 12U, LH_TEST_ZIP_FIRST_CRC, 9U, 9U, lh_bool_false);
    const lh_zip_entry_t wrong_crc =
        make_entry(&raw, 0U, LH_TEST_ZIP_FIRST_CRC + 1U, 9U, 9U, lh_bool_false);
    lh_byte_t out[16] = {0U};
    lh_usize_t consumed = 0U;
    lh_usize_t written = 0U;

    lh_test_check(test, !lh_zip_inflate_try_data(&unknown, out, sizeof(out), &consumed, &written));
    lh_test_check_death(test, lh_zip_inflate_data(&unknown, out, sizeof(out), &consumed, &written));

    lh_test_check(test, !lh_zip_inflate_try_entry(&wrong_crc, out, sizeof(out), &written));
    lh_test_check_death(test, lh_zip_inflate_entry(&wrong_crc, out, sizeof(out), &written));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip_inflate, copies_a_stored_member),
    lh_test_entry_of(zip_inflate, refuses_a_stored_member_that_does_not_fit),
    lh_test_entry_of(zip_inflate, decodes_a_deflated_member),
    lh_test_entry_of(zip_inflate, refuses_a_method_it_does_not_know),
    lh_test_entry_of(zip_inflate, refuses_a_stored_member_whose_extent_is_unknown),
    lh_test_entry_of(zip_inflate, verifies_a_stored_member_against_the_record),
    lh_test_entry_of(zip_inflate, verifies_a_deflated_member_against_the_record),
    lh_test_entry_of(zip_inflate, refuses_a_member_whose_crc_does_not_match),
    lh_test_entry_of(zip_inflate, refuses_a_member_whose_size_does_not_match),
    lh_test_entry_of(zip_inflate, verifies_a_member_against_its_data_descriptor),
    lh_test_entry_of(zip_inflate, refuses_a_member_without_the_data_descriptor_it_needs),
    lh_test_entry_of(zip_inflate, checked_forms_die_on_a_member_they_cannot_read),
};

const lh_test_list_t lh_core_zip_inflate_tests = lh_test_list_initializer(entries);
