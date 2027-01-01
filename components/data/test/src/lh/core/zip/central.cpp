/**
 * @file central.cpp
 * @brief Reading one central directory record of a ZIP archive.
 */

#include <lh/test/cpp.h>

#include <lh/core/zip/central.h>
#include <lh/expect/death.h>
#include <lh/test/core/zip/archive.h>

using namespace lh::test::zip;

TEST(zip_central, reads_one_record_and_resolves_the_data)
{
    std::vector<lh_byte_t> archive;
    const lh_usize_t local_offset = append_local(archive, first_member, first_crc, 9U, 9U);
    const lh_usize_t directory_offset = archive.size();
    append_central(archive, first_member, first_crc, 9U, 9U, static_cast<lh_u32_t>(local_offset));
    const lh_usize_t directory_size = archive.size() - directory_offset;
    append_eocd(archive, 1U, static_cast<lh_u32_t>(directory_size),
                static_cast<lh_u32_t>(directory_offset));

    const lh_memory_view_t view = view_of(archive);
    lh_zip_entry_t entry;
    lh_usize_t next = 99U;

    ASSERT_TRUE(lh_zip_central_try_read(&view, directory_offset, &entry, &next));
    EXPECT_EQ(next, archive.size() - 22U);
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), local_offset);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");
    EXPECT_FALSE(lh_zip_entry_needs_descriptor(&entry));

    /* A record whose local file header is not there cannot be resolved. */
    std::vector<lh_byte_t> broken = archive;
    broken[directory_offset + 42U] = 0xFFU;
    broken[directory_offset + 43U] = 0xFFU;
    const lh_memory_view_t broken_view = view_of(broken);
    EXPECT_FALSE(lh_zip_central_try_read(&broken_view, directory_offset, &entry, &next));
    EXPECT_EQ(next, archive.size() - 22U);

    EXPECT_FALSE(lh_zip_central_try_read(&view, archive.size(), &entry, &next));
}

TEST(zip_central, reads_a_record_whose_sizes_and_offset_are_in_a_zip64_extra_field)
{
    std::vector<lh_byte_t> archive;

    /* A member in front of it, so that the offset the field holds is not zero. */
    append_local(archive, second_member, second_crc, 5U, 5U);

    const lh_usize_t local_offset = append_local(archive, first_member, first_crc, 9U, 9U);
    const lh_usize_t directory_offset = archive.size();
    const std::vector<lh_byte_t> extra =
        zip64_extra({9U, 9U, static_cast<lh_u64_t>(local_offset)});

    append_central_with_extra(archive, first_member, first_crc, 0xFFFFFFFFU, 0xFFFFFFFFU,
                              0xFFFFFFFFU, extra);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_entry_t entry;
    lh_usize_t next = 99U;

    ASSERT_TRUE(lh_zip_central_try_read(&view, directory_offset, &entry, &next));
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), local_offset);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");
    EXPECT_FALSE(lh_zip_entry_needs_descriptor(&entry));

    /* A record that defers values its extra field does not hold is not a member. */
    const lh_usize_t next_before = next;
    std::vector<lh_byte_t> without_extra;

    append_local(without_extra, first_member, first_crc, 9U, 9U);
    const lh_usize_t without_extra_directory = without_extra.size();
    append_central(without_extra, first_member, first_crc, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU);

    const lh_memory_view_t without_extra_view = view_of(without_extra);
    EXPECT_FALSE(lh_zip_central_try_read(&without_extra_view, without_extra_directory, &entry,
                                         &next));
    EXPECT_EQ(next, next_before);
}

TEST(zip_central, checked_form_dies_when_the_record_cannot_be_read)
{
    std::vector<lh_byte_t> archive;
    const lh_usize_t local_offset = append_local(archive, first_member, first_crc, 9U, 9U);
    const lh_usize_t directory_offset = archive.size();
    append_central(archive, first_member, first_crc, 9U, 9U, static_cast<lh_u32_t>(local_offset));
    const lh_usize_t directory_size = archive.size() - directory_offset;
    append_eocd(archive, 1U, static_cast<lh_u32_t>(directory_size),
                static_cast<lh_u32_t>(directory_offset));

    const lh_memory_view_t view = view_of(archive);
    lh_zip_entry_t entry;
    lh_usize_t next = 0U;

    /* Past the end of the archive there is no record. */
    EXPECT_FALSE(lh_zip_central_try_read(&view, archive.size(), &entry, &next));
    LH_EXPECT_CHECK_DEATH(lh_zip_central_read(&view, archive.size(), &entry, &next));

    /* And bytes that are not a record at all are none either. */
    const std::vector<lh_byte_t> not_a_record(8U, 0x41U);
    const lh_memory_view_t not_a_record_view = view_of(not_a_record);

    EXPECT_FALSE(lh_zip_central_try_read(&not_a_record_view, 0U, &entry, &next));
    LH_EXPECT_CHECK_DEATH(lh_zip_central_read(&not_a_record_view, 0U, &entry, &next));

    /* No argument may be null. */
    LH_EXPECT_DEATH(lh_zip_central_try_read(lh_null, 0U, &entry, &next));
}
