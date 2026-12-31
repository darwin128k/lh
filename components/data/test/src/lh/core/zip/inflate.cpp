/**
 * @file inflate.cpp
 * @brief Decompressing one member of a ZIP archive into caller-owned bytes.
 */

#include <gtest/gtest.h>

#include <lh/core/zip/inflate.h>
#include <lh/expect/death.h>

#include <string>
#include <vector>

namespace
{

/* The check value of CRC-32: the nine bytes "123456789". */
const lh_u32_t check_crc = 0xCBF43926U;

const std::string payload = "123456789";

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

/* A raw DEFLATE stream of one stored block: the block header, LEN, NLEN, payload. */
std::vector<lh_byte_t>
stored_deflate(const std::string &text)
{
    std::vector<lh_byte_t> out;

    out.push_back(0x01U);
    put16(out, static_cast<lh_u16_t>(text.size()));
    put16(out, static_cast<lh_u16_t>(~static_cast<lh_u32_t>(text.size()) & 0xFFFFU));
    out.insert(out.end(), text.begin(), text.end());
    return out;
}

/* A data descriptor with its signature in front of it. */
std::vector<lh_byte_t>
descriptor(lh_u32_t crc, lh_u32_t compressed_size, lh_u32_t uncompressed_size)
{
    std::vector<lh_byte_t> out;

    put32(out, 0x08074B50U);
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

lh_zip_entry_t
make_entry(const std::vector<lh_byte_t> &bytes, lh_u16_t method, lh_u32_t crc,
           lh_usize_t compressed_size, lh_usize_t uncompressed_size,
           lh_bool_t needs_descriptor)
{
    lh_zip_entry_t entry;

    lh_zip_entry_set(&entry, lh_str_view_lit("a.txt"), method, crc, compressed_size,
                     uncompressed_size, 0U, view_of(bytes), needs_descriptor);
    return entry;
}

std::string
bytes_of(const std::vector<lh_byte_t> &bytes, lh_usize_t size)
{
    return std::string(reinterpret_cast<const char *>(bytes.data()), size);
}

}

TEST(zip_inflate, copies_a_stored_member)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t entry = make_entry(raw, 0U, check_crc, 9U, 9U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    ASSERT_TRUE(lh_zip_inflate_try_data(&entry, out.data(), out.size(), &consumed, &written));
    EXPECT_EQ(consumed, 9U);
    EXPECT_EQ(written, 9U);
    EXPECT_EQ(bytes_of(out, written), payload);
}

TEST(zip_inflate, refuses_a_stored_member_that_does_not_fit)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t entry = make_entry(raw, 0U, check_crc, 9U, 9U, lh_bool_false);
    std::vector<lh_byte_t> out(4U, 0U);
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    EXPECT_FALSE(lh_zip_inflate_try_data(&entry, out.data(), out.size(), &consumed, &written));
    EXPECT_EQ(consumed, 99U);
    EXPECT_EQ(written, 99U);
}

TEST(zip_inflate, decodes_a_deflated_member)
{
    const std::vector<lh_byte_t> stream = stored_deflate(payload);
    const lh_zip_entry_t entry =
        make_entry(stream, 8U, check_crc, stream.size(), 9U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    ASSERT_TRUE(lh_zip_inflate_try_data(&entry, out.data(), out.size(), &consumed, &written));
    EXPECT_EQ(consumed, stream.size());
    EXPECT_EQ(written, 9U);
    EXPECT_EQ(bytes_of(out, written), payload);
}

TEST(zip_inflate, refuses_a_method_it_does_not_know)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t entry = make_entry(raw, 12U, check_crc, 9U, 9U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    EXPECT_FALSE(lh_zip_inflate_try_data(&entry, out.data(), out.size(), &consumed, &written));
}

TEST(zip_inflate, refuses_a_stored_member_whose_extent_is_unknown)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t entry = make_entry(raw, 0U, check_crc, 0U, 0U, lh_bool_true);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t consumed = 99U;
    lh_usize_t written = 99U;

    EXPECT_FALSE(lh_zip_inflate_try_data(&entry, out.data(), out.size(), &consumed, &written));
}

