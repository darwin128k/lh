/**
 * @file namestr.cpp
 * @brief Reading the length and the name out of one 140-byte NAMESTR record.
 */

#include <gtest/gtest.h>

#include <lh/core/xpt/namestr.h>
#include <lh/expect/death.h>

#include <string>

namespace
{

/* One NAMESTR record: the length at byte 4, big-endian, and the name at byte
   8, eight bytes padded with spaces. Every other byte is left as a space. */
std::string
record_of(const std::string &name, lh_usize_t length)
{
    std::string record(LH_XPT_NAMESTR_RECORD_SIZE, ' ');
    record[LH_XPT_NAMESTR_LENGTH_OFFSET] = static_cast<char>((length >> 8) & 0xFFU);
    record[LH_XPT_NAMESTR_LENGTH_OFFSET + 1U] = static_cast<char>(length & 0xFFU);

    std::string padded = name;
    padded.resize(LH_XPT_NAMESTR_NAME_SIZE, ' ');
    record.replace(LH_XPT_NAMESTR_NAME_OFFSET, LH_XPT_NAMESTR_NAME_SIZE, padded);

    return record;
}

lh_memory_view_t
view_of(const std::string &bytes)
{
    lh_memory_view_t view;
    lh_memory_view_init(&view, bytes.data(), bytes.size());
    return view;
}

std::string
text_of(lh_str_view_t view)
{
    const lh_usize_t size = lh_str_view_get_size(&view);

    return size == 0U ? std::string() : std::string(lh_str_view_get_data(&view), size);
}

} // namespace

TEST(xpt_namestr_try_get_length, reads_the_field_at_offset_four)
{
    const std::string bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = view_of(bytes);
    lh_usize_t length = 777U;

    ASSERT_TRUE(lh_xpt_namestr_try_get_length(&view, 0U, &length));
    EXPECT_EQ(length, 8U);
}

TEST(xpt_namestr_try_get_length, covers_the_whole_16_bit_range)
{
    const lh_usize_t lengths[] = {0U, 1U, 255U, 256U, 65535U};

    for (const lh_usize_t expected : lengths)
    {
        const std::string bytes = record_of("N", expected);
        const lh_memory_view_t view = view_of(bytes);
        lh_usize_t length = 777U;

        ASSERT_TRUE(lh_xpt_namestr_try_get_length(&view, 0U, &length));
        EXPECT_EQ(length, expected);
    }
}

TEST(xpt_namestr_try_get_length, is_big_endian)
{
    /* 0x01 0x00 is 256 the way the format writes it, and 1 the other way round. */
    std::string bytes = record_of("AGE", 0U);
    bytes[LH_XPT_NAMESTR_LENGTH_OFFSET] = static_cast<char>(0x01);
    bytes[LH_XPT_NAMESTR_LENGTH_OFFSET + 1U] = static_cast<char>(0x00);
    const lh_memory_view_t view = view_of(bytes);
    lh_usize_t length = 0U;

    ASSERT_TRUE(lh_xpt_namestr_try_get_length(&view, 0U, &length));
    EXPECT_EQ(length, 256U);
}

TEST(xpt_namestr_get_length, is_the_checked_form)
{
    const std::string bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_EQ(lh_xpt_namestr_get_length(&view, 0U), 8U);
}

TEST(xpt_namestr_try_get_name, drops_the_padding_and_keeps_inner_spaces)
{
    lh_str_view_t name;

    const std::string short_name = record_of("AGE", 8U);
    const lh_memory_view_t short_view = view_of(short_name);
    ASSERT_TRUE(lh_xpt_namestr_try_get_name(&short_view, 0U, &name));
    EXPECT_EQ(text_of(name), "AGE");

    const std::string inner = record_of("A B", 8U);
    const lh_memory_view_t inner_view = view_of(inner);
    ASSERT_TRUE(lh_xpt_namestr_try_get_name(&inner_view, 0U, &name));
    EXPECT_EQ(text_of(name), "A B");

    const std::string full = record_of("ABCDEFGH", 8U);
    const lh_memory_view_t full_view = view_of(full);
    ASSERT_TRUE(lh_xpt_namestr_try_get_name(&full_view, 0U, &name));
    EXPECT_EQ(text_of(name), "ABCDEFGH");

    const std::string blank = record_of("", 8U);
    const lh_memory_view_t blank_view = view_of(blank);
    ASSERT_TRUE(lh_xpt_namestr_try_get_name(&blank_view, 0U, &name));
    EXPECT_EQ(text_of(name), "");
}

TEST(xpt_namestr_get_name, is_the_checked_form)
{
    const std::string bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_EQ(text_of(lh_xpt_namestr_get_name(&view, 0U)), "AGE");
}

TEST(xpt_namestr_try_get, reads_the_record_at_the_given_offset)
{
    const std::string bytes = record_of("FIRST", 2U) + record_of("SECOND", 4U);
    const lh_memory_view_t view = view_of(bytes);
    lh_str_view_t name;
    lh_usize_t length = 0U;

    ASSERT_TRUE(lh_xpt_namestr_try_get_name(&view, LH_XPT_NAMESTR_RECORD_SIZE, &name));
    EXPECT_EQ(text_of(name), "SECOND");

    ASSERT_TRUE(lh_xpt_namestr_try_get_length(&view, LH_XPT_NAMESTR_RECORD_SIZE, &length));
    EXPECT_EQ(length, 4U);
}

TEST(xpt_namestr_try_get, refuses_a_record_that_runs_past_the_end)
{
    const std::string bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = view_of(bytes);
    lh_usize_t length = 777U;
    lh_str_view_t name = lh_str_view_lit("untouched");

    /* The name field ends 16 bytes into the record, the length field 6. */
    EXPECT_FALSE(lh_xpt_namestr_try_get_name(&view, 125U, &name));
    EXPECT_EQ(text_of(name), "untouched");
    EXPECT_FALSE(lh_xpt_namestr_try_get_length(&view, 135U, &length));
    EXPECT_EQ(length, 777U);

    EXPECT_TRUE(lh_xpt_namestr_try_get_name(&view, 124U, &name));
    EXPECT_TRUE(lh_xpt_namestr_try_get_length(&view, 134U, &length));
}

TEST(xpt_namestr_get, dies_on_a_record_that_runs_past_the_end)
{
    const std::string bytes = record_of("AGE", 8U);
    const lh_memory_view_t view = view_of(bytes);

    LH_EXPECT_CHECK_DEATH(lh_xpt_namestr_get_length(&view, 135U));
    LH_EXPECT_CHECK_DEATH(lh_xpt_namestr_get_name(&view, 125U));
}

TEST(xpt_namestr, refuses_a_null_view)
{
    lh_usize_t length = 0U;
    lh_str_view_t name;

    LH_EXPECT_DEATH(lh_xpt_namestr_try_get_length(nullptr, 0U, &length));
    LH_EXPECT_DEATH(lh_xpt_namestr_try_get_name(nullptr, 0U, &name));
    LH_EXPECT_DEATH(lh_xpt_namestr_get_length(nullptr, 0U));
    LH_EXPECT_DEATH(lh_xpt_namestr_get_name(nullptr, 0U));
}
