/**
 * @file parser.cpp
 * @brief CSV pull parser: records, line ends, blank lines and errors.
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

/* Every record of `csv`, as written, without its line break. */
std::vector<std::string>
records_of(const std::string &csv)
{
    lh_csv_parser_t parser;
    lh_csv_record_t record;
    std::vector<std::string> out;

    lh_csv_parser_init(&parser, view_of(csv));
    while (lh_csv_parser_next(&parser, &record))
    {
        out.push_back(text(lh_csv_record_get_text(&record)));
    }
    return out;
}

using records_t = std::vector<std::string>;

} // namespace

TEST(csv_parser, reads_records_with_any_line_end)
{
    EXPECT_EQ(records_of("a,b\r\nc,d\ne,f\rg,h"), (records_t{"a,b", "c,d", "e,f", "g,h"}));
}

TEST(csv_parser, reads_a_last_record_without_a_line_break)
{
    EXPECT_EQ(records_of("a,b\nc,d"), (records_t{"a,b", "c,d"}));
}

TEST(csv_parser, skips_blank_lines)
{
    EXPECT_EQ(records_of("a\n\n\nb\n"), (records_t{"a", "b"}));
    EXPECT_EQ(records_of("a\n\n"), (records_t{"a"}));
    EXPECT_EQ(records_of("\n"), records_t{});
    EXPECT_EQ(records_of("\r\n\r\n"), records_t{});
}

TEST(csv_parser, empty_text_has_no_records)
{
    const std::string csv;
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, view_of(csv));

    EXPECT_FALSE(lh_csv_parser_next(&parser, &record));
    EXPECT_FALSE(lh_csv_parser_has_error(&parser));
    EXPECT_EQ(lh_csv_parser_get_number(&parser), 0U);
}

TEST(csv_parser, keeps_a_line_break_inside_a_quoted_field_in_one_record)
{
    EXPECT_EQ(records_of("\"x\r\ny\",z\nnext,1"), (records_t{"\"x\r\ny\",z", "next,1"}));
}

TEST(csv_parser, reads_a_record_of_one_empty_quoted_field)
{
    EXPECT_EQ(records_of("\"\"\n"), (records_t{"\"\""}));
}

TEST(csv_parser, counts_the_records_it_reads)
{
    const std::string csv = "a\nb\nc\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, view_of(csv));

    EXPECT_EQ(lh_csv_parser_get_number(&parser), 0U);
    ASSERT_TRUE(lh_csv_parser_next(&parser, &record));
    EXPECT_EQ(lh_csv_parser_get_number(&parser), 1U);
    ASSERT_TRUE(lh_csv_parser_next(&parser, &record));
    EXPECT_EQ(lh_csv_parser_get_number(&parser), 2U);
    ASSERT_TRUE(lh_csv_parser_next(&parser, &record));
    EXPECT_EQ(lh_csv_parser_get_number(&parser), 3U);
    EXPECT_FALSE(lh_csv_parser_next(&parser, &record));
    EXPECT_EQ(lh_csv_parser_get_number(&parser), 3U);
}

TEST(csv_parser, stops_on_a_syntax_error)
{
    const std::string csv = "\"abc\nx,y\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, view_of(csv));

    EXPECT_FALSE(lh_csv_parser_next(&parser, &record));
    EXPECT_TRUE(lh_csv_parser_has_error(&parser));
    EXPECT_EQ(lh_csv_reader_get_error(lh_csv_parser_get_reader(&parser)),
              lh_csv_error_unterminated_quote);
    EXPECT_FALSE(lh_csv_parser_next(&parser, &record));
    EXPECT_EQ(lh_csv_parser_get_number(&parser), 0U);
}

TEST(csv_parser, resumes_after_the_error_is_cleared)
{
    const std::string csv = "\"abc\nx,y\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;

    lh_csv_parser_init(&parser, view_of(csv));

    ASSERT_FALSE(lh_csv_parser_next(&parser, &record));
    ASSERT_TRUE(lh_csv_parser_has_error(&parser));

    lh_csv_reader_t *reader = lh_csv_parser_get_reader_mut(&parser);
    lh_csv_reader_set_error(reader, lh_csv_error_none);
    lh_csv_reader_set_pending(reader, lh_bool_false);
    lh_str_cursor_set_pos(lh_csv_reader_get_cursor_mut(reader), 5U);

    ASSERT_TRUE(lh_csv_parser_next(&parser, &record));
    EXPECT_EQ(text(lh_csv_record_get_text(&record)), "x,y");
    EXPECT_EQ(lh_csv_parser_get_number(&parser), 1U);
    EXPECT_FALSE(lh_csv_parser_next(&parser, &record));
    EXPECT_FALSE(lh_csv_parser_has_error(&parser));
}

TEST(csv_parser, hands_out_records_whose_fields_can_be_read)
{
    const std::string csv = "name,value\n\"a, b\",1\n";
    lh_csv_parser_t parser;
    lh_csv_record_t record;
    lh_csv_field_t field;
    lh_usize_t name_column = 0U;
    lh_usize_t value_column = 0U;
    const lh_str_view_t name = lh_str_view_lit("name");
    const lh_str_view_t value = lh_str_view_lit("value");

    lh_csv_parser_init(&parser, view_of(csv));

    ASSERT_TRUE(lh_csv_parser_next(&parser, &record));
    ASSERT_TRUE(lh_csv_record_try_find_field(&record, &name, &name_column));
    ASSERT_TRUE(lh_csv_record_try_find_field(&record, &value, &value_column));
    EXPECT_EQ(name_column, 0U);
    EXPECT_EQ(value_column, 1U);

    ASSERT_TRUE(lh_csv_parser_next(&parser, &record));
    ASSERT_TRUE(lh_csv_record_try_get_field(&record, name_column, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a, b");
    EXPECT_TRUE(lh_csv_field_is_quoted(&field));
    ASSERT_TRUE(lh_csv_record_try_get_field(&record, value_column, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "1");
}

TEST(csv_parser_death, rejects_null_references)
{
    lh_csv_parser_t parser;
    lh_csv_record_t record;
    lh_csv_parser_init(&parser, lh_str_view_lit("a\n"));

    LH_EXPECT_DEATH(lh_csv_parser_get_reader(nullptr));
    LH_EXPECT_DEATH(lh_csv_parser_get_reader_mut(nullptr));
    LH_EXPECT_DEATH(lh_csv_parser_get_number(nullptr));
    LH_EXPECT_DEATH(lh_csv_parser_set_number(nullptr, 1U));
    LH_EXPECT_DEATH(lh_csv_parser_has_error(nullptr));
    LH_EXPECT_DEATH(lh_csv_parser_init(nullptr, lh_str_view_lit("a")));
    LH_EXPECT_DEATH(lh_csv_parser_next(nullptr, &record));
    LH_EXPECT_DEATH(lh_csv_parser_next(&parser, nullptr));
}
