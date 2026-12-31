/**
 * @file reader.cpp
 * @brief CSV field scanning by RFC 4180: quoting, record ends and errors.
 */

#include <gtest/gtest.h>

#include <lh/core/csv.h>
#include <lh/expect/death.h>

#include <string>
#include <vector>

namespace
{

std::string
text(lh_str_view_t v)
{
    return std::string(lh_str_view_get_data(&v), lh_str_view_get_size(&v));
}

lh_str_view_t
view_of(const std::string &s)
{
    lh_str_view_t v;
    if (s.empty())
    {
        lh_str_view_init_empty(&v);
    }
    else
    {
        lh_str_view_init_by_size(&v, s.data(), s.size());
    }
    return v;
}

lh_str_view_t
view_of(const std::string &&) = delete;

/* Every field of `csv`, read to the end of the text. */
std::vector<std::string>
fields_of(const std::string &csv)
{
    lh_csv_reader_t reader;
    lh_csv_field_t field;
    std::vector<std::string> out;

    lh_csv_reader_init(&reader, view_of(csv));
    while (lh_csv_reader_try_next_field(&reader, &field))
    {
        out.push_back(text(lh_csv_field_get_text(&field)));
    }
    return out;
}

using fields_t = std::vector<std::string>;

} // namespace

TEST(csv_reader, reads_plain_and_quoted_fields)
{
    const std::string csv = "a,\"b, c\",d";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a");
    EXPECT_FALSE(lh_csv_field_is_quoted(&field));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "b, c");
    EXPECT_TRUE(lh_csv_field_is_quoted(&field));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "d");

    EXPECT_FALSE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_TRUE(lh_csv_reader_is_end(&reader));
    EXPECT_FALSE(lh_csv_reader_has_error(&reader));
}

TEST(csv_reader, keeps_a_doubled_quote_in_the_text_of_a_quoted_field)
{
    const std::string csv = "\"a\"\"b\"";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a\"\"b");
    EXPECT_TRUE(lh_csv_field_is_quoted(&field));
    EXPECT_TRUE(lh_csv_field_needs_unescape(&field));
    EXPECT_EQ(lh_csv_field_get_unescaped_size(&field), 3U);

    char buffer[8] = {};
    EXPECT_EQ(lh_csv_field_unescape(&field, buffer, sizeof(buffer)), 3U);
    EXPECT_EQ(std::string(buffer, 3U), "a\"b");
}

TEST(csv_reader, keeps_a_line_break_inside_a_quoted_field)
{
    const std::string csv = "\"line1\r\nline2\",x";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "line1\r\nline2");
    EXPECT_FALSE(lh_csv_reader_is_record_end(&reader));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "x");
}

TEST(csv_reader, reads_empty_fields)
{
    EXPECT_EQ(fields_of("a,,b"), (fields_t{"a", "", "b"}));
    EXPECT_EQ(fields_of(",,"), (fields_t{"", "", ""}));
    EXPECT_EQ(fields_of("a,"), (fields_t{"a", ""}));
}

TEST(csv_reader, reads_an_empty_quoted_field)
{
    const std::string csv = "\"\",\"\"";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_TRUE(lh_csv_field_is_empty(&field));
    EXPECT_TRUE(lh_csv_field_is_quoted(&field));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_TRUE(lh_csv_field_is_empty(&field));
}

TEST(csv_reader, keeps_a_quote_inside_a_plain_field)
{
    EXPECT_EQ(fields_of("a\"b,c"), (fields_t{"a\"b", "c"}));
}

TEST(csv_reader, steps_over_every_kind_of_record_end)
{
    for (const std::string &csv : {std::string("a\r\nb"), std::string("a\nb"), std::string("a\rb")})
    {
        lh_csv_reader_t reader;
        lh_csv_field_t field;

        lh_csv_reader_init(&reader, view_of(csv));

        ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
        EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a");
        EXPECT_TRUE(lh_csv_reader_is_record_end(&reader));
        EXPECT_TRUE(lh_csv_reader_skip_record_end(&reader));

        ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
        EXPECT_EQ(text(lh_csv_field_get_text(&field)), "b");
        EXPECT_TRUE(lh_csv_reader_is_end(&reader));
        EXPECT_FALSE(lh_csv_reader_is_record_end(&reader));
        EXPECT_FALSE(lh_csv_reader_skip_record_end(&reader));
    }
}

