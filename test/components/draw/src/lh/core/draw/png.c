/**
 * @file png.c
 * @brief Tests for ::lh_draw_png_try_probe, ::lh_draw_png_try_unfilter_row,
 *        ::lh_draw_png_try_decode, and ::lh_draw_png_try_encode.
 */

#include <string.h>

#include <lh/core/draw/png.h>
#include <lh/core/hash/crc.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
push_be32(lh_test_block_t *out, lh_u32_t v)
{
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 24U) & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 16U) & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)((v >> 8U) & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)(v & 0xFFU));
}

lh_void
push_chunk(lh_test_block_t *out, const char tag[4], const lh_test_block_t *payload)
{
    push_be32(out, (lh_u32_t)payload->size);
    const lh_usize_t tag_pos = out->size;
    lh_test_block_append(out, tag, 4U);
    lh_test_block_append(out, payload->data, payload->size);
    const lh_u32_t crc = lh_hash_crc32_update(0U, out->data + tag_pos, payload->size + 4U);
    push_be32(out, crc);
}

/* One encoder for the file: it is too big for a stack. */
static lh_compress_deflate_encoder_t encoder;

lh_test_block_t
build_test_png_rgba(lh_test_t *test, lh_u32_t w, lh_u32_t h, const lh_byte_t *scanlines,
                    lh_usize_t scanlines_size)
{
    lh_test_block_t png = lh_test_block_of(0x89U, 0x50U, 0x4EU, 0x47U, 0x0DU, 0x0AU, 0x1AU, 0x0AU);

    lh_test_block_t ihdr = lh_test_block_from(lh_null, 0U);
    push_be32(&ihdr, w);
    push_be32(&ihdr, h);
    /* Bit depth, RGBA, and three zeros. */
    lh_test_block_append(&ihdr, "\x08\x06\x00\x00\x00", 5U);
    push_chunk(&png, "IHDR", &ihdr);

    /* The zlib header (CMF=0x78, FLG=0x9C -> 0x789C % 31 == 0) and the DEFLATE payload. */
    lh_test_block_t zlib_data = lh_test_block_of(0x78U, 0x9CU);
    lh_byte_t deflated[128];
    lh_usize_t written = 0U;
    lh_test_check(test, lh_compress_deflate_try_encode(&encoder, scanlines, scanlines_size,
                                                       deflated, sizeof(deflated), &written));
    lh_test_block_append(&zlib_data, deflated, written);
    /* The place of the adler32: deflate_try_decode stops at the end of the last block. */
    push_be32(&zlib_data, 1U);
    push_chunk(&png, "IDAT", &zlib_data);

    const lh_test_block_t nothing = lh_test_block_from(lh_null, 0U);
    push_chunk(&png, "IEND", &nothing);
    return png;
}

lh_void
draw_png_probe_and_decode_rgba_with_filters(lh_test_t *test)
{
    // 2x2 RGBA:
    // row 0 (filter 0 None): (10, 20, 30, 255), (40, 50, 60, 128)
    // row 1 (filter 1 Sub):  delta from left -> (70, 80, 90, 255), (100, 110, 120, 200)
    const lh_byte_t scanlines[] = {0U, 10U, 20U, 30U, 255U, 40U, 50U, 60U, 128U,
                                   1U, 70U, 80U, 90U, 255U, 30U, 30U, 30U, 201U};
    const lh_test_block_t png = build_test_png_rgba(test, 2U, 2U, scanlines, sizeof(scanlines));

    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_test_require(test, lh_draw_png_try_probe(png.data, png.size, &w, &h));
    lh_test_check_eq(test, w, 2U);
    lh_test_check_eq(test, h, 2U);

    lh_byte_t rgba[16] = {0U};
    lh_test_require(test, lh_draw_png_try_decode(png.data, png.size, rgba, sizeof(rgba), &w, &h));
    lh_test_check_eq(test, rgba[0], 10U);
    lh_test_check_eq(test, rgba[1], 20U);
    lh_test_check_eq(test, rgba[2], 30U);
    lh_test_check_eq(test, rgba[3], 255U);
    lh_test_check_eq(test, rgba[4], 40U);
    lh_test_check_eq(test, rgba[5], 50U);
    lh_test_check_eq(test, rgba[6], 60U);
    lh_test_check_eq(test, rgba[7], 128U);
    lh_test_check_eq(test, rgba[8], 70U);
    lh_test_check_eq(test, rgba[9], 80U);
    lh_test_check_eq(test, rgba[10], 90U);
    lh_test_check_eq(test, rgba[11], 255U);
    lh_test_check_eq(test, rgba[12], 100U);
    lh_test_check_eq(test, rgba[13], 110U);
    lh_test_check_eq(test, rgba[14], 120U);
    lh_test_check_eq(test, rgba[15], 200U);
}

