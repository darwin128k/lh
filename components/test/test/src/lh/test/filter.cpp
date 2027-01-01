/**
 * @file filter.cpp
 * @brief Full names and patterns.
 */

#include <gtest/gtest.h>

#include <lh/test/entry/initializer.h>
#include <lh/test/filter.h>

namespace
{

bool
matches(const char *pattern)
{
    const lh_test_entry_t entry = lh_test_entry_initializer("date", "leap_year", nullptr);

    return lh_test_filter_matches(pattern, &entry) != lh_bool_false;
}

} // namespace

TEST(test_filter, no_pattern_and_a_star_choose_everything)
{
    EXPECT_TRUE(matches(nullptr));
    EXPECT_TRUE(matches("*"));
    EXPECT_TRUE(matches("**"));
}

TEST(test_filter, a_name_has_to_be_whole)
{
    EXPECT_TRUE(matches("date.leap_year"));
    EXPECT_FALSE(matches("date.leap"));
    EXPECT_FALSE(matches("date.leap_years"));
    EXPECT_FALSE(matches("leap_year"));
    EXPECT_FALSE(matches(""));
}

TEST(test_filter, a_star_stands_for_any_characters)
{
    EXPECT_TRUE(matches("date.*"));
    EXPECT_TRUE(matches("*.leap_year"));
    EXPECT_TRUE(matches("date*year"));
    EXPECT_TRUE(matches("*e*e*r"));
    EXPECT_TRUE(matches("date.leap_year*"));
    EXPECT_FALSE(matches("time.*"));
    EXPECT_FALSE(matches("*month"));
}

TEST(test_filter, a_star_tries_again_after_a_false_start)
{
    /* The first "ea" is in "leap", the one that fits is in "year". */
    EXPECT_TRUE(matches("*ear"));
}
