/**
 * @file span.c
 * @brief A span of packed pixels in memory, and the blend of one colour over it.
 */

#include <lh/core/draw/span.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/bit/lanes.h>
#include <lh/core/draw/color.h>
#include <lh/core/memory/word.h>
#include <lh/core/memory.h>
#include <lh/core/numeric/mul.h>
#include <lh/config.h>

#if LH_LIBRARY_OPTION_SIMD_HAVE_SSE2
#    include <lh/core/cpu/simd.h>
#    include <immintrin.h>

/** @brief Compile one function for SSE2 (GCC / Clang `target`; MSVC needs none). */
#    if LH_COMPILER_TYPE_IS_GCC_LIKE
#        define LH_DRAW_SPAN_SSE2_TARGET __attribute__((target("sse2")))
#    else
#        define LH_DRAW_SPAN_SSE2_TARGET
#    endif

/** @brief Pixels one step of the SSE2 kernel takes: the sixteen bytes of a register. */
#    define LH_DRAW_SPAN_SSE2_PIXELS 4U

/** @brief Half of 255, what ::lh_bit_lanes_div_255_round adds before it divides. */
#    define LH_DRAW_SPAN_SSE2_ROUNDING 0x0080

/**
 * @brief 65536 / 255 to the nearest integer: the multiplier whose high half is
 *        the division.
 *
 * A lane `t` divided by 255 with the rounding of ::lh_bit_lanes_div_255_round is
 * `(t + (t >> 8)) >> 8`, and that is `(t * 257) >> 16` for every `t` up to
 * 65535 — one multiply-high instead of a shift, an add and a shift.
 */
#    define LH_DRAW_SPAN_SSE2_DIVISOR 257

#    define LH_DRAW_SPAN_SSE2_UNKNOWN 0U
#    define LH_DRAW_SPAN_SSE2_NO 1U
#    define LH_DRAW_SPAN_SSE2_YES 2U

/* CPUID once per process, like the lh_memory_std_* dispatch: a race only repeats
   the same answer. */
static lh_byte_t m_sse2 = LH_DRAW_SPAN_SSE2_UNKNOWN;
#endif /* LH_LIBRARY_OPTION_SIMD_HAVE_SSE2 */

#if LH_LIBRARY_OPTION_SIMD_HAVE_SSE2

/* Count leading complete SIMD blocks with opaque destination alpha. Check
   sixteen pixels per step before falling back to individual four-pixel blocks.
   Alpha bytes are at offsets 3, 7, 11, 15 of an SSE2 register: mask 0x8888.
   Kept separate from the blend kernel so its hot loop stays branch-free. */
LH_DRAW_SPAN_SSE2_TARGET
lh_usize_t
lh_draw_span_count_opaque_sse2(const lh_byte_ptr pixels, lh_usize_t count)
{
    const __m128i opaque = _mm_set1_epi8(-1);
    lh_usize_t done = 0U;
    for (; count - done >= 16U; done += 16U)
    {
        const lh_byte_ptr at =
            lh_ptr_add_by_offset(lh_byte_t, pixels, done * LH_DRAW_COLOR_PACKED_SIZE);
        const __m128i a = _mm_loadu_si128(lh_ptr_rcast(const __m128i, at));
        const __m128i b =
            _mm_loadu_si128(lh_ptr_rcast(const __m128i, lh_ptr_add_by_offset(lh_byte_t, at, 16U)));
        const __m128i c =
            _mm_loadu_si128(lh_ptr_rcast(const __m128i, lh_ptr_add_by_offset(lh_byte_t, at, 32U)));
        const __m128i d =
            _mm_loadu_si128(lh_ptr_rcast(const __m128i, lh_ptr_add_by_offset(lh_byte_t, at, 48U)));
        const __m128i all = _mm_and_si128(_mm_and_si128(a, b), _mm_and_si128(c, d));
        if ((_mm_movemask_epi8(_mm_cmpeq_epi8(all, opaque)) & 0x8888) != 0x8888)
        {
            break;
        }
    }
    for (; count - done >= LH_DRAW_SPAN_SSE2_PIXELS; done += LH_DRAW_SPAN_SSE2_PIXELS)
    {
        const lh_byte_ptr at =
            lh_ptr_add_by_offset(lh_byte_t, pixels, done * LH_DRAW_COLOR_PACKED_SIZE);
        const __m128i four = _mm_loadu_si128(lh_ptr_rcast(const __m128i, at));
        if ((_mm_movemask_epi8(_mm_cmpeq_epi8(four, opaque)) & 0x8888) != 0x8888)
        {
            break;
        }
    }
    return done;
}

