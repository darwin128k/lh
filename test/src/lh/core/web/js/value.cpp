/**
 * @file value.cpp
 * @brief Tests for ::lh_web_js_value_t conversions, equality, and lifecycle.
 */

#include <gtest/gtest.h>

#include <lh/core/web/js/value.h>

#include <cmath>
#include <string>

namespace
{
std::string
to_std_string(const lh_web_js_value_t *v)
{
    lh_str_t out;
    lh_str_init(&out);
    EXPECT_TRUE(lh_web_js_value_try_to_string(v, &out));
    lh_str_view_t view;
    lh_str_as_view(&out, &view);
    std::string res(lh_str_view_get_begin(&view), lh_str_view_get_size(&view));
    lh_str_deinit(&out);
    return res;
}
} // namespace

TEST(web_js_value, constructors_and_to_bool)
{
    lh_web_js_value_t v;
    lh_web_js_value_init(&v);
    EXPECT_TRUE(lh_web_js_value_has_kind(&v, lh_web_js_value_kind_undefined));
    EXPECT_FALSE(lh_web_js_value_to_bool(&v));

    lh_web_js_value_set_null(&v);
    EXPECT_TRUE(lh_web_js_value_has_kind(&v, lh_web_js_value_kind_null));
    EXPECT_FALSE(lh_web_js_value_to_bool(&v));

    lh_web_js_value_make_bool(&v, lh_bool_true);
    EXPECT_TRUE(lh_web_js_value_to_bool(&v));

    lh_web_js_value_make_number(&v, 0.0);
    EXPECT_FALSE(lh_web_js_value_to_bool(&v));
    lh_web_js_value_make_number(&v, lh_web_js_value_nan());
    EXPECT_FALSE(lh_web_js_value_to_bool(&v));
    lh_web_js_value_make_number(&v, 42.0);
    EXPECT_TRUE(lh_web_js_value_to_bool(&v));

    lh_web_js_value_make_string(&v, lh_str_view_lit(""));
    EXPECT_FALSE(lh_web_js_value_to_bool(&v));
    lh_web_js_value_make_string(&v, lh_str_view_lit("0"));
    EXPECT_TRUE(lh_web_js_value_to_bool(&v));

    int dummy = 0;
    lh_web_js_value_make_object(&v, &dummy);
    EXPECT_TRUE(lh_web_js_value_to_bool(&v));

    lh_web_js_value_deinit(&v);
}

TEST(web_js_value, to_number_and_to_string)
{
    lh_web_js_value_t v;
    lh_web_js_value_init(&v);

    EXPECT_TRUE(std::isnan(lh_web_js_value_to_number(&v)));
    EXPECT_EQ(to_std_string(&v), "undefined");

    lh_web_js_value_set_null(&v);
    EXPECT_EQ(lh_web_js_value_to_number(&v), 0.0);
    EXPECT_EQ(to_std_string(&v), "null");

    lh_web_js_value_make_bool(&v, lh_bool_true);
    EXPECT_EQ(lh_web_js_value_to_number(&v), 1.0);
    EXPECT_EQ(to_std_string(&v), "true");

    lh_web_js_value_make_number(&v, 12.5);
    EXPECT_EQ(to_std_string(&v), "12.5");

    lh_web_js_value_make_string(&v, lh_str_view_lit("3.25"));
    EXPECT_EQ(lh_web_js_value_to_number(&v), 3.25);

    lh_web_js_value_make_string(&v, lh_str_view_lit(""));
    EXPECT_EQ(lh_web_js_value_to_number(&v), 0.0);

    lh_web_js_value_make_string(&v, lh_str_view_lit("abc"));
    EXPECT_TRUE(std::isnan(lh_web_js_value_to_number(&v)));

    lh_web_js_value_deinit(&v);
}

TEST(web_js_value, equality_and_assign)
{
    lh_web_js_value_t a;
    lh_web_js_value_t b;
    lh_web_js_value_init(&a);
    lh_web_js_value_init(&b);

    lh_web_js_value_set_null(&b);
    EXPECT_FALSE(lh_web_js_value_strict_equals(&a, &b));
    EXPECT_TRUE(lh_web_js_value_equals(&a, &b));

    lh_web_js_value_make_number(&a, 5.0);
    lh_web_js_value_make_string(&b, lh_str_view_lit("5"));
    EXPECT_FALSE(lh_web_js_value_strict_equals(&a, &b));
    EXPECT_TRUE(lh_web_js_value_equals(&a, &b));

    lh_web_js_value_assign(&a, &b);
    EXPECT_TRUE(lh_web_js_value_strict_equals(&a, &b));

    lh_web_js_value_make_number(&a, lh_web_js_value_nan());
    lh_web_js_value_make_number(&b, lh_web_js_value_nan());
    EXPECT_FALSE(lh_web_js_value_strict_equals(&a, &b));

    lh_web_js_value_deinit(&a);
    lh_web_js_value_deinit(&b);
}
