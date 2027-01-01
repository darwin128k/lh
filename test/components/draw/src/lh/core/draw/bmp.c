/**
 * @file bmp.c
 * @brief Tests for ::lh_draw_bmp_try_probe and ::lh_draw_bmp_try_decode.
 */

#include <lh/core/draw/bmp.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
push_le16(lh_test_block_t *out, lh_u16_t v)
{
    lh_test_block_append_byte(out, (lh_byte_t)(v & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 8U) & 0xFFU));
}

lh_void
push_le32(lh_test_block_t *out, lh_u32_t v)
{
    lh_test_block_append_byte(out, (lh_byte_t)(v & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 8U) & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 16U) & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 24U) & 0xFFU));
}

/* Two pixels, blue first, and the two bytes that fill the row up. */
lh_void
append_row(lh_test_block_t *out, lh_byte_t b0, lh_byte_t g0, lh_byte_t r0, lh_byte_t b1,
           lh_byte_t g1, lh_byte_t r1)
{
    const lh_byte_t row[] = {b0, g0, r0, b1, g1, r1, 0, 0};

    lh_test_block_append(out, row, sizeof(row));
}

lh_test_block_t
make_bmp_24_bottom_up_2x2(lh_void)
{
    lh_test_block_t bmp = {0};
    // File header (14 bytes)
    lh_test_block_append_byte(&bmp, 'B');
    lh_test_block_append_byte(&bmp, 'M');
    push_le32(&bmp, 54U + 16U); // 2 rows * (6 bytes + 2 padding) = 16 bytes
    push_le16(&bmp, 0U);
    push_le16(&bmp, 0U);
    push_le32(&bmp, 54U);

    // DIB header (40 bytes)
    push_le32(&bmp, 40U);
    push_le32(&bmp, 2U);
    push_le32(&bmp, 2U);
    push_le16(&bmp, 1U);
    push_le16(&bmp, 24U);
    push_le32(&bmp, 0U);
    push_le32(&bmp, 16U);
    push_le32(&bmp, 0U);
    push_le32(&bmp, 0U);
    push_le32(&bmp, 0U);
    push_le32(&bmp, 0U);

    // Bottom row (y=1): blue (0,0,255), white (255,255,255) + 2 pad bytes
    append_row(&bmp, 255, 0, 0, 255, 255, 255);
    // Top row (y=0): red (255,0,0), green (0,255,0) + 2 pad bytes
    append_row(&bmp, 0, 0, 255, 0, 255, 0);
    return bmp;
}

lh_void
draw_bmp_probe_and_decode_24bpp_bottom_up(lh_test_t *test)
{
    const lh_test_block_t bmp = make_bmp_24_bottom_up_2x2();
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_test_require(test, lh_draw_bmp_try_probe(bmp.data, bmp.size, &w, &h));
    lh_test_check_eq(test, w, 2U);
    lh_test_check_eq(test, h, 2U);

    lh_byte_t rgba[16U] = {0};
    lh_test_require(test, lh_draw_bmp_try_decode(bmp.data, bmp.size, rgba, sizeof(rgba), &w, &h));
    // y=0: red, green
    lh_test_check_eq(test, rgba[0], 255U);
    lh_test_check_eq(test, rgba[1], 0U);
    lh_test_check_eq(test, rgba[2], 0U);
    lh_test_check_eq(test, rgba[3], 255U);
    lh_test_check_eq(test, rgba[4], 0U);
    lh_test_check_eq(test, rgba[5], 255U);
    lh_test_check_eq(test, rgba[6], 0U);
    lh_test_check_eq(test, rgba[7], 255U);
    // y=1: blue, white
    lh_test_check_eq(test, rgba[8], 0U);
    lh_test_check_eq(test, rgba[9], 0U);
    lh_test_check_eq(test, rgba[10], 255U);
    lh_test_check_eq(test, rgba[11], 255U);
    lh_test_check_eq(test, rgba[12], 255U);
    lh_test_check_eq(test, rgba[13], 255U);
    lh_test_check_eq(test, rgba[14], 255U);
    lh_test_check_eq(test, rgba[15], 255U);
}

lh_void
draw_bmp_rejects_bad_header_or_small_output(lh_test_t *test)
{
    const lh_test_block_t bmp = make_bmp_24_bottom_up_2x2();
    lh_byte_t small[8U] = {0};
    lh_test_check(
        test, !lh_draw_bmp_try_decode(bmp.data, bmp.size, small, sizeof(small), lh_null, lh_null));
    lh_test_check(test, !lh_draw_bmp_try_probe(bmp.data, 10U, lh_null, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_bmp, probe_and_decode_24bpp_bottom_up),
    lh_test_entry_of(draw_bmp, rejects_bad_header_or_small_output),
};

const lh_test_list_t lh_core_draw_bmp_tests = lh_test_list_initializer(entries);
