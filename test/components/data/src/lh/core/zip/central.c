/**
 * @file central.c
 * @brief Reading one central directory record of a ZIP archive.
 */

#include <lh/core/zip/central.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/core/zip/archive.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
zip_central_reads_one_record_and_resolves_the_data(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    const lh_usize_t local_offset =
        lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);
    const lh_usize_t directory_offset = archive.size;
    lh_test_zip_append_central(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U,
                               (lh_u32_t)local_offset);
    const lh_usize_t directory_size = archive.size - directory_offset;
    lh_test_zip_append_eocd(&archive, 1U, directory_size, directory_offset, "");

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_entry_t entry;
    lh_usize_t next = 99U;

    lh_test_require(test, lh_zip_central_try_read(&view, directory_offset, &entry, &next));
    lh_test_check_eq(test, next, archive.size - 22U);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), local_offset);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");
    lh_test_check(test, !lh_zip_entry_needs_descriptor(&entry));

    /* A record whose local file header is not there cannot be resolved. */
    lh_test_block_t broken = archive;
    broken.data[directory_offset + 42U] = 0xFFU;
    broken.data[directory_offset + 43U] = 0xFFU;
    const lh_memory_view_t broken_view = lh_test_block_get_view(&broken);
    lh_test_check(test, !lh_zip_central_try_read(&broken_view, directory_offset, &entry, &next));
    lh_test_check_eq(test, next, archive.size - 22U);

    lh_test_check(test, !lh_zip_central_try_read(&view, archive.size, &entry, &next));
}

lh_void
zip_central_reads_a_record_whose_sizes_and_offset_are_in_a_zip64_extra_field(lh_test_t *test)
{
    lh_test_block_t archive = {0};

    /* A member in front of it, so that the offset the field holds is not zero. */
    lh_test_zip_append_local(&archive, &lh_test_zip_second, LH_TEST_ZIP_SECOND_CRC, 5U, 5U);

    const lh_usize_t local_offset =
        lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);
    const lh_usize_t directory_offset = archive.size;
    const lh_test_block_t extra = lh_test_zip64_extra_of(9U, 9U, local_offset);

    lh_test_zip_append_central_with_extra(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC,
                                          0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, &extra);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_entry_t entry;
    lh_usize_t next = 99U;

    lh_test_require(test, lh_zip_central_try_read(&view, directory_offset, &entry, &next));
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), local_offset);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");
    lh_test_check(test, !lh_zip_entry_needs_descriptor(&entry));

    /* A record that defers values its extra field does not hold is not a member. */
    const lh_usize_t next_before = next;
    lh_test_block_t without_extra = {0};

    lh_test_zip_append_local(&without_extra, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);
    const lh_usize_t without_extra_directory = without_extra.size;
    lh_test_zip_append_central(&without_extra, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC,
                               0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU);

    const lh_memory_view_t without_extra_view = lh_test_block_get_view(&without_extra);
    lh_test_check(test, !lh_zip_central_try_read(&without_extra_view, without_extra_directory,
                                                 &entry, &next));
    lh_test_check_eq(test, next, next_before);
}

lh_void
zip_central_checked_form_dies_when_the_record_cannot_be_read(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    const lh_usize_t local_offset =
        lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);
    const lh_usize_t directory_offset = archive.size;
    lh_test_zip_append_central(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U,
                               (lh_u32_t)local_offset);
    const lh_usize_t directory_size = archive.size - directory_offset;
    lh_test_zip_append_eocd(&archive, 1U, directory_size, directory_offset, "");

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_entry_t entry;
    lh_usize_t next = 0U;

    /* Past the end of the archive there is no record. */
    lh_test_check(test, !lh_zip_central_try_read(&view, archive.size, &entry, &next));
    lh_test_check_death(test, lh_zip_central_read(&view, archive.size, &entry, &next));

    /* And bytes that are not a record at all are none either. */
    const lh_test_block_t not_a_record = lh_test_block_from_byte(0x41U, 8U);
    const lh_memory_view_t not_a_record_view = lh_test_block_get_view(&not_a_record);

    lh_test_check(test, !lh_zip_central_try_read(&not_a_record_view, 0U, &entry, &next));
    lh_test_check_death(test, lh_zip_central_read(&not_a_record_view, 0U, &entry, &next));

    /* No argument may be null. */
    lh_test_check_death_of_assert(test, lh_zip_central_try_read(lh_null, 0U, &entry, &next));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip_central, reads_one_record_and_resolves_the_data),
    lh_test_entry_of(zip_central, reads_a_record_whose_sizes_and_offset_are_in_a_zip64_extra_field),
    lh_test_entry_of(zip_central, checked_form_dies_when_the_record_cannot_be_read),
};

const lh_test_list_t lh_core_zip_central_tests = lh_test_list_initializer(entries);
