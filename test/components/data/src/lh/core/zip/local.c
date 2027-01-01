/**
 * @file local.c
 * @brief Reading one local file header of a ZIP archive.
 */

#include <string.h>

#include <lh/core/zip/local.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/core/zip/archive.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
zip_local_reads_one_header_and_its_data(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_entry_t entry;
    lh_usize_t data_offset = 99U;
    lh_usize_t next = 99U;

    lh_test_require(test, lh_zip_local_try_read(&view, 0U, &entry, &data_offset, &next));
    lh_test_check_eq(test, data_offset, 30U + strlen(lh_test_zip_first.name));
    lh_test_check_eq(test, next, archive.size);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), LH_TEST_ZIP_FIRST_CRC);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");

    /* Past the end of the archive there is no header. */
    lh_test_check(test,
                  !lh_zip_local_try_read(&view, archive.size + 1U, &entry, &data_offset, &next));
    lh_test_check_eq(test, data_offset, 30U + strlen(lh_test_zip_first.name));
    lh_test_check_eq(test, next, archive.size);
}

lh_void
zip_local_reads_a_header_whose_sizes_are_in_a_zip64_extra_field(lh_test_t *test)
{
    const lh_test_block_t extra = lh_test_zip64_extra_of(9U, 9U);
    lh_test_block_t archive = {0};

    lh_test_zip_append_local_with_extra(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC,
                                        0xFFFFFFFFU, 0xFFFFFFFFU, &extra);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_entry_t entry;
    lh_usize_t data_offset = 99U;
    lh_usize_t next = 99U;

    lh_test_require(test, lh_zip_local_try_read(&view, 0U, &entry, &data_offset, &next));
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 9U);
    lh_test_check_eq(test, data_offset, 30U + strlen(lh_test_zip_first.name) + extra.size);
    lh_test_check_eq(test, next, archive.size);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");
    lh_test_check(test, lh_zip_entry_is_crc_valid(&entry));

    /* A header that defers a size its extra field does not hold is not a member. */
    lh_test_block_t without_extra = {0};
    lh_test_zip_append_local(&without_extra, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 0xFFFFFFFFU,
                             0xFFFFFFFFU);

    const lh_memory_view_t without_extra_view = lh_test_block_get_view(&without_extra);
    lh_test_check(test,
                  !lh_zip_local_try_read(&without_extra_view, 0U, &entry, &data_offset, &next));
    lh_test_check_eq(test, data_offset, 30U + strlen(lh_test_zip_first.name) + extra.size);
}

lh_void
zip_local_checked_form_dies_when_the_header_cannot_be_read(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_entry_t entry;
    lh_usize_t data_offset = 0U;
    lh_usize_t next = 0U;

    /* Past the end of the archive there is no header. */
    lh_test_check(test,
                  !lh_zip_local_try_read(&view, archive.size + 1U, &entry, &data_offset, &next));
    lh_test_check_death(test,
                        lh_zip_local_read(&view, archive.size + 1U, &entry, &data_offset, &next));

    /* And bytes that are not a header at all are none either. */
    const lh_test_block_t not_a_header = lh_test_block_from_byte(0x41U, 8U);
    const lh_memory_view_t not_a_header_view = lh_test_block_get_view(&not_a_header);

    lh_test_check(test,
                  !lh_zip_local_try_read(&not_a_header_view, 0U, &entry, &data_offset, &next));
    lh_test_check_death(test,
                        lh_zip_local_read(&not_a_header_view, 0U, &entry, &data_offset, &next));

    /* No argument may be null. */
    lh_test_check_death_of_assert(test,
                                  lh_zip_local_try_read(lh_null, 0U, &entry, &data_offset, &next));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip_local, reads_one_header_and_its_data),
    lh_test_entry_of(zip_local, reads_a_header_whose_sizes_are_in_a_zip64_extra_field),
    lh_test_entry_of(zip_local, checked_form_dies_when_the_header_cannot_be_read),
};

const lh_test_list_t lh_core_zip_local_tests = lh_test_list_initializer(entries);
