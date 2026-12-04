/**
 * @file field.cpp
 * @brief CSV field: quoting, the escaped walk, unescaping and comparison.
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

/* A quoted field whose raw text is `a""b""c`: the value is `a"b"c`. */
lh_csv_field_t
escaped_field()
{
    return lh_csv_field_make(lh_str_view_lit("a\"\"b\"\"c"), lh_bool_true);
}

} // namespace

TEST(csv_field, make_set_and_assign)
{
    const lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("x"), lh_bool_true);

    EXPECT_EQ(text(lh_csv_field_get_text(&field)), "x");
    EXPECT_TRUE(lh_csv_field_is_quoted(&field));

    lh_csv_field_t other;
    lh_csv_field_set(&other, lh_str_view_lit("y"), lh_bool_false);
    EXPECT_EQ(text(lh_csv_field_get_text(&other)), "y");
    EXPECT_FALSE(lh_csv_field_is_quoted(&other));

    lh_csv_field_assign(&other, &field);
    EXPECT_EQ(text(lh_csv_field_get_text(&other)), "x");
    EXPECT_TRUE(lh_csv_field_is_quoted(&other));
}

TEST(csv_field, is_empty)
{
    const lh_csv_field_t empty = lh_csv_field_make(lh_str_view_lit(""), lh_bool_false);
    const lh_csv_field_t quoted_empty = lh_csv_field_make(lh_str_view_lit(""), lh_bool_true);
    const lh_csv_field_t one = lh_csv_field_make(lh_str_view_lit("a"), lh_bool_false);

    EXPECT_TRUE(lh_csv_field_is_empty(&empty));
    EXPECT_TRUE(lh_csv_field_is_empty(&quoted_empty));
    EXPECT_FALSE(lh_csv_field_is_empty(&one));
}

TEST(csv_field, needs_unescape_only_for_a_doubled_quote_in_a_quoted_field)
{
    const lh_csv_field_t plain = lh_csv_field_make(lh_str_view_lit("a\"b"), lh_bool_false);
    const lh_csv_field_t quoted = lh_csv_field_make(lh_str_view_lit("a b"), lh_bool_true);
    const lh_csv_field_t doubled = lh_csv_field_make(lh_str_view_lit("a\"\"b"), lh_bool_true);

    EXPECT_FALSE(lh_csv_field_needs_unescape(&plain));
    EXPECT_FALSE(lh_csv_field_needs_unescape(&quoted));
    EXPECT_TRUE(lh_csv_field_needs_unescape(&doubled));
}

TEST(csv_field, next_run_walks_the_runs_between_doubled_quotes)
{
    const lh_csv_field_t field = escaped_field();
    lh_usize_t pos = 0U;
    lh_str_view_t run;
    lh_bool_t had_quote = lh_bool_false;

    ASSERT_TRUE(lh_csv_field_next_run(&field, &pos, &run, &had_quote));
    EXPECT_EQ(text(run), "a");
    EXPECT_TRUE(had_quote);

    ASSERT_TRUE(lh_csv_field_next_run(&field, &pos, &run, &had_quote));
    EXPECT_EQ(text(run), "b");
    EXPECT_TRUE(had_quote);

    ASSERT_TRUE(lh_csv_field_next_run(&field, &pos, &run, &had_quote));
    EXPECT_EQ(text(run), "c");
    EXPECT_FALSE(had_quote);

    EXPECT_FALSE(lh_csv_field_next_run(&field, &pos, &run, &had_quote));
}

TEST(csv_field, unescaped_size_counts_one_character_per_doubled_quote)
{
    const lh_csv_field_t field = escaped_field();
    const lh_csv_field_t plain = lh_csv_field_make(lh_str_view_lit("abc"), lh_bool_false);

    EXPECT_EQ(lh_csv_field_get_unescaped_size(&field), 5U);
    EXPECT_EQ(lh_csv_field_get_unescaped_size(&plain), 3U);
}

TEST(csv_field, try_unescape_writes_the_value_of_a_doubled_quote)
{
    const lh_csv_field_t field = escaped_field();
    char buffer[8] = {};
    lh_usize_t size = 0U;

    ASSERT_TRUE(lh_csv_field_try_unescape(&field, buffer, sizeof(buffer), &size));
    EXPECT_EQ(size, 5U);
    EXPECT_EQ(std::string(buffer, size), "a\"b\"c");
}

TEST(csv_field, try_unescape_copies_a_field_that_needs_nothing)
{
    const lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("plain"), lh_bool_false);
    char buffer[8] = {};
    lh_usize_t size = 0U;

    ASSERT_TRUE(lh_csv_field_try_unescape(&field, buffer, sizeof(buffer), &size));
    EXPECT_EQ(size, 5U);
    EXPECT_EQ(std::string(buffer, size), "plain");
}

TEST(csv_field, try_unescape_refuses_a_buffer_that_is_too_small)
{
    const lh_csv_field_t field = escaped_field();
    char buffer[4] = {'x', 'x', 'x', 'x'};
    lh_usize_t size = 77U;

    EXPECT_FALSE(lh_csv_field_try_unescape(&field, buffer, 4U, &size));
    EXPECT_EQ(size, 77U);
    EXPECT_EQ(std::string(buffer, 4U), "xxxx");
}

