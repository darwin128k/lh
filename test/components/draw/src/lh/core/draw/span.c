/**
 * @file span.c
 * @brief A span of packed pixels in memory, and the blend of one colour over it.
 */

#include <lh/core/draw/color.h>
#include <lh/core/draw/span.h>
#include <lh/test/block.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* What the span brick has to give: the single-colour blend, one pixel at a time. */
lh_void
span_reference_blend(lh_byte_ptr pixels, lh_usize_t count, lh_u32_t color)
{
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_byte_ptr pixel = pixels + i * LH_DRAW_COLOR_PACKED_SIZE;
        lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(pixel), color), pixel);
    }
}

static const lh_usize_t guard_bytes = 16U;

/* A run of pixels from a fixed sequence, starting @p offset bytes into a block of
   guard bytes, so that a write past either end of the span shows up as a
   difference. */
struct run
{
    lh_test_block_t bytes;
    lh_usize_t count;
    lh_usize_t start;
};

typedef struct run run_t;

lh_byte_ptr
run_pixels(const run_t *self)
{
    return (lh_byte_ptr)(self->bytes.data + self->start);
}

lh_void
run_init(run_t *self, lh_usize_t pixels, lh_usize_t offset, lh_u32_t seed)
{
    const run_t zero = {0};

    *self = zero;

    self->bytes =
        lh_test_block_from_byte(0xA5U, 2U * guard_bytes + pixels * LH_DRAW_COLOR_PACKED_SIZE + 16U);
    self->count = pixels;
    self->start = guard_bytes + offset;
    lh_u32_t state = seed;
    for (lh_usize_t i = 0U; i < self->count * LH_DRAW_COLOR_PACKED_SIZE; ++i)
    {
        state = state * 1664525U + 1013904223U;
        self->bytes.data[self->start + i] = (lh_byte_t)(state >> 24);
    }
}

lh_void
draw_span_blends_exactly_what_the_single_colour_blend_gives(lh_test_t *test)
{
    /* Every alpha, every width from 0 to 40 pixels — so that both the vector
       steps and the 0..3 pixels they leave over are covered — and the span
       starting at every offset inside a 16-byte block: the same bytes, byte for
       byte, guards included. */
    lh_u32_t seed = 20261204U;
    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_usize_t count = 0U; count <= 40U; ++count)
        {
            for (lh_usize_t offset = 0U; offset < 16U; ++offset)
            {
                seed = seed * 1664525U + 1013904223U;
                const lh_u32_t color =
                    lh_draw_color_from_channels((lh_u8_t)(seed >> 24), (lh_u8_t)(seed >> 16),
                                                (lh_u8_t)(seed >> 8), (lh_u8_t)alpha);
                run_t expected;

                run_init(&expected, count, offset, seed);
                run_t actual;

                run_init(&actual, count, offset, seed);
                span_reference_blend(run_pixels(&expected), count, color);
                lh_draw_span_blend(run_pixels(&actual), count, color);

                lh_test_at(test, alpha);
                lh_test_at(test, count);
                lh_test_at(test, offset);
                lh_test_check_block_eq(test, actual.bytes, expected.bytes);
            }
        }
    }
}

lh_void
draw_span_every_value_a_lane_can_take_is_the_single_colour_blends(lh_test_t *test)
{
    /* The vector kernel divides a lane by 255 with one multiply-high, where the
       scalar brick shifts and adds. This walks every mix a lane can be asked
       for: all 256 alphas, all 256 values of the source's channels and all 256
       values of a pixel's channels, in spans long enough for whole vector
       steps. */
    const lh_usize_t count = 256U;
    lh_test_block_t pristine = lh_test_block_from_byte(0u, count * LH_DRAW_COLOR_PACKED_SIZE);
    lh_test_block_t expected = lh_test_block_from_byte(0u, count * LH_DRAW_COLOR_PACKED_SIZE);
    lh_test_block_t actual = lh_test_block_from_byte(0u, count * LH_DRAW_COLOR_PACKED_SIZE);

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_draw_color_pack(lh_draw_color_from_channels((lh_u8_t)i, (lh_u8_t)(255U - i),
                                                       (lh_u8_t)((i * 7U) & 0xFFU), 255U),
                           pristine.data + i * LH_DRAW_COLOR_PACKED_SIZE);
    }

    for (lh_u32_t alpha = 0U; alpha < 256U; ++alpha)
    {
        for (lh_u32_t value = 0U; value < 256U; ++value)
        {
            expected = pristine;
            actual = pristine;

            const lh_u32_t color = lh_draw_color_from_channels((lh_u8_t)value, (lh_u8_t)value,
                                                               (lh_u8_t)value, (lh_u8_t)alpha);
            span_reference_blend(expected.data, count, color);
            lh_draw_span_blend(actual.data, count, color);
            lh_test_check_block_eq(test, actual, expected);
            actual = pristine;
            lh_draw_span_blend_with_opaque_destination(actual.data, count, color, lh_bool_true);

            lh_test_at(test, alpha);
            lh_test_at(test, value);
            lh_test_check_block_eq(test, actual, expected);
        }
    }
}

