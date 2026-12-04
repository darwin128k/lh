/**
 * @file ref.c
 * @brief Implementation of `lh/core/xlsx/ref.h`.
 */

#include <lh/core/xlsx/ref.h>
#include <lh/core/assert.h>
#include <lh/core/char/digit.h>
#include <lh/core/math/ops.h>
#include <lh/core/str/parse/ullong.h>
#include <lh/core/util/numeric.h>

/* ── parsing ─────────────────────────────────────────────────────────────── */
lh_bool_t
lh_xlsx_ref_try_parse(lh_str_view_t ref, lh_usize_t *column, lh_usize_t *row)
{
    lh_assert_runtime_ref(column);
    lh_assert_runtime_ref(row);

    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(ref));
    lh_uint_t letters_value = 0U;
    lh_uint_t ones = 0U;
    lh_usize_t letters = 0U;

    /* Bijective base 26: `A` is 1 and `Z` is 26, so the letters alone are not
       a plain base-26 number. `letters_value` accumulates them as 0..25 and
       `ones` the +1 every position carries; the two together are the 1-based
       column number. At most three letters, so neither can overflow. */
    while (lh_math_lt(letters, size) && lh_math_lt(letters, LH_XLSX_REF_LETTERS_MAX) &&
           lh_char_is_upper(lh_str_view_get_char_from_begin(lh_addr_of(ref), letters)))
    {
        const lh_char_t ch = lh_str_view_get_char_from_begin(lh_addr_of(ref), letters);
        const lh_byte_t digit = lh_cast_static(
            lh_byte_t, lh_math_sub(lh_char_ord(ch), lh_char_ord(lh_char_map_capital_a)));

        if (!lh_char_digit_accumulate_radix(lh_addr_of(letters_value), digit, LH_XLSX_REF_RADIX) ||
            !lh_char_digit_accumulate_radix(lh_addr_of(ones), 1U, LH_XLSX_REF_RADIX))
        {
            return lh_bool_false;
        }
        letters = lh_math_add_one(letters);
    }
    if (lh_math_is_zero(letters) || lh_math_ge(letters, size))
    {
        return lh_bool_false;
    }

    lh_str_view_t digits;

    lh_str_view_from_offset(lh_addr_of(ref), letters, lh_math_sub(size, letters),
                            lh_addr_of(digits));

    lh_ullong_t parsed = 0U;

    /* The row number starts at 1: `A0` is not a reference. */
    if (!lh_str_ptr_parse_ullong_digits(lh_str_view_get_data(lh_addr_of(digits)),
                                        lh_str_view_get_size(lh_addr_of(digits)),
                                        lh_numeric_limit_max(lh_usize_t), lh_addr_of(parsed)) ||
        lh_math_is_zero(parsed))
    {
        return lh_bool_false;
    }
    lh_ptr_deref(column) =
        lh_cast_static(lh_usize_t, lh_math_sub_one(lh_math_add(letters_value, ones)));
    lh_ptr_deref(row) = lh_cast_static(lh_usize_t, parsed);
    return lh_bool_true;
}

lh_bool_t
lh_xlsx_ref_is_valid(lh_str_view_t ref)
{
    lh_usize_t column = 0U;
    lh_usize_t row = 0U;

    return lh_xlsx_ref_try_parse(ref, lh_addr_of(column), lh_addr_of(row));
}

lh_bool_t
lh_xlsx_ref_try_get_column(lh_str_view_t ref, lh_usize_t *out)
{
    lh_usize_t row = 0U;

    return lh_xlsx_ref_try_parse(ref, out, lh_addr_of(row));
}

lh_bool_t
lh_xlsx_ref_try_get_row(lh_str_view_t ref, lh_usize_t *out)
{
    lh_usize_t column = 0U;

    return lh_xlsx_ref_try_parse(ref, lh_addr_of(column), out);
}

lh_usize_t
lh_xlsx_ref_get_column(lh_str_view_t ref)
{
    lh_usize_t column = 0U;

    lh_runtime_check_ifn(lh_xlsx_ref_try_get_column(ref, lh_addr_of(column)),
                         lh_runtime_error_code_invalid_argument);
    return column;
}

lh_usize_t
lh_xlsx_ref_get_row(lh_str_view_t ref)
{
    lh_usize_t row = 0U;

    lh_runtime_check_ifn(lh_xlsx_ref_try_get_row(ref, lh_addr_of(row)),
                         lh_runtime_error_code_invalid_argument);
    return row;
}

/* ── writing ─────────────────────────────────────────────────────────────── */
lh_bool_t
lh_xlsx_ref_try_append_column(lh_usize_t column, lh_str_t *out)
{
    lh_assert_runtime_ref(out);
    if (lh_math_gt(column, LH_XLSX_REF_COLUMN_MAX))
    {
        return lh_bool_false;
    }

    /* At most LH_XLSX_REF_COLUMN_MAX, which is `ZZZ`: the loop below runs at
       most LH_XLSX_REF_LETTERS_MAX times, so `letters` cannot overflow. */
    lh_char_t letters[LH_XLSX_REF_LETTERS_MAX];
    lh_usize_t count = 0U;
    lh_usize_t value = lh_math_add_one(column);

    while (lh_math_gt(value, 0U))
    {
        value = lh_math_sub_one(value);
        letters[count] = lh_char_ord_to(
            lh_char_t, lh_math_add(lh_cast_static(lh_usize_t, lh_char_ord(lh_char_map_capital_a)),
                                   lh_math_mod(value, LH_XLSX_REF_RADIX)));
        count = lh_math_add_one(count);
        value = lh_math_div(value, LH_XLSX_REF_RADIX);
    }
    /* The letters come out least significant first. */
    for (lh_usize_t i = count; lh_math_gt(i, 0U); i = lh_math_sub_one(i))
    {
        lh_str_push_back(out, letters[lh_math_sub_one(i)]);
    }
    return lh_bool_true;
}

lh_void
lh_xlsx_ref_append_column(lh_usize_t column, lh_str_t *out)
{
    lh_runtime_check_ifn(lh_xlsx_ref_try_append_column(column, out),
                         lh_runtime_error_code_invalid_argument);
}
