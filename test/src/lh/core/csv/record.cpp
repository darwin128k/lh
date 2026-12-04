/**
 * @file record.cpp
 * @brief CSV record: counting fields, reading one by index, finding a column by
 *        name.
 */

#include <gtest/gtest.h>

#include <lh/core/csv.h>
#include <lh/expect/death.h>

#include <string>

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

} // namespace

TEST(csv_record, make_and_text)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    EXPECT_EQ(text(lh_csv_record_get_text(&record)), "a,b");

    lh_csv_record_t other;
    lh_csv_record_set_text(&other, lh_str_view_lit("c"));
    EXPECT_EQ(text(lh_csv_record_get_text(&other)), "c");
}

TEST(csv_record, counts_a_comma_inside_a_quoted_field_as_no_separator)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,\"b, c\",d"));

    EXPECT_EQ(lh_csv_record_get_field_count(&record), 3U);
}

TEST(csv_record, counts_the_empty_field_a_trailing_comma_owes)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b,"));

    EXPECT_EQ(lh_csv_record_get_field_count(&record), 3U);
}

TEST(csv_record, counts_no_field_in_an_empty_record)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit(""));

    EXPECT_EQ(lh_csv_record_get_field_count(&record), 0U);
}

TEST(csv_record, reads_a_field_by_index)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,\"b, c\",d"));
    lh_csv_field_t field;

    ASSERT_TRUE(lh_csv_record_try_get_field(&record, 0U, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "a");
    EXPECT_FALSE(lh_csv_field_is_quoted(&field));

    ASSERT_TRUE(lh_csv_record_try_get_field(&record, 1U, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "b, c");
    EXPECT_TRUE(lh_csv_field_is_quoted(&field));

    ASSERT_TRUE(lh_csv_record_try_get_field(&record, 2U, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "d");
}

TEST(csv_record, try_get_field_leaves_the_field_alone_when_there_is_none)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("kept"), lh_bool_true);

    EXPECT_FALSE(lh_csv_record_try_get_field(&record, 2U, &field));
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "kept");
    EXPECT_TRUE(lh_csv_field_is_quoted(&field));
}

TEST(csv_record, get_field_checks_the_try_result)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_csv_field_t field;

    lh_csv_record_get_field(&record, 1U, &field);
    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "b");
    LH_EXPECT_CHECK_DEATH(lh_csv_record_get_field(&record, 2U, &field));
}

TEST(csv_record, finds_a_column_by_name)
{
    const lh_csv_record_t header =
        lh_csv_record_make(lh_str_view_lit("name,\"country code\",value"));
    lh_usize_t index = 99U;
    const lh_str_view_t code = view_of("country code");
    const lh_str_view_t value = view_of("value");
    const lh_str_view_t missing = view_of("missing");

    ASSERT_TRUE(lh_csv_record_try_find_field(&header, &code, &index));
    EXPECT_EQ(index, 1U);

    ASSERT_TRUE(lh_csv_record_try_find_field(&header, &value, &index));
    EXPECT_EQ(index, 2U);

    EXPECT_FALSE(lh_csv_record_try_find_field(&header, &missing, &index));
    EXPECT_EQ(index, 2U);
}

TEST(csv_record, finds_a_column_whose_name_holds_a_doubled_quote)
{
    const lh_csv_record_t header = lh_csv_record_make(lh_str_view_lit("\"a\"\"b\",c"));
    lh_usize_t index = 99U;
    const lh_str_view_t name = view_of("a\"b");
    const lh_str_view_t as_written = view_of("a\"\"b");

    ASSERT_TRUE(lh_csv_record_try_find_field(&header, &name, &index));
    EXPECT_EQ(index, 0U);

    EXPECT_FALSE(lh_csv_record_try_find_field(&header, &as_written, &index));
}

TEST(csv_record, find_field_checks_the_try_result)
{
    const lh_csv_record_t header = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_usize_t index = 0U;
    const lh_str_view_t name = view_of("a");
    const lh_str_view_t missing = view_of("z");

    lh_csv_record_find_field(&header, &name, &index);
    EXPECT_EQ(index, 0U);
    LH_EXPECT_CHECK_DEATH(lh_csv_record_find_field(&header, &missing, &index));
}

TEST(csv_record, stops_at_a_field_it_cannot_read)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("\"abc"));
    lh_csv_field_t field;

    EXPECT_EQ(lh_csv_record_get_field_count(&record), 0U);
    EXPECT_FALSE(lh_csv_record_try_get_field(&record, 0U, &field));
}

TEST(csv_record_death, rejects_null_references)
{
    const lh_csv_record_t record = lh_csv_record_make(lh_str_view_lit("a,b"));
    lh_csv_field_t field;
    lh_usize_t index = 0U;
    const lh_str_view_t name = view_of("a");

    LH_EXPECT_DEATH(lh_csv_record_get_text(nullptr));
    LH_EXPECT_DEATH(lh_csv_record_set_text(nullptr, name));
    LH_EXPECT_DEATH(lh_csv_record_get_field_count(nullptr));
    LH_EXPECT_DEATH(lh_csv_record_try_get_field(nullptr, 0U, &field));
    LH_EXPECT_DEATH(lh_csv_record_try_get_field(&record, 0U, nullptr));
    LH_EXPECT_DEATH(lh_csv_record_try_find_field(nullptr, &name, &index));
    LH_EXPECT_DEATH(lh_csv_record_try_find_field(&record, nullptr, &index));
    LH_EXPECT_DEATH(lh_csv_record_try_find_field(&record, &name, nullptr));
}
