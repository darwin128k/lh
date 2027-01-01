#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <lh/core/real.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/near.h>
#include <lh/test/random.h>
#include <lh/test/string.h>

#if LH_REAL_ENABLED

#    include <lh/core/real/bits.h>
#    include <lh/core/real/decimal.h>
#    include <lh/core/str/format/real.h>
#    include <lh/core/str/parse/real.h>

/* The reference: libc's correctly rounded conversion for this build's type. */
lh_real_t
reference(const char *text)
{
#    if LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE
    return strtod(text, lh_null);
#    else
    return strtof(text, lh_null);
#    endif
}

lh_bool_t
real_parse(const char *text, lh_real_t *out)
{
    return lh_str_ptr_parse_real(text, lh_test_text_get_size(text), out);
}

lh_test_string_t
real_format(lh_real_t value)
{
    char buf[LH_STR_FORMAT_REAL_SIZE_MAX];
    const lh_usize_t n = lh_str_ptr_format_real(value, buf, sizeof(buf));
    return lh_test_string_from_bytes(buf, n);
}

/* What the parser gives, or "fail", as bits for exact comparison. */
lh_test_string_t
parsed_bits(const char *text)
{
    lh_real_t value = 0;
    if (!real_parse(text, &value))
    {
        return lh_test_string_from("fail");
    }
    lh_test_string_t bits = {0};

    lh_test_string_append_number(&bits, lh_real_to_bits(value));
    return bits;
}

lh_test_string_t
reference_bits(const char *text)
{
    const lh_real_t value = reference(text);
    if (isinf(value))
    {
        return lh_test_string_from("fail");
    }
    lh_test_string_t bits = {0};

    lh_test_string_append_number(&bits, lh_real_to_bits(value));
    return bits;
}

/* ── decimal ─────────────────────────────────────────────────────────────── */

lh_void
real_decimal_takes_the_text_apart(lh_test_t *test)
{
    lh_real_decimal_t d;

    lh_test_require(test, lh_real_decimal_parse(&d, "-12.5e3", 7));
    lh_test_check_eq(test, lh_real_decimal_get_mantissa(&d), 125U);
    lh_test_check_eq(test, lh_real_decimal_get_exponent(&d), 2);
    lh_test_check(test, lh_real_decimal_is_negative(&d));
    lh_test_check(test, !lh_real_decimal_is_truncated(&d));

    lh_test_require(test, lh_real_decimal_parse(&d, "0.00120", 7));
    lh_test_check_eq(test, lh_real_decimal_get_mantissa(&d), 120U);
    lh_test_check_eq(test, lh_real_decimal_get_exponent(&d), -5);
}

lh_void
real_decimal_keeps_nineteen_digits_and_notes_the_rest(lh_test_t *test)
{
    const char *const many = "12345678901234567890123";

    lh_real_decimal_t d;
    lh_test_require(test, lh_real_decimal_parse(&d, many, lh_test_text_get_size(many)));
    lh_test_check_eq(test, lh_real_decimal_get_mantissa(&d), 1234567890123456789ULL);
    lh_test_check_eq(test, lh_real_decimal_get_exponent(&d), 4);
    lh_test_check(test, lh_real_decimal_is_truncated(&d));

    const char *const zeros = "1000000000000000000000000";
    lh_test_require(test, lh_real_decimal_parse(&d, zeros, lh_test_text_get_size(zeros)));
    lh_test_check(test, !lh_real_decimal_is_truncated(&d));
}

lh_void
real_decimal_accepts_and_rejects_forms(lh_test_t *test)
{
    lh_real_decimal_t d;
    const char *oks[] = {"0", "-0", ".5", "5.", "1e5", "1E+5", "1e-5", "007", "0.000"};

    for (lh_usize_t i_ok = 0; i_ok < sizeof(oks) / sizeof(oks[0]); ++i_ok)
    {
        const char *ok = oks[i_ok];

        lh_test_at(test, ok);
        lh_test_check(test, lh_real_decimal_parse(&d, ok, strlen(ok)));
    }
    static const char *const bads[] = {"",   "-",  ".",     "e5",  "1e",  "1e+",  "+1",
                                       " 1", "1 ", "1.2.3", "inf", "nan", "0x10", "1,5"};

    for (lh_usize_t i = 0; i < sizeof(bads) / sizeof(bads[0]); ++i)
    {
        const char *bad = bads[i];

        lh_test_at(test, bad);
        lh_test_check(test, !lh_real_decimal_parse(&d, bad, strlen(bad)));
    }
}

