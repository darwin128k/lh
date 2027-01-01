/**
 * @file zip.c
 * @brief Walking the members of an archive held in memory, by either layout.
 */

#include <string.h>

#include <lh/core/zip.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/core/zip/archive.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_void
zip_reads_members_from_a_central_directory(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    const lh_usize_t first_local =
        lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);
    const lh_usize_t second_local =
        lh_test_zip_append_local(&archive, &lh_test_zip_second, LH_TEST_ZIP_SECOND_CRC, 5U, 5U);
    const lh_usize_t directory_offset = archive.size;
    lh_test_zip_append_central(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U,
                               (lh_u32_t)first_local);
    lh_test_zip_append_central(&archive, &lh_test_zip_second, LH_TEST_ZIP_SECOND_CRC, 5U, 5U,
                               (lh_u32_t)second_local);
    const lh_usize_t directory_size = archive.size - directory_offset;
    lh_test_zip_append_eocd(&archive, 2U, directory_size, directory_offset, "");

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open_central(&zip));
    lh_test_check(test, lh_zip_has_central_directory(&zip));
    lh_test_check(test, !lh_zip_has_local_headers(&zip));
    lh_test_check_eq(test, lh_zip_get_cursor(&zip), directory_offset);
    lh_test_check_eq(test, lh_zip_get_remaining(&zip), 2U);

    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check_eq(test, lh_zip_entry_get_method(&entry), 0U);
    lh_test_check(test, lh_zip_entry_is_stored(&entry));
    lh_test_check(test, !lh_zip_entry_is_deflated(&entry));
    lh_test_check(test, !lh_zip_entry_needs_descriptor(&entry));
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), LH_TEST_ZIP_FIRST_CRC);
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), first_local);
    lh_test_check(test, lh_zip_entry_is_crc_valid(&entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");
    lh_test_check_eq(test, lh_zip_get_remaining(&zip), 1U);

    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)),
                            "dir/b.bin");
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), LH_TEST_ZIP_SECOND_CRC);
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 5U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), second_local);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)), "hello");
    lh_test_check_eq(test, lh_zip_get_remaining(&zip), 0U);

    lh_test_check(test, !lh_zip_next(&zip, &entry));
}

lh_void
zip_walks_local_headers_when_there_is_no_central_directory(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);
    lh_test_zip_append_local(&archive, &lh_test_zip_second, LH_TEST_ZIP_SECOND_CRC, 5U, 5U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_check(test, !lh_zip_try_open_central(&zip));
    lh_test_require(test, lh_zip_try_open_local(&zip));
    lh_test_check(test, lh_zip_has_local_headers(&zip));
    lh_test_check(test, !lh_zip_has_central_directory(&zip));
    lh_test_check_eq(test, lh_zip_get_cursor(&zip), 0U);
    lh_test_check_eq(test, lh_zip_get_remaining(&zip), 0U);

    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), LH_TEST_ZIP_FIRST_CRC);
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), 0U);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");

    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)),
                            "dir/b.bin");
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 5U);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)), "hello");

    lh_test_check(test, !lh_zip_next(&zip, &entry));
}

lh_void
zip_open_falls_back_to_local_headers(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open(&zip));
    lh_test_check(test, lh_zip_has_local_headers(&zip));
    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check(test, !lh_zip_next(&zip, &entry));
}

lh_void
zip_a_local_member_whose_sizes_are_in_a_data_descriptor_stops_the_walk(lh_test_t *test)
{
    const lh_test_zip_member_t streamed = {"a.txt", "123456789", 0x0008U};
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &streamed, 0U, 0U, 0U);
    lh_test_zip_append_local(&archive, &lh_test_zip_second, LH_TEST_ZIP_SECOND_CRC, 5U, 5U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    const lh_usize_t data_start = 30U + strlen(streamed.name);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open(&zip));

    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check(test, lh_zip_entry_needs_descriptor(&entry));
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 0U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 0U);
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), 0U);
    lh_test_check(test, !lh_zip_entry_is_crc_valid(&entry));

    /* The member's extent is unknown, so its data runs to the end of the archive. */
    const lh_memory_view_t data = lh_zip_entry_get_data(&entry);
    lh_test_check_eq(test, lh_memory_view_get_size(&data), archive.size - data_start);
    lh_test_check_bytes_eq(test, lh_memory_view_get_begin(&data), "123456789", 9U);

    /* And the walk cannot go on: nothing says where the next header is. */
    lh_test_check(test, !lh_zip_next(&zip, &entry));
}

lh_void
zip_a_central_record_resolves_a_member_that_needs_a_data_descriptor(lh_test_t *test)
{
    const lh_test_zip_member_t streamed = {"a.txt", "123456789", 0x0008U};
    lh_test_block_t archive = {0};
    const lh_usize_t local_offset = lh_test_zip_append_local(&archive, &streamed, 0U, 0U, 0U);
    const lh_usize_t directory_offset = archive.size;
    lh_test_zip_append_central(&archive, &streamed, LH_TEST_ZIP_FIRST_CRC, 9U, 9U,
                               (lh_u32_t)local_offset);
    const lh_usize_t directory_size = archive.size - directory_offset;
    lh_test_zip_append_eocd(&archive, 1U, directory_size, directory_offset, "");

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open(&zip));
    lh_test_require(test, lh_zip_has_central_directory(&zip));

    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check(test, !lh_zip_entry_needs_descriptor(&entry));
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), LH_TEST_ZIP_FIRST_CRC);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");
    lh_test_check(test, lh_zip_entry_is_crc_valid(&entry));
}

