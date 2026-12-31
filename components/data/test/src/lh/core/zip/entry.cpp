/**
 * @file entry.cpp
 * @brief One member of a ZIP archive: accessors, predicates and the CRC check.
 */

#include <gtest/gtest.h>

#include <lh/core/zip/entry.h>
#include <lh/expect/death.h>

#include <string>

namespace
{

/* The check value of CRC-32: the nine bytes "123456789". */
const lh_u32_t check_crc = 0xCBF43926U;

lh_memory_view_t
view_of(const char *text, lh_usize_t size)
{
    lh_memory_view_t view;

    lh_memory_view_set(&view, text, size);
    return view;
}

std::string
text_of(lh_str_view_t view)
{
    const lh_usize_t size = lh_str_view_get_size(&view);

    return size == 0U ? std::string() : std::string(lh_str_view_get_data(&view), size);
}

}

TEST(zip_entry, init_leaves_an_empty_stored_member)
{
    lh_zip_entry_t entry;

    lh_zip_entry_init(&entry);
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "");
    EXPECT_EQ(lh_zip_entry_get_method(&entry), 0U);
    EXPECT_TRUE(lh_zip_entry_is_stored(&entry));
    EXPECT_FALSE(lh_zip_entry_is_deflated(&entry));
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), 0U);
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 0U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 0U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), 0U);
    EXPECT_FALSE(lh_zip_entry_needs_descriptor(&entry));

    const lh_memory_view_t data = lh_zip_entry_get_data(&entry);
    EXPECT_TRUE(lh_memory_view_is_uninitialized(&data));
    EXPECT_EQ(lh_memory_view_get_size(&data), 0U);

    /* The CRC-32 of zero bytes is zero, so an empty stored member that records
       CRC 0 is a valid one; the entry has no state that says nothing was read. */
    EXPECT_TRUE(lh_zip_entry_is_crc_valid(&entry));
}

TEST(zip_entry, accessors_store_what_they_are_given)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set_name(&entry, lh_str_view_lit("a.txt"));
    lh_zip_entry_set_method(&entry, 8U);
    lh_zip_entry_set_crc(&entry, check_crc);
    lh_zip_entry_set_compressed_size(&entry, 11U);
    lh_zip_entry_set_uncompressed_size(&entry, 9U);
    lh_zip_entry_set_local_offset(&entry, 30U);
    lh_zip_entry_set_data(&entry, view_of(text, 9U));
    lh_zip_entry_set_needs_descriptor(&entry, lh_bool_true);

    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_EQ(lh_zip_entry_get_method(&entry), 8U);
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), check_crc);
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 11U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), 30U);
    EXPECT_TRUE(lh_zip_entry_needs_descriptor(&entry));

    const lh_memory_view_t data = lh_zip_entry_get_data(&entry);
    EXPECT_EQ(lh_memory_view_get_size(&data), 9U);

    lh_zip_entry_set(&entry, lh_str_view_lit("b.bin"), 0U, 1U, 2U, 3U, 4U,
                     view_of(text, 9U), lh_bool_false);
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "b.bin");
    EXPECT_EQ(lh_zip_entry_get_method(&entry), 0U);
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), 1U);
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 2U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 3U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), 4U);
    EXPECT_FALSE(lh_zip_entry_needs_descriptor(&entry));
}

TEST(zip_entry, method_predicates_know_stored_deflate_and_nothing_else)
{
    lh_zip_entry_t entry;

    lh_zip_entry_init(&entry);
    EXPECT_TRUE(lh_zip_entry_has_method(&entry, lh_zip_method_stored));
    EXPECT_TRUE(lh_zip_entry_is_stored(&entry));
    EXPECT_FALSE(lh_zip_entry_is_deflated(&entry));

    lh_zip_entry_set_method(&entry, 8U);
    EXPECT_TRUE(lh_zip_entry_has_method(&entry, lh_zip_method_deflate));
    EXPECT_TRUE(lh_zip_entry_is_deflated(&entry));
    EXPECT_FALSE(lh_zip_entry_is_stored(&entry));

    lh_zip_entry_set_method(&entry, 12U);
    EXPECT_FALSE(lh_zip_entry_has_method(&entry, lh_zip_method_stored));
    EXPECT_FALSE(lh_zip_entry_has_method(&entry, lh_zip_method_deflate));
    EXPECT_FALSE(lh_zip_entry_is_stored(&entry));
    EXPECT_FALSE(lh_zip_entry_is_deflated(&entry));
}

TEST(zip_entry, crc_of_a_stored_member_matches)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 0U, check_crc, 9U, 9U, 0U,
                     view_of(text, 9U), lh_bool_false);
    EXPECT_TRUE(lh_zip_entry_is_crc_valid(&entry));
}

TEST(zip_entry, crc_of_a_stored_member_can_be_wrong)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 0U, check_crc + 1U, 9U, 9U, 0U,
                     view_of(text, 9U), lh_bool_false);
    EXPECT_FALSE(lh_zip_entry_is_crc_valid(&entry));
}

TEST(zip_entry, crc_is_not_checked_for_a_deflated_member)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 8U, check_crc, 9U, 9U, 0U,
                     view_of(text, 9U), lh_bool_false);
    EXPECT_FALSE(lh_zip_entry_is_crc_valid(&entry));
}

TEST(zip_entry, crc_is_not_checked_when_a_data_descriptor_holds_it)
{
    const char text[] = "123456789";
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), 0U, check_crc, 9U, 9U, 0U,
                     view_of(text, 9U), lh_bool_true);
    EXPECT_FALSE(lh_zip_entry_is_crc_valid(&entry));
}

TEST(zip_entry, accessors_reject_a_null_entry)
{
    LH_EXPECT_DEATH(lh_zip_entry_get_name(lh_null));
    LH_EXPECT_DEATH(lh_zip_entry_set_crc(lh_null, 1U));
}
