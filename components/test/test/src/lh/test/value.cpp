/**
 * @file value.cpp
 * @brief Values of a check: compared as numbers, addresses and texts, and printed.
 */

#include <lh/test/cpp.h>

#include <lh/test/value.h>

#include "../../record.h"

namespace
{

bool
equal(lh_test_value_t left, lh_test_value_t right)
{
    EXPECT_EQ(lh_test_value_is_equal(&left, &right), lh_test_value_is_equal(&right, &left));
    return lh_test_value_is_equal(&left, &right) != lh_bool_false;
}

bool
less(lh_test_value_t left, lh_test_value_t right)
{
    return lh_test_value_is_less(&left, &right) != lh_bool_false;
}

std::string
written(lh_test_value_t value)
{
    lh::test::record record;

    EXPECT_TRUE(lh_test_value_write(&value, record.writer()));
    return record.text;
}

} // namespace

TEST(test_value, integers_of_one_sign_are_compared)
{
    EXPECT_TRUE(equal(lh_test_value_from_sint(-5), lh_test_value_from_sint(-5)));
    EXPECT_TRUE(less(lh_test_value_from_sint(-5), lh_test_value_from_sint(3)));
    EXPECT_FALSE(less(lh_test_value_from_sint(3), lh_test_value_from_sint(-5)));
    EXPECT_TRUE(less(lh_test_value_from_uint(1), lh_test_value_from_uint(~0ull)));
}

TEST(test_value, integers_of_different_signs_are_compared_as_numbers)
{
    EXPECT_TRUE(equal(lh_test_value_from_sint(7), lh_test_value_from_uint(7)));
    EXPECT_FALSE(equal(lh_test_value_from_sint(-1), lh_test_value_from_uint(~0ull)));
    EXPECT_TRUE(less(lh_test_value_from_sint(-1), lh_test_value_from_uint(0)));
    EXPECT_FALSE(less(lh_test_value_from_uint(~0ull), lh_test_value_from_sint(-1)));
    EXPECT_TRUE(less(lh_test_value_from_uint(6), lh_test_value_from_sint(7)));
}

TEST(test_value, texts_are_compared_by_their_characters)
{
    char copy[] = "abc";

    EXPECT_TRUE(equal(lh_test_value_from_text("abc"), lh_test_value_from_text(copy)));
    EXPECT_FALSE(equal(lh_test_value_from_text("abc"), lh_test_value_from_text("ab")));
    EXPECT_TRUE(less(lh_test_value_from_text("ab"), lh_test_value_from_text("abc")));
    EXPECT_TRUE(less(lh_test_value_from_text("z"), lh_test_value_from_text("\xff")));
}

TEST(test_value, a_null_text_equals_only_a_null_text)
{
    EXPECT_TRUE(equal(lh_test_value_from_text(nullptr), lh_test_value_from_text(nullptr)));
    EXPECT_FALSE(equal(lh_test_value_from_text(nullptr), lh_test_value_from_text("")));
    EXPECT_TRUE(less(lh_test_value_from_text(nullptr), lh_test_value_from_text("")));
    EXPECT_FALSE(less(lh_test_value_from_text(nullptr), lh_test_value_from_text(nullptr)));
}

TEST(test_value, addresses_are_compared_by_position)
{
    const int numbers[2] = {1, 1};

    EXPECT_TRUE(equal(lh_test_value_from_ptr(numbers), lh_test_value_from_ptr(numbers)));
    EXPECT_FALSE(equal(lh_test_value_from_ptr(numbers), lh_test_value_from_ptr(numbers + 1)));
    EXPECT_TRUE(less(lh_test_value_from_ptr(numbers), lh_test_value_from_ptr(numbers + 1)));
}

TEST(test_value, different_families_are_never_equal)
{
    EXPECT_FALSE(equal(lh_test_value_from_uint(0), lh_test_value_from_ptr(nullptr)));
    EXPECT_FALSE(equal(lh_test_value_from_ptr(nullptr), lh_test_value_from_text(nullptr)));
    EXPECT_FALSE(less(lh_test_value_from_sint(0), lh_test_value_from_text("a")));
}

TEST(test_value, is_written_for_a_reader)
{
    EXPECT_EQ(written(lh_test_value_from_sint(LLONG_MIN)), "-9223372036854775808");
    EXPECT_EQ(written(lh_test_value_from_uint(~0ull)), "18446744073709551615");
    EXPECT_EQ(written(lh_test_value_from_text("a b")), "\"a b\"");
    EXPECT_EQ(written(lh_test_value_from_text(nullptr)), "(null)");
    EXPECT_EQ(written(lh_test_value_from_ptr(nullptr)).substr(0, 2), "0x");
}

TEST(test_value, a_text_longer_than_the_print_buffer_is_written_whole)
{
    const std::string text(3 * LH_IO_WRITER_PRINT_CAPACITY, 'x');

    EXPECT_EQ(written(lh_test_value_from_text(text.c_str())), "\"" + text + "\"");
}