lh_void
draw_png_rejects_corrupted_crc(lh_test_t *test)
{
    const lh_byte_t scanlines[] = {0U, 1U, 2U, 3U, 4U};
    lh_test_block_t png = build_test_png_rgba(test, 1U, 1U, scanlines, sizeof(scanlines));
    png.data[15] ^= 0xFFU; // corrupt IHDR
    lh_byte_t rgba[4] = {0U};
    lh_test_check(
        test, !lh_draw_png_try_decode(png.data, png.size, rgba, sizeof(rgba), lh_null, lh_null));
}

lh_void
draw_png_encoded_pixels_decode_to_the_same_bytes(lh_test_t *test)
{
    enum
    {
        width = 37,
        height = 21,
        stride = width * 4 + 5
    };

    lh_byte_t pixels[stride * height];
    for (lh_usize_t i = 0U; i < sizeof(pixels); ++i)
    {
        pixels[i] = (lh_byte_t)(i * i / 7U);
    }
    lh_draw_image_t image;
    lh_draw_image_init(&image, pixels, width, height, stride);
    lh_compress_deflate_encoder_init(&encoder, LH_COMPRESS_DEFLATE_MATCHER_CHAIN_LIMIT);
    lh_usize_t bound = 0U;
    lh_test_require(test, lh_draw_png_try_bound(width, height, &bound));
    lh_byte_t png[8192];
    lh_test_require_le(test, bound, sizeof(png));
    lh_usize_t size = 0U;
    lh_test_require(test, lh_draw_png_try_encode(&encoder, &image, png, bound, &size));
    lh_test_require_le(test, size, bound);

    lh_byte_t rgba[width * height * 4];
    lh_u32_t w = 0U;
    lh_u32_t h = 0U;
    lh_test_require(test, lh_draw_png_try_decode(png, size, rgba, sizeof(rgba), &w, &h));
    lh_test_check_eq(test, w, width);
    lh_test_check_eq(test, h, height);
    for (lh_u32_t y = 0U; y < height; ++y)
    {
        lh_test_at(test, y);
        lh_test_check_eq(test, memcmp(rgba + y * width * 4U, pixels + y * stride, width * 4U), 0);
    }

    /* A buffer one byte short of what was written is refused at every length. */
    for (lh_usize_t capacity = 0U; capacity < size; ++capacity)
    {
        lh_usize_t untouched = 12345U;

        lh_test_check(test, !lh_draw_png_try_encode(&encoder, &image, png, capacity, &untouched));
        lh_test_check_eq(test, untouched, 12345U);
    }
}

lh_void
draw_png_an_empty_image_is_not_encoded(lh_test_t *test)
{
    lh_byte_t pixel[4] = {0U, 0U, 0U, 0U};
    lh_byte_t out[256];
    lh_usize_t size = 0U;
    lh_draw_image_t image;

    lh_compress_deflate_encoder_init(&encoder, 0U);
    lh_draw_image_init(&image, pixel, 0U, 1U, 0U);
    lh_test_check(test, !lh_draw_png_try_encode(&encoder, &image, out, sizeof(out), &size));
    lh_draw_image_init(&image, lh_null, 1U, 1U, 4U);
    lh_test_check(test, !lh_draw_png_try_encode(&encoder, &image, out, sizeof(out), &size));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_png, probe_and_decode_rgba_with_filters),
    lh_test_entry_of(draw_png, rejects_corrupted_crc),
    lh_test_entry_of(draw_png, encoded_pixels_decode_to_the_same_bytes),
    lh_test_entry_of(draw_png, an_empty_image_is_not_encoded),
};

const lh_test_list_t lh_core_draw_png_tests = lh_test_list_initializer(entries);