lh_void
zip_next_hands_out_nothing_before_an_open_form(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_check_eq(test, lh_zip_get_layout(&zip), lh_zip_layout_none);
    lh_test_check(test, !lh_zip_has_central_directory(&zip));
    lh_test_check(test, !lh_zip_has_local_headers(&zip));
    lh_test_check(test, !lh_zip_next(&zip, &entry));
}

lh_void
zip_next_reports_false_for_a_member_whose_data_runs_past_the_archive(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 100U, 100U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open(&zip));

    lh_zip_entry_init(&entry);
    lh_test_check(test, !lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "");
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 0U);
}

lh_void
zip_next_reports_false_for_a_record_that_is_not_one(lh_test_t *test)
{
    const lh_test_block_t archive = lh_test_block_from_byte(0x41U, 8U);
    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open_local(&zip));
    lh_test_check(test, !lh_zip_next(&zip, &entry));
}

lh_void
zip_open_central_fails_without_an_end_of_central_directory(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;

    lh_zip_init(&zip, view);
    lh_test_check(test, !lh_zip_try_open_central(&zip));
    lh_test_check_eq(test, lh_zip_get_layout(&zip), lh_zip_layout_none);
    lh_test_check_eq(test, lh_zip_get_cursor(&zip), 0U);
}

lh_void
zip_checked_open_forms_die_on_an_archive_they_cannot_open(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_zip_append_local(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 9U, 9U);

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;

    lh_zip_init(&zip, view);
    lh_test_check(test, !lh_zip_try_open_central(&zip));
    lh_test_check_death(test, lh_zip_open_central(&zip));

    /* A view with no bytes behind it cannot be read by either layout. */
    lh_memory_view_t unreadable;
    lh_memory_view_set(&unreadable, lh_null, 4U);

    lh_zip_t broken;
    lh_zip_init(&broken, unreadable);
    lh_test_check(test, !lh_zip_try_open_local(&broken));
    lh_test_check(test, !lh_zip_try_open(&broken));
    lh_test_check_death(test, lh_zip_open_local(&broken));
    lh_test_check_death(test, lh_zip_open(&broken));
}

lh_void
zip_both_layouts_read_a_member_whose_sizes_are_in_a_zip64_extra_field(lh_test_t *test)
{
    lh_test_block_t archive = {0};
    lh_test_block_t extra = lh_test_zip64_extra_of(9U, 9U);
    const lh_usize_t local_offset = lh_test_zip_append_local_with_extra(
        &archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC, 0xFFFFFFFFU, 0xFFFFFFFFU, &extra);
    const lh_usize_t directory_offset = archive.size;

    extra = lh_test_zip64_extra_of(9U, 9U, local_offset);
    lh_test_zip_append_central_with_extra(&archive, &lh_test_zip_first, LH_TEST_ZIP_FIRST_CRC,
                                          0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, &extra);

    const lh_usize_t directory_size = archive.size - directory_offset;

    lh_test_zip_append_eocd(&archive, 1U, directory_size, directory_offset, "");

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    /* By the central directory, whose record defers all three values. */
    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open_central(&zip));
    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), local_offset);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");
    lh_test_check(test, !lh_zip_next(&zip, &entry));

    /* And by the local headers, whose header defers both sizes. */
    lh_zip_init(&zip, view);
    lh_test_require(test, lh_zip_try_open_local(&zip));
    lh_test_require(test, lh_zip_next(&zip, &entry));
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), local_offset);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_data(&entry)),
                            "123456789");
    lh_test_check(test, !lh_zip_next(&zip, &entry));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip, reads_members_from_a_central_directory),
    lh_test_entry_of(zip, walks_local_headers_when_there_is_no_central_directory),
    lh_test_entry_of(zip, open_falls_back_to_local_headers),
    lh_test_entry_of(zip, a_local_member_whose_sizes_are_in_a_data_descriptor_stops_the_walk),
    lh_test_entry_of(zip, a_central_record_resolves_a_member_that_needs_a_data_descriptor),
    lh_test_entry_of(zip, next_hands_out_nothing_before_an_open_form),
    lh_test_entry_of(zip, next_reports_false_for_a_member_whose_data_runs_past_the_archive),
    lh_test_entry_of(zip, next_reports_false_for_a_record_that_is_not_one),
    lh_test_entry_of(zip, open_central_fails_without_an_end_of_central_directory),
    lh_test_entry_of(zip, checked_open_forms_die_on_an_archive_they_cannot_open),
    lh_test_entry_of(zip, both_layouts_read_a_member_whose_sizes_are_in_a_zip64_extra_field),
};

const lh_test_list_t lh_core_zip_tests = lh_test_list_initializer(entries);
