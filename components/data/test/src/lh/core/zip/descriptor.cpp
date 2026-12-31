/**
 * @file descriptor.cpp
 * @brief Reading the data descriptor that follows a member's data.
 */

#include <gtest/gtest.h>

#include <lh/core/zip/descriptor.h>
#include <lh/expect/death.h>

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

/* A data descriptor, with or without the signature in front of it. */
std::vector<lh_byte_t>
descriptor(bool with_signature, lh_u32_t crc, lh_u32_t compressed_size, lh_u32_t uncompressed_size)
{
    std::vector<lh_byte_t> out;

    if (with_signature)
    {
        put32(out, 0x08074B50U);
    }
    put32(out, crc);
    put32(out, compressed_size);
    put32(out, uncompressed_size);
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

TEST(zip_descriptor, reads_a_bare_descriptor)
{
    const std::vector<lh_byte_t> bytes = descriptor(false, 0xCBF43926U, 14U, 9U);
    const lh_memory_view_t view = view_of(bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    ASSERT_TRUE(lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size, &uncompressed_size,
                                           &size));
    EXPECT_EQ(crc, 0xCBF43926U);
    EXPECT_EQ(compressed_size, 14U);
    EXPECT_EQ(uncompressed_size, 9U);
    EXPECT_EQ(size, 12U);
}

TEST(zip_descriptor, reads_a_descriptor_with_its_signature)
{
    const std::vector<lh_byte_t> bytes = descriptor(true, 0x3610A686U, 5U, 5U);
    const lh_memory_view_t view = view_of(bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    ASSERT_TRUE(lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size, &uncompressed_size,
                                           &size));
    EXPECT_EQ(crc, 0x3610A686U);
    EXPECT_EQ(compressed_size, 5U);
    EXPECT_EQ(uncompressed_size, 5U);
    EXPECT_EQ(size, 16U);
}

TEST(zip_descriptor, reads_a_descriptor_after_the_data)
{
    std::vector<lh_byte_t> bytes(9U, 0x41U);
    const std::vector<lh_byte_t> record = descriptor(true, 0xCBF43926U, 9U, 9U);
    bytes.insert(bytes.end(), record.begin(), record.end());

    const lh_memory_view_t view = view_of(bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    ASSERT_TRUE(lh_zip_descriptor_try_read(&view, 9U, &crc, &compressed_size, &uncompressed_size,
                                           &size));
    EXPECT_EQ(crc, 0xCBF43926U);
    EXPECT_EQ(compressed_size, 9U);
    EXPECT_EQ(uncompressed_size, 9U);
    EXPECT_EQ(size, 16U);
}

TEST(zip_descriptor, refuses_a_truncated_descriptor)
{
    const std::vector<lh_byte_t> bytes(11U, 0U);
    const lh_memory_view_t view = view_of(bytes);
    lh_u32_t crc = 7U;
    lh_usize_t compressed_size = 7U;
    lh_usize_t uncompressed_size = 7U;
    lh_usize_t size = 7U;

    EXPECT_FALSE(lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size, &uncompressed_size,
                                            &size));
    EXPECT_EQ(crc, 7U);
    EXPECT_EQ(compressed_size, 7U);
    EXPECT_EQ(uncompressed_size, 7U);
    EXPECT_EQ(size, 7U);
}

TEST(zip_descriptor, refuses_an_offset_past_the_end)
{
    const std::vector<lh_byte_t> bytes = descriptor(false, 1U, 2U, 3U);
    const lh_memory_view_t view = view_of(bytes);
    lh_u32_t crc = 7U;
    lh_usize_t compressed_size = 7U;
    lh_usize_t uncompressed_size = 7U;
    lh_usize_t size = 7U;

    EXPECT_FALSE(lh_zip_descriptor_try_read(&view, 13U, &crc, &compressed_size, &uncompressed_size,
                                            &size));
    EXPECT_EQ(crc, 7U);
    EXPECT_EQ(size, 7U);
}

TEST(zip_descriptor, checked_form_dies_on_a_truncated_descriptor)
{
    const std::vector<lh_byte_t> bytes(11U, 0U);
    const lh_memory_view_t view = view_of(bytes);
    lh_u32_t crc = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t size = 0U;

    EXPECT_FALSE(lh_zip_descriptor_try_read(&view, 0U, &crc, &compressed_size, &uncompressed_size,
                                            &size));
    LH_EXPECT_CHECK_DEATH(
        lh_zip_descriptor_read(&view, 0U, &crc, &compressed_size, &uncompressed_size, &size));
}