TEST(csv_field, try_unescape_writes_nothing_for_an_empty_field)
{
    const lh_csv_field_t plain = lh_csv_field_make(lh_str_view_lit(""), lh_bool_false);
    const lh_csv_field_t quoted = lh_csv_field_make(lh_str_view_lit(""), lh_bool_true);
    lh_str_view_t null_text;
    lh_str_view_init_empty(&null_text);
    const lh_csv_field_t null_data = lh_csv_field_make(null_text, lh_bool_false);
    lh_usize_t size = 77U;

    EXPECT_TRUE(lh_csv_field_try_unescape(&plain, lh_null, 0U, &size));
    EXPECT_EQ(size, 0U);

    size = 77U;
    EXPECT_TRUE(lh_csv_field_try_unescape(&quoted, lh_null, 0U, &size));
    EXPECT_EQ(size, 0U);

    size = 77U;
    EXPECT_TRUE(lh_csv_field_try_unescape(&null_data, lh_null, 0U, &size));
    EXPECT_EQ(size, 0U);
}

TEST(csv_field, unescape_checks_the_try_result)
{
    const lh_csv_field_t field = escaped_field();
    char buffer[8] = {};

    EXPECT_EQ(lh_csv_field_unescape(&field, buffer, sizeof(buffer)), 5U);
    EXPECT_EQ(std::string(buffer, 5U), "a\"b\"c");
    LH_EXPECT_CHECK_DEATH(lh_csv_field_unescape(&field, buffer, 4U));
}

TEST(csv_field, equals_compares_values_not_text_as_written)
{
    const lh_csv_field_t field = escaped_field();
    const lh_str_view_t value = view_of("a\"b\"c");
    const lh_str_view_t other = view_of("a\"\"b\"\"c");

    EXPECT_TRUE(lh_csv_field_equals(&field, &value, lh_bool_false));
    EXPECT_FALSE(lh_csv_field_equals(&field, &other, lh_bool_false));
}

TEST(csv_field, equals_reads_a_field_that_needs_no_unescaping)
{
    const lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("Name"), lh_bool_true);
    const lh_str_view_t same = view_of("Name");
    const lh_str_view_t lower = view_of("name");
    const lh_str_view_t other = view_of("Nam");

    EXPECT_TRUE(lh_csv_field_equals(&field, &same, lh_bool_false));
    EXPECT_FALSE(lh_csv_field_equals(&field, &lower, lh_bool_false));
    EXPECT_TRUE(lh_csv_field_equals(&field, &lower, lh_bool_true));
    EXPECT_FALSE(lh_csv_field_equals(&field, &other, lh_bool_true));
}

TEST(csv_field, equals_rejects_a_value_that_ends_before_the_field)
{
    const lh_csv_field_t field = escaped_field();
    const lh_str_view_t shorter = view_of("a\"b\"");
    const lh_str_view_t longer = view_of("a\"b\"c\"");
    const lh_str_view_t no_quote = view_of("a\"bc");

    EXPECT_FALSE(lh_csv_field_equals(&field, &shorter, lh_bool_false));
    EXPECT_FALSE(lh_csv_field_equals(&field, &longer, lh_bool_false));
    EXPECT_FALSE(lh_csv_field_equals(&field, &no_quote, lh_bool_false));
}

TEST(csv_field_death, rejects_null_references)
{
    lh_csv_field_t field = lh_csv_field_make(lh_str_view_lit("a"), lh_bool_false);
    lh_str_view_t value = lh_str_view_lit("a");
    lh_usize_t pos = 0U;
    lh_str_view_t run;
    lh_bool_t had_quote = lh_bool_false;
    char buffer[4] = {};
    lh_usize_t size = 0U;

    LH_EXPECT_DEATH(lh_csv_field_get_text(nullptr));
    LH_EXPECT_DEATH(lh_csv_field_set_text(nullptr, value));
    LH_EXPECT_DEATH(lh_csv_field_is_quoted(nullptr));
    LH_EXPECT_DEATH(lh_csv_field_set_quoted(nullptr, lh_bool_true));
    LH_EXPECT_DEATH(lh_csv_field_set(nullptr, value, lh_bool_true));
    LH_EXPECT_DEATH(lh_csv_field_assign(nullptr, &field));
    LH_EXPECT_DEATH(lh_csv_field_assign(&field, nullptr));
    LH_EXPECT_DEATH(lh_csv_field_is_empty(nullptr));
    LH_EXPECT_DEATH(lh_csv_field_needs_unescape(nullptr));
    LH_EXPECT_DEATH(lh_csv_field_next_run(nullptr, &pos, &run, &had_quote));
    LH_EXPECT_DEATH(lh_csv_field_next_run(&field, nullptr, &run, &had_quote));
    LH_EXPECT_DEATH(lh_csv_field_next_run(&field, &pos, &run, nullptr));
    LH_EXPECT_DEATH(lh_csv_field_get_unescaped_size(nullptr));
    LH_EXPECT_DEATH(lh_csv_field_try_unescape(nullptr, buffer, sizeof(buffer), &size));
    LH_EXPECT_DEATH(lh_csv_field_try_unescape(&field, buffer, sizeof(buffer), nullptr));
    LH_EXPECT_DEATH(lh_csv_field_equals(nullptr, &value, lh_bool_false));
    LH_EXPECT_DEATH(lh_csv_field_equals(&field, nullptr, lh_bool_false));
}
