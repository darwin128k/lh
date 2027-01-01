/**
 * @file extra.c
 * @brief Reading the ZIP64 extra field of a record.
 */

#include <lh/core/numeric/fixed/limits.h>
#include <lh/core/size/limits.h>
#include <lh/core/zip/extra.h>
#include <lh/core/zip/format.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/core/zip/archive.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
zip_extra_reads_a_field_that_holds_only_the_sizes(lh_test_t *test)
{
    const lh_test_block_t extra = lh_test_zip64_extra_of(9U, 9U);

    const lh_memory_view_t view = lh_test_block_get_view(&extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    lh_test_require(test,
                    lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_true, lh_bool_false,
                                          &uncompressed_size, &compressed_size, &local_offset));
    lh_test_check_eq(test, uncompressed_size, 9U);
    lh_test_check_eq(test, compressed_size, 9U);

    /* The offset was not asked for, so it is left alone. */
    lh_test_check_eq(test, local_offset, 99U);
}

lh_void
zip_extra_reads_a_field_that_holds_the_sizes_and_the_offset(lh_test_t *test)
{
    const lh_test_block_t extra = lh_test_zip64_extra_of(5U, 7U, 30U);

    const lh_memory_view_t view = lh_test_block_get_view(&extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    lh_test_require(test,
                    lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_true, lh_bool_true,
                                          &uncompressed_size, &compressed_size, &local_offset));
    lh_test_check_eq(test, uncompressed_size, 5U);
    lh_test_check_eq(test, compressed_size, 7U);
    lh_test_check_eq(test, local_offset, 30U);
}

lh_void
zip_extra_skips_the_slot_of_a_field_the_record_does_not_defer(lh_test_t *test)
{
    /* The record states the compressed size itself, so the field holds the
       uncompressed size and the offset of the local file header only. */
    const lh_test_block_t extra = lh_test_zip64_extra_of(5U, 30U);

    const lh_memory_view_t view = lh_test_block_get_view(&extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    lh_test_require(test,
                    lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_false, lh_bool_true,
                                          &uncompressed_size, &compressed_size, &local_offset));
    lh_test_check_eq(test, uncompressed_size, 5U);
    lh_test_check_eq(test, local_offset, 30U);
    lh_test_check_eq(test, compressed_size, 99U);
}

