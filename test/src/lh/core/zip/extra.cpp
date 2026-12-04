/**
 * @file extra.cpp
 * @brief Reading the ZIP64 extra field of a record.
 */

#include <gtest/gtest.h>

#include <lh/core/numeric/fixed/limits.h>
#include <lh/core/size/limits.h>
#include <lh/core/zip/extra.h>
#include <lh/core/zip/format.h>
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
    put16(out, static_cast<lh_u16_t>(value >> 16));
}

void
put64(std::vector<lh_byte_t> &out, lh_u64_t value)
{
    put32(out, static_cast<lh_u32_t>(value & 0xFFFFFFFFU));
    put32(out, static_cast<lh_u32_t>(value >> 32));
}

/* One extra field: a 16-bit id, a 16-bit size, then that many bytes. */
void
append_field(std::vector<lh_byte_t> &out, lh_u16_t id, const std::vector<lh_byte_t> &payload)
{
    put16(out, id);
    put16(out, static_cast<lh_u16_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
}

/* The ZIP64 field: the values the record defers, in the order the format fixes. */
void
append_zip64(std::vector<lh_byte_t> &out, const std::vector<lh_u64_t> &values)
{
    std::vector<lh_byte_t> payload;

    for (const lh_u64_t value : values)
    {
        put64(payload, value);
    }
    append_field(out, LH_ZIP_EXTRA_ZIP64_ID, payload);
}

lh_memory_view_t
view_of(const std::vector<lh_byte_t> &bytes)
{
    lh_memory_view_t view;

    lh_memory_view_set(&view, bytes.data(), bytes.size());
    return view;
}

}

TEST(zip_extra, reads_a_field_that_holds_only_the_sizes)
{
    std::vector<lh_byte_t> extra;
    append_zip64(extra, {9U, 9U});

    const lh_memory_view_t view = view_of(extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    ASSERT_TRUE(lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_true, lh_bool_false,
                                      &uncompressed_size, &compressed_size, &local_offset));
    EXPECT_EQ(uncompressed_size, 9U);
    EXPECT_EQ(compressed_size, 9U);

    /* The offset was not asked for, so it is left alone. */
    EXPECT_EQ(local_offset, 99U);
}

TEST(zip_extra, reads_a_field_that_holds_the_sizes_and_the_offset)
{
    std::vector<lh_byte_t> extra;
    append_zip64(extra, {5U, 7U, 30U});

    const lh_memory_view_t view = view_of(extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    ASSERT_TRUE(lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_true, lh_bool_true,
                                      &uncompressed_size, &compressed_size, &local_offset));
    EXPECT_EQ(uncompressed_size, 5U);
    EXPECT_EQ(compressed_size, 7U);
    EXPECT_EQ(local_offset, 30U);
}

TEST(zip_extra, skips_the_slot_of_a_field_the_record_does_not_defer)
{
    /* The record states the compressed size itself, so the field holds the
       uncompressed size and the offset of the local file header only. */
    std::vector<lh_byte_t> extra;
    append_zip64(extra, {5U, 30U});

    const lh_memory_view_t view = view_of(extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    ASSERT_TRUE(lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_false, lh_bool_true,
                                      &uncompressed_size, &compressed_size, &local_offset));
    EXPECT_EQ(uncompressed_size, 5U);
    EXPECT_EQ(local_offset, 30U);
    EXPECT_EQ(compressed_size, 99U);
}

TEST(zip_extra, succeeds_without_reading_when_no_field_is_asked_for)
{
    /* Not even an empty chain is a failure when the record defers nothing. */
    const std::vector<lh_byte_t> extra;
    const lh_memory_view_t view = view_of(extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    EXPECT_TRUE(lh_zip_extra_try_read(&view, lh_bool_false, lh_bool_false, lh_bool_false,
                                      &uncompressed_size, &compressed_size, &local_offset));
    EXPECT_EQ(uncompressed_size, 99U);
    EXPECT_EQ(compressed_size, 99U);
    EXPECT_EQ(local_offset, 99U);
}

TEST(zip_extra, refuses_a_chain_without_a_zip64_field)
{
    std::vector<lh_byte_t> extra;
    append_field(extra, 0x5455U, {1U, 2U, 3U});
    append_field(extra, 0x7875U, {4U});

    const lh_memory_view_t view = view_of(extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    EXPECT_FALSE(lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_false, lh_bool_false,
                                       &uncompressed_size, &compressed_size, &local_offset));
    EXPECT_EQ(uncompressed_size, 99U);
    EXPECT_EQ(compressed_size, 99U);
    EXPECT_EQ(local_offset, 99U);
}

TEST(zip_extra, refuses_a_field_that_is_shorter_than_the_values_asked_for)
{
    /* One value is there, two are asked for: the second one would be read out of
       the field's own bytes. */
    std::vector<lh_byte_t> extra;
    append_zip64(extra, {9U});

    const lh_memory_view_t view = view_of(extra);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    EXPECT_FALSE(lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_true, lh_bool_false,
                                       &uncompressed_size, &compressed_size, &local_offset));
    EXPECT_EQ(uncompressed_size, 99U);
    EXPECT_EQ(compressed_size, 99U);
    EXPECT_EQ(local_offset, 99U);
}

