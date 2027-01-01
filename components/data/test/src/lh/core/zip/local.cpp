/**
 * @file local.cpp
 * @brief Reading one local file header of a ZIP archive.
 */

#include <lh/test/cpp.h>

#include <lh/core/zip/local.h>
#include <lh/expect/death.h>
#include <lh/test/core/zip/archive.h>

using namespace lh::test::zip;

TEST(zip_local, reads_one_header_and_its_data)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 9U, 9U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_entry_t entry;
    lh_usize_t data_offset = 99U;
    lh_usize_t next = 99U;

    ASSERT_TRUE(lh_zip_local_try_read(&view, 0U, &entry, &data_offset, &next));
    EXPECT_EQ(data_offset, 30U + first_member.name.size());
    EXPECT_EQ(next, archive.size());
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), first_crc);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");

    /* Past the end of the archive there is no header. */
    EXPECT_FALSE(lh_zip_local_try_read(&view, archive.size() + 1U, &entry, &data_offset, &next));
    EXPECT_EQ(data_offset, 30U + first_member.name.size());
    EXPECT_EQ(next, archive.size());
}

TEST(zip_local, reads_a_header_whose_sizes_are_in_a_zip64_extra_field)
{
    const std::vector<lh_byte_t> extra = zip64_extra({9U, 9U});
    std::vector<lh_byte_t> archive;

    append_local_with_extra(archive, first_member, first_crc, 0xFFFFFFFFU, 0xFFFFFFFFU, extra);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_entry_t entry;
    lh_usize_t data_offset = 99U;
    lh_usize_t next = 99U;

    ASSERT_TRUE(lh_zip_local_try_read(&view, 0U, &entry, &data_offset, &next));
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 9U);
    EXPECT_EQ(data_offset, 30U + first_member.name.size() + extra.size());
    EXPECT_EQ(next, archive.size());
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");
    EXPECT_TRUE(lh_zip_entry_is_crc_valid(&entry));

    /* A header that defers a size its extra field does not hold is not a member. */
    std::vector<lh_byte_t> without_extra;
    append_local(without_extra, first_member, first_crc, 0xFFFFFFFFU, 0xFFFFFFFFU);

    const lh_memory_view_t without_extra_view = view_of(without_extra);
    EXPECT_FALSE(lh_zip_local_try_read(&without_extra_view, 0U, &entry, &data_offset, &next));
    EXPECT_EQ(data_offset, 30U + first_member.name.size() + extra.size());
}

TEST(zip_local, checked_form_dies_when_the_header_cannot_be_read)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 9U, 9U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_entry_t entry;
    lh_usize_t data_offset = 0U;
    lh_usize_t next = 0U;

    /* Past the end of the archive there is no header. */
    EXPECT_FALSE(lh_zip_local_try_read(&view, archive.size() + 1U, &entry, &data_offset, &next));
    LH_EXPECT_CHECK_DEATH(
        lh_zip_local_read(&view, archive.size() + 1U, &entry, &data_offset, &next));

    /* And bytes that are not a header at all are none either. */
    const std::vector<lh_byte_t> not_a_header(8U, 0x41U);
    const lh_memory_view_t not_a_header_view = view_of(not_a_header);

    EXPECT_FALSE(lh_zip_local_try_read(&not_a_header_view, 0U, &entry, &data_offset, &next));
    LH_EXPECT_CHECK_DEATH(
        lh_zip_local_read(&not_a_header_view, 0U, &entry, &data_offset, &next));

    /* No argument may be null. */
    LH_EXPECT_DEATH(lh_zip_local_try_read(lh_null, 0U, &entry, &data_offset, &next));
}
