/**
 * @file entry.c
 * @brief One member of a ZIP archive: accessors, predicates and the CRC check.
 */

#include <lh/core/zip/entry.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* The check value of CRC-32: the nine bytes "123456789". */
static const lh_u32_t check_crc = 0xCBF43926U;

lh_memory_view_t
entry_view_of(const char *text, lh_usize_t size)
{
    lh_memory_view_t view;

    lh_memory_view_set(&view, text, size);
    return view;
}

lh_void
zip_entry_init_leaves_an_empty_stored_member(lh_test_t *test)
{
    lh_zip_entry_t entry;

    lh_zip_entry_init(&entry);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "");
    lh_test_check_eq(test, lh_zip_entry_get_method(&entry), 0U);
    lh_test_check(test, lh_zip_entry_is_stored(&entry));
    lh_test_check(test, !lh_zip_entry_is_deflated(&entry));
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), 0U);
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 0U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 0U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), 0U);
    lh_test_check(test, !lh_zip_entry_needs_descriptor(&entry));

    const lh_memory_view_t data = lh_zip_entry_get_data(&entry);
    lh_test_check(test, lh_memory_view_is_uninitialized(&data));
    lh_test_check_eq(test, lh_memory_view_get_size(&data), 0U);

    /* The CRC-32 of zero bytes is zero, so an empty stored member that records
       CRC 0 is a valid one; the entry has no state that says nothing was read. */
    lh_test_check(test, lh_zip_entry_is_crc_valid(&entry));
}

lh_void
zip_entry_accessors_store_what_they_are_given(lh_test_t *test)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set_name(&entry, lh_str_view_lit("a.txt"));
    lh_zip_entry_set_method(&entry, 8U);
    lh_zip_entry_set_crc(&entry, check_crc);
    lh_zip_entry_set_compressed_size(&entry, 11U);
    lh_zip_entry_set_uncompressed_size(&entry, 9U);
    lh_zip_entry_set_local_offset(&entry, 30U);
    lh_zip_entry_set_data(&entry, entry_view_of(text, 9U));
    lh_zip_entry_set_needs_descriptor(&entry, lh_bool_true);

    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "a.txt");
    lh_test_check_eq(test, lh_zip_entry_get_method(&entry), 8U);
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), check_crc);
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 11U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 9U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), 30U);
    lh_test_check(test, lh_zip_entry_needs_descriptor(&entry));

    const lh_memory_view_t data = lh_zip_entry_get_data(&entry);
    lh_test_check_eq(test, lh_memory_view_get_size(&data), 9U);

    lh_zip_entry_set(&entry, lh_str_view_lit("b.bin"), 0U, 1U, 2U, 3U, 4U, entry_view_of(text, 9U),
                     lh_bool_false);
    lh_test_check_string_eq(test, lh_test_string_from_view(lh_zip_entry_get_name(&entry)), "b.bin");
    lh_test_check_eq(test, lh_zip_entry_get_method(&entry), 0U);
    lh_test_check_eq(test, lh_zip_entry_get_crc(&entry), 1U);
    lh_test_check_eq(test, lh_zip_entry_get_compressed_size(&entry), 2U);
    lh_test_check_eq(test, lh_zip_entry_get_uncompressed_size(&entry), 3U);
    lh_test_check_eq(test, lh_zip_entry_get_local_offset(&entry), 4U);
    lh_test_check(test, !lh_zip_entry_needs_descriptor(&entry));
}

lh_void
zip_entry_method_predicates_know_stored_deflate_and_nothing_else(lh_test_t *test)
{
    lh_zip_entry_t entry;

    lh_zip_entry_init(&entry);
    lh_test_check(test, lh_zip_entry_has_method(&entry, lh_zip_method_stored));
    lh_test_check(test, lh_zip_entry_is_stored(&entry));
    lh_test_check(test, !lh_zip_entry_is_deflated(&entry));

    lh_zip_entry_set_method(&entry, 8U);
    lh_test_check(test, lh_zip_entry_has_method(&entry, lh_zip_method_deflate));
    lh_test_check(test, lh_zip_entry_is_deflated(&entry));
    lh_test_check(test, !lh_zip_entry_is_stored(&entry));

    lh_zip_entry_set_method(&entry, 12U);
    lh_test_check(test, !lh_zip_entry_has_method(&entry, lh_zip_method_stored));
    lh_test_check(test, !lh_zip_entry_has_method(&entry, lh_zip_method_deflate));
    lh_test_check(test, !lh_zip_entry_is_stored(&entry));
    lh_test_check(test, !lh_zip_entry_is_deflated(&entry));
}

lh_void
zip_entry_crc_of_a_stored_member_matches(lh_test_t *test)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 0U, check_crc, 9U, 9U, 0U,
                     entry_view_of(text, 9U), lh_bool_false);
    lh_test_check(test, lh_zip_entry_is_crc_valid(&entry));
}

lh_void
zip_entry_crc_of_a_stored_member_can_be_wrong(lh_test_t *test)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 0U, check_crc + 1U, 9U, 9U, 0U,
                     entry_view_of(text, 9U), lh_bool_false);
    lh_test_check(test, !lh_zip_entry_is_crc_valid(&entry));
}

lh_void
zip_entry_crc_is_not_checked_for_a_deflated_member(lh_test_t *test)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 8U, check_crc, 9U, 9U, 0U,
                     entry_view_of(text, 9U), lh_bool_false);
    lh_test_check(test, !lh_zip_entry_is_crc_valid(&entry));
}

lh_void
zip_entry_crc_is_not_checked_when_a_data_descriptor_holds_it(lh_test_t *test)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 0U, check_crc, 9U, 9U, 0U,
                     entry_view_of(text, 9U), lh_bool_true);
    lh_test_check(test, !lh_zip_entry_is_crc_valid(&entry));
}

lh_void
zip_entry_accessors_reject_a_null_entry(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_zip_entry_get_name(lh_null));
    lh_test_check_death_of_assert(test, lh_zip_entry_set_crc(lh_null, 1U));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(zip_entry, init_leaves_an_empty_stored_member),
    lh_test_entry_of(zip_entry, accessors_store_what_they_are_given),
    lh_test_entry_of(zip_entry, method_predicates_know_stored_deflate_and_nothing_else),
    lh_test_entry_of(zip_entry, crc_of_a_stored_member_matches),
    lh_test_entry_of(zip_entry, crc_of_a_stored_member_can_be_wrong),
    lh_test_entry_of(zip_entry, crc_is_not_checked_for_a_deflated_member),
    lh_test_entry_of(zip_entry, crc_is_not_checked_when_a_data_descriptor_holds_it),
    lh_test_entry_of(zip_entry, accessors_reject_a_null_entry),
};

const lh_test_list_t lh_core_zip_entry_tests = lh_test_list_initializer(entries);