LH_DRAW_SPAN_SSE2_TARGET
lh_usize_t
lh_draw_span_blend_sse2(lh_byte_ptr pixels, lh_usize_t count, lh_u64_t source, lh_u64_t weight)
{
    /* Four pixels a step: sixteen channels, each widened into its own 16-bit
       lane, in two registers of eight. Every lane is then mixed and divided by
       255 on its own — ::lh_bit_lanes_div_255_round in vector form — so the
       bytes are the scalar path's; nothing is read or written past the pixels
       a step covers.

       The rounding of the division is added to the source's share once, before
       the loop: a lane of the mix is at most 255 * 255, so with the rounding it
       stays under 65536 and the sum in the loop needs no second add. */
    const lh_usize_t steps = count / LH_DRAW_SPAN_SSE2_PIXELS;
    const __m128i source_lanes = _mm_add_epi16(
        _mm_set_epi64x(lh_cast_static(lh_s64_t, source), lh_cast_static(lh_s64_t, source)),
        _mm_set1_epi16(LH_DRAW_SPAN_SSE2_ROUNDING));
    const __m128i weight_lanes = _mm_set1_epi16(lh_cast_static(lh_s16_t, weight));
    const __m128i divisor = _mm_set1_epi16(LH_DRAW_SPAN_SSE2_DIVISOR);
    const __m128i zero = _mm_setzero_si128();

    for (lh_usize_t step = 0U; step < steps; ++step)
    {
        lh_byte_ptr at = lh_ptr_add_by_offset(
            lh_byte_t, pixels, step * LH_DRAW_SPAN_SSE2_PIXELS * LH_DRAW_COLOR_PACKED_SIZE);
        const __m128i four = _mm_loadu_si128(lh_ptr_rcast(const __m128i, at));
        const __m128i low = _mm_unpacklo_epi8(four, zero);
        const __m128i high = _mm_unpackhi_epi8(four, zero);
        const __m128i low_r = _mm_mulhi_epu16(
            _mm_add_epi16(source_lanes, _mm_mullo_epi16(low, weight_lanes)), divisor);
        const __m128i high_r = _mm_mulhi_epu16(
            _mm_add_epi16(source_lanes, _mm_mullo_epi16(high, weight_lanes)), divisor);

        _mm_storeu_si128(lh_ptr_rcast(__m128i, at), _mm_packus_epi16(low_r, high_r));
    }
    return steps * LH_DRAW_SPAN_SSE2_PIXELS;
}

#endif /* LH_LIBRARY_OPTION_SIMD_HAVE_SSE2 */

lh_void
lh_draw_span_blend_with_opaque_destination(lh_byte_ptr pixels, lh_usize_t count, lh_u32_t color,
                                           lh_bool_t dst_opaque)
{
    lh_assert_runtime_ref(pixels);
    const lh_u8_t src_alpha = lh_draw_color_get_alpha(color);
    if (count == 0U || src_alpha == 0U)
    {
        return;
    }
    if (src_alpha == LH_DRAW_COLOR_OPAQUE)
    {
        lh_byte_t pattern[LH_DRAW_COLOR_PACKED_SIZE];
        lh_draw_color_pack(color, pattern);
        lh_memory_set_pattern(pixels, count * LH_DRAW_COLOR_PACKED_SIZE, pattern,
                              LH_DRAW_COLOR_PACKED_SIZE);
        return;
    }

#if LH_COMPILER_ARCH < LH_COMPILER_ARCH_64 && !LH_LIBRARY_OPTION_SIMD_HAVE_SSE2
    /* On 8/16/32-bit CPUs without 64-bit hardware multiply (such as the 68000),
       64-bit lane products lower to a libgcc helper call per pixel. Blending the
       opaque destination RGB channels directly in 16-bit arithmetic via lh_numeric_mul_u16_full
       and lh_bit_lanes_div_255_rounded_u16 emits native mulu.w + shifts with the
       exact same bit-for-bit rounding and no 64-bit math. */
    const lh_u16_t alpha = lh_cast_static(lh_u16_t, src_alpha);
    const lh_u16_t weight = lh_cast_static(lh_u16_t, LH_DRAW_COLOR_OPAQUE) - alpha;
    const lh_u16_t rounding = 0x0080U;
    const lh_u16_t src_r = lh_cast_static(
        lh_u16_t, lh_numeric_mul_u16_full(lh_draw_color_get_red(color), alpha) + rounding);
    const lh_u16_t src_g = lh_cast_static(
        lh_u16_t, lh_numeric_mul_u16_full(lh_draw_color_get_green(color), alpha) + rounding);
    const lh_u16_t src_b = lh_cast_static(
        lh_u16_t, lh_numeric_mul_u16_full(lh_draw_color_get_blue(color), alpha) + rounding);
    lh_byte_ptr pixel = pixels;
    for (lh_usize_t done = 0U; done < count; ++done)
    {
        if (dst_opaque || pixel[3] == LH_DRAW_COLOR_OPAQUE)
        {
            pixel[0] = lh_bit_lanes_div_255_rounded_u16(
                lh_cast_static(lh_u16_t, src_r + lh_numeric_mul_u16_full(pixel[0], weight)));
            pixel[1] = lh_bit_lanes_div_255_rounded_u16(
                lh_cast_static(lh_u16_t, src_g + lh_numeric_mul_u16_full(pixel[1], weight)));
            pixel[2] = lh_bit_lanes_div_255_rounded_u16(
                lh_cast_static(lh_u16_t, src_b + lh_numeric_mul_u16_full(pixel[2], weight)));
        }
        else
        {
            lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(pixel), color), pixel);
        }
        pixel = lh_ptr_add_by_offset(lh_byte_t, pixel, LH_DRAW_COLOR_PACKED_SIZE);
    }
