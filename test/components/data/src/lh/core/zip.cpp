/**
 * @file zip.cpp
 * @brief Walking the members of an archive held in memory, by either layout.
 */

#include <lh/test/cpp.h>

#include <lh/core/zip.h>
#include <lh/expect/death.h>
#include <lh/test/core/zip/archive.h>

using namespace lh::test::zip;

TEST(zip, reads_members_from_a_central_directory)
{
    std::vector<lh_byte_t> archive;
    const lh_usize_t first_local = append_local(archive, first_member, first_crc, 9U, 9U);
    const lh_usize_t second_local = append_local(archive, second_member, second_crc, 5U, 5U);
    const lh_usize_t directory_offset = archive.size();
    append_central(archive, first_member, first_crc, 9U, 9U, static_cast<lh_u32_t>(first_local));
    append_central(archive, second_member, second_crc, 5U, 5U, static_cast<lh_u32_t>(second_local));
    const lh_usize_t directory_size = archive.size() - directory_offset;
    append_eocd(archive, 2U, static_cast<lh_u32_t>(directory_size),
                static_cast<lh_u32_t>(directory_offset));

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open_central(&zip));
    EXPECT_TRUE(lh_zip_has_central_directory(&zip));
    EXPECT_FALSE(lh_zip_has_local_headers(&zip));
    EXPECT_EQ(lh_zip_get_cursor(&zip), directory_offset);
    EXPECT_EQ(lh_zip_get_remaining(&zip), 2U);

    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_EQ(lh_zip_entry_get_method(&entry), 0U);
    EXPECT_TRUE(lh_zip_entry_is_stored(&entry));
    EXPECT_FALSE(lh_zip_entry_is_deflated(&entry));
    EXPECT_FALSE(lh_zip_entry_needs_descriptor(&entry));
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), first_crc);
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), first_local);
    EXPECT_TRUE(lh_zip_entry_is_crc_valid(&entry));
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");
    EXPECT_EQ(lh_zip_get_remaining(&zip), 1U);

    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "dir/b.bin");
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), second_crc);
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 5U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), second_local);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "hello");
    EXPECT_EQ(lh_zip_get_remaining(&zip), 0U);

    EXPECT_FALSE(lh_zip_next(&zip, &entry));
}

TEST(zip, walks_local_headers_when_there_is_no_central_directory)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 9U, 9U);
    append_local(archive, second_member, second_crc, 5U, 5U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    EXPECT_FALSE(lh_zip_try_open_central(&zip));
    ASSERT_TRUE(lh_zip_try_open_local(&zip));
    EXPECT_TRUE(lh_zip_has_local_headers(&zip));
    EXPECT_FALSE(lh_zip_has_central_directory(&zip));
    EXPECT_EQ(lh_zip_get_cursor(&zip), 0U);
    EXPECT_EQ(lh_zip_get_remaining(&zip), 0U);

    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), first_crc);
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), 0U);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");

    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "dir/b.bin");
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 5U);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "hello");

    EXPECT_FALSE(lh_zip_next(&zip, &entry));
}

TEST(zip, open_falls_back_to_local_headers)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 9U, 9U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open(&zip));
    EXPECT_TRUE(lh_zip_has_local_headers(&zip));
    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_FALSE(lh_zip_next(&zip, &entry));
}

TEST(zip, a_local_member_whose_sizes_are_in_a_data_descriptor_stops_the_walk)
{
    const member streamed{"a.txt", "123456789", 0x0008U};
    std::vector<lh_byte_t> archive;
    append_local(archive, streamed, 0U, 0U, 0U);
    append_local(archive, second_member, second_crc, 5U, 5U);

    const lh_memory_view_t view = view_of(archive);
    const lh_usize_t data_start = 30U + streamed.name.size();
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open(&zip));

    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_TRUE(lh_zip_entry_needs_descriptor(&entry));
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 0U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 0U);
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), 0U);
    EXPECT_FALSE(lh_zip_entry_is_crc_valid(&entry));

    /* The member's extent is unknown, so its data runs to the end of the archive. */
    const lh_memory_view_t data = lh_zip_entry_get_data(&entry);
    EXPECT_EQ(lh_memory_view_get_size(&data), archive.size() - data_start);
    EXPECT_EQ(bytes_of(data).substr(0U, 9U), "123456789");

    /* And the walk cannot go on: nothing says where the next header is. */
    EXPECT_FALSE(lh_zip_next(&zip, &entry));
}

