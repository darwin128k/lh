/**
 * @file zip.cpp
 * @brief Walking the members of an archive held in memory, by either layout.
 */

#include <gtest/gtest.h>

#include <lh/core/zip.h>
#include <lh/core/zip/central.h>
#include <lh/core/zip/local.h>
#include <lh/expect/death.h>

#include <string>
#include <vector>

namespace
{

struct member
{
    std::string name;
    std::string data;
    lh_u16_t flags;
};

const member first_member{"a.txt", "123456789", 0U};
const member second_member{"dir/b.bin", "hello", 0U};

/* CRC-32 of the two payloads. */
const lh_u32_t first_crc = 0xCBF43926U;
const lh_u32_t second_crc = 0x3610A686U;

void
put16(std::vector<lh_byte_t> &out, lh_u16_t value)
{
    out.push_back(static_cast<lh_byte_t>(value & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((value >> 8) & 0xFFU));
}

void
put32(std::vector<lh_byte_t> &out, lh_u32_t value)
{
    put16(out, static_cast<lh_u16_t>(value & 0xFFFFU));
    put16(out, static_cast<lh_u16_t>((value >> 16) & 0xFFFFU));
}

void
put64(std::vector<lh_byte_t> &out, lh_u64_t value)
{
    put32(out, static_cast<lh_u32_t>(value & 0xFFFFFFFFU));
    put32(out, static_cast<lh_u32_t>(value >> 32));
}

/* A ZIP64 extra field: the values the record defers, in the order the format fixes. */
std::vector<lh_byte_t>
zip64_extra(const std::vector<lh_u64_t> &values)
{
    std::vector<lh_byte_t> out;
    std::vector<lh_byte_t> payload;

    for (const lh_u64_t value : values)
    {
        put64(payload, value);
    }
    put16(out, 0x0001U);
    put16(out, static_cast<lh_u16_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    return out;
}

/* A local file header and the member's bytes after it; returns the header offset. */
lh_usize_t
append_local_with_extra(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
                        lh_u32_t compressed_size, lh_u32_t uncompressed_size,
                        const std::vector<lh_byte_t> &extra)
{
    const lh_usize_t offset = archive.size();

    put32(archive, 0x04034B50U);
    put16(archive, 20U);
    put16(archive, m.flags);
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, 0U);
    put32(archive, crc);
    put32(archive, compressed_size);
    put32(archive, uncompressed_size);
    put16(archive, static_cast<lh_u16_t>(m.name.size()));
    put16(archive, static_cast<lh_u16_t>(extra.size()));
    archive.insert(archive.end(), m.name.begin(), m.name.end());
    archive.insert(archive.end(), extra.begin(), extra.end());
    archive.insert(archive.end(), m.data.begin(), m.data.end());
    return offset;
}

lh_usize_t
append_local(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
             lh_u32_t compressed_size, lh_u32_t uncompressed_size)
{
    return append_local_with_extra(archive, m, crc, compressed_size, uncompressed_size, {});
}

void
append_central_with_extra(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
                          lh_u32_t compressed_size, lh_u32_t uncompressed_size,
                          lh_u32_t local_offset, const std::vector<lh_byte_t> &extra)
{
    put32(archive, 0x02014B50U);
    put16(archive, 20U);
    put16(archive, 20U);
    put16(archive, m.flags);
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, 0U);
    put32(archive, crc);
    put32(archive, compressed_size);
    put32(archive, uncompressed_size);
    put16(archive, static_cast<lh_u16_t>(m.name.size()));
    put16(archive, static_cast<lh_u16_t>(extra.size()));
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, 0U);
    put32(archive, 0U);
    put32(archive, local_offset);
    archive.insert(archive.end(), m.name.begin(), m.name.end());
    archive.insert(archive.end(), extra.begin(), extra.end());
}

void
append_central(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
               lh_u32_t compressed_size, lh_u32_t uncompressed_size, lh_u32_t local_offset)
{
    append_central_with_extra(archive, m, crc, compressed_size, uncompressed_size, local_offset,
                              {});
}

void
append_eocd(std::vector<lh_byte_t> &archive, lh_u16_t entries, lh_u32_t directory_size,
            lh_u32_t directory_offset)
{
    put32(archive, 0x06054B50U);
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, entries);
    put16(archive, entries);
    put32(archive, directory_size);
    put32(archive, directory_offset);
    put16(archive, 0U);
}

lh_memory_view_t
view_of(const std::vector<lh_byte_t> &bytes)
{
    lh_memory_view_t view;

    lh_memory_view_set(&view, bytes.data(), bytes.size());
    return view;
}

std::string
text_of(lh_str_view_t view)
{
    const lh_usize_t size = lh_str_view_get_size(&view);

    return size == 0U ? std::string() : std::string(lh_str_view_get_data(&view), size);
}

std::string
bytes_of(lh_memory_view_t view)
{
    const lh_usize_t size = lh_memory_view_get_size(&view);

    return size == 0U ? std::string()
                      : std::string(static_cast<const char *>(lh_memory_view_get_begin(&view)),
                                    size);
}

}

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
    LH_EXPECT_CHECK_DEATH(
        lh_zip_local_read(&view, archive.size() + 1U, &entry, &data_offset, &next));
}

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
    LH_EXPECT_CHECK_DEATH(lh_zip_central_read(&view, archive.size(), &entry, &next));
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
