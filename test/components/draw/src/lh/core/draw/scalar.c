/**
 * @file scalar.c
 * @brief One coordinate of the drawing format: s16, little-endian.
 */

#include <lh/core/draw/scalar.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
draw_scalar_the_s16_range_is_packable_and_nothing_past_it(lh_test_t *test)
{
    lh_test_check(test, lh_draw_scalar_is_packable(0));
    lh_test_check(test, lh_draw_scalar_is_packable(-32768));
    lh_test_check(test, lh_draw_scalar_is_packable(32767));
    lh_test_check(test, !lh_draw_scalar_is_packable(-32769));
    lh_test_check(test, !lh_draw_scalar_is_packable(32768));
}

lh_void
draw_scalar_packs_little_endian_on_every_cpu(lh_test_t *test)
{
    lh_byte_t out[2];

    lh_draw_scalar_pack(0x1234, out);
    lh_test_check_eq(test, out[0], 0x34);
    lh_test_check_eq(test, out[1], 0x12);
    lh_draw_scalar_pack(-2, out);
    lh_test_check_eq(test, out[0], 0xFE);
    lh_test_check_eq(test, out[1], 0xFF);
    lh_draw_scalar_pack(-32768, out);
    lh_test_check_eq(test, out[0], 0x00);
    lh_test_check_eq(test, out[1], 0x80);
}

lh_void
draw_scalar_unpack_sign_extends_and_round_trips(lh_test_t *test)
{
    const lh_byte_t minus_one[] = {0xFF, 0xFF};
    const lh_byte_t max[] = {0xFF, 0x7F};
    lh_test_check_eq(test, lh_draw_scalar_unpack(minus_one), -1);
    lh_test_check_eq(test, lh_draw_scalar_unpack(max), 32767);

    const lh_math_scalar_t values[] = {-32768, -300, -1, 0, 1, 255, 256, 32767};

    for (lh_usize_t i_value = 0; i_value < sizeof(values) / sizeof(values[0]); ++i_value)
    {
        const lh_math_scalar_t value = values[i_value];

        lh_byte_t out[2];
        lh_draw_scalar_pack(value, out);
        lh_test_check_eq(test, lh_draw_scalar_unpack(out), value);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_scalar, the_s16_range_is_packable_and_nothing_past_it),
    lh_test_entry_of(draw_scalar, packs_little_endian_on_every_cpu),
    lh_test_entry_of(draw_scalar, unpack_sign_extends_and_round_trips),
};

const lh_test_list_t lh_core_draw_scalar_tests = lh_test_list_initializer(entries);
