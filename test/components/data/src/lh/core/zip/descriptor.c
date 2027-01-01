/**
 * @file descriptor.c
 * @brief Reading the data descriptor that follows a member's data.
 */

#include <lh/core/zip/descriptor.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/core/zip/archive.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/* A data descriptor, with or without the signature in front of it. */
lh_test_block_t
descriptor(lh_bool_t with_signature, lh_u32_t crc, lh_u32_t compressed_size,
           lh_u32_t uncompressed_size)
{
    lh_test_block_t out = {0};

    if (with_signature)
    {
        lh_test_zip_put32(&out, 0x08074B50U);
    }
    lh_test_zip_put32(&out, crc);
    lh_test_zip_put32(&out, compressed_size);
    lh_test_zip_put32(&out, uncompressed_size);
    return out;
}

lh_void
zip_descriptor_reads_a_bare_descriptor(lh_test_t *test)
{
    const lh_test_block_t bytes = descriptor(lh_bool_false, 0xCBF43926U, 14U, 9U);
    const lh_memory_view_t view = lh_test_block_get_view(&bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    lh_test_require(test, lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size,
                                                     &uncompressed_size, &size));
    lh_test_check_eq(test, crc, 0xCBF43926U);
    lh_test_check_eq(test, compressed_size, 14U);
    lh_test_check_eq(test, uncompressed_size, 9U);
    lh_test_check_eq(test, size, 12U);
}

lh_void
zip_descriptor_reads_a_descriptor_with_its_signature(lh_test_t *test)
{
    const lh_test_block_t bytes = descriptor(lh_bool_true, 0x3610A686U, 5U, 5U);
    const lh_memory_view_t view = lh_test_block_get_view(&bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    lh_test_require(test, lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size,
                                                     &uncompressed_size, &size));
    lh_test_check_eq(test, crc, 0x3610A686U);
    lh_test_check_eq(test, compressed_size, 5U);
    lh_test_check_eq(test, uncompressed_size, 5U);
    lh_test_check_eq(test, size, 16U);
}

lh_void
zip_descriptor_reads_a_descriptor_after_the_data(lh_test_t *test)
{
    lh_test_block_t bytes = lh_test_block_from_byte(0x41U, 9U);
    const lh_test_block_t record = descriptor(lh_bool_true, 0xCBF43926U, 9U, 9U);
    lh_test_block_append(&bytes, record.data, record.size);

    const lh_memory_view_t view = lh_test_block_get_view(&bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    lh_test_require(test, lh_zip_descriptor_try_read(&view, 9U, &crc, &compressed_size,
                                                     &uncompressed_size, &size));
    lh_test_check_eq(test, crc, 0xCBF43926U);
    lh_test_check_eq(test, compressed_size, 9U);
    lh_test_check_eq(test, uncompressed_size, 9U);
    lh_test_check_eq(test, size, 16U);
}

lh_void
zip_descriptor_refuses_a_truncated_descriptor(lh_test_t *test)
{
    const lh_test_block_t bytes = lh_test_block_from_byte(0U, 11U);
    const lh_memory_view_t view = lh_test_block_get_view(&bytes);
    lh_u32_t crc = 7U;
    lh_usize_t compressed_size = 7U;
    lh_usize_t uncompressed_size = 7U;
    lh_usize_t size = 7U;

    lh_test_check(test, !lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size,
                                                    &uncompressed_size, &size));
    lh_test_check_eq(test, crc, 7U);
    lh_test_check_eq(test, compressed_size, 7U);
    lh_test_check_eq(test, uncompressed_size, 7U);
    lh_test_check_eq(test, size, 7U);
}

lh_void
zip_descriptor_refuses_an_offset_past_the_end(lh_test_t *test)
{
    const lh_test_block_t bytes = descriptor(lh_bool_false, 1U, 2U, 3U);
    const lh_memory_view_t view = lh_test_block_get_view(&bytes);
    lh_u32_t crc = 7U;
    lh_usize_t compressed_size = 7U;
    lh_usize_t uncompressed_size = 7U;
    lh_usize_t size = 7U;

    lh_test_check(test, !lh_zip_descriptor_try_read(&view, 13U, &crc, &compressed_size,
                                                    &uncompressed_size, &size));
    lh_test_check_eq(test, crc, 7U);
    lh_test_check_eq(test, size, 7U);
}

lh_void
zip_descriptor_checked_form_dies_on_a_truncated_descriptor(lh_test_t *test)
{
    const lh_test_block_t bytes = lh_test_block_from_byte(0U, 11U);
    const lh_memory_view_t view = lh_test_block_get_view(&bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    lh_test_check(test, !lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size,
                                                    &uncompressed_size, &size));
    lh_test_check_death(
        test, lh_zip_descriptor_read(&view, 0U, &crc, &compressed_size, &uncompressed_size, &size));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip_descriptor, reads_a_bare_descriptor),
    lh_test_entry_of(zip_descriptor, reads_a_descriptor_with_its_signature),
    lh_test_entry_of(zip_descriptor, reads_a_descriptor_after_the_data),
    lh_test_entry_of(zip_descriptor, refuses_a_truncated_descriptor),
    lh_test_entry_of(zip_descriptor, refuses_an_offset_past_the_end),
    lh_test_entry_of(zip_descriptor, checked_form_dies_on_a_truncated_descriptor),
};

const lh_test_list_t lh_core_zip_descriptor_tests = lh_test_list_initializer(entries);
