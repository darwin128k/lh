/**
 * @file value.c
 * @brief Tests for ::lh_web_js_value_t conversions, equality, and lifecycle.
 */

#include <math.h>

#include <lh/core/web/js/value.h>
#include <lh/test/near.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
to_std_string(lh_test_t *test, const lh_web_js_value_t *v)
{
    lh_str_t out;
    lh_str_init(&out);
    lh_test_check(test, lh_web_js_value_try_to_string(v, &out));
    lh_str_view_t view;
    lh_str_as_view(&out, &view);
    lh_test_string_t res =
        lh_test_string_from_bytes(lh_str_view_get_begin(&view), lh_str_view_get_size(&view));
    lh_str_deinit(&out);
    return res;
}

lh_void
web_js_value_constructors_and_to_bool(lh_test_t *test)
{
    lh_web_js_value_t v;
    lh_web_js_value_init(&v);
    lh_test_check(test, lh_web_js_value_has_kind(&v, lh_web_js_value_kind_undefined));
    lh_test_check(test, !lh_web_js_value_to_bool(&v));

    lh_web_js_value_set_null(&v);
    lh_test_check(test, lh_web_js_value_has_kind(&v, lh_web_js_value_kind_null));
    lh_test_check(test, !lh_web_js_value_to_bool(&v));

    lh_web_js_value_make_bool(&v, lh_bool_true);
    lh_test_check(test, lh_web_js_value_to_bool(&v));

    lh_web_js_value_make_number(&v, 0.0);
    lh_test_check(test, !lh_web_js_value_to_bool(&v));
    lh_web_js_value_make_number(&v, lh_web_js_value_nan());
    lh_test_check(test, !lh_web_js_value_to_bool(&v));
    lh_web_js_value_make_number(&v, 42.0);
    lh_test_check(test, lh_web_js_value_to_bool(&v));

    lh_web_js_value_make_string(&v, lh_str_view_lit(""));
    lh_test_check(test, !lh_web_js_value_to_bool(&v));
    lh_web_js_value_make_string(&v, lh_str_view_lit("0"));
    lh_test_check(test, lh_web_js_value_to_bool(&v));

    int dummy = 0;
    lh_web_js_value_make_object(&v, &dummy);
    lh_test_check(test, lh_web_js_value_to_bool(&v));

    lh_web_js_value_deinit(&v);
}

lh_void
web_js_value_to_number_and_to_string(lh_test_t *test)
{
    lh_web_js_value_t v;
    lh_web_js_value_init(&v);

    lh_test_check(test, isnan(lh_web_js_value_to_number(&v)));
    lh_test_check_string_eq(test, to_std_string(test, &v), "undefined");

    lh_web_js_value_set_null(&v);
    lh_test_check_real_eq(test, lh_web_js_value_to_number(&v), 0.0);
    lh_test_check_string_eq(test, to_std_string(test, &v), "null");

    lh_web_js_value_make_bool(&v, lh_bool_true);
    lh_test_check_real_eq(test, lh_web_js_value_to_number(&v), 1.0);
    lh_test_check_string_eq(test, to_std_string(test, &v), "true");

    lh_web_js_value_make_number(&v, 12.5);
    lh_test_check_string_eq(test, to_std_string(test, &v), "12.5");

    lh_web_js_value_make_string(&v, lh_str_view_lit("3.25"));
    lh_test_check_real_eq(test, lh_web_js_value_to_number(&v), 3.25);

    lh_web_js_value_make_string(&v, lh_str_view_lit(""));
    lh_test_check_real_eq(test, lh_web_js_value_to_number(&v), 0.0);

    lh_web_js_value_make_string(&v, lh_str_view_lit("abc"));
    lh_test_check(test, isnan(lh_web_js_value_to_number(&v)));

    lh_web_js_value_deinit(&v);
}

lh_void
web_js_value_equality_and_assign(lh_test_t *test)
{
    lh_web_js_value_t a;
    lh_web_js_value_t b;
    lh_web_js_value_init(&a);
    lh_web_js_value_init(&b);

    lh_web_js_value_set_null(&b);
    lh_test_check(test, !lh_web_js_value_strict_equals(&a, &b));
    lh_test_check(test, lh_web_js_value_equals(&a, &b));

    lh_web_js_value_make_number(&a, 5.0);
    lh_web_js_value_make_string(&b, lh_str_view_lit("5"));
    lh_test_check(test, !lh_web_js_value_strict_equals(&a, &b));
    lh_test_check(test, lh_web_js_value_equals(&a, &b));

    lh_web_js_value_assign(&a, &b);
    lh_test_check(test, lh_web_js_value_strict_equals(&a, &b));

    lh_web_js_value_make_number(&a, lh_web_js_value_nan());
    lh_web_js_value_make_number(&b, lh_web_js_value_nan());
    lh_test_check(test, !lh_web_js_value_strict_equals(&a, &b));

    lh_web_js_value_deinit(&a);
    lh_web_js_value_deinit(&b);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_js_value, constructors_and_to_bool),
    lh_test_entry_of(web_js_value, to_number_and_to_string),
    lh_test_entry_of(web_js_value, equality_and_assign),
};

const lh_test_list_t lh_core_web_js_value_tests = lh_test_list_initializer(entries);