TEST(zip_inflate, verifies_a_stored_member_against_the_record)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t entry = make_entry(raw, 0U, check_crc, 9U, 9U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t written = 99U;

    ASSERT_TRUE(lh_zip_inflate_try_entry(&entry, out.data(), out.size(), &written));
    EXPECT_EQ(written, 9U);
    EXPECT_EQ(bytes_of(out, written), payload);
}

TEST(zip_inflate, verifies_a_deflated_member_against_the_record)
{
    const std::vector<lh_byte_t> stream = stored_deflate(payload);
    const lh_zip_entry_t entry =
        make_entry(stream, 8U, check_crc, stream.size(), 9U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t written = 99U;

    ASSERT_TRUE(lh_zip_inflate_try_entry(&entry, out.data(), out.size(), &written));
    EXPECT_EQ(written, 9U);
    EXPECT_EQ(bytes_of(out, written), payload);
}

TEST(zip_inflate, refuses_a_member_whose_crc_does_not_match)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t entry = make_entry(raw, 0U, check_crc + 1U, 9U, 9U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t written = 99U;

    EXPECT_FALSE(lh_zip_inflate_try_entry(&entry, out.data(), out.size(), &written));
    EXPECT_EQ(written, 99U);
}

TEST(zip_inflate, refuses_a_member_whose_size_does_not_match)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t entry = make_entry(raw, 0U, check_crc, 9U, 10U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t written = 99U;

    EXPECT_FALSE(lh_zip_inflate_try_entry(&entry, out.data(), out.size(), &written));
    EXPECT_EQ(written, 99U);
}

TEST(zip_inflate, verifies_a_member_against_its_data_descriptor)
{
    std::vector<lh_byte_t> bytes = stored_deflate(payload);
    const lh_usize_t compressed_size = bytes.size();
    const std::vector<lh_byte_t> record =
        descriptor(check_crc, static_cast<lh_u32_t>(compressed_size), 9U);
    bytes.insert(bytes.end(), record.begin(), record.end());

    /* The record has no sizes of its own: the descriptor after the data has them. */
    const lh_zip_entry_t entry = make_entry(bytes, 8U, 0U, 0U, 0U, lh_bool_true);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t written = 99U;

    ASSERT_TRUE(lh_zip_inflate_try_entry(&entry, out.data(), out.size(), &written));
    EXPECT_EQ(written, 9U);
    EXPECT_EQ(bytes_of(out, written), payload);
}

TEST(zip_inflate, refuses_a_member_without_the_data_descriptor_it_needs)
{
    const std::vector<lh_byte_t> stream = stored_deflate(payload);
    const lh_zip_entry_t entry = make_entry(stream, 8U, 0U, 0U, 0U, lh_bool_true);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t written = 99U;

    EXPECT_FALSE(lh_zip_inflate_try_entry(&entry, out.data(), out.size(), &written));
    EXPECT_EQ(written, 99U);
}

TEST(zip_inflate, checked_forms_die_on_a_member_they_cannot_read)
{
    const std::vector<lh_byte_t> raw(payload.begin(), payload.end());
    const lh_zip_entry_t unknown = make_entry(raw, 12U, check_crc, 9U, 9U, lh_bool_false);
    const lh_zip_entry_t wrong_crc = make_entry(raw, 0U, check_crc + 1U, 9U, 9U, lh_bool_false);
    std::vector<lh_byte_t> out(16U, 0U);
    lh_usize_t consumed = 0U;
    lh_usize_t written = 0U;

    EXPECT_FALSE(lh_zip_inflate_try_data(&unknown, out.data(), out.size(), &consumed, &written));
    LH_EXPECT_CHECK_DEATH(
        lh_zip_inflate_data(&unknown, out.data(), out.size(), &consumed, &written));

    EXPECT_FALSE(lh_zip_inflate_try_entry(&wrong_crc, out.data(), out.size(), &written));
    LH_EXPECT_CHECK_DEATH(lh_zip_inflate_entry(&wrong_crc, out.data(), out.size(), &written));
}
