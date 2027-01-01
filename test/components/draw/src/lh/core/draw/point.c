/**
 * @file point.c
 * @brief One point of the drawing format: x, then y.
 */

#include <lh/core/draw/point.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
draw_point_packs_x_then_y(lh_test_t *test)
{
    lh_math_point_t point;
    lh_math_point_init(&point, 1, -1);
    lh_byte_t out[LH_DRAW_POINT_PACKED_SIZE];
    lh_draw_point_pack(&point, out);

    lh_test_check_block_eq(test, lh_test_block_from(out, sizeof(out)),
                           (lh_test_block_of(0x01, 0x00, 0xFF, 0xFF)));

    lh_math_point_t back;
    lh_draw_point_unpack(&back, out);
    lh_test_check_eq(test, lh_math_point_get_x(&back), 1);
    lh_test_check_eq(test, lh_math_point_get_y(&back), -1);
}

lh_void
draw_point_is_packable_only_when_both_coordinates_are(lh_test_t *test)
{
    lh_math_point_t point;
    lh_math_point_init(&point, 32767, -32768);
    lh_test_check(test, lh_draw_point_is_packable(&point));
    lh_math_point_init(&point, 32768, 0);
    lh_test_check(test, !lh_draw_point_is_packable(&point));
    lh_math_point_init(&point, 0, -32769);
    lh_test_check(test, !lh_draw_point_is_packable(&point));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_point, packs_x_then_y),
    lh_test_entry_of(draw_point, is_packable_only_when_both_coordinates_are),
};

const lh_test_list_t lh_core_draw_point_tests = lh_test_list_initializer(entries);
