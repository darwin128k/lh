/**
 * @file jpeg.c
 * @brief Tests for YCbCr color brick, 8x8 IDCT brick, JPEG Huffman/bits, and baseline JPEG decode.
 */

#include <string.h>

#include <lh/core/draw/color.h>
#include <lh/core/draw/jpeg.h>
#include <lh/core/math/idct8x8.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
push_be16(lh_test_block_t *out, lh_u16_t v)
{
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 8U) & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)(v & 0xFFU));
}

/* Minimal valid 8x8 grayscale baseline JPEG (SOI, DQT, SOF0, DHT DC+AC, SOS, 1 DC=0 + EOB, EOI).
   Quant[0] = 1, DC=0 (symbol 0 -> code 0), AC=EOB (symbol 0 -> code 0). All pixels -> 128. */
lh_test_block_t
make_minimal_jpeg_gray_8x8(lh_void)
{
    lh_test_block_t j = lh_test_block_of(0xFFU, 0xD8U);

    // DQT (marker FF DB, length 67)
    lh_test_block_append_byte(&j, 0xFFU);
    lh_test_block_append_byte(&j, 0xDBU);
    push_be16(&j, 67U);
    lh_test_block_append_byte(&j, 0x00U); // 8-bit, table 0
    for (int i = 0; i < 64; ++i)
    {
        lh_test_block_append_byte(&j, 1U);
    }

    // SOF0 (marker FF C0, length 11, 8x8, 1 component)
    lh_test_block_append_byte(&j, 0xFFU);
    lh_test_block_append_byte(&j, 0xC0U);
    push_be16(&j, 11U);
    lh_test_block_append_byte(&j, 8U);
    push_be16(&j, 8U);
    push_be16(&j, 8U);
    lh_test_block_append_byte(&j, 1U);
    lh_test_block_append_byte(&j, 1U);    // component id 1
    lh_test_block_append_byte(&j, 0x11U); // 1x1
    lh_test_block_append_byte(&j, 0U);    // quant 0

    // DHT DC0: 1 code of length 1 -> symbol 0 (code '0')
    lh_test_block_append_byte(&j, 0xFFU);
    lh_test_block_append_byte(&j, 0xC4U);
    push_be16(&j, 20U);
    lh_test_block_append_byte(&j, 0x00U);
    lh_test_block_append_byte(&j, 1U);
    for (int i = 1; i < 16; ++i)
    {
        lh_test_block_append_byte(&j, 0U);
    }
    lh_test_block_append_byte(&j, 0U);

    // DHT AC0: 1 code of length 1 -> symbol 0 (EOB, code '0')
    lh_test_block_append_byte(&j, 0xFFU);
    lh_test_block_append_byte(&j, 0xC4U);
    push_be16(&j, 20U);
    lh_test_block_append_byte(&j, 0x10U);
    lh_test_block_append_byte(&j, 1U);
    for (int i = 1; i < 16; ++i)
    {
        lh_test_block_append_byte(&j, 0U);
    }
    lh_test_block_append_byte(&j, 0U);

    // SOS (marker FF DA, length 8)
    lh_test_block_append_byte(&j, 0xFFU);
    lh_test_block_append_byte(&j, 0xDAU);
    push_be16(&j, 8U);
    lh_test_block_append_byte(&j, 1U);
    lh_test_block_append_byte(&j, 1U);
    lh_test_block_append_byte(&j, 0x00U);
    lh_test_block_append_byte(&j, 0U);
    lh_test_block_append_byte(&j, 63U);
    lh_test_block_append_byte(&j, 0U);

    // Entropy data: '0' (DC=0) + '0' (EOB) -> 0x00
    lh_test_block_append_byte(&j, 0x00U);
    // EOI
    lh_test_block_append_byte(&j, 0xFFU);
    lh_test_block_append_byte(&j, 0xD9U);
    return j;
}

lh_void
draw_color_ycbcr_to_rgba_brick(lh_test_t *test)
{
    // Black (Y=0, Cb=128, Cr=128) -> (0,0,0,255)
    lh_test_check_eq(test, lh_draw_color_from_ycbcr(0U, 128U, 128U), 0x000000FFU);
    // White (Y=255, Cb=128, Cr=128) -> (255,255,255,255)
    lh_test_check_eq(test, lh_draw_color_from_ycbcr(255U, 128U, 128U), 0xFFFFFFFFU);
    // Red-ish (Y=76, Cb=85, Cr=255)
    const lh_u32_t red = lh_draw_color_from_ycbcr(76U, 85U, 255U);
    lh_test_check_ge(test, lh_draw_color_get_red(red), 250U);
    lh_test_check_le(test, lh_draw_color_get_green(red), 5U);
    lh_test_check_le(test, lh_draw_color_get_blue(red), 5U);
    lh_test_check_eq(test, lh_draw_color_get_alpha(red), 255U);
}

lh_void
math_idct8x8_dc_only_block_produces_constant_samples(lh_test_t *test)
{
    lh_s32_t coef[64];
    memset(coef, 0, sizeof(coef));
    // With all AC=0 and DC=0, output is 128 everywhere after +128 level shift.
    lh_byte_t out[64];
    lh_math_idct8x8(coef, out, 8U);
    for (int i = 0; i < 64; ++i)
    {
        lh_test_check_eq(test, out[i], 128U);
    }
}

lh_void
draw_jpeg_probe_and_decode_minimal_grayscale_8x8(lh_test_t *test)
{
    const lh_test_block_t jpg = make_minimal_jpeg_gray_8x8();
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_test_require(test, lh_draw_jpeg_try_probe(jpg.data, jpg.size, &w, &h));
    lh_test_check_eq(test, w, 8U);
    lh_test_check_eq(test, h, 8U);

    lh_byte_t rgba[8U * 8U * 4U] = {0};
    lh_test_require(test, lh_draw_jpeg_try_decode(jpg.data, jpg.size, rgba, sizeof(rgba), &w, &h));
    for (lh_usize_t i = 0U; i < 64U; ++i)
    {
        lh_test_check_eq(test, rgba[i * 4U + 0U], 128U);
        lh_test_check_eq(test, rgba[i * 4U + 1U], 128U);
        lh_test_check_eq(test, rgba[i * 4U + 2U], 128U);
        lh_test_check_eq(test, rgba[i * 4U + 3U], 255U);
    }
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_color, ycbcr_to_rgba_brick),
    lh_test_entry_of(math_idct8x8, dc_only_block_produces_constant_samples),
    lh_test_entry_of(draw_jpeg, probe_and_decode_minimal_grayscale_8x8),
};

const lh_test_list_t lh_core_draw_jpeg_tests = lh_test_list_initializer(entries);
