/**
 * @file text.cpp
 * @brief The printable-ASCII test that tells text columns from numeric ones.
 */

#include <gtest/gtest.h>

#include <lh/core/xpt/text.h>
#include <lh/expect/death.h>

#include <string>

namespace
{

lh_memory_view_t
view_of(const std::string &bytes)
{
    lh_memory_view_t view;
    lh_memory_view_init(&view, bytes.data(), bytes.size());
    return view;
}

} // namespace

TEST(xpt_text_is_printable, accepts_the_whole_printable_range)
{
    const std::string bytes = std::string(" ") + "~" + "0" + "a";
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_TRUE(lh_xpt_text_is_printable(&view));
}

TEST(xpt_text_is_printable, accepts_an_empty_cell)
{
    lh_memory_view_t view;
    lh_memory_view_init_empty(&view);

    EXPECT_TRUE(lh_xpt_text_is_printable(&view));
}

TEST(xpt_text_is_printable, refuses_a_byte_below_space_or_above_tilde)
{
    const std::string below = std::string("\x1F", 1);
    const std::string del = std::string("\x7F", 1);
    const std::string high = std::string("\x80", 1);
    const std::string nul = std::string("\x00", 1);
    const lh_memory_view_t below_view = view_of(below);
    const lh_memory_view_t del_view = view_of(del);
    const lh_memory_view_t high_view = view_of(high);
    const lh_memory_view_t nul_view = view_of(nul);

    EXPECT_FALSE(lh_xpt_text_is_printable(&below_view));
    EXPECT_FALSE(lh_xpt_text_is_printable(&del_view));
    EXPECT_FALSE(lh_xpt_text_is_printable(&high_view));
    EXPECT_FALSE(lh_xpt_text_is_printable(&nul_view));
}

TEST(xpt_text_is_printable, finds_one_bad_byte_anywhere_in_a_long_cell)
{
    std::string bytes(96, 'x');
    lh_memory_view_t view = view_of(bytes);
    EXPECT_TRUE(lh_xpt_text_is_printable(&view));

    bytes[1] = '\x1F';
    view = view_of(bytes);
    EXPECT_FALSE(lh_xpt_text_is_printable(&view));

    bytes[1] = 'x';
    bytes[70] = '\x7F';
    view = view_of(bytes);
    EXPECT_FALSE(lh_xpt_text_is_printable(&view));

    bytes[70] = 'x';
    bytes[95] = '\x00';
    view = view_of(bytes);
    EXPECT_FALSE(lh_xpt_text_is_printable(&view));
}

TEST(xpt_text_is_printable, refuses_a_null_view)
{
    LH_EXPECT_DEATH(lh_xpt_text_is_printable(nullptr));
}