TEST(csv_reader, owes_an_empty_field_after_a_comma_at_the_end)
{
    const std::string csv = "a,";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a");
    EXPECT_TRUE(lh_csv_reader_has_pending(&reader));
    EXPECT_FALSE(lh_csv_reader_is_end(&reader));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_TRUE(lh_csv_field_is_empty(&field));
    EXPECT_FALSE(lh_csv_reader_has_pending(&reader));
    EXPECT_TRUE(lh_csv_reader_is_end(&reader));

    EXPECT_FALSE(lh_csv_reader_try_next_field(&reader, &field));
}

TEST(csv_reader, drops_the_owed_field_at_a_record_end)
{
    const std::string csv = "a,\nb";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a");
    EXPECT_TRUE(lh_csv_reader_has_pending(&reader));
    EXPECT_TRUE(lh_csv_reader_is_record_end(&reader));
    ASSERT_TRUE(lh_csv_reader_skip_record_end(&reader));
    EXPECT_FALSE(lh_csv_reader_has_pending(&reader));

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "b");
    EXPECT_FALSE(lh_csv_reader_try_next_field(&reader, &field));
}

TEST(csv_reader, reports_an_unterminated_quote_and_stays_stopped)
{
    const std::string csv = "\"abc";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    EXPECT_FALSE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(lh_csv_reader_get_error(&reader), lh_csv_error_unterminated_quote);
    EXPECT_TRUE(lh_csv_reader_has_error(&reader));
    EXPECT_FALSE(lh_csv_reader_try_next_field(&reader, &field));
}

TEST(csv_reader, reports_text_after_a_closing_quote)
{
    const std::string csv = "\"a\"b";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    EXPECT_FALSE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(lh_csv_reader_get_error(&reader), lh_csv_error_text_after_quote);
}

TEST(csv_reader, try_read_quoted_needs_a_quote)
{
    const std::string csv = "abc";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    EXPECT_FALSE(lh_csv_reader_try_read_quoted(&reader, &field));
    EXPECT_EQ(lh_csv_reader_get_error(&reader), lh_csv_error_expected_quote);
}

TEST(csv_reader, try_read_plain_reads_up_to_the_delimiter)
{
    const std::string csv = "ab,cd";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_TRUE(lh_csv_reader_try_read_plain(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "ab");
    EXPECT_FALSE(lh_csv_field_is_quoted(&field));
}

TEST(csv_reader, resumes_after_the_error_is_cleared)
{
    const std::string csv = "\"bad,ok";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    ASSERT_FALSE(lh_csv_reader_try_next_field(&reader, &field));
    ASSERT_EQ(lh_csv_reader_get_error(&reader), lh_csv_error_unterminated_quote);

    lh_csv_reader_set_error(&reader, lh_csv_error_none);
    lh_str_cursor_set_pos(lh_csv_reader_get_cursor_mut(&reader), 5U);

    ASSERT_TRUE(lh_csv_reader_try_next_field(&reader, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "ok");
    EXPECT_FALSE(lh_csv_reader_has_error(&reader));
}

TEST(csv_reader, next_field_checks_the_try_result)
{
    const std::string csv = "a";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));

    lh_csv_reader_next_field(&reader, &field);
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a");
    LH_EXPECT_CHECK_DEATH(lh_csv_reader_next_field(&reader, &field));
}

TEST(csv_reader, next_field_checks_a_syntax_error_too)
{
    const std::string csv = "\"abc";
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(&reader, view_of(csv));
    LH_EXPECT_CHECK_DEATH(lh_csv_reader_next_field(&reader, &field));
}

TEST(csv_reader_death, rejects_null_references)
{
    lh_csv_reader_t reader;
    lh_csv_field_t field;
    lh_csv_reader_init(&reader, lh_str_view_lit("a,b"));

    LH_EXPECT_DEATH(lh_csv_reader_get_cursor(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_get_cursor_mut(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_get_error(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_set_error(nullptr, lh_csv_error_none));
    LH_EXPECT_DEATH(lh_csv_reader_has_error(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_has_pending(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_set_pending(nullptr, lh_bool_false));
    LH_EXPECT_DEATH(lh_csv_reader_fail(nullptr, lh_csv_error_none));
    LH_EXPECT_DEATH(lh_csv_reader_init(nullptr, lh_str_view_lit("a")));
    LH_EXPECT_DEATH(lh_csv_reader_is_end(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_is_record_end(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_skip_record_end(nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_try_read_plain(nullptr, &field));
    LH_EXPECT_DEATH(lh_csv_reader_try_read_plain(&reader, nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_try_read_quoted(nullptr, &field));
    LH_EXPECT_DEATH(lh_csv_reader_try_read_quoted(&reader, nullptr));
    LH_EXPECT_DEATH(lh_csv_reader_try_next_field(nullptr, &field));
    LH_EXPECT_DEATH(lh_csv_reader_try_next_field(&reader, nullptr));
}