/* ── parse ───────────────────────────────────────────────────────────────── */

lh_void
str_ptr_parse_real_agrees_with_libc_on_hard_cases(lh_test_t *test)
{
    const char *texts[] = {
        "0",
        "-0",
        "1",
        "0.1",
        "0.2",
        "0.3",
        "1.5",
        "3.14159",
        "100",
        "1e23",
        "8.5e-5",
        "9007199254740993",        /* 2^53 + 1: a tie, to even */
        "9007199254740995",        /* 2^53 + 3: a tie, up to even */
        "2.2250738585072011e-308", /* the largest subnormal, almost */
        "2.2250738585072014e-308", /* the smallest normal */
        "4.9406564584124654e-324", /* the smallest subnormal */
        "2.4703282292062327e-324", /* just under half of it: zero */
        "2.4703282292062328e-324", /* just over half: the smallest */
        "1.7976931348623157e308",  /* the largest double */
        "1.7976931348623158e308",  /* still rounds to it */
        "1.7976931348623159e308",  /* infinity: fails */
        "1e-400",
        "1e400",
        "-1e400",
        "123456789012345678",
        "0.000000000000000000000001",
        "3.4028234663852886e38", /* the largest float */
        "3.4028235677973366e38", /* float infinity */
        "1.401298464324817e-45", /* the smallest float */
        "7.006492321624085e-46", /* half of it */
        "1.17549435e-38",
        "16777217",
        "33554435",
        "1e38",
        "1e39",
        "1e-46",
        "7e-46",
    };

    for (lh_usize_t i_text = 0; i_text < sizeof(texts) / sizeof(texts[0]); ++i_text)
    {
        const char *text = texts[i_text];

        lh_test_at(test, text);
        lh_test_check_strings_eq(test, parsed_bits(text), reference_bits(text));
    }
}

/* What a loop over many numbers asks: no text is made while the answer is yes. */
lh_bool_t
is_parsed_like_libc(const lh_char_t *text)
{
    const lh_real_t expected = reference(text);
    lh_real_t value = 0;

    if (!real_parse(text, &value))
    {
        return isinf(expected) ? lh_bool_true : lh_bool_false;
    }
    return lh_real_to_bits(value) == lh_real_to_bits(expected);
}

lh_void
str_ptr_parse_real_agrees_with_libc_on_random_numbers(lh_test_t *test)
{
    lh_test_random_t random;

    lh_test_random_init(&random, 20261022U);
    for (lh_usize_t i = 0u; i < 200000u; ++i)
    {
        /* A random finite value, printed with a random number of digits. */
        lh_u64_t bits = lh_test_random_next(&random);
        lh_char_t text[64];

#    if LH_LIBRARY_OPTION_REAL == LH_REAL_FLOAT
        bits &= 0xFFFFFFFFU;
#    endif
        const lh_real_t value = lh_real_from_bits(bits);

        if (!isfinite(value))
        {
            continue;
        }
        snprintf(text, sizeof(text), "%.*e", (int)(lh_test_random_next(&random) % 19U),
                 (double)value);
        lh_test_at_text(test, text);
        lh_test_require(test, is_parsed_like_libc(text));
    }
}

lh_void
str_ptr_parse_real_agrees_with_libc_on_random_digit_strings(lh_test_t *test)
{
    lh_test_random_t random;

    lh_test_random_init(&random, 42U);
    for (lh_usize_t i = 0u; i < 200000u; ++i)
    {
        /* Up to 19 digits (exact territory), any exponent the type can hold. */
        const lh_ullong_t digits = lh_test_random_next(&random) % 10000000000000000000ULL;
        const int exponent = (int)(lh_test_random_next(&random) % 700U) - 360;
        lh_char_t text[64];

        snprintf(text, sizeof(text), "%llue%d", digits, exponent);
        lh_test_at_text(test, text);
        lh_test_require(test, is_parsed_like_libc(text));
    }
}

lh_void
str_ptr_parse_real_rejects_what_is_not_a_number(lh_test_t *test)
{
    lh_real_t value = 7;
    lh_test_check(test, !real_parse("abc", &value));
    lh_test_check(test, !real_parse("1.0x", &value));
    lh_test_check(test, !real_parse("", &value));
    lh_test_check_real_eq(test, value, 7);
}

/* ── format ──────────────────────────────────────────────────────────────── */

