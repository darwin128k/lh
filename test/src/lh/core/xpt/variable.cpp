/**
 * @file variable.cpp
 * @brief One variable of an XPORT dataset: its accessors, its kind and its name.
 */

#include <gtest/gtest.h>

#include <lh/core/xpt/variable.h>
#include <lh/expect/death.h>

#include <string>

namespace
{

std::string
text_of(lh_str_view_t view)
{
    const lh_usize_t size = lh_str_view_get_size(&view);

    return size == 0U ? std::string() : std::string(lh_str_view_get_data(&view), size);
}

} // namespace

TEST(xpt_variable_init, leaves_no_variable)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_set(&variable, lh_str_view_lit("AGE"), 8U, 16U, lh_xpt_variable_kind_character);

    lh_xpt_variable_init(&variable);

    EXPECT_EQ(text_of(lh_xpt_variable_get_name(&variable)), "");
    EXPECT_EQ(lh_xpt_variable_get_length(&variable), 0U);
    EXPECT_EQ(lh_xpt_variable_get_offset(&variable), 0U);
    EXPECT_EQ(lh_xpt_variable_get_kind(&variable), lh_xpt_variable_kind_numeric);
    EXPECT_FALSE(lh_xpt_variable_is_character(&variable));
}

TEST(xpt_variable_accessors, store_what_they_are_given)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_init(&variable);

    lh_xpt_variable_set_name(&variable, lh_str_view_lit("RIDAGEYR"));
    lh_xpt_variable_set_length(&variable, 8U);
    lh_xpt_variable_set_offset(&variable, 16U);
    lh_xpt_variable_set_kind(&variable, lh_xpt_variable_kind_character);

    EXPECT_EQ(text_of(lh_xpt_variable_get_name(&variable)), "RIDAGEYR");
    EXPECT_EQ(lh_xpt_variable_get_length(&variable), 8U);
    EXPECT_EQ(lh_xpt_variable_get_offset(&variable), 16U);
    EXPECT_EQ(lh_xpt_variable_get_kind(&variable), lh_xpt_variable_kind_character);
    EXPECT_TRUE(lh_xpt_variable_is_character(&variable));
}

TEST(xpt_variable_set, stores_the_four_fields_at_once)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_init(&variable);

    lh_xpt_variable_set(&variable, lh_str_view_lit("SEX"), 2U, 0U, lh_xpt_variable_kind_numeric);

    EXPECT_EQ(text_of(lh_xpt_variable_get_name(&variable)), "SEX");
    EXPECT_EQ(lh_xpt_variable_get_length(&variable), 2U);
    EXPECT_EQ(lh_xpt_variable_get_offset(&variable), 0U);
    EXPECT_EQ(lh_xpt_variable_get_kind(&variable), lh_xpt_variable_kind_numeric);
    EXPECT_FALSE(lh_xpt_variable_is_character(&variable));
}

TEST(xpt_variable_has_name, compares_byte_for_byte_case_included)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_set(&variable, lh_str_view_lit("AGE"), 8U, 0U, lh_xpt_variable_kind_numeric);

    EXPECT_TRUE(lh_xpt_variable_has_name(&variable, lh_str_view_lit("AGE")));
    EXPECT_FALSE(lh_xpt_variable_has_name(&variable, lh_str_view_lit("age")));
    EXPECT_FALSE(lh_xpt_variable_has_name(&variable, lh_str_view_lit("AG")));
    EXPECT_FALSE(lh_xpt_variable_has_name(&variable, lh_str_view_lit("AGE ")));
}

TEST(xpt_variable_has_name, refuses_an_empty_name_on_either_side)
{
    lh_xpt_variable_t named;
    lh_xpt_variable_set(&named, lh_str_view_lit("AGE"), 8U, 0U, lh_xpt_variable_kind_numeric);

    lh_xpt_variable_t nameless;
    lh_xpt_variable_init(&nameless);

    EXPECT_TRUE(lh_xpt_variable_has_name(&named, lh_str_view_lit("AGE")));
    EXPECT_FALSE(lh_xpt_variable_has_name(&named, lh_str_view_empty()));
    EXPECT_FALSE(lh_xpt_variable_has_name(&named, lh_str_view_lit("")));
    EXPECT_FALSE(lh_xpt_variable_has_name(&nameless, lh_str_view_empty()));
    EXPECT_FALSE(lh_xpt_variable_has_name(&nameless, lh_str_view_lit("")));
    EXPECT_FALSE(lh_xpt_variable_has_name(&nameless, lh_str_view_lit("AGE")));
}

TEST(xpt_variable_get_name, is_empty_for_a_variable_that_has_no_name)
{
    lh_xpt_variable_t variable;
    lh_xpt_variable_init(&variable);

    EXPECT_EQ(text_of(lh_xpt_variable_get_name(&variable)), "");
}

TEST(xpt_variable, refuses_a_null_variable)
{
    LH_EXPECT_DEATH(lh_xpt_variable_get_name(nullptr));
    LH_EXPECT_DEATH(lh_xpt_variable_get_length(nullptr));
    LH_EXPECT_DEATH(lh_xpt_variable_get_offset(nullptr));
    LH_EXPECT_DEATH(lh_xpt_variable_get_kind(nullptr));
    LH_EXPECT_DEATH(lh_xpt_variable_is_character(nullptr));
    LH_EXPECT_DEATH(lh_xpt_variable_has_name(nullptr, lh_str_view_lit("AGE")));
    LH_EXPECT_DEATH(lh_xpt_variable_init(nullptr));
    LH_EXPECT_DEATH(lh_xpt_variable_set(nullptr, lh_str_view_lit("AGE"), 8U, 0U,
                                        lh_xpt_variable_kind_numeric));
    LH_EXPECT_DEATH(lh_xpt_variable_set_name(nullptr, lh_str_view_lit("AGE")));
    LH_EXPECT_DEATH(lh_xpt_variable_set_length(nullptr, 8U));
    LH_EXPECT_DEATH(lh_xpt_variable_set_offset(nullptr, 8U));
    LH_EXPECT_DEATH(lh_xpt_variable_set_kind(nullptr, lh_xpt_variable_kind_numeric));
}
