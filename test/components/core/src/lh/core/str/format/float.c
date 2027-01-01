#include <string.h>

#include <lh/core/str/format/float.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
float_format(lh_u32_t bits, lh_usize_t digits)
{
    float value;
    memcpy(&value, &bits, sizeof value);
    char out[64];
    const lh_usize_t n = lh_str_ptr_format_float(value, digits, out, sizeof out);
    return lh_test_string_from_bytes(out, n);
}

lh_void
str_format_float_writes_shortest_g_style_text(lh_test_t *test)
{
    lh_test_check_string_eq(test, float_format(0x3f800000U, 0), "1");
    lh_test_check_string_eq(test, float_format(0x3dcccccdU, 0), "0.1");
    lh_test_check_string_eq(test, float_format(0x3dcccccdU, 9), "0.100000001");
    lh_test_check_string_eq(test, float_format(0x461c3c00U, 0), "9999");
    lh_test_check_string_eq(test, float_format(0x38d1b717U, 0), "0.0001");
    lh_test_check_string_eq(test, float_format(0xc0490fdbU, 6), "-3.14159");
}

lh_void
str_format_float_switches_to_exponent_form_outside_the_precision(lh_test_t *test)
{
    lh_test_check_string_eq(test, float_format(0x4e6e6b28U, 0), "1e+09");
    lh_test_check_string_eq(test, float_format(0x447a0000U, 3), "1e+03");
    lh_test_check_string_eq(test, float_format(0x7f7fffffU, 3), "3.4e+38");
    lh_test_check_string_eq(test, float_format(0x00000001U, 0),
                            "1.4013e-45"); // the smallest subnormal
}

lh_void
str_format_float_rounds_half_to_even_and_carries_into_the_exponent(lh_test_t *test)
{
    lh_test_check_string_eq(test, float_format(0x3f7fffffU, 2), "1"); // 0.99999994 to two digits
}

lh_void
str_format_float_writes_special_values(lh_test_t *test)
{
    lh_test_check_string_eq(test, float_format(0x80000000U, 0), "-0");
    lh_test_check_string_eq(test, float_format(0xff800000U, 0), "-inf");
    lh_test_check_string_eq(test, float_format(0x7fc00000U, 0), "nan");
}

lh_void
str_format_float_writes_nothing_when_it_does_not_fit(lh_test_t *test)
{
    char out[4] = {'x', 'x', 'x', 'x'};
    lh_test_check_eq(test, lh_str_ptr_format_float(-3.14159f, 6, out, sizeof out), 0u);
    lh_test_check_eq(test, out[0], 'x');
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_format_float, writes_shortest_g_style_text),
    lh_test_entry_of(str_format_float, switches_to_exponent_form_outside_the_precision),
    lh_test_entry_of(str_format_float, rounds_half_to_even_and_carries_into_the_exponent),
    lh_test_entry_of(str_format_float, writes_special_values),
    lh_test_entry_of(str_format_float, writes_nothing_when_it_does_not_fit),
};

const lh_test_list_t lh_core_str_format_float_tests = lh_test_list_initializer(entries);
