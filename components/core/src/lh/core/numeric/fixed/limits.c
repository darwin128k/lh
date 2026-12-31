#include <lh/core/numeric/fixed/limits.h>
#include <lh/core/assert/static.h>

/*
 * LH_*_T_MIN / LH_*_T_MAX from lh/core/numeric/fixed/limits.h read interval struct members
 * and are not C constant expressions, so they cannot appear in _Static_assert under GCC.
 * These checks compute the same bounds with lh_numeric_limit_* and hold each type of the
 * fixed family (lh/core/numeric/fixed/types.h) to its exact width, whatever the base C
 * type behind it is on the target. The sizes are checked in types.c.
 */

lh_assert_static(lh_numeric_limit_umin(lh_u8_t) == 0, "lh_u8_t minimum must be 0");
lh_assert_static(lh_numeric_limit_umax(lh_u8_t) == 255U, "lh_u8_t must be 8-bit unsigned");
lh_assert_static(lh_numeric_limit_umin(lh_u16_t) == 0, "lh_u16_t minimum must be 0");
lh_assert_static(lh_numeric_limit_umax(lh_u16_t) == 65535U, "lh_u16_t must be 16-bit unsigned");
lh_assert_static(lh_numeric_limit_umin(lh_u32_t) == 0, "lh_u32_t minimum must be 0");
lh_assert_static(lh_numeric_limit_umax(lh_u32_t) == 4294967295UL,
                 "lh_u32_t must be 32-bit unsigned");
lh_assert_static(lh_numeric_limit_umin(lh_u64_t) == 0, "lh_u64_t minimum must be 0");
lh_assert_static(lh_numeric_limit_umax(lh_u64_t) == 18446744073709551615ULL,
                 "lh_u64_t must be 64-bit unsigned");

lh_assert_static(lh_numeric_limit_smin(lh_s8_t) == -128, "lh_s8_t must be 8-bit signed");
lh_assert_static(lh_numeric_limit_smax(lh_s8_t) == 127, "lh_s8_t must be 8-bit signed");
lh_assert_static(lh_numeric_limit_smin(lh_s16_t) == -32767 - 1, "lh_s16_t must be 16-bit signed");
lh_assert_static(lh_numeric_limit_smax(lh_s16_t) == 32767, "lh_s16_t must be 16-bit signed");
lh_assert_static(lh_numeric_limit_smin(lh_s32_t) == -2147483647L - 1,
                 "lh_s32_t must be 32-bit signed");
lh_assert_static(lh_numeric_limit_smax(lh_s32_t) == 2147483647L, "lh_s32_t must be 32-bit signed");
lh_assert_static(lh_numeric_limit_smin(lh_s64_t) == -9223372036854775807LL - 1,
                 "lh_s64_t must be 64-bit signed");
lh_assert_static(lh_numeric_limit_smax(lh_s64_t) == 9223372036854775807LL,
                 "lh_s64_t must be 64-bit signed");
