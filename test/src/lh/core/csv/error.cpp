/**
 * @file error.cpp
 * @brief CSV error descriptions.
 */

#include <gtest/gtest.h>

#include <lh/core/csv/error.h>

TEST(csv_error_get_message, describes_every_error)
{
    EXPECT_STREQ(lh_csv_error_get_message(lh_csv_error_none), "no error");
    EXPECT_STREQ(lh_csv_error_get_message(lh_csv_error_expected_quote),
                 "field does not start with a quote");
    EXPECT_STREQ(lh_csv_error_get_message(lh_csv_error_unterminated_quote),
                 "quoted field is not closed");
    EXPECT_STREQ(lh_csv_error_get_message(lh_csv_error_text_after_quote),
                 "text after the closing quote of a field");
    EXPECT_STREQ(lh_csv_error_get_message(200U), "unknown error");
}
