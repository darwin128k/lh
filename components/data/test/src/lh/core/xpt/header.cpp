/**
 * @file header.cpp
 * @brief Finding and reading the `HEADER RECORD*******` lines of an XPORT file.
 */

#include <gtest/gtest.h>

#include <lh/core/xpt/header.h>
#include <lh/expect/death.h>

#include <string>

namespace
{

const char k_marker[] = "HEADER RECORD*******";
const char k_namestr[] = "NAMESTR HEADER RECORD!!!!!!!";
const char k_obs[] = "OBS     HEADER RECORD!!!!!!!";

void
append_record(std::string &bytes, const std::string &name)
{
    std::string record(80, ' ');
    record.replace(0, 20, k_marker);
    record.replace(20, name.size(), name);
    bytes += record;
}

lh_memory_view_t
view_of(const std::string &bytes)
{
    lh_memory_view_t view;
    lh_memory_view_init(&view, bytes.data(), bytes.size());
    return view;
}

} // namespace

TEST(xpt_header_find, returns_the_offset_of_the_named_record)
{
    std::string bytes;
    append_record(bytes, "LIBRARY HEADER RECORD!!!!!!!");
    append_record(bytes, k_namestr);
    append_record(bytes, k_obs);
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_EQ(lh_xpt_header_find(&view, lh_str_view_lit("LIBRARY HEADE")), 0U);
    EXPECT_EQ(lh_xpt_header_find(&view, lh_str_view_lit("NAMESTR HEADE")), 80U);
    EXPECT_EQ(lh_xpt_header_find(&view, lh_str_view_lit("OBS     HEAD")), 160U);
}

TEST(xpt_header_find, keeps_the_last_record_of_that_name)
{
    std::string bytes;
    append_record(bytes, k_namestr);
    append_record(bytes, k_obs);
    append_record(bytes, k_namestr);
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_EQ(lh_xpt_header_find(&view, lh_str_view_lit("NAMESTR HEADE")), 160U);
}

TEST(xpt_header_find, reports_no_record_at_all)
{
    const std::string bytes(400, 'A');
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_EQ(lh_xpt_header_find(&view, lh_str_view_lit("NAMESTR HEADE")), LH_XPT_HEADER_INVALID);
}

TEST(xpt_header_has_name, compares_the_bytes_at_offset_twenty)
{
    std::string bytes;
    append_record(bytes, k_namestr);
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_TRUE(lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("NAMESTR HEADE")));
    /* One byte more is one byte more of the record to match, and it matches too. */
    EXPECT_TRUE(lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("NAMESTR HEADER")));
    EXPECT_FALSE(lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("OBS     HEAD")));
    EXPECT_FALSE(lh_xpt_header_has_name(&view, 0U, lh_str_view_lit("NAMESTR HEADE ")));
}

TEST(xpt_header_has_name, refuses_a_record_that_runs_past_the_end)
{
    std::string bytes;
    append_record(bytes, k_namestr);
    const lh_memory_view_t view = view_of(bytes);

    EXPECT_FALSE(lh_xpt_header_has_name(&view, 75U, lh_str_view_lit("NAMESTR HEADE")));
    EXPECT_FALSE(lh_xpt_header_has_name(&view, 80U, lh_str_view_lit("NAMESTR HEADE")));
}

TEST(xpt_header_get_nvars, reads_the_right_aligned_decimal_at_offset_54)
{
    std::string bytes;
    append_record(bytes, k_namestr);

    bytes.replace(54, 4, "  12");
    lh_memory_view_t view = view_of(bytes);
    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 0U), 12U);

    bytes.replace(54, 4, "0012");
    view = view_of(bytes);
    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 0U), 12U);

    bytes.replace(54, 4, "9999");
    view = view_of(bytes);
    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 0U), 9999U);
}

TEST(xpt_header_get_nvars, reports_zero_when_the_field_is_not_a_number)
{
    std::string bytes;
    append_record(bytes, k_namestr);

    bytes.replace(54, 4, "    ");
    lh_memory_view_t view = view_of(bytes);
    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 0U), 0U);

    bytes.replace(54, 4, "1 2 ");
    view = view_of(bytes);
    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 0U), 0U);

    bytes.replace(54, 4, "12x4");
    view = view_of(bytes);
    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 0U), 0U);

    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 70U), 0U);
    EXPECT_EQ(lh_xpt_header_get_nvars(&view, 400U), 0U);
}

TEST(xpt_header, refuses_a_null_view)
{
    LH_EXPECT_DEATH(lh_xpt_header_find(nullptr, lh_str_view_lit("NAMESTR HEADE")));
    LH_EXPECT_DEATH(lh_xpt_header_get_nvars(nullptr, 0U));
}
