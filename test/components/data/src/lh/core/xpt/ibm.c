/**
 * @file ibm.c
 * @brief The IBM System/360 float of one XPORT numeric cell.
 */

#include <lh/core/real.h>
#include <lh/core/xpt/ibm.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/near.h>

/* 1.0: exponent 65, mantissa 0x100000, positive. */
static const lh_byte_t k_one[] = {0x41, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* 2.5: exponent 65, mantissa 0x280000, positive. */
static const lh_byte_t k_two_and_a_half[] = {0x41, 0x28, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* -1.0: the same as k_one with the sign bit set. */
static const lh_byte_t k_minus_one[] = {0xC1, 0x10, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* 100.0: exponent 66, mantissa 0x640000. */
static const lh_byte_t k_hundred[] = {0x42, 0x64, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* The missing value: a dot in the first byte. */
static const lh_byte_t k_missing[] = {0x2E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
/* A true zero: every byte zero. */
static const lh_byte_t k_zero[] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

lh_void
xpt_ibm_is_missing_is_the_dot_in_the_first_byte(lh_test_t *test)
{
    lh_test_check(test, lh_xpt_ibm_is_missing(k_missing));
    lh_test_check(test, !lh_xpt_ibm_is_missing(k_one));
    lh_test_check(test, !lh_xpt_ibm_is_missing(k_zero));
}

lh_void
xpt_ibm_is_negative_is_the_top_bit_of_the_first_byte(lh_test_t *test)
{
    lh_test_check(test, lh_xpt_ibm_is_negative(k_minus_one));
    lh_test_check(test, !lh_xpt_ibm_is_negative(k_one));
    lh_test_check(test, !lh_xpt_ibm_is_negative(k_missing));
}

lh_void
xpt_ibm_get_exponent_masks_the_sign_bit_away(lh_test_t *test)
{
    lh_test_check_eq(test, lh_xpt_ibm_get_exponent(k_one), 65U);
    lh_test_check_eq(test, lh_xpt_ibm_get_exponent(k_minus_one), 65U);
    lh_test_check_eq(test, lh_xpt_ibm_get_exponent(k_hundred), 66U);
    lh_test_check_eq(test, lh_xpt_ibm_get_exponent(k_zero), 0U);
}

lh_void
xpt_ibm_get_mantissa_reads_bytes_one_to_three_big_endian(lh_test_t *test)
{
    const lh_byte_t cell[] = {0x41, 0x12, 0x34, 0x56, 0xFF, 0xFF, 0xFF, 0xFF};

    lh_test_check_eq(test, lh_xpt_ibm_get_mantissa(cell), 0x123456U);
    lh_test_check_eq(test, lh_xpt_ibm_get_mantissa(k_one), 0x100000U);
    lh_test_check_eq(test, lh_xpt_ibm_get_mantissa(k_zero), 0U);
}

lh_void
xpt_ibm_get_shift_is_four_times_the_exponent_below_seventy(lh_test_t *test)
{
    lh_test_check_eq(test, lh_xpt_ibm_get_shift(k_one), -20);
    lh_test_check_eq(test, lh_xpt_ibm_get_shift(k_hundred), -16);
    lh_test_check_eq(test, lh_xpt_ibm_get_shift(k_zero), -280);
}

#if LH_REAL_ENABLED
lh_void
xpt_ibm_get_value_decodes_the_values_a_file_holds(lh_test_t *test)
{
    lh_test_check_real_eq(test, lh_xpt_ibm_get_value(k_one), (lh_real_t)1.0f);
    lh_test_check_real_eq(test, lh_xpt_ibm_get_value(k_two_and_a_half), (lh_real_t)2.5f);
    lh_test_check_real_eq(test, lh_xpt_ibm_get_value(k_minus_one), (lh_real_t)-1.0f);
    lh_test_check_real_eq(test, lh_xpt_ibm_get_value(k_hundred), (lh_real_t)100.0f);
    lh_test_check_real_eq(test, lh_xpt_ibm_get_value(k_zero), (lh_real_t)0.0f);
}
#endif /* LH_REAL_ENABLED */

lh_void
xpt_ibm_refuses_a_null_cell(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_xpt_ibm_is_missing(lh_null));
#if LH_REAL_ENABLED
    lh_test_check_death_of_assert(test, lh_xpt_ibm_get_value(lh_null));
#endif /* LH_REAL_ENABLED */
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(xpt_ibm_is_missing, is_the_dot_in_the_first_byte),
    lh_test_entry_of(xpt_ibm_is_negative, is_the_top_bit_of_the_first_byte),
    lh_test_entry_of(xpt_ibm_get_exponent, masks_the_sign_bit_away),
    lh_test_entry_of(xpt_ibm_get_mantissa, reads_bytes_one_to_three_big_endian),
    lh_test_entry_of(xpt_ibm_get_shift, is_four_times_the_exponent_below_seventy),
#if LH_REAL_ENABLED
    lh_test_entry_of(xpt_ibm_get_value, decodes_the_values_a_file_holds),
#endif /* LH_REAL_ENABLED */
    lh_test_entry_of(xpt_ibm, refuses_a_null_cell),
};

const lh_test_list_t lh_core_xpt_ibm_tests = lh_test_list_initializer(entries);