#    if LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE
lh_void
str_ptr_format_real_lays_out_like_javascript(lh_test_t *test)
{
    lh_test_check_string_eq(test, real_format(0.0), "0");
    lh_test_check_string_eq(test, real_format(-0.0), "-0");
    lh_test_check_string_eq(test, real_format(1.0), "1");
    lh_test_check_string_eq(test, real_format(-1.5), "-1.5");
    lh_test_check_string_eq(test, real_format(0.1), "0.1");
    lh_test_check_string_eq(test, real_format(0.1 + 0.2), "0.30000000000000004");
    lh_test_check_string_eq(test, real_format(100.0), "100");
    lh_test_check_string_eq(test, real_format(123.456), "123.456");
    lh_test_check_string_eq(test, real_format(0.000001), "0.000001");
    lh_test_check_string_eq(test, real_format(1e-7), "1e-7");
    lh_test_check_string_eq(test, real_format(1.5e-7), "1.5e-7");
    lh_test_check_string_eq(test, real_format(1e20), "100000000000000000000");
    lh_test_check_string_eq(test, real_format(1e21), "1e+21");
    lh_test_check_string_eq(test, real_format(1.7976931348623157e308), "1.7976931348623157e+308");
    lh_test_check_string_eq(test, real_format(5e-324), "5e-324");
    lh_test_check_string_eq(test, real_format(-2.2250738585072014e-308),
                            "-2.2250738585072014e-308");
}
#    else
lh_void
str_ptr_format_real_gives_the_shortest_float_digits(lh_test_t *test)
{
    lh_test_check_string_eq(test, real_format(0.1f), "0.1");
    lh_test_check_string_eq(test, real_format(16777216.0f), "16777216");
    lh_test_check_string_eq(test, real_format(3.4028235e38f), "3.4028235e+38");
    lh_test_check_string_eq(test, real_format(1e-45f), "1e-45");
}
#    endif

lh_void
str_ptr_format_real_refuses_infinity_and_nan_and_a_short_buffer(lh_test_t *test)
{
    lh_test_check_string_eq(test, real_format(INFINITY), "");
    lh_test_check_string_eq(test, real_format(-INFINITY), "");
    lh_test_check_string_eq(test, real_format(NAN), "");
    char buf[4];
    lh_test_check_eq(test, lh_str_ptr_format_real((lh_real_t)123.5, buf, sizeof(buf)), 0U);
    lh_test_check_eq(test, lh_str_ptr_format_real((lh_real_t)12.5, buf, sizeof(buf)), 4U);
}

/* Digits of @p text before the exponent; zeros at either end are layout, not digits. */
lh_usize_t
count_digits(const lh_char_t *text)
{
    lh_usize_t count = 0u;
    lh_usize_t zeros = 0u;

    for (; *text != '\0' && *text != 'e'; ++text)
    {
        if (*text == '0')
        {
            ++zeros;
        }
        else if (*text >= '1' && *text <= '9')
        {
            count += count != 0u ? zeros + 1u : 1u;
            zeros = 0u;
        }
    }
    return count;
}

/* The fewest digits libc reads back as @p value. */
lh_usize_t
count_shortest_digits(lh_real_t value)
{
    lh_usize_t count = 0u;
    lh_char_t text[64];

    do
    {
        ++count;
        snprintf(text, sizeof(text), "%.*e", (int)count - 1, (double)value);
    } while (lh_real_to_bits(reference(text)) != lh_real_to_bits(value));
    return count_digits(text);
}

lh_void
str_ptr_format_real_every_number_reads_back_and_is_nearly_always_shortest(lh_test_t *test)
{
    lh_test_random_t random;
    lh_usize_t longer = 0u;
    lh_usize_t total = 0u;

    lh_test_random_init(&random, 7U);
    for (lh_usize_t i = 0u; i < 100000u; ++i)
    {
        lh_u64_t bits = lh_test_random_next(&random);
        lh_char_t text[LH_STR_FORMAT_REAL_SIZE_MAX + 1];
        lh_real_t parsed = 0;

#    if LH_LIBRARY_OPTION_REAL == LH_REAL_FLOAT
        bits &= 0xFFFFFFFFU;
#    endif
        const lh_real_t value = lh_real_from_bits(bits);

        if (!isfinite(value))
        {
            continue;
        }
        text[lh_str_ptr_format_real(value, text, LH_STR_FORMAT_REAL_SIZE_MAX)] = '\0';
        lh_test_at_text(test, text);
        /* Exactly the same number back, through libc and through our own parser. */
        lh_test_require_eq(test, lh_real_to_bits(reference(text)), lh_real_to_bits(value));
        lh_test_require(test, real_parse(text, &parsed));
        lh_test_require_eq(test, lh_real_to_bits(parsed), lh_real_to_bits(value));

        const lh_usize_t ours = count_digits(text);
        const lh_usize_t shortest = count_shortest_digits(value);

        lh_test_require_ge(test, ours, shortest);
        longer += ours > shortest ? 1u : 0u;
        ++total;
    }
    lh_test_leave(test);
    /* Grisu2 misses the shortest digits for a fraction of a percent of inputs. */
    lh_test_check_lt(test, longer * 100u, total);
}

