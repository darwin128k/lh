/**
 * @file pixel.cpp
 * @brief Tests for `lh/core/pixel/channel.h`, `argb.h`, `rgb565.h` and `span.h`.
 *
 * The pixel arithmetic every renderer of LH shares. The rounding divide is
 * checked against the real divide over its whole range, the blends at their
 * ends (nothing, everything, half), and the spans against the per-pixel blend
 * they speed up.
 */

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <vector>

#include <lh/core/cpu/simd.h>
#include <lh/core/pixel/argb.h>
#include <lh/core/pixel/buffer.h>
#include <lh/core/pixel/rgb565.h>
#include <lh/core/pixel/round.h>
#include <lh/core/pixel/span.h>

namespace
{

TEST(pixel_channel, the_rounding_divide_is_the_real_one_over_its_whole_range)
{
    for (lh_u32_t x = 0U; x <= 255U * 255U; ++x)
    {
        ASSERT_EQ(lh_pixel_channel_div255_round(x), (x + 127U) / 255U) << x;
    }
}

TEST(pixel_channel, the_pair_divide_is_two_divides_in_one_word)
{
    for (lh_u32_t x = 0U; x <= 255U * 255U; x += 97U)
    {
        const lh_u32_t y = 255U * 255U - x;

        ASSERT_EQ(lh_pixel_channel_div255_round_pair((x << 16) | y),
                  (lh_pixel_channel_div255_round(x) << 16) | lh_pixel_channel_div255_round(y));
    }
}

TEST(pixel_channel, widening_keeps_the_ends)
{
    EXPECT_EQ(lh_pixel_channel_expand_bits(0U, 5U), 0U);
    EXPECT_EQ(lh_pixel_channel_expand_bits(31U, 5U), 255U);
    EXPECT_EQ(lh_pixel_channel_expand_bits(63U, 6U), 255U);
}

TEST(pixel_argb, from_rgba_moves_the_alpha_to_the_top)
{
    EXPECT_EQ(lh_pixel_argb_from_rgba(0x11223344U), 0x44112233U);
    EXPECT_EQ(lh_pixel_argb_from_rgba(0xFFFFFFFFU), 0xFFFFFFFFU);
    EXPECT_EQ(lh_pixel_argb_from_rgba(0x506080FFU), 0xFF506080U);
    EXPECT_EQ(lh_pixel_argb_from_rgba(0x00000000U), 0x00000000U);
}

TEST(pixel_argb, laying_a_colour_over_an_opaque_pixel)
{
    EXPECT_EQ(lh_pixel_argb_over_opaque(0xFF102030U, 0xFFA0B0C0U), 0xFFA0B0C0U) << "opaque wins";
    EXPECT_EQ(lh_pixel_argb_over_opaque(0xFF102030U, 0x00A0B0C0U), 0xFF102030U)
        << "clear is nothing";
    EXPECT_EQ(lh_pixel_argb_over_opaque(0xFF000000U, 0x80FFFFFFU), 0xFF808080U);
    EXPECT_EQ(lh_pixel_argb_make(1U, 2U, 3U, 4U), 0x04010203U);
    EXPECT_EQ(lh_pixel_argb_get_channel(0x04010203U, 16), 1U);
}

TEST(pixel_argb, laying_a_colour_over_a_translucent_pixel)
{
    EXPECT_EQ(lh_pixel_argb_over_translucent(0x00000000U, 0x00FFFFFFU), 0U)
        << "nothing over nothing";
    EXPECT_EQ(lh_pixel_argb_over_translucent(0x00000000U, 0x80FF0000U), 0x80FF0000U);
    EXPECT_EQ(lh_pixel_argb_over(0xFF000000U, 0x80FFFFFFU),
              lh_pixel_argb_over_opaque(0xFF000000U, 0x80FFFFFFU));
}

TEST(pixel_rgb565, packing_and_widening_keep_the_ends)
{
    EXPECT_EQ(lh_pixel_rgb565_from_argb(0xFFFFFFFFU), 0xFFFFU);
    EXPECT_EQ(lh_pixel_rgb565_from_argb(0xFFFF0000U), 0xF800U);
    EXPECT_EQ(lh_pixel_rgb565_to_argb(0xF800U), 0xFFFF0000U);
    EXPECT_EQ(lh_pixel_rgb565_to_argb(0x07E0U), 0xFF00FF00U);
    EXPECT_EQ(lh_pixel_rgb565_to_argb(0x001FU), 0xFF0000FFU);
    EXPECT_EQ(lh_pixel_rgb565_order(0x1234U, lh_bool_true), 0x3412U);
    EXPECT_EQ(lh_pixel_rgb565_order(0x1234U, lh_bool_false), 0x1234U);
}

TEST(pixel_rgb565, a_full_mix_is_the_colour_and_none_is_the_pixel)
{
    EXPECT_EQ(lh_pixel_rgb565_mix(0x0000U, 0xFFFFFFU, 255U), 0xFFFFU);
    EXPECT_EQ(lh_pixel_rgb565_mix(0x1234U, 0xFFFFFFU, 0U), 0x1234U);
}

/* A run of equal words is mixed once; the result is the per-pixel blend all the same. */
TEST(pixel_span, a_translucent_blend_is_the_per_pixel_blend)
{
    lh_u32_t row[6] = {0xFF000000U, 0xFF000000U, 0xFF000000U,
                       0xFFFFFFFFU, 0xFFFFFFFFU, 0xFF102030U};
    lh_u32_t want[6];

    for (int i = 0; i < 6; ++i)
    {
        want[i] = lh_pixel_argb_over(row[i], 0x40336699U);
    }
    lh_pixel_span_blend_argb(row, 6U, 0x336699U, 0x40U);
    for (int i = 0; i < 6; ++i)
    {
        EXPECT_EQ(row[i], want[i]) << i;
    }
}

TEST(pixel_span, an_opaque_blend_stores_and_a_clear_one_does_nothing)
{
    lh_u32_t row[3] = {1U, 2U, 3U};

    lh_pixel_span_blend_argb(row, 3U, 0x112233U, 0U);
    EXPECT_EQ(row[1], 2U);
    lh_pixel_span_blend_argb(row, 3U, 0x112233U, 255U);
    EXPECT_EQ(row[0], 0xFF112233U);
    EXPECT_EQ(row[2], 0xFF112233U);
}

TEST(pixel_span, a_swapped_565_row_stays_swapped)
{
    lh_u16_t row[2] = {0U, 0U};

    lh_pixel_span_blend_rgb565(row, 2U, 0xFF0000U, 255U, lh_bool_true);
    EXPECT_EQ(row[0], 0x00F8U) << "0xF800 with its bytes swapped";
    lh_pixel_span_blend_rgb565(row, 2U, 0x0000FFU, 255U, lh_bool_false);
    EXPECT_EQ(row[1], 0x001FU);
}

TEST(pixel_span, a_mask_scales_the_colour_pixel_by_pixel)
{
    lh_u32_t row[3] = {0xFF000000U, 0xFF000000U, 0xFF000000U};
    const lh_byte_t cover[3] = {0U, 128U, 255U};

    lh_pixel_span_cover_argb(row, cover, 3U, 0xFFFFFFU, 255U);
    EXPECT_EQ(row[0], 0xFF000000U) << "no coverage, no change";
    EXPECT_EQ(row[1], 0xFF808080U);
    EXPECT_EQ(row[2], 0xFFFFFFFFU);
    lh_u16_t row16[2] = {0U, 0U};
    const lh_byte_t cover16[2] = {0U, 255U};

    lh_pixel_span_cover_rgb565(row16, cover16, 2U, 0xFFFFFFU, 255U, lh_bool_false);
    EXPECT_EQ(row16[0], 0U);
    EXPECT_EQ(row16[1], 0xFFFFU);
}

/* A colour per pixel is each pixel laid over with its own colour by the one-colour
   kernel: opaque, clear and translucent, over opaque and translucent pixels. */
TEST(pixel_span, each_pixel_of_its_own_colour_is_the_one_colour_span_per_pixel)
{
    const lh_u32_t src[5] = {0xFF112233U, 0x00445566U, 0x80FF0000U, 0x4000FF00U, 0xC00000FFU};
    const lh_u32_t base[5] = {0xFF000000U, 0xFFFFFFFFU, 0xFF102030U, 0x80FFFFFFU, 0xFF808080U};
    const lh_byte_t cover[5] = {255U, 128U, 0U, 200U, 64U};
    lh_u32_t row[5];
    lh_u32_t covered[5];
    lh_u16_t row16[5];
    lh_u16_t covered16[5];

    for (int i = 0; i < 5; ++i)
    {
        row[i] = covered[i] = base[i];
        row16[i] = covered16[i] = static_cast<lh_u16_t>(0x1234U * (i + 1));
    }
    lh_pixel_span_blend_each_argb(row, src, 5U);
    lh_pixel_span_cover_each_argb(covered, cover, src, 5U);
    lh_pixel_span_blend_each_rgb565(row16, src, 5U, lh_bool_true);
    lh_pixel_span_cover_each_rgb565(covered16, cover, src, 5U, lh_bool_false);
    for (int i = 0; i < 5; ++i)
    {
        lh_u32_t one = base[i];
        lh_u32_t one_covered = base[i];
        lh_u16_t one16 = static_cast<lh_u16_t>(0x1234U * (i + 1));
        lh_u16_t one_covered16 = one16;

        lh_pixel_span_blend_argb(&one, 1U, src[i], src[i] >> 24);
        lh_pixel_span_cover_argb(&one_covered, &cover[i], 1U, src[i], src[i] >> 24);
        lh_pixel_span_blend_rgb565(&one16, 1U, src[i], src[i] >> 24, lh_bool_true);
        lh_pixel_span_cover_rgb565(&one_covered16, &cover[i], 1U, src[i], src[i] >> 24,
                                   lh_bool_false);
        EXPECT_EQ(row[i], one) << i;
        EXPECT_EQ(covered[i], one_covered) << i;
        EXPECT_EQ(row16[i], one16) << i;
        EXPECT_EQ(covered16[i], one_covered16) << i;
    }
}

/* What a word becomes under @p rgb at @p alpha: the per-pixel contract every alpha
   kernel answers to. */
lh_u32_t
over_reference(lh_u32_t dst, lh_u32_t rgb, lh_u32_t alpha)
{
    if (alpha == 0U)
    {
        return dst;
    }
    if (alpha == 255U)
    {
        return 0xFF000000U | rgb;
    }
    return lh_pixel_argb_over(dst, (alpha << 24) | rgb);
}

/* A row of alphas over a row of words, the dispatcher and the scalar kernel alike,
   against the per-pixel word: long runs of one alpha, short ones, 0 and 255, an
   opaque background with a translucent word in it, every length to 40 — so the
   const runs, the short-row path, the blocks and their tails are all crossed. */
TEST(pixel_span, a_row_of_alphas_is_every_pixel_laid_alone)
{
    const lh_u32_t rgb = 0x0033CCFFU;

    for (int count = 1; count <= 40; ++count)
    {
        for (int pattern = 0; pattern < 3; ++pattern)
        {
            lh_u32_t row[40];
            lh_u32_t scalar[40];
            lh_u32_t want[40];
            lh_byte_t alpha[40];

            for (int i = 0; i < count; ++i)
            {
                row[i] = (pattern == 2 && i % 7 == 3) ? 0x80FFFFFFU : 0xFF14181DU;
                alpha[i] = static_cast<lh_byte_t>(pattern == 0   ? i * 7
                                                  : pattern == 1 ? (i / 5) * 60
                                                                 : (i % 3 == 0 ? 0 : 255 - i));
                scalar[i] = row[i];
                want[i] = over_reference(row[i], rgb, alpha[i]);
            }
            lh_pixel_span_blend_alphas_argb(row, alpha, static_cast<lh_usize_t>(count), rgb);
            lh_pixel_span_blend_vary_argb(scalar, alpha, static_cast<lh_usize_t>(count), rgb);
            for (int i = 0; i < count; ++i)
            {
                ASSERT_EQ(row[i], want[i])
                    << "count " << count << " pattern " << pattern << " " << i;
                ASSERT_EQ(scalar[i], want[i]) << "scalar, count " << count << " " << i;
            }
        }
    }
}

/* A board has no SIMD, so a run of changing alphas over one background goes through
   the opaque run, two channels at a time: every alpha, 0 and 255 included. */
TEST(pixel_span, the_opaque_run_is_the_per_pixel_word_for_every_alpha)
{
    lh_u32_t at[256];
    lh_byte_t alpha[256];
    const lh_u32_t dst = 0xFF14181DU;
    const lh_u32_t rgb = 0x002E6BE6U;

    for (int i = 0; i < 256; ++i)
    {
        at[i] = dst;
        alpha[i] = static_cast<lh_byte_t>(i);
    }
    lh_pixel_span_over_opaque_argb(at, alpha, 256U, dst, rgb);
    for (int i = 0; i < 256; ++i)
    {
        EXPECT_EQ(at[i], over_reference(dst, rgb, static_cast<lh_u32_t>(i))) << i;
    }
}

#if LH_LIBRARY_OPTION_SIMD_HAVE_SSE2
/* The SIMD kernel trades three branches a pixel for one formula, so what is pinned is
   that it lands on the scalar word for every alpha — 0 and 255 included, which the
   formula reproduces rather than special-cases — and every run length to 40: the
   four-pixel loop, its tail, both. A translucent destination anywhere in a block
   sends the block through the "over"; its alpha walks the range, transparent too,
   where a zero alpha must leave the word. */
TEST(pixel_span, the_sse2_kernel_is_the_scalar_word_for_every_alpha_and_length)
{
    if (!lh_cpu_simd_has_sse2())
    {
        GTEST_SKIP() << "SSE2 not available on this CPU";
    }
    const lh_u32_t rgb = 0x0077AA33U;
    const lh_u32_t dest_alpha[] = {0xFF000000U, 0x00000000U, 0x01000000U,
                                   0x7F000000U, 0x80000000U, 0xFE000000U};

    for (lh_u32_t dst_alpha : dest_alpha)
    {
        for (int count = 1; count <= 40; ++count)
        {
            for (int hole = 0; hole < count; hole += 3)
            {
                lh_u32_t at[40];
                lh_u32_t want[40];
                lh_byte_t alpha[40];

                for (int i = 0; i < count; ++i)
                {
                    at[i] = (i == hole ? dst_alpha : 0xFF000000U) |
                            ((static_cast<lh_u32_t>(i) * 7U * 2654435761U) & 0x00FFFFFFU);
                    alpha[i] = static_cast<lh_byte_t>(i % 3 == 0 ? 0 : i * 13);
                    want[i] = over_reference(at[i], rgb, alpha[i]);
                }
                lh_pixel_span_blend_alphas_sse2_argb(at, alpha, static_cast<lh_usize_t>(count),
                                                     rgb);
                for (int i = 0; i < count; ++i)
                {
                    ASSERT_EQ(at[i], want[i]) << "dst alpha " << (dst_alpha >> 24) << " count "
                                              << count << " pixel " << i;
                }
            }
        }
    }
}

/* One colour at one alpha over a row: every alpha, every length to 40, a flat run
   (the block the SSE2 form takes again) beside varied words and a translucent word
   in it -- bit for bit the per-pixel word. */
TEST(pixel_span, the_sse2_one_colour_blend_is_the_scalar_word_for_every_alpha_and_length)
{
    if (!lh_cpu_simd_has_sse2())
    {
        GTEST_SKIP() << "SSE2 not available on this CPU";
    }
    const lh_u32_t rgb = 0x0077AA33U;

    for (lh_u32_t alpha = 0U; alpha <= 255U; ++alpha)
    {
        for (int count = 1; count <= 40; ++count)
        {
            lh_u32_t at[40];
            lh_u32_t want[40];

            for (int i = 0; i < count; ++i)
            {
                const lh_u32_t varied = (static_cast<lh_u32_t>(i) * 7U * 2654435761U) & 0x00FFFFFFU;

                at[i] = i < 12    ? 0xFF203040U
                        : i == 17 ? 0x80000000U | varied
                                  : 0xFF000000U | varied;
                want[i] = over_reference(at[i], rgb, alpha);
            }
            lh_pixel_span_blend_sse2_argb(at, static_cast<lh_usize_t>(count), rgb, alpha);
            for (int i = 0; i < count; ++i)
            {
                ASSERT_EQ(at[i], want[i])
                    << "alpha " << alpha << " count " << count << " pixel " << i;
            }
        }
    }
}

/* A colour a pixel over a row: blocks of four opaque, four clear and mixed colours,
   opaque and translucent words under them, every length to 40 -- bit for bit what
   the per-pixel form leaves. */
TEST(pixel_span, the_sse2_colour_a_pixel_blend_is_the_scalar_word_for_every_length)
{
    if (!lh_cpu_simd_has_sse2())
    {
        GTEST_SKIP() << "SSE2 not available on this CPU";
    }
    for (int count = 1; count <= 40; ++count)
    {
        for (lh_u32_t seed = 0U; seed < 64U; ++seed)
        {
            lh_u32_t at[40];
            lh_u32_t src[40];
            lh_u32_t want[40];

            for (int i = 0; i < count; ++i)
            {
                const lh_u32_t k = static_cast<lh_u32_t>(i) + seed * 41U;
                const lh_u32_t hash = k * 2654435761U;
                const lh_u32_t a = i < 4    ? 255U
                                   : i < 8  ? 0U
                                   : i < 12 ? (seed & 1U ? 255U : 0U)
                                            : (hash >> 24);

                src[i] = (a << 24) | (hash & 0x00FFFFFFU);
                at[i] = ((k % 5U == 0U) ? ((hash >> 8) & 0xFF000000U) : 0xFF000000U) |
                        ((hash >> 4) & 0x00FFFFFFU);
                const lh_u32_t sa = src[i] >> 24;

                want[i] = sa == 255U ? src[i]
                          : sa == 0U ? at[i]
                                     : lh_pixel_argb_over(at[i], src[i]);
            }
            lh_pixel_span_blend_each_sse2_argb(at, src, static_cast<lh_usize_t>(count));
            for (int i = 0; i < count; ++i)
            {
                ASSERT_EQ(at[i], want[i])
                    << "count " << count << " seed " << seed << " pixel " << i;
            }
        }
    }
}

/* The general "over" divides in single precision, exact only because every numerator
   stays below 2^24 and every quotient that is not whole stays more than half an ulp
   from the next integer. The tightest cases: a large total with channels near 255,
   a tiny total with channels at the ends — every destination alpha and every source
   alpha against those channels, bit for bit with the scalar word. */
TEST(pixel_span, the_sse2_over_is_exact_for_every_alpha_pair)
{
    if (!lh_cpu_simd_has_sse2())
    {
        GTEST_SKIP() << "SSE2 not available on this CPU";
    }
    const lh_u32_t channels[] = {0U, 1U, 2U, 63U, 64U, 127U, 128U, 129U, 191U, 253U, 254U, 255U};
    lh_u32_t at[256];
    lh_u32_t want[256];
    lh_byte_t alpha[256];

    for (lh_u32_t dst_a = 0U; dst_a < 256U; ++dst_a)
    {
        for (const lh_u32_t s : channels)
        {
            for (const lh_u32_t d : channels)
            {
                const lh_u32_t rgb = (s << 16) | (d << 8) | (255U - s);
                const lh_u32_t dst = (dst_a << 24) | (d << 16) | (s << 8) | (255U - d);

                for (lh_u32_t a = 0U; a < 256U; ++a)
                {
                    at[a] = dst;
                    alpha[a] = static_cast<lh_byte_t>(a);
                    want[a] = a == 0U ? dst : lh_pixel_argb_over(dst, (a << 24) | rgb);
                }
                lh_pixel_span_over_alphas_sse2_argb(at, alpha, 256U, rgb);
                for (lh_u32_t a = 0U; a < 256U; ++a)
                {
                    ASSERT_EQ(at[a], want[a]) << "dst alpha " << dst_a << " alpha " << a;
                }
            }
        }
    }
}
#endif

/* A 10 by 10 rectangle at 0, 0 with a radius of 4, in fixed point. */
lh_byte_t
round_at(int x, int y)
{
    const lh_s64_t s = LH_PIXEL_ROUND_SUBPIXEL;

    return lh_pixel_round_coverage(0, 0, 10 * s, 10 * s, 4 * s, x, y);
}

TEST(pixel_round, the_straight_parts_are_whole_and_the_outside_is_empty)
{
    EXPECT_EQ(round_at(5, 5), 255U) << "the middle";
    EXPECT_EQ(round_at(5, 0), 255U) << "the top edge between the corners";
    EXPECT_EQ(round_at(0, 5), 255U) << "the left edge between the corners";
    EXPECT_EQ(round_at(10, 5), 0U) << "outside";
    EXPECT_EQ(round_at(-1, 5), 0U);
}

TEST(pixel_round, a_corner_is_cut_and_its_edge_is_a_ramp)
{
    EXPECT_EQ(round_at(0, 0), 0U) << "the corner pixel is outside the curve";
    EXPECT_EQ(round_at(9, 9), 0U);
    const lh_byte_t edge = round_at(1, 1);

    EXPECT_GT(edge, 0U);
    EXPECT_LT(edge, 255U);
    EXPECT_EQ(round_at(3, 3), 255U) << "inside the curve";
}

/* The RGB565 blend as it was before the word path: widen to 888, blend each channel
   with the scalar formula, truncate back. The reference every RGB565 kernel is held to. */
lh_u32_t
mix_565_reference(lh_u32_t word, lh_u32_t src, lh_u32_t a)
{
    const lh_u32_t r5 = (word >> 11) & 0x1Fu;
    const lh_u32_t g6 = (word >> 5) & 0x3Fu;
    const lh_u32_t b5 = word & 0x1Fu;
    const lh_u32_t r = ((src >> 16) & 0xFFu) * a + ((r5 << 3) | (r5 >> 2)) * (255u - a) + 127u;
    const lh_u32_t g = ((src >> 8) & 0xFFu) * a + ((g6 << 2) | (g6 >> 4)) * (255u - a) + 127u;
    const lh_u32_t b = (src & 0xFFu) * a + ((b5 << 3) | (b5 >> 2)) * (255u - a) + 127u;

    return ((r / 255u) >> 3) << 11 | ((g / 255u) >> 2) << 5 | ((b / 255u) >> 3);
}

lh_u16_t
swap_565(lh_u32_t w)
{
    return static_cast<lh_u16_t>(((w & 0xFFu) << 8) | ((w >> 8) & 0xFFu));
}

/* The portable kernel against the reference, pixel for pixel: every length from 0
   to 9, from a word-aligned and an unaligned start, in both byte orders, with the
   ends (0, 255) and the middle alphas mixed in; the pixels around the row are never
   written. */
TEST(pixel_span, the_rgb565_vary_kernel_is_the_reference_for_every_length_and_start)
{
    const lh_byte_t alphas[] = {0u, 1u, 127u, 128u, 254u, 255u, 60u, 200u, 0u, 9u};
    const lh_u32_t src = 0x0033CCFFu;
    const lh_u32_t solid = lh_pixel_rgb565_from_argb(src);

    for (lh_bool_t swapped : {lh_bool_false, lh_bool_true})
    {
        for (int start = 0; start < 2; ++start)
        {
            for (int count = 0; count <= 9; ++count)
            {
                alignas(4) lh_u16_t row[16];
                lh_u16_t want[16];

                for (int i = 0; i < 16; ++i)
                {
                    row[i] = want[i] = static_cast<lh_u16_t>((i * 2654435761u) >> 7);
                }
                for (int i = 0; i < count; ++i)
                {
                    const lh_u32_t a = alphas[i];
                    const lh_u32_t w =
                        swapped ? swap_565(want[start + 1 + i]) : want[start + 1 + i];
                    const lh_u32_t mixed =
                        a == 0u ? w : (a == 255u ? solid : mix_565_reference(w, src, a));

                    want[start + 1 + i] = swapped ? swap_565(mixed) : static_cast<lh_u16_t>(mixed);
                }
                lh_pixel_span_blend_vary_rgb565(row + start + 1, alphas,
                                                static_cast<lh_usize_t>(count), src, swapped);
                for (int i = 0; i < 16; ++i)
                {
                    ASSERT_EQ(row[i], want[i]) << "swapped " << swapped << " start " << start
                                               << " count " << count << " pixel " << i;
                }
            }
        }
    }
}

#if LH_LIBRARY_OPTION_SIMD_HAVE_SSE2
/* Eight pixels a step, and the tail, against the portable kernel: every length to 40,
   every alpha from 0 to 255 somewhere, both byte orders. */
TEST(pixel_span, the_rgb565_sse2_kernel_is_the_vary_kernel_for_every_alpha_and_length)
{
    if (!lh_cpu_simd_has_sse2())
    {
        GTEST_SKIP() << "SSE2 not available on this CPU";
    }
    for (lh_bool_t swapped : {lh_bool_false, lh_bool_true})
    {
        for (int round = 0; round < 8; ++round)
        {
            for (int count = 1; count <= 40; ++count)
            {
                lh_u16_t at[40];
                lh_u16_t want[40];
                lh_byte_t alpha[40];

                for (int i = 0; i < count; ++i)
                {
                    at[i] = want[i] = static_cast<lh_u16_t>(((i + round) * 2654435761u) & 0xffffu);
                    alpha[i] = static_cast<lh_byte_t>(i * 32 + round * 4 + (i == 3 ? 255 : 0));
                }
                lh_pixel_span_blend_vary_rgb565(want, alpha, static_cast<lh_usize_t>(count),
                                                0x0033CCFFu, swapped);
                lh_pixel_span_blend_alphas_sse2_rgb565(at, alpha, static_cast<lh_usize_t>(count),
                                                       0x0033CCFFu, swapped);
                for (int i = 0; i < count; ++i)
                {
                    ASSERT_EQ(at[i], want[i]) << "swapped " << swapped << " count " << count
                                              << " pixel " << i << " alpha " << int(alpha[i]);
                }
            }
        }
    }
}

/* Eight alphas in a register are the same blend as the same alphas in a buffer, for
   every count, and nothing past the count is written. */
TEST(pixel_span, the_rgb565_eight_from_a_register_is_the_vary_kernel_for_every_count)
{
    if (!lh_cpu_simd_has_sse2())
    {
        GTEST_SKIP() << "SSE2 not available on this CPU";
    }
    const lh_byte_t alpha[8] = {0U, 255U, 17U, 128U, 200U, 1U, 254U, 99U};
    lh_u64_t alphas = 0U;

    for (unsigned i = 0; i < 8U; ++i)
    {
        alphas |= static_cast<lh_u64_t>(alpha[i]) << (8U * i);
    }
    for (lh_bool_t swapped : {lh_bool_false, lh_bool_true})
    {
        for (unsigned count = 1U; count <= 8U; ++count)
        {
            lh_u16_t words[8] = {0x0000U, 0xFFFFU, 0xF800U, 0x07E0U,
                                 0x001FU, 0x1234U, 0xABCDU, 0x8410U};
            lh_u16_t want[8];

            std::copy(std::begin(words), std::end(words), want);
            lh_pixel_span_blend_vary_rgb565(want, alpha, count, 0x3C78B4U, swapped);
            lh_pixel_span_blend_alphas8_sse2_rgb565(words, count, alphas, 0x3C78B4U, swapped);
            for (unsigned i = 0; i < 8U; ++i)
            {
                EXPECT_EQ(words[i], want[i])
                    << "swapped " << swapped << " count " << count << " pixel " << i;
            }
        }
    }
}
#endif /* LH_LIBRARY_OPTION_SIMD_HAVE_SSE2 */

/* The dispatcher picks a kernel and the words are the portable kernel's either way. */
TEST(pixel_span, the_rgb565_alpha_row_is_the_vary_kernel)
{
    const lh_byte_t alpha[11] = {0U, 3U, 255U, 255U, 90U, 0U, 180U, 255U, 1U, 254U, 0U};
    lh_u16_t at[11];
    lh_u16_t want[11];

    for (int i = 0; i < 11; ++i)
    {
        at[i] = want[i] = static_cast<lh_u16_t>(i * 5003u);
    }
    lh_pixel_span_blend_vary_rgb565(want, alpha, 11U, 0x00F08040U, lh_bool_true);
    lh_pixel_span_blend_alphas_rgb565(at, alpha, 11U, 0x00F08040U, lh_bool_true);
    for (int i = 0; i < 11; ++i)
    {
        EXPECT_EQ(at[i], want[i]) << i;
    }
}

/* A block of alphas laid over in one call gives every row the row form's words, for
   short rows (the SSE2 block kernel, when there is SSE2) and long ones alike, with
   strides wider than the block and a translucent word here and there. */
TEST(pixel_span, the_block_form_is_the_row_form_on_every_row)
{
    const lh_u32_t rgb = 0x00C08040U;

    for (int width = 1; width <= 20; ++width)
    {
        const int height = 5;
        const int stride = 24;
        const int alpha_stride = 22;
        lh_u32_t block[24 * 5];
        lh_u32_t rows[24 * 5];
        lh_byte_t alpha[22 * 5];

        for (int i = 0; i < 24 * 5; ++i)
        {
            block[i] = (i % 11 == 0 ? 0x80000000U : 0xFF000000U) |
                       ((static_cast<lh_u32_t>(i) * 2654435761U) & 0x00FFFFFFU);
            rows[i] = block[i];
        }
        for (int i = 0; i < 22 * 5; ++i)
        {
            alpha[i] = static_cast<lh_byte_t>(i % 4 == 0 ? 0 : i % 4 == 1 ? 255 : i * 37);
        }
        lh_pixel_span_blend_alphas_rect_argb(block, stride, alpha, alpha_stride,
                                             static_cast<lh_usize_t>(width), height, rgb);
        for (int row = 0; row < height; ++row)
        {
            lh_pixel_span_blend_alphas_argb(rows + row * stride, alpha + row * alpha_stride,
                                            static_cast<lh_usize_t>(width), rgb);
        }
        for (int i = 0; i < 24 * 5; ++i)
        {
            ASSERT_EQ(block[i], rows[i]) << "width " << width << " word " << i;
        }
    }
}

TEST(pixel_span, scaling_a_coverage_is_the_rounded_product_for_every_pair)
{
    lh_byte_t cover[256];
    lh_byte_t out[256];

    for (int i = 0; i < 256; ++i)
    {
        cover[i] = static_cast<lh_byte_t>(i);
    }
    for (lh_u32_t alpha = 0U; alpha <= 255U; ++alpha)
    {
        lh_pixel_span_scale_alphas(out, cover, 256U, alpha);
        for (lh_u32_t i = 0U; i < 256U; ++i)
        {
            ASSERT_EQ(out[i], (i * alpha + 127U) / 255U) << i << " at " << alpha;
        }
    }
}

/* A block of coverages laid in any colour gives every row the row form's words: a
   glyph-sized block (scaled whole on the stack) and one too large for it (row by
   row), opaque, clear and translucent alike. */
TEST(pixel_span, the_covered_block_is_the_covered_row_on_every_row)
{
    const lh_u32_t src = 0xAAC08040U;
    const lh_u32_t alphas[] = {0U, 1U, 128U, 254U, 255U};
    const int stride = 72;
    const int cover_stride = 70;
    const int height = 20;
    std::vector<lh_u32_t> block(static_cast<std::size_t>(stride * height));
    std::vector<lh_u32_t> rows(block.size());
    std::vector<lh_byte_t> cover(static_cast<std::size_t>(cover_stride * height));

    for (std::size_t i = 0U; i < cover.size(); ++i)
    {
        cover[i] = static_cast<lh_byte_t>(i % 4U == 0U ? 0U : i % 4U == 1U ? 255U : i * 37U);
    }
    for (const lh_u32_t alpha : alphas)
    {
        for (const int width : {1, 7, 15, 16, 64})
        {
            for (std::size_t i = 0U; i < block.size(); ++i)
            {
                block[i] = (i % 11U == 0U ? 0x80000000U : 0xFF000000U) |
                           ((static_cast<lh_u32_t>(i) * 2654435761U) & 0x00FFFFFFU);
                rows[i] = block[i];
            }
            lh_pixel_span_cover_rect_argb(block.data(), stride, cover.data(), cover_stride,
                                          static_cast<lh_usize_t>(width), height, src, alpha);
            for (int row = 0; row < height; ++row)
            {
                lh_pixel_span_cover_argb(rows.data() + row * stride,
                                         cover.data() + row * cover_stride,
                                         static_cast<lh_usize_t>(width), src, alpha);
            }
            for (std::size_t i = 0U; i < block.size(); ++i)
            {
                ASSERT_EQ(block[i], rows[i])
                    << "alpha " << alpha << " width " << width << " word " << i;
            }
        }
    }
}

/* A view of pixels: what it is given, and empty without memory, width or height. */
TEST(pixel_buffer, a_view_keeps_what_it_is_given_and_is_empty_without_pixels)
{
    lh_u32_t picture[6] = {};
    lh_pixel_buffer_t view;

    lh_pixel_buffer_init(&view, picture, 2, 3, 2);
    EXPECT_EQ(lh_pixel_buffer_get_pixels(&view), picture);
    EXPECT_EQ(lh_pixel_buffer_get_width(&view), 2);
    EXPECT_EQ(lh_pixel_buffer_get_height(&view), 3);
    EXPECT_EQ(lh_pixel_buffer_get_stride(&view), 2);
    EXPECT_FALSE(lh_pixel_buffer_is_empty(&view));
    lh_pixel_buffer_get_pixels_mut(&view)[5] = 7U;
    EXPECT_EQ(picture[5], 7U);
    lh_pixel_buffer_set_height(&view, 0);
    EXPECT_TRUE(lh_pixel_buffer_is_empty(&view));
    lh_pixel_buffer_init(&view, nullptr, 2, 3, 2);
    EXPECT_TRUE(lh_pixel_buffer_is_empty(&view));
}

} // namespace