TEST(zip_extra, refuses_a_chain_that_breaks)
{
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    /* A header cut short: two bytes of the size field are missing. */
    std::vector<lh_byte_t> short_header;
    put16(short_header, LH_ZIP_EXTRA_ZIP64_ID);
    put16(short_header, 8U);
    short_header.resize(3U);

    const lh_memory_view_t short_header_view = view_of(short_header);
    EXPECT_FALSE(lh_zip_extra_try_read(&short_header_view, lh_bool_true, lh_bool_false,
                                       lh_bool_false, &uncompressed_size, &compressed_size,
                                       &local_offset));

    /* A field that says eight bytes and holds four: nothing says where it ends. */
    std::vector<lh_byte_t> past_the_end;
    put16(past_the_end, LH_ZIP_EXTRA_ZIP64_ID);
    put16(past_the_end, 8U);
    put32(past_the_end, 0U);

    const lh_memory_view_t past_the_end_view = view_of(past_the_end);
    EXPECT_FALSE(lh_zip_extra_try_read(&past_the_end_view, lh_bool_true, lh_bool_false,
                                       lh_bool_false, &uncompressed_size, &compressed_size,
                                       &local_offset));

    EXPECT_EQ(uncompressed_size, 99U);
    EXPECT_EQ(compressed_size, 99U);
    EXPECT_EQ(local_offset, 99U);
}

TEST(zip_extra, refuses_a_value_that_does_not_fit_lh_usize_t)
{
    const lh_u64_t limit = static_cast<lh_u64_t>(LH_USIZE_T_MAX);
    lh_usize_t uncompressed_size = 99U;
    lh_usize_t compressed_size = 99U;
    lh_usize_t local_offset = 99U;

    /* The largest value lh_usize_t can hold is taken as it stands. */
    std::vector<lh_byte_t> at_limit;
    append_zip64(at_limit, {limit});

    const lh_memory_view_t at_limit_view = view_of(at_limit);
    ASSERT_TRUE(lh_zip_extra_try_read(&at_limit_view, lh_bool_true, lh_bool_false, lh_bool_false,
                                      &uncompressed_size, &compressed_size, &local_offset));
    EXPECT_EQ(static_cast<lh_u64_t>(uncompressed_size), limit);

    /* One above it is refused, not truncated. Where lh_usize_t is 64 bits wide
       there is no value above the limit, so there is nothing to refuse there. */
    if (limit == LH_U64_T_MAX)
    {
        return;
    }

    std::vector<lh_byte_t> over;
    append_zip64(over, {limit + 1U});

    const lh_memory_view_t over_view = view_of(over);
    lh_usize_t untouched = 99U;
    EXPECT_FALSE(lh_zip_extra_try_read(&over_view, lh_bool_true, lh_bool_false, lh_bool_false,
                                       &untouched, &compressed_size, &local_offset));
    EXPECT_EQ(untouched, 99U);
}

TEST(zip_extra, checked_form_dies_when_the_field_cannot_be_read)
{
    std::vector<lh_byte_t> extra;
    append_field(extra, 0x5455U, {1U});

    const lh_memory_view_t view = view_of(extra);
    lh_usize_t uncompressed_size = 0U;
    lh_usize_t compressed_size = 0U;
    lh_usize_t local_offset = 0U;

    EXPECT_FALSE(lh_zip_extra_try_read(&view, lh_bool_true, lh_bool_false, lh_bool_false,
                                       &uncompressed_size, &compressed_size, &local_offset));
    LH_EXPECT_CHECK_DEATH(lh_zip_extra_read(&view, lh_bool_true, lh_bool_false, lh_bool_false,
                                            &uncompressed_size, &compressed_size,
                                            &local_offset));

    /* No argument may be null. */
    LH_EXPECT_DEATH(lh_zip_extra_try_read(lh_null, lh_bool_true, lh_bool_false, lh_bool_false,
                                          &uncompressed_size, &compressed_size, &local_offset));
}
