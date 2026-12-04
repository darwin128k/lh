/**
 * @file eocd.cpp
 * @brief Finding and reading the end of central directory record.
 */

#include <gtest/gtest.h>

#include <lh/core/zip/eocd.h>
#include <lh/expect/death.h>

#include <string>
#include <vector>

namespace
{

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

/* An end of central directory record: the 22 fixed bytes, then the comment. */
std::vector<lh_byte_t>
eocd_record(lh_u16_t entries, lh_u32_t directory_size, lh_u32_t directory_offset,
            const std::string &comment)
{
    std::vector<lh_byte_t> out;

    put32(out, 0x06054B50U);
    put16(out, 0U);
    put16(out, 0U);
    put16(out, entries);
    put16(out, entries);
    put32(out, directory_size);
    put32(out, directory_offset);
    put16(out, static_cast<lh_u16_t>(comment.size()));
    out.insert(out.end(), comment.begin(), comment.end());
    return out;
}

lh_memory_view_t
view_of(const std::vector<lh_byte_t> &bytes)
{
    lh_memory_view_t view;

    lh_memory_view_set(&view, bytes.data(), bytes.size());
    return view;
}

}

TEST(zip_eocd, reads_a_record_that_ends_the_archive)
{
    const std::vector<lh_byte_t> archive = eocd_record(2U, 96U, 40U, "");
    const lh_memory_view_t view = view_of(archive);
    lh_zip_eocd_t eocd;

    ASSERT_TRUE(lh_zip_eocd_try_find(&view, &eocd));
    EXPECT_EQ(lh_zip_eocd_get_offset(&eocd), 0U);
    EXPECT_EQ(lh_zip_eocd_get_entries(&eocd), 2U);
    EXPECT_EQ(lh_zip_eocd_get_directory_size(&eocd), 96U);
    EXPECT_EQ(lh_zip_eocd_get_directory_offset(&eocd), 40U);
}

TEST(zip_eocd, reads_a_record_in_front_of_its_comment)
{
    const std::vector<lh_byte_t> archive = eocd_record(7U, 12U, 345U, "an archive comment");
    const lh_memory_view_t view = view_of(archive);
    lh_zip_eocd_t eocd;

    ASSERT_TRUE(lh_zip_eocd_try_find(&view, &eocd));
    EXPECT_EQ(lh_zip_eocd_get_offset(&eocd), 0U);
    EXPECT_EQ(lh_zip_eocd_get_entries(&eocd), 7U);
    EXPECT_EQ(lh_zip_eocd_get_directory_size(&eocd), 12U);
    EXPECT_EQ(lh_zip_eocd_get_directory_offset(&eocd), 345U);
}

TEST(zip_eocd, skips_a_signature_whose_comment_length_does_not_fit)
{
    /* The comment opens with a second signature whose comment length field says
       five bytes, while only four follow it: not the record. */
    std::vector<lh_byte_t> archive = eocd_record(1U, 10U, 20U, std::string(22U, 'x'));
    archive[22] = 0x50U;
    archive[23] = 0x4BU;
    archive[24] = 0x05U;
    archive[25] = 0x06U;
    archive[42] = 0x05U;
    archive[43] = 0x00U;

    const lh_memory_view_t view = view_of(archive);
    lh_zip_eocd_t eocd;

    ASSERT_TRUE(lh_zip_eocd_try_find(&view, &eocd));
    EXPECT_EQ(lh_zip_eocd_get_offset(&eocd), 0U);
    EXPECT_EQ(lh_zip_eocd_get_entries(&eocd), 1U);
}

TEST(zip_eocd, reports_no_record_in_a_short_archive)
{
    const std::vector<lh_byte_t> archive(21U, 0U);
    const lh_memory_view_t view = view_of(archive);
    lh_zip_eocd_t eocd;

    lh_zip_eocd_set(&eocd, 7U, 7U, 7U, 7U);
    EXPECT_FALSE(lh_zip_eocd_try_find(&view, &eocd));
    EXPECT_EQ(lh_zip_eocd_get_offset(&eocd), 7U);
    EXPECT_EQ(lh_zip_eocd_get_entries(&eocd), 7U);
}

TEST(zip_eocd, reports_no_record_without_a_signature)
{
    const std::vector<lh_byte_t> archive(64U, 0x11U);
    const lh_memory_view_t view = view_of(archive);
    lh_zip_eocd_t eocd;

    lh_zip_eocd_set(&eocd, 7U, 7U, 7U, 7U);
    EXPECT_FALSE(lh_zip_eocd_try_find(&view, &eocd));
    EXPECT_EQ(lh_zip_eocd_get_offset(&eocd), 7U);
    EXPECT_EQ(lh_zip_eocd_get_directory_size(&eocd), 7U);
    EXPECT_EQ(lh_zip_eocd_get_directory_offset(&eocd), 7U);
}

TEST(zip_eocd, reports_no_record_when_the_comment_length_does_not_fit)
{
    /* The record is complete, but its comment length field claims more bytes than
       the archive holds, so the signature does not name a record. */
    std::vector<lh_byte_t> archive = eocd_record(1U, 10U, 20U, "");
    archive[20] = 0x40U;
    archive[21] = 0x00U;

    const lh_memory_view_t view = view_of(archive);
    lh_zip_eocd_t eocd;

    EXPECT_FALSE(lh_zip_eocd_try_find(&view, &eocd));
}

TEST(zip_eocd, accessors_store_what_they_are_given)
{
    lh_zip_eocd_t eocd;

    lh_zip_eocd_set_offset(&eocd, 1U);
    lh_zip_eocd_set_entries(&eocd, 2U);
    lh_zip_eocd_set_directory_size(&eocd, 3U);
    lh_zip_eocd_set_directory_offset(&eocd, 4U);
    EXPECT_EQ(lh_zip_eocd_get_offset(&eocd), 1U);
    EXPECT_EQ(lh_zip_eocd_get_entries(&eocd), 2U);
    EXPECT_EQ(lh_zip_eocd_get_directory_size(&eocd), 3U);
    EXPECT_EQ(lh_zip_eocd_get_directory_offset(&eocd), 4U);

    lh_zip_eocd_set(&eocd, 10U, 20U, 30U, 40U);
    EXPECT_EQ(lh_zip_eocd_get_offset(&eocd), 10U);
    EXPECT_EQ(lh_zip_eocd_get_entries(&eocd), 20U);
    EXPECT_EQ(lh_zip_eocd_get_directory_size(&eocd), 30U);
    EXPECT_EQ(lh_zip_eocd_get_directory_offset(&eocd), 40U);
}

TEST(zip_eocd, checked_form_dies_without_a_record)
{
    const std::vector<lh_byte_t> archive(64U, 0x11U);
    const lh_memory_view_t view = view_of(archive);
    lh_zip_eocd_t eocd;

    EXPECT_FALSE(lh_zip_eocd_try_find(&view, &eocd));
    LH_EXPECT_CHECK_DEATH(lh_zip_eocd_find(&view, &eocd));
}

TEST(zip_eocd, accessors_reject_a_null_record)
{
    LH_EXPECT_DEATH(lh_zip_eocd_get_offset(lh_null));
    LH_EXPECT_DEATH(lh_zip_eocd_set_entries(lh_null, 1U));
}