lh_void
draw_span_a_whole_row_is_the_same_as_its_pixels_blended_one_by_one(lh_test_t *test)
{
    run_t expected;

    run_init(&expected, 480U, 0U, 7U);
    run_t actual;

    run_init(&actual, 480U, 0U, 7U);
    span_reference_blend(run_pixels(&expected), 480U, 0x00000080U);
    lh_draw_span_blend(run_pixels(&actual), 480U, 0x00000080U);

    lh_test_check_block_eq(test, actual.bytes, expected.bytes);
}

lh_void
draw_span_an_opaque_colour_writes_its_own_bytes_and_a_transparent_one_changes_nothing(
    lh_test_t *test)
{
    lh_byte_t pixels[2U * LH_DRAW_COLOR_PACKED_SIZE] = {0x10, 0x20, 0x30, 0xFF,
                                                        0x40, 0x50, 0x60, 0x00};
    lh_draw_span_blend(pixels, 2U, 0x112233FFU);

    lh_test_check_eq(test, lh_draw_color_unpack(pixels), 0x112233FFU);
    lh_test_check_eq(test, lh_draw_color_unpack(pixels + LH_DRAW_COLOR_PACKED_SIZE), 0x112233FFU);

    const lh_test_block_t before = lh_test_block_from(pixels, sizeof(pixels));
    lh_draw_span_blend(pixels, 2U, 0x11223300U);

    lh_test_check_block_eq(test, lh_test_block_from(pixels, sizeof(pixels)), before);
}

lh_void
draw_span_no_pixels_means_no_bytes_touched(lh_test_t *test)
{
    run_t actual;

    run_init(&actual, 0U, 3U, 11U);
    const lh_test_block_t before = actual.bytes;
    lh_draw_span_blend(run_pixels(&actual), 0U, 0x33669980U);

    lh_test_check_block_eq(test, actual.bytes, before);
}

lh_void
draw_span_opaque_vector_blocks_mixed_blocks_and_scalar_tail_match_on_transparent_layers(
    lh_test_t *test)
{
    const lh_u32_t colors[] = {0x112233FFU, 0x895623FFU, 0x404040FFU, 0xFE23ABFFU, 0x0000FF80U,
                               0x112233FFU, 0x00000000U, 0x12345601U, 0x10203040U};
    lh_byte_t pixels[sizeof(colors)];
    lh_byte_t want[sizeof(colors)];
    for (lh_usize_t i = 0U; i < sizeof(colors) / sizeof(colors[0]); ++i)
    {
        lh_draw_color_pack(colors[i], pixels + 4U * i);
        lh_draw_color_pack(colors[i], want + 4U * i);
    }
    const lh_u32_t src = 0xFF000080U;
    span_reference_blend(want, sizeof(colors) / sizeof(colors[0]), src);
    lh_draw_span_blend(pixels, sizeof(colors) / sizeof(colors[0]), src);
    lh_test_check_block_eq(test, lh_test_block_from(pixels, sizeof(pixels)),
                           lh_test_block_from(want, sizeof(want)));
    lh_test_check_eq(test, lh_draw_color_unpack(pixels + 4U * 4U), 0xAA0055C0U);
    lh_test_check_eq(test, lh_draw_color_unpack(pixels + 4U * 6U), src);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(draw_span, blends_exactly_what_the_single_colour_blend_gives),
    lh_test_entry_of(draw_span, every_value_a_lane_can_take_is_the_single_colour_blends),
    lh_test_entry_of(draw_span, a_whole_row_is_the_same_as_its_pixels_blended_one_by_one),
    lh_test_entry_of(draw_span,
                     an_opaque_colour_writes_its_own_bytes_and_a_transparent_one_changes_nothing),
    lh_test_entry_of(draw_span, no_pixels_means_no_bytes_touched),
    lh_test_entry_of(draw_span,
                     opaque_vector_blocks_mixed_blocks_and_scalar_tail_match_on_transparent_layers),
};

const lh_test_list_t lh_core_draw_span_tests = lh_test_list_initializer(entries);
