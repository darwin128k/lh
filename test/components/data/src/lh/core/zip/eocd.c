/**
 * @file eocd.c
 * @brief Finding and reading the end of central directory record.
 */

#include <lh/core/zip/eocd.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/core/zip/archive.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

/* An end of central directory record: the 22 fixed bytes, then the comment. */
lh_test_block_t
eocd_record(lh_u16_t entries, lh_u32_t directory_size, lh_u32_t directory_offset,
            const char *comment)
{
    lh_test_block_t out = {0};

    lh_test_zip_append_eocd(&out, entries, directory_size, directory_offset, comment);
    return out;
}

lh_void
zip_eocd_reads_a_record_that_ends_the_archive(lh_test_t *test)
{
    const lh_test_block_t archive = eocd_record(2U, 96U, 40U, "");
    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;

    lh_test_require(test, lh_zip_eocd_try_find(&view, &eocd));
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 0U);
    lh_test_check_eq(test, lh_zip_eocd_get_entries(&eocd), 2U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_size(&eocd), 96U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_offset(&eocd), 40U);
}

lh_void
zip_eocd_reads_a_record_in_front_of_its_comment(lh_test_t *test)
{
    const lh_test_block_t archive = eocd_record(7U, 12U, 345U, "an archive comment");
    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;

    lh_test_require(test, lh_zip_eocd_try_find(&view, &eocd));
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 0U);
    lh_test_check_eq(test, lh_zip_eocd_get_entries(&eocd), 7U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_size(&eocd), 12U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_offset(&eocd), 345U);
}

lh_void
zip_eocd_skips_a_signature_whose_comment_length_does_not_fit(lh_test_t *test)
{
    /* The comment opens with a second signature whose comment length field says
       five bytes, while only four follow it: not the record. */
    lh_test_block_t archive = eocd_record(1U, 10U, 20U, "xxxxxxxxxxxxxxxxxxxxxx");
    archive.data[22] = 0x50U;
    archive.data[23] = 0x4BU;
    archive.data[24] = 0x05U;
    archive.data[25] = 0x06U;
    archive.data[42] = 0x05U;
    archive.data[43] = 0x00U;

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;

    lh_test_require(test, lh_zip_eocd_try_find(&view, &eocd));
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 0U);
    lh_test_check_eq(test, lh_zip_eocd_get_entries(&eocd), 1U);
}

lh_void
zip_eocd_reports_no_record_in_a_short_archive(lh_test_t *test)
{
    const lh_test_block_t archive = lh_test_block_from_byte(0U, 21U);
    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;

    lh_zip_eocd_set(&eocd, 7U, 7U, 7U, 7U);
    lh_test_check(test, !lh_zip_eocd_try_find(&view, &eocd));
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 7U);
    lh_test_check_eq(test, lh_zip_eocd_get_entries(&eocd), 7U);
}

lh_void
zip_eocd_reports_no_record_without_a_signature(lh_test_t *test)
{
    const lh_test_block_t archive = lh_test_block_from_byte(0x11U, 64U);
    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;

    lh_zip_eocd_set(&eocd, 7U, 7U, 7U, 7U);
    lh_test_check(test, !lh_zip_eocd_try_find(&view, &eocd));
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 7U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_size(&eocd), 7U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_offset(&eocd), 7U);
}

lh_void
zip_eocd_reports_no_record_when_the_comment_length_does_not_fit(lh_test_t *test)
{
    /* The record is complete, but its comment length field claims more bytes than
       the archive holds, so the signature does not name a record. */
    lh_test_block_t archive = eocd_record(1U, 10U, 20U, "");
    archive.data[20] = 0x40U;
    archive.data[21] = 0x00U;

    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;

    lh_test_check(test, !lh_zip_eocd_try_find(&view, &eocd));
}

lh_void
zip_eocd_accessors_store_what_they_are_given(lh_test_t *test)
{
    lh_zip_eocd_t eocd;

    lh_zip_eocd_set_offset(&eocd, 1U);
    lh_zip_eocd_set_entries(&eocd, 2U);
    lh_zip_eocd_set_directory_size(&eocd, 3U);
    lh_zip_eocd_set_directory_offset(&eocd, 4U);
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 1U);
    lh_test_check_eq(test, lh_zip_eocd_get_entries(&eocd), 2U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_size(&eocd), 3U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_offset(&eocd), 4U);

    lh_zip_eocd_set(&eocd, 10U, 20U, 30U, 40U);
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 10U);
    lh_test_check_eq(test, lh_zip_eocd_get_entries(&eocd), 20U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_size(&eocd), 30U);
    lh_test_check_eq(test, lh_zip_eocd_get_directory_offset(&eocd), 40U);
}

lh_void
zip_eocd_checked_form_dies_without_a_record(lh_test_t *test)
{
    const lh_test_block_t archive = lh_test_block_from_byte(0x11U, 64U);
    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;

    lh_test_check(test, !lh_zip_eocd_try_find(&view, &eocd));
    lh_test_check_death(test, lh_zip_eocd_find(&view, &eocd));
}

lh_void
zip_eocd_accessors_reject_a_null_record(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_zip_eocd_get_offset(lh_null));
    lh_test_check_death_of_assert(test, lh_zip_eocd_set_entries(lh_null, 1U));
}

lh_void
zip_eocd_ignores_truncated_signature_at_end_of_comment(lh_test_t *test)
{
    /* A second signature at the exact end cannot contain even the fixed header. */
    const lh_test_block_t archive = eocd_record(1U, 10U, 20U, "PK\x05\x06");
    const lh_memory_view_t view = lh_test_block_get_view(&archive);
    lh_zip_eocd_t eocd;
    lh_test_require(test, lh_zip_eocd_try_find(&view, &eocd));
    lh_test_check_eq(test, lh_zip_eocd_get_offset(&eocd), 0U);
    lh_test_check_eq(test, lh_zip_eocd_get_entries(&eocd), 1U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip_eocd, reads_a_record_that_ends_the_archive),
    lh_test_entry_of(zip_eocd, reads_a_record_in_front_of_its_comment),
    lh_test_entry_of(zip_eocd, skips_a_signature_whose_comment_length_does_not_fit),
    lh_test_entry_of(zip_eocd, ignores_truncated_signature_at_end_of_comment),
    lh_test_entry_of(zip_eocd, reports_no_record_in_a_short_archive),
    lh_test_entry_of(zip_eocd, reports_no_record_without_a_signature),
    lh_test_entry_of(zip_eocd, reports_no_record_when_the_comment_length_does_not_fit),
    lh_test_entry_of(zip_eocd, accessors_store_what_they_are_given),
    lh_test_entry_of(zip_eocd, checked_form_dies_without_a_record),
    lh_test_entry_of(zip_eocd, accessors_reject_a_null_record),
};

const lh_test_list_t lh_core_zip_eocd_tests = lh_test_list_initializer(entries);
