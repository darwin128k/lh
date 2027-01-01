/**
 * @file target.c
 * @brief A pixel buffer in memory and the reference rasterizer into it.
 */

#include <lh/core/draw/target.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_math_rect_t
target_rect(lh_math_scalar_t x, lh_math_scalar_t y, lh_math_scalar_t w, lh_math_scalar_t h)
{
    lh_math_rect_t r;
    lh_math_rect_init(&r, x, y, w, h);
    return r;
}

/* A target of w x h pixels, rows padded by 4 bytes, all bytes 0. */
struct buffer
{
    lh_test_block_t bytes;
    lh_draw_target_t target;
};

typedef struct buffer buffer_t;

lh_u32_t
buffer_at(const buffer_t *self, lh_math_scalar_t x, lh_math_scalar_t y)
{
    return lh_draw_target_get_color(&self->target, x, y);
}

lh_void
buffer_init(buffer_t *self, lh_math_scalar_t w, lh_math_scalar_t h)
{
    const buffer_t zero = {0};

    *self = zero;

    self->bytes = lh_test_block_from_byte(0U, (lh_usize_t)h * ((lh_usize_t)w * 4U + 4U));
    lh_draw_target_init(&self->target, self->bytes.data, w, h, (lh_usize_t)w * 4U + 4U);
}

lh_void
draw_target_describes_its_buffer(lh_test_t *test)
{
    buffer_t b;

    buffer_init(&b, 3, 2);
    lh_math_rect_t bounds;
    lh_draw_target_get_bounds(&b.target, &bounds);
    const lh_math_rect_t expected = target_rect(0, 0, 3, 2);

    lh_test_check(test, lh_math_rect_eq(&bounds, &expected));
    lh_test_check_eq(test, lh_draw_target_get_stride(&b.target), 16u);
    lh_test_check_eq(test, lh_draw_target_get_offset(&b.target, 2, 1), 16u + 8u);
    lh_test_check_eq(test, lh_draw_target_get_pixel(&b.target, 2, 1), b.bytes.data + 24);
}

lh_void
draw_target_an_opaque_fill_writes_its_bytes_and_nothing_else(lh_test_t *test)
{
    buffer_t b;

    buffer_init(&b, 3, 2);
    const lh_math_rect_t box = target_rect(1, 0, 2, 1);
    lh_draw_target_fill_rect(&b.target, &box, 0x11223344U | 0xFFU);

    lh_test_check_block_eq(test, b.bytes,
                           (lh_test_block_of(0, 0, 0, 0, 0x11, 0x22, 0x33, 0xFF, 0x11, 0x22, 0x33,
                                             0xFF, 0, 0, 0, 0, /* row 0 + padding */
                                             0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0)));
}

lh_void
draw_target_a_fill_is_cut_to_the_bounds(lh_test_t *test)
{
    buffer_t b;

    buffer_init(&b, 4, 4);
    const lh_math_rect_t spill = target_rect(-2, 2, 100, 100);
    const lh_math_rect_t outside = target_rect(10, 10, 5, 5);
    lh_draw_target_fill_rect(&b.target, &spill, 0xFFFFFFFFU);
    lh_draw_target_fill_rect(&b.target, &outside, 0xFF0000FFU);

    for (lh_math_scalar_t y = 0; y < 4; ++y)
    {
        for (lh_math_scalar_t x = 0; x < 4; ++x)
        {
            lh_test_at(test, x);
            lh_test_at(test, y);
            lh_test_check_eq(test, buffer_at(&b, x, y), y >= 2 ? 0xFFFFFFFFU : 0U);
        }
    }
    lh_test_check_eq(test, b.bytes.data[16], 0u); /* padding of row 0 untouched */
}

lh_void
draw_target_transparent_changes_nothing_and_translucent_blends(lh_test_t *test)
{
    buffer_t b;

    buffer_init(&b, 2, 1);
    const lh_math_rect_t all = target_rect(0, 0, 2, 1);
    const lh_math_rect_t right = target_rect(1, 0, 1, 1);
    lh_draw_target_fill_rect(&b.target, &all, 0xFFFFFFFFU);
    lh_draw_target_fill_rect(&b.target, &all, 0x00FF0000U);
    lh_draw_target_fill_rect(&b.target, &right, 0xFF000080U);

    lh_test_check_eq(test, buffer_at(&b, 0, 0), 0xFFFFFFFFU);
    lh_test_check_eq(test, buffer_at(&b, 1, 0), 0xFF7F7FFFU);
}

lh_void
draw_target_a_blended_span_of_no_pixels_draws_nothing(lh_test_t *test)
{
    buffer_t b;

    buffer_init(&b, 3, 2);
    const lh_math_rect_t row = target_rect(0, 0, 3, 1);
    lh_draw_target_fill_rect(&b.target, &row, 0xFFFFFFFFU);
    const lh_test_block_t before = b.bytes;
    lh_draw_target_blend_span(&b.target, 0, 0, 0, 0xFF000080U);
    lh_draw_target_blend_span(&b.target, 0, 0, -1, 0xFF000080U);

    lh_test_check_block_eq(test, b.bytes, before);
}

lh_void
draw_target_two_translucent_fills_keep_straight_rgba(lh_test_t *test)
{
    buffer_t b;

    buffer_init(&b, 2, 1);
    const lh_math_rect_t all = target_rect(0, 0, 2, 1);
    lh_draw_target_fill_rect(&b.target, &all, 0x0000FF80U);
    lh_test_check_eq(test, buffer_at(&b, 0, 0), 0x0000FF80U);
    lh_draw_target_fill_rect(&b.target, &all, 0xFF000080U);
    lh_test_check_eq(test, buffer_at(&b, 0, 0), 0xAA0055C0U);
    lh_test_check_eq(test, buffer_at(&b, 1, 0), 0xAA0055C0U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_target, describes_its_buffer),
    lh_test_entry_of(draw_target, an_opaque_fill_writes_its_bytes_and_nothing_else),
    lh_test_entry_of(draw_target, a_fill_is_cut_to_the_bounds),
    lh_test_entry_of(draw_target, transparent_changes_nothing_and_translucent_blends),
    lh_test_entry_of(draw_target, a_blended_span_of_no_pixels_draws_nothing),
    lh_test_entry_of(draw_target, two_translucent_fills_keep_straight_rgba),
};

const lh_test_list_t lh_core_draw_target_tests = lh_test_list_initializer(entries);