lh_void
zip_extra_succeeds_without_reading_when_no_field_is_asked_for(lh_test_t *test)
{
    /* Not even an empty chain is a failure when the record defers nothing. */
    const lh_test_block_t extra = {0};
    const lh_memory_view_t view = lh_test_block_get_view(&extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    lh_test_check(test, lh_zip_extra_try_read(&view, lh_bool_false, lh_bool_false, lh_bool_false,
                                              &uncompressed_size, &compressed_size, &local_offset));
    lh_test_check_eq(test, uncompressed_size, 99U);
    lh_test_check_eq(test, compressed_size, 99U);
    lh_test_check_eq(test, local_offset, 99U);
}

/* One extra field: a 16-bit id, a 16-bit size, then that many bytes. */
lh_void
append_field(lh_test_block_t *out, lh_u16_t id, lh_test_block_t payload)
{
    lh_test_zip_append_extra(out, id, &payload);
}

lh_void
zip_extra_refuses_a_chain_without_a_zip64_field(lh_test_t *test)
{
    lh_test_block_t extra = {0};
    append_field(&extra, 0x5455U, lh_test_block_of(1U, 2U, 3U));
    append_field(&extra, 0x7875U, lh_test_block_of(4U));

    const lh_memory_view_t view = lh_test_block_get_view(&extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    lh_test_check(test,
                  !lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_false, lh_bool_false,
                                         &uncompressed_size, &compressed_size, &local_offset));
    lh_test_check_eq(test, uncompressed_size, 99U);
    lh_test_check_eq(test, compressed_size, 99U);
    lh_test_check_eq(test, local_offset, 99U);
}

lh_void
zip_extra_refuses_a_field_that_is_shorter_than_the_values_asked_for(lh_test_t *test)
{
    /* One value is there, two are asked for: the second one would be read out of
       the field's own bytes. */
    const lh_test_block_t extra = lh_test_zip64_extra_of(9U);

    const lh_memory_view_t view = lh_test_block_get_view(&extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    lh_test_check(test,
                  !lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_true, lh_bool_false,
                                         &uncompressed_size, &compressed_size, &local_offset));
    lh_test_check_eq(test, uncompressed_size, 99U);
    lh_test_check_eq(test, compressed_size, 99U);
    lh_test_check_eq(test, local_offset, 99U);
}

lh_void
zip_extra_refuses_a_chain_that_breaks(lh_test_t *test)
{
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    /* A header cut short: two bytes of the size field are missing. */
    lh_test_block_t short_header = {0};
    lh_test_zip_put16(&short_header, LH_ZIP_EXTRA_ZIP64_ID);
    lh_test_zip_put16(&short_header, 8U);
    lh_test_block_resize(&short_header, 3U);

    const lh_memory_view_t short_header_view = lh_test_block_get_view(&short_header);
    lh_test_check(test, !lh_zip_extra_try_read(&short_header_view, lh_bool_true, lh_bool_false,
                                               lh_bool_false, &uncompressed_size, &compressed_size,
                                               &local_offset));

    /* A field that says eight bytes and holds four: nothing says where it ends. */
    lh_test_block_t past_the_end = {0};
    lh_test_zip_put16(&past_the_end, LH_ZIP_EXTRA_ZIP64_ID);
    lh_test_zip_put16(&past_the_end, 8U);
    lh_test_zip_put32(&past_the_end, 0U);

    const lh_memory_view_t past_the_end_view = lh_test_block_get_view(&past_the_end);
    lh_test_check(test, !lh_zip_extra_try_read(&past_the_end_view, lh_bool_true, lh_bool_false,
                                               lh_bool_false, &uncompressed_size, &compressed_size,
                                               &local_offset));

    lh_test_check_eq(test, uncompressed_size, 99U);
    lh_test_check_eq(test, compressed_size, 99U);
    lh_test_check_eq(test, local_offset, 99U);
}

lh_void
zip_extra_refuses_a_value_that_does_not_fit_lh_usize_t(lh_test_t *test)
{
    const lh_u64_t limit = (lh_u64_t)LH_USIZE_T_MAX;
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    /* The largest value lh_usize_t can hold is taken as it stands. */
    const lh_test_block_t at_limit = lh_test_zip64_extra_of(limit);

    const lh_memory_view_t at_limit_view = lh_test_block_get_view(&at_limit);
    lh_test_require(test, lh_zip_extra_try_read(&at_limit_view, lh_bool_true, lh_bool_false,
                                                lh_bool_false, &uncompressed_size, &compressed_size,
                                                &local_offset));
    lh_test_check_eq(test, (lh_u64_t)uncompressed_size, limit);

    /* One above it is refused, not truncated. Where lh_usize_t is 64 bits wide
       there is no value above the limit, so there is nothing to refuse there. */
    if (limit == LH_U64_T_MAX)
    {
        return;
    }

    const lh_test_block_t over = lh_test_zip64_extra_of(limit + 1U);

    const lh_memory_view_t over_view = lh_test_block_get_view(&over);
    lh_usize_t untouched = 99U;
    lh_test_check(test,
                  !lh_zip_extra_try_read(&over_view, lh_bool_true, lh_bool_false, lh_bool_false,
                                         &untouched, &compressed_size, &local_offset));
    lh_test_check_eq(test, untouched, 99U);
}

lh_void
zip_extra_checked_form_dies_when_the_field_cannot_be_read(lh_test_t *test)
{
    lh_test_block_t extra = {0};
    append_field(&extra, 0x5455U, lh_test_block_of(1U));

    const lh_memory_view_t view = lh_test_block_get_view(&extra);
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t local_offset = 0U;

    lh_test_check(test,
                  !lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_false, lh_bool_false,
                                         &uncompressed_size, &compressed_size, &local_offset));
    lh_test_check_death(test,
                        lh_zip_extra_read(&view, lh_bool_true, lh_bool_false, lh_bool_false,
                                          &uncompressed_size, &compressed_size, &local_offset));

    /* No argument may be null. */
    lh_test_check_death_of_assert(test, lh_zip_extra_try_read(lh_null, lh_bool_true, lh_bool_false,
                                                              lh_bool_false, &uncompressed_size,
                                                              &compressed_size, &local_offset));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip_extra, reads_a_field_that_holds_only_the_sizes),
    lh_test_entry_of(zip_extra, reads_a_field_that_holds_the_sizes_and_the_offset),
    lh_test_entry_of(zip_extra, skips_the_slot_of_a_field_the_record_does_not_defer),
    lh_test_entry_of(zip_extra, succeeds_without_reading_when_no_field_is_asked_for),
    lh_test_entry_of(zip_extra, refuses_a_chain_without_a_zip64_field),
    lh_test_entry_of(zip_extra, refuses_a_field_that_is_shorter_than_the_values_asked_for),
    lh_test_entry_of(zip_extra, refuses_a_chain_that_breaks),
    lh_test_entry_of(zip_extra, refuses_a_value_that_does_not_fit_lh_usize_t),
    lh_test_entry_of(zip_extra, checked_form_dies_when_the_field_cannot_be_read),
};

const lh_test_list_t lh_core_zip_extra_tests = lh_test_list_initializer(entries);