lh_test_string_t
fixed(lh_real_t value, lh_usize_t decimals)
{
    char buf[64];
    const lh_usize_t n = lh_str_ptr_format_real_fixed(value, decimals, buf, sizeof(buf));
    return lh_test_string_from_bytes(buf, n);
}

lh_void
str_ptr_format_real_fixed_rounds_to_the_decimals_asked(lh_test_t *test)
{
    lh_test_check_string_eq(test, fixed((lh_real_t)3.14159, 2U), "3.14");
    lh_test_check_string_eq(test, fixed((lh_real_t)2.5, 0U), "3");
    lh_test_check_string_eq(test, fixed((lh_real_t)9.995, 2U), "10.00");
    lh_test_check_string_eq(test, fixed((lh_real_t)-0.004, 2U), "-0.00");
    lh_test_check_string_eq(test, fixed((lh_real_t)0, 6U), "0.000000");
    lh_test_check_string_eq(test, fixed((lh_real_t)1500, 1U), "1500.0");
    lh_test_check_string_eq(test, fixed((lh_real_t)0.0001234, 6U), "0.000123");
    lh_test_check_string_eq(test, fixed((lh_real_t)-12.75, 1U), "-12.8");
}

lh_void
str_ptr_format_real_fixed_refuses_what_has_no_number_text_or_no_room(lh_test_t *test)
{
    lh_test_check_string_eq(test, fixed(INFINITY, 2U), "");
    lh_test_check_string_eq(test, fixed(NAN, 2U), "");
    char buf[3];
    lh_test_check_eq(test, lh_str_ptr_format_real_fixed((lh_real_t)1.5, 2U, buf, sizeof(buf)), 0U);
}

#endif /* LH_REAL_ENABLED */

static const lh_test_entry_t entries[] = {
#if LH_REAL_ENABLED
    lh_test_entry_of(real_decimal, takes_the_text_apart),
    lh_test_entry_of(real_decimal, keeps_nineteen_digits_and_notes_the_rest),
    lh_test_entry_of(real_decimal, accepts_and_rejects_forms),
    lh_test_entry_of(str_ptr_parse_real, agrees_with_libc_on_hard_cases),
    lh_test_entry_of(str_ptr_parse_real, agrees_with_libc_on_random_numbers),
    lh_test_entry_of(str_ptr_parse_real, agrees_with_libc_on_random_digit_strings),
    lh_test_entry_of(str_ptr_parse_real, rejects_what_is_not_a_number),
#endif /* LH_REAL_ENABLED */
#if LH_REAL_ENABLED && LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE
    lh_test_entry_of(str_ptr_format_real, lays_out_like_javascript),
#endif /* LH_REAL_ENABLED && LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE */
#if LH_REAL_ENABLED && !(LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE)
    lh_test_entry_of(str_ptr_format_real, gives_the_shortest_float_digits),
#endif /* LH_REAL_ENABLED && !(LH_LIBRARY_OPTION_REAL == LH_REAL_DOUBLE) */
#if LH_REAL_ENABLED
    lh_test_entry_of(str_ptr_format_real, refuses_infinity_and_nan_and_a_short_buffer),
    lh_test_entry_of(str_ptr_format_real, every_number_reads_back_and_is_nearly_always_shortest),
    lh_test_entry_of(str_ptr_format_real_fixed, rounds_to_the_decimals_asked),
    lh_test_entry_of(str_ptr_format_real_fixed, refuses_what_has_no_number_text_or_no_room),
#endif /* LH_REAL_ENABLED */
};

const lh_test_list_t lh_core_real_tests = lh_test_list_initializer(entries);
