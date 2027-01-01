/**
 * @file image_scale.c
 * @brief Tests for `lh/core/draw/image/scale.h`.
 */

#include <lh/core/draw/image/scale.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/items.h>
#include <lh/test/list.h>

enum
{
    pixels_max = 8
};

/* The colours as the bytes of an image. */
lh_test_block_t
pixels_of(const lh_u32_t *colors, lh_usize_t count)
{
    lh_test_block_t bytes = lh_test_block_from_byte(0U, count * LH_DRAW_COLOR_PACKED_SIZE);

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_draw_color_pack(colors[i], bytes.data + i * LH_DRAW_COLOR_PACKED_SIZE);
    }
    return bytes;
}

/* @p colors as an image of @p width by @p height, scaled; the pixels go to @p result. */
lh_void
scale(lh_test_t *test, const lh_u32_t *colors, lh_u32_t width, lh_u32_t height, int out_width,
      int out_height, lh_u32_t *result)
{
    const lh_test_block_t bytes = pixels_of(colors, (lh_usize_t)width * height);
    lh_byte_t out[pixels_max * LH_DRAW_COLOR_PACKED_SIZE];
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_image_init(&image, bytes.data, width, height, width * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_target_init(&target, out, out_width, out_height,
                        (lh_usize_t)out_width * LH_DRAW_COLOR_PACKED_SIZE);
    lh_test_check(test, lh_draw_image_try_scale(&image, &target));
    for (int i = 0; i < out_width * out_height; ++i)
    {
        result[i] = lh_draw_color_unpack(out + i * LH_DRAW_COLOR_PACKED_SIZE);
    }
}

/* The image in braces, scaled to @p out_width by @p out_height, is these colours. */
#define check_scaled(colors, width, height, out_width, out_height, ...)                            \
    do                                                                                             \
    {                                                                                              \
        lh_u32_t scaled[pixels_max];                                                               \
                                                                                                   \
        scale(test, colors, width, height, out_width, out_height, scaled);                         \
        lh_test_check_items_eq(test, scaled, (out_width) * (out_height), lh_u32_t, __VA_ARGS__);   \
    } while (0)

/* The colours of an image, as a list. */
#define colors_of(...) ((const lh_u32_t[]){__VA_ARGS__})

lh_void
draw_image_scale_the_overlaps_of_a_result_pixel_add_up_to_the_source(lh_test_t *test)
{
    for (lh_u32_t from_size = 1U; from_size < 9U; ++from_size)
    {
        for (lh_u32_t to_size = 1U; to_size < 9U; ++to_size)
        {
            for (lh_u32_t to = 0U; to < to_size; ++to)
            {
                lh_u64_t sum = 0U;

                for (lh_u32_t from = 0U; from < from_size; ++from)
                {
                    sum += lh_draw_image_get_scale_overlap(from, from_size, to, to_size);
                }
                lh_test_at(test, from_size);
                lh_test_at(test, to_size);
                lh_test_at(test, to);
                lh_test_check_eq(test, sum, from_size);
            }
        }
    }
}

lh_void
draw_image_scale_the_same_size_copies_even_the_transparent_pixels(lh_test_t *test)
{
    check_scaled(colors_of(0x10203040U, 0xAABBCC00U, 0x01020304U, 0xFFFFFFFFU), 2U, 2U, 2, 2,
                 0x10203040U, 0xAABBCC00U, 0x01020304U, 0xFFFFFFFFU);
}

lh_void
draw_image_scale_a_whole_factor_larger_keeps_the_pixels_sharp(lh_test_t *test)
{
    check_scaled(colors_of(0xFF0000FFU, 0x00FF00FFU), 2U, 1U, 4, 2, 0xFF0000FFU, 0xFF0000FFU,
                 0x00FF00FFU, 0x00FF00FFU, 0xFF0000FFU, 0xFF0000FFU, 0x00FF00FFU, 0x00FF00FFU);
}

lh_void
draw_image_scale_a_pixel_on_a_border_is_mixed_from_both_sides(lh_test_t *test)
{
    check_scaled(colors_of(0x000000FFU, 0xFFFFFFFFU), 2U, 1U, 3, 1, 0x000000FFU, 0x808080FFU,
                 0xFFFFFFFFU);
}

lh_void
draw_image_scale_smaller_is_the_average_by_area(lh_test_t *test)
{
    check_scaled(colors_of(0x000000FFU, 0x030303FFU, 0x060606FFU, 0x0F0F0FFFU), 2U, 2U, 1, 1,
                 0x060606FFU);
    /* Two thirds of the first and one third of the second, and the mirror of it. */
    check_scaled(colors_of(0x000000FFU, 0x030303FFU, 0x000000FFU), 3U, 1U, 2, 1, 0x010101FFU,
                 0x010101FFU);
}

lh_void
draw_image_scale_a_transparent_pixel_lends_no_colour(lh_test_t *test)
{
    check_scaled(colors_of(0xFF000000U, 0x00FF00FFU), 2U, 1U, 1, 1, 0x00FF0080U);
    check_scaled(colors_of(0xFF000000U, 0x00FF0000U), 2U, 1U, 1, 1, 0U);
}

lh_void
draw_image_scale_a_part_is_an_image_with_the_stride_of_the_whole(lh_test_t *test)
{
    const lh_test_block_t bytes =
        pixels_of(colors_of(1U, 2U, 0x111111FFU, 4U, 5U, 0x333333FFU), 6U);
    lh_byte_t out[LH_DRAW_COLOR_PACKED_SIZE];
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_image_init(&image, bytes.data + 2U * LH_DRAW_COLOR_PACKED_SIZE, 1U, 2U,
                       3U * LH_DRAW_COLOR_PACKED_SIZE);
    lh_draw_target_init(&target, out, 1, 1, LH_DRAW_COLOR_PACKED_SIZE);
    lh_test_require(test, lh_draw_image_try_scale(&image, &target));
    lh_test_check_eq(test, lh_draw_color_unpack(out), 0x222222FFU);
}

lh_void
draw_image_scale_nothing_to_read_or_to_write_is_refused(lh_test_t *test)
{
    lh_byte_t pixel[LH_DRAW_COLOR_PACKED_SIZE] = {1U, 2U, 3U, 4U};
    lh_draw_image_t image;
    lh_draw_target_t target;

    lh_draw_target_init(&target, pixel, 1, 1, sizeof(pixel));
    lh_draw_image_init(&image, pixel, 0U, 1U, 0U);
    lh_test_check(test, !lh_draw_image_try_scale(&image, &target));
    lh_draw_image_init(&image, lh_null, 1U, 1U, sizeof(pixel));
    lh_test_check(test, !lh_draw_image_try_scale(&image, &target));
    lh_draw_image_init(&image, pixel, 1U, 1U, sizeof(pixel));
    lh_draw_target_init(&target, pixel, 1, 0, sizeof(pixel));
    lh_test_check(test, !lh_draw_image_try_scale(&image, &target));
    lh_test_check_eq(test, pixel[0], 1U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_image_scale, the_overlaps_of_a_result_pixel_add_up_to_the_source),
    lh_test_entry_of(draw_image_scale, the_same_size_copies_even_the_transparent_pixels),
    lh_test_entry_of(draw_image_scale, a_whole_factor_larger_keeps_the_pixels_sharp),
    lh_test_entry_of(draw_image_scale, a_pixel_on_a_border_is_mixed_from_both_sides),
    lh_test_entry_of(draw_image_scale, smaller_is_the_average_by_area),
    lh_test_entry_of(draw_image_scale, a_transparent_pixel_lends_no_colour),
    lh_test_entry_of(draw_image_scale, a_part_is_an_image_with_the_stride_of_the_whole),
    lh_test_entry_of(draw_image_scale, nothing_to_read_or_to_write_is_refused),
};

const lh_test_list_t lh_core_draw_image_scale_tests = lh_test_list_initializer(entries);