TEST(zip, a_central_record_resolves_a_member_that_needs_a_data_descriptor)
{
    const member streamed{"a.txt", "123456789", 0x0008U};
    std::vector<lh_byte_t> archive;
    const lh_usize_t local_offset = append_local(archive, streamed, 0U, 0U, 0U);
    const lh_usize_t directory_offset = archive.size();
    append_central(archive, streamed, first_crc, 9U, 9U, static_cast<lh_u32_t>(local_offset));
    const lh_usize_t directory_size = archive.size() - directory_offset;
    append_eocd(archive, 1U, static_cast<lh_u32_t>(directory_size),
                static_cast<lh_u32_t>(directory_offset));

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open(&zip));
    ASSERT_TRUE(lh_zip_has_central_directory(&zip));

    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_FALSE(lh_zip_entry_needs_descriptor(&entry));
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_crc(&entry), first_crc);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");
    EXPECT_TRUE(lh_zip_entry_is_crc_valid(&entry));
}

TEST(zip, next_hands_out_nothing_before_an_open_form)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 9U, 9U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    EXPECT_EQ(lh_zip_get_layout(&zip), lh_zip_layout_none);
    EXPECT_FALSE(lh_zip_has_central_directory(&zip));
    EXPECT_FALSE(lh_zip_has_local_headers(&zip));
    EXPECT_FALSE(lh_zip_next(&zip, &entry));
}

TEST(zip, next_reports_false_for_a_member_whose_data_runs_past_the_archive)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 100U, 100U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open(&zip));

    lh_zip_entry_init(&entry);
    EXPECT_FALSE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "");
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 0U);
}

TEST(zip, next_reports_false_for_a_record_that_is_not_one)
{
    const std::vector<lh_byte_t> archive(8U, 0x41U);
    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open_local(&zip));
    EXPECT_FALSE(lh_zip_next(&zip, &entry));
}

TEST(zip, open_central_fails_without_an_end_of_central_directory)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 9U, 9U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;

    lh_zip_init(&zip, view);
    EXPECT_FALSE(lh_zip_try_open_central(&zip));
    EXPECT_EQ(lh_zip_get_layout(&zip), lh_zip_layout_none);
    EXPECT_EQ(lh_zip_get_cursor(&zip), 0U);
}

TEST(zip, checked_open_forms_die_on_an_archive_they_cannot_open)
{
    std::vector<lh_byte_t> archive;
    append_local(archive, first_member, first_crc, 9U, 9U);

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;

    lh_zip_init(&zip, view);
    EXPECT_FALSE(lh_zip_try_open_central(&zip));
    LH_EXPECT_CHECK_DEATH(lh_zip_open_central(&zip));

    /* A view with no bytes behind it cannot be read by either layout. */
    lh_memory_view_t unreadable;
    lh_memory_view_set(&unreadable, lh_null, 4U);

    lh_zip_t broken;
    lh_zip_init(&broken, unreadable);
    EXPECT_FALSE(lh_zip_try_open_local(&broken));
    EXPECT_FALSE(lh_zip_try_open(&broken));
    LH_EXPECT_CHECK_DEATH(lh_zip_open_local(&broken));
    LH_EXPECT_CHECK_DEATH(lh_zip_open(&broken));
}

TEST(zip, both_layouts_read_a_member_whose_sizes_are_in_a_zip64_extra_field)
{
    std::vector<lh_byte_t> archive;
    const lh_usize_t local_offset =
        append_local_with_extra(archive, first_member, first_crc, 0xFFFFFFFFU, 0xFFFFFFFFU,
                                zip64_extra({9U, 9U}));
    const lh_usize_t directory_offset = archive.size();

    append_central_with_extra(archive, first_member, first_crc, 0xFFFFFFFFU, 0xFFFFFFFFU,
                              0xFFFFFFFFU,
                              zip64_extra({9U, 9U, static_cast<lh_u64_t>(local_offset)}));

    const lh_usize_t directory_size = archive.size() - directory_offset;

    append_eocd(archive, 1U, static_cast<lh_u32_t>(directory_size),
                static_cast<lh_u32_t>(directory_offset));

    const lh_memory_view_t view = view_of(archive);
    lh_zip_t zip;
    lh_zip_entry_t entry;

    /* By the central directory, whose record defers all three values. */
    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open_central(&zip));
    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), local_offset);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");
    EXPECT_FALSE(lh_zip_next(&zip, &entry));

    /* And by the local headers, whose header defers both sizes. */
    lh_zip_init(&zip, view);
    ASSERT_TRUE(lh_zip_try_open_local(&zip));
    ASSERT_TRUE(lh_zip_next(&zip, &entry));
    EXPECT_EQ(text_of(lh_zip_entry_get_name(&entry)), "a.txt");
    EXPECT_EQ(lh_zip_entry_get_compressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_uncompressed_size(&entry), 9U);
    EXPECT_EQ(lh_zip_entry_get_local_offset(&entry), local_offset);
    EXPECT_EQ(bytes_of(lh_zip_entry_get_data(&entry)), "123456789");
    EXPECT_FALSE(lh_zip_next(&zip, &entry));
}
