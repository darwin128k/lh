/**
 * @file ref.cpp
 * @brief ::lh_xlsx_ref_*: a cell reference to a column index and a row number,
 *        and back; what is not a reference; the checked forms.
 */

#include <gtest/gtest.h>

#include <lh/core/xlsx/ref.h>
#include <lh/expect/death.h>

#include <string>

namespace
{

lh_str_view_t
view_of(const std::string &text)
{
    lh_str_view_t view;

    lh_str_view_init_by_size(&view, text.data(), text.size());
    return view;
}

} // namespace

TEST(xlsx_ref, parses_column_and_row)
{
    const struct
    {
        const char *ref;
        lh_usize_t column;
        lh_usize_t row;
    } cases[] = {
        {"A1", 0U, 1U},        {"B1", 1U, 1U},          {"Z1", 25U, 1U},
        {"AA1", 26U, 1U},      {"AB12", 27U, 12U},      {"BA1", 52U, 1U},
        {"AZ10", 51U, 10U},    {"XFD1048576", 16383U, 1048576U},
        {"ZZZ7", 18277U, 7U},  {"A007", 0U, 7U},
    };

    for (const auto &one : cases)
    {
        lh_usize_t column = 99U;
        lh_usize_t row = 99U;

        EXPECT_TRUE(lh_xlsx_ref_try_parse(view_of(one.ref), &column, &row)) << one.ref;
        EXPECT_EQ(column, one.column) << one.ref;
        EXPECT_EQ(row, one.row) << one.ref;
        EXPECT_TRUE(lh_xlsx_ref_is_valid(view_of(one.ref))) << one.ref;
    }
}

TEST(xlsx_ref, what_is_not_a_reference_is_reported_and_leaves_the_outputs_alone)
{
    const char *const cases[] = {"",   "A",    "1",     "1A",  "a1",  "A0",   "AAAA1",
                                 "A1B", "A 1",  "A1 ",   "A-1", "A1.5", "A99999999999999999999999",
                                 "A1\t"};

    for (const char *ref : cases)
    {
        lh_usize_t column = 77U;
        lh_usize_t row = 77U;

        EXPECT_FALSE(lh_xlsx_ref_try_parse(view_of(ref), &column, &row)) << ref;
        EXPECT_FALSE(lh_xlsx_ref_is_valid(view_of(ref))) << ref;
        EXPECT_EQ(column, 77U) << ref;
        EXPECT_EQ(row, 77U) << ref;
    }
}

TEST(xlsx_ref, one_part_at_a_time)
{
    lh_usize_t column = 0U;
    lh_usize_t row = 0U;

    EXPECT_TRUE(lh_xlsx_ref_try_get_column(view_of("AB12"), &column));
    EXPECT_EQ(column, 27U);
    EXPECT_TRUE(lh_xlsx_ref_try_get_row(view_of("AB12"), &row));
    EXPECT_EQ(row, 12U);

    column = 77U;
    EXPECT_FALSE(lh_xlsx_ref_try_get_column(view_of("A"), &column));
    EXPECT_EQ(column, 77U);
    row = 77U;
    EXPECT_FALSE(lh_xlsx_ref_try_get_row(view_of("A"), &row));
    EXPECT_EQ(row, 77U);

    EXPECT_EQ(lh_xlsx_ref_get_column(view_of("AB12")), 27U);
    EXPECT_EQ(lh_xlsx_ref_get_row(view_of("AB12")), 12U);
}

TEST(xlsx_ref, checked_forms_fail_on_what_is_not_a_reference)
{
    LH_EXPECT_CHECK_DEATH(lh_xlsx_ref_get_column(view_of("A")));
    LH_EXPECT_CHECK_DEATH(lh_xlsx_ref_get_row(view_of("A0")));
    LH_EXPECT_CHECK_DEATH(lh_xlsx_ref_get_column(view_of("")));
    LH_EXPECT_DEATH(lh_xlsx_ref_try_get_column(view_of("A1"), nullptr));
}

TEST(xlsx_ref, writes_the_letters_of_a_column_back)
{
    const struct
    {
        lh_usize_t column;
        const char *letters;
    } cases[] = {
        {0U, "A"}, {1U, "B"}, {25U, "Z"}, {26U, "AA"}, {27U, "AB"}, {51U, "AZ"},
        {52U, "BA"}, {16383U, "XFD"}, {18277U, "ZZZ"},
    };

    for (const auto &one : cases)
    {
        lh_str_t out;

        lh_str_init(&out);
        EXPECT_TRUE(lh_xlsx_ref_try_append_column(one.column, &out)) << one.column;
        EXPECT_EQ(std::string(lh_str_get_data(&out), lh_str_get_size(&out)), one.letters)
            << one.column;

        /* What was written, with a row number after it, parses back to the same column. */
        lh_str_append_view(&out, lh_str_view_lit("1"));

        lh_str_view_t written;
        lh_usize_t column = 0U;
        lh_usize_t row = 0U;

        lh_str_as_view(&out, &written);
        EXPECT_TRUE(lh_xlsx_ref_try_parse(written, &column, &row)) << one.column;
        EXPECT_EQ(column, one.column) << one.column;
        EXPECT_EQ(row, 1U) << one.column;
        lh_str_deinit(&out);
    }
}

TEST(xlsx_ref, a_column_past_the_last_one_has_no_letters)
{
    lh_str_t out;

    lh_str_init(&out);
    EXPECT_FALSE(lh_xlsx_ref_try_append_column(LH_XLSX_REF_COLUMN_MAX + 1U, &out));
    EXPECT_EQ(lh_str_get_size(&out), 0u);
    EXPECT_TRUE(lh_xlsx_ref_try_append_column(LH_XLSX_REF_COLUMN_MAX, &out));
    EXPECT_EQ(std::string(lh_str_get_data(&out), lh_str_get_size(&out)), "ZZZ");
    lh_str_deinit(&out);
}

TEST(xlsx_ref, checked_append_fails_past_the_last_column)
{
    lh_str_t out;

    lh_str_init(&out);
    LH_EXPECT_CHECK_DEATH(lh_xlsx_ref_append_column(LH_XLSX_REF_COLUMN_MAX + 1U, &out));
    LH_EXPECT_DEATH(lh_xlsx_ref_try_append_column(0U, nullptr));
    lh_str_deinit(&out);
}
