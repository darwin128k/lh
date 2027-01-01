/**
 * @file rect.c
 * @brief One rectangle of the drawing format: x, y, width, height.
 */

#include <lh/core/draw/rect.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
draw_rect_packs_origin_then_size(lh_test_t *test)
{
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 1, 2, 300, -4);
    lh_byte_t out[LH_DRAW_RECT_PACKED_SIZE];
    lh_draw_rect_pack(&rect, out);

    lh_test_check_block_eq(test, lh_test_block_from(out, sizeof(out)),
                           (lh_test_block_of(0x01, 0x00, 0x02, 0x00, 0x2C, 0x01, 0xFC, 0xFF)));

    lh_math_rect_t back;
    lh_draw_rect_unpack(&back, out);
    lh_test_check(test, lh_math_rect_eq(&back, &rect));
}

lh_void
draw_rect_is_packable_only_when_origin_and_size_are(lh_test_t *test)
{
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, -32768, 0, 32767, 1);
    lh_test_check(test, lh_draw_rect_is_packable(&rect));
    lh_math_rect_init(&rect, 0, 0, 40000, 1);
    lh_test_check(test, !lh_draw_rect_is_packable(&rect));
    lh_math_rect_init(&rect, 0, -40000, 1, 1);
    lh_test_check(test, !lh_draw_rect_is_packable(&rect));
}

lh_void
draw_rect_rounds_out_to_whole_cells(lh_test_t *test)
{
    lh_math_size_t cell;
    lh_math_size_init(&cell, 8, 4);
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 3, 5, 6, 2); /* x 3..9, y 5..7 */
    lh_math_rect_t out;
    lh_draw_rect_round_out(&rect, &cell, &out);
    lh_test_check_eq(test, lh_math_rect_get_x(&out), 0);
    lh_test_check_eq(test, lh_math_rect_get_y(&out), 4);
    lh_test_check_eq(test, lh_math_rect_get_width(&out), 16);
    lh_test_check_eq(test, lh_math_rect_get_height(&out), 4);

    lh_math_rect_init(&rect, 8, 4, 8, 4); /* already on the grid */
    lh_draw_rect_round_out(&rect, &cell, &out);
    lh_test_check(test, lh_math_rect_eq(&out, &rect));

    lh_math_rect_init(&rect, -3, -1, 2, 1); /* x -3..-1, y -1..0 */
    lh_draw_rect_round_out(&rect, &cell, &out);
    lh_test_check_eq(test, lh_math_rect_get_x(&out), -8);
    lh_test_check_eq(test, lh_math_rect_get_y(&out), -4);
    lh_test_check_eq(test, lh_math_rect_get_width(&out), 8);
    lh_test_check_eq(test, lh_math_rect_get_height(&out), 4);
}

/* The edges by plain 64-bit floor arithmetic, for any value. */
long long
floor_to(long long v, long long c)
{
    return (v >= 0 ? v / c : -((-v + c - 1) / c)) * c;
}

lh_void
check_rounded(lh_test_t *test, lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w,
              lh_math_scalar_t h, lh_math_scalar_t cw, lh_math_scalar_t ch)
{
    lh_math_size_t cell;
    lh_math_size_init(&cell, cw, ch);
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, x, y, w, h);
    const long long left = floor_to(x, cw);
    const long long top = floor_to(y, ch);
    const long long right = -floor_to(-((long long)x + w), cw);
    const long long bottom = -floor_to(-((long long)y + h), ch);
    lh_math_rect_t out;
    lh_draw_rect_round_out(&rect, &cell, &out);
    lh_test_at(test, x);
    lh_test_at(test, y);
    lh_test_check_eq(test, lh_math_rect_get_x(&out), left);
    lh_test_check_eq(test, lh_math_rect_get_y(&out), top);
    lh_test_check_eq(test, lh_math_rect_get_width(&out), right - left);
    lh_test_check_eq(test, lh_math_rect_get_height(&out), bottom - top);
    if (lh_draw_rect_is_packable(&rect))
    {
        lh_math_rect_t fast;
        lh_draw_rect_round_out_s32(&rect, &cell, &fast);
        lh_test_check(test, lh_math_rect_eq(&fast, &out));
    }
}

lh_void
draw_rect_rounds_out_in_32_bits_what_the_format_holds_and_in_64_bits_the_rest(lh_test_t *test)
{
    check_rounded(test, -32768, -32768, 32767, 32767, 8, 8); /* the format's extremes */
    check_rounded(test, 32760, 32766, 7, 1, 64, 224);
    check_rounded(test, -5, 3, 320, 224, 320, 8);
    check_rounded(test, 40000, -70000, 9, 9, 8, 8); /* beyond the format: 64 bits */
    check_rounded(test, 2000000000, 0, 100000000, 8, 7, 8);
}

lh_void
draw_rect_rounds_an_empty_rect_out_to_empty(lh_test_t *test)
{
    lh_math_size_t cell;
    lh_math_size_init(&cell, 8, 8);
    lh_math_rect_t rect;
    lh_math_rect_init(&rect, 5, 5, 0, 3);
    lh_math_rect_t out;
    lh_math_rect_init(&out, 1, 1, 1, 1);

    lh_draw_rect_round_out(&rect, &cell, &out);
    lh_test_check(test, lh_math_rect_is_empty(&out));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_rect, packs_origin_then_size),
    lh_test_entry_of(draw_rect, is_packable_only_when_origin_and_size_are),
    lh_test_entry_of(draw_rect, rounds_out_to_whole_cells),
    lh_test_entry_of(draw_rect,
                     rounds_out_in_32_bits_what_the_format_holds_and_in_64_bits_the_rest),
    lh_test_entry_of(draw_rect, rounds_an_empty_rect_out_to_empty),
};

const lh_test_list_t lh_core_draw_rect_tests = lh_test_list_initializer(entries);