#else
    /* The source's share of the mix, once for the whole span: its four channels
       as 16-bit lanes in memory order, each already multiplied by the alpha. The
       alpha channel mixes like a channel whose source is opaque, so the source's
       alpha lane is 0xFF here while the weight stays the colour's own alpha. A
       pixel's share is its lanes times what is left of 255. */
    lh_byte_t packed[LH_DRAW_COLOR_PACKED_SIZE];
    lh_draw_color_pack(lh_bit_or(color, LH_DRAW_COLOR_OPAQUE), packed);

    const lh_u64_t alpha = lh_cast_static(lh_u64_t, src_alpha);
    const lh_u64_t source = lh_bit_lanes_widen_u32(lh_memory_load_u32(packed)) * alpha;
    const lh_u64_t weight = lh_cast_static(lh_u64_t, LH_DRAW_COLOR_OPAQUE) - alpha;

    lh_usize_t done = 0U;

#    if LH_LIBRARY_OPTION_SIMD_HAVE_SSE2
    if (m_sse2 == LH_DRAW_SPAN_SSE2_UNKNOWN)
    {
        m_sse2 = lh_cpu_simd_has_sse2() ? LH_DRAW_SPAN_SSE2_YES : LH_DRAW_SPAN_SSE2_NO;
    }
    if (m_sse2 == LH_DRAW_SPAN_SSE2_YES && dst_opaque)
    {
        done = lh_draw_span_blend_sse2(pixels, count, source, weight);
    }
    else if (m_sse2 == LH_DRAW_SPAN_SSE2_YES)
    {
        while (count - done >= LH_DRAW_SPAN_SSE2_PIXELS)
        {
            lh_byte_ptr at =
                lh_ptr_add_by_offset(lh_byte_t, pixels, done * LH_DRAW_COLOR_PACKED_SIZE);
            const lh_usize_t opaque_count = lh_draw_span_count_opaque_sse2(at, count - done);
            if (opaque_count != 0U)
            {
                done += lh_draw_span_blend_sse2(at, opaque_count, source, weight);
            }
            else
            {
                for (lh_usize_t i = 0U; i < LH_DRAW_SPAN_SSE2_PIXELS; ++i)
                {
                    lh_byte_ptr mixed =
                        lh_ptr_add_by_offset(lh_byte_t, at, i * LH_DRAW_COLOR_PACKED_SIZE);
                    lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(mixed), color),
                                       mixed);
                }
                done += LH_DRAW_SPAN_SSE2_PIXELS;
            }
        }
    }
#    endif /* LH_LIBRARY_OPTION_SIMD_HAVE_SSE2 */

    /* The pixels a vector step left over, and every pixel on a CPU without it. */
    lh_byte_ptr pixel = lh_ptr_add_by_offset(lh_byte_t, pixels, done * LH_DRAW_COLOR_PACKED_SIZE);
    for (; done < count; ++done)
    {
        if (dst_opaque || pixel[3] == LH_DRAW_COLOR_OPAQUE)
        {
            const lh_u64_t mixed =
                source + lh_bit_lanes_widen_u32(lh_memory_load_u32(pixel)) * weight;
            lh_memory_store_u32(pixel, lh_bit_lanes_narrow_u32(lh_bit_lanes_div_255_round(mixed)));
        }
        else
        {
            lh_draw_color_pack(lh_draw_color_blend_over(lh_draw_color_unpack(pixel), color), pixel);
        }
        pixel = lh_ptr_add_by_offset(lh_byte_t, pixel, LH_DRAW_COLOR_PACKED_SIZE);
    }
#endif
}

lh_void
lh_draw_span_blend(lh_byte_ptr pixels, lh_usize_t count, lh_u32_t color)
{
    lh_draw_span_blend_with_opaque_destination(pixels, count, color, lh_bool_false);
}
