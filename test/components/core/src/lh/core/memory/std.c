#include <string.h>

#include <lh/core/memory/std.h>
#include <lh/core/null.h>
#include <lh/test/buffer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>

lh_void
memory_std_copy_copies_bytes_and_returns_end(lh_test_t *test)
{
    lh_byte_t dst[8] = {0};
    const lh_byte_t src[] = {1, 2, 3, 4};
    lh_ptr end = lh_memory_std_copy(dst, src, 4);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 4));
    lh_test_check_eq(test, dst[0], 1);
    lh_test_check_eq(test, dst[1], 2);
    lh_test_check_eq(test, dst[2], 3);
    lh_test_check_eq(test, dst[3], 4);
}

lh_void
memory_std_copy_zero_bytes(lh_test_t *test)
{
    lh_byte_t dst[1] = {42};
    const lh_byte_t src[1] = {99};
    lh_ptr end = lh_memory_std_copy(dst, src, 0);
    lh_test_check_eq(test, end, (lh_ptr)dst);
    lh_test_check_eq(test, dst[0], 42);
}

/*
 * lh_memory_std_copy has a REP MOVSB path on both MSVC (__movsb, unconditional) and
 * GCC/Clang (inline asm, only above LH_MEMORY_STD_GCC_REP_MOVSB_THRESHOLD — see
 * src/lh/core/memory/std.c) — the n=4 case above never reaches either. 1024 bytes crosses
 * that GCC-side threshold (measured at 512) with room either side; every byte gets a
 * distinct value so any off-by-one in the copied range or its returned end pointer
 * would show up as a mismatch, not just a coincidentally-right total.
 */
lh_void
memory_std_copy_copies_bytes_above_rep_movsb_threshold(lh_test_t *test)
{
    const lh_usize_t n = 1024;
    lh_test_buffer_t src;

    lh_test_buffer_init(&src, n, 0u);
    lh_test_buffer_t dst;

    lh_test_buffer_init(&dst, n, 0);
    for (lh_usize_t i = 0; i < n; ++i)
    {
        src.data[i] = (lh_byte_t)i;
    }

    lh_ptr end = lh_memory_std_copy(dst.data, src.data, n);

    lh_test_check_eq(test, end, (lh_ptr)(dst.data + n));
    lh_test_check(test, lh_test_buffer_is_equal(&dst, &src));
    lh_test_buffer_deinit(&src);
    lh_test_buffer_deinit(&dst);
}

/*
 * lh_memory_std_copy's SIMD tier (src/lh/core/memory/std.c, above
 * LH_MEMORY_STD_SIMD_COPY_THRESHOLD) processes the bulk of a copy in fixed-width
 * blocks — 128 bytes at a time for AVX2's unrolled loop, then 32, then 16 for SSE2 —
 * and hands off whatever is left over (0 to one block width minus one) to
 * the scalar copy kernel for the tail. A regression here once had that handoff read an
 * uninitialized pointer instead of the real one (a local named the same as a macro-
 * internal variable, shadowing it at its own initializer — see git history for
 * src/lh/core/memory/std.c), silently leaving the tail bytes untouched for any length that
 * wasn't an exact multiple of every block width in play; it passed every other test in
 * this file because none of them used a length large enough to reach the SIMD tier
 * *and* leave a non-empty tail. This sweeps every tail remainder from 0 to past one
 * full 128-byte block so no particular leftover count can go unexercised again, and
 * checks both that every requested byte is correct and that nothing past the
 * requested range was touched.
 */
lh_void
memory_std_copy_exact_bytes_across_every_tail_remainder(lh_test_t *test)
{
    const lh_usize_t base = 512; // LH_MEMORY_STD_SIMD_COPY_THRESHOLD
    const lh_usize_t guard = 8;

    for (lh_usize_t extra = 0; extra <= 200; ++extra)
    {
        const lh_usize_t n = base + extra;
        lh_test_buffer_t src;

        lh_test_buffer_init(&src, n, 0u);
        lh_test_buffer_t dst;

        lh_test_buffer_init(&dst, n + guard, 0xEE);
        for (lh_usize_t i = 0; i < n; ++i)
        {
            src.data[i] = (lh_byte_t)((i * 37U + 11U) & 0xFFU);
        }

        lh_ptr end = lh_memory_std_copy(dst.data, src.data, n);

        lh_test_at(test, n);
        lh_test_require_eq(test, end, (lh_ptr)(dst.data + n));
        for (lh_usize_t i = 0; i < n; ++i)
        {
            lh_test_at(test, n);
            lh_test_at(test, i);
            lh_test_require_eq(test, dst.data[i], src.data[i]);
        }
        for (lh_usize_t i = n; i < dst.size; ++i)
        {
            lh_test_at(test, n);
            lh_test_at(test, i);
            lh_test_require_eq(test, dst.data[i], 0xEE);
        }
        lh_test_buffer_deinit(&src);
        lh_test_buffer_deinit(&dst);
    }
}

/*
 * Same tail-remainder concern as the sweep above, but with src/dst each offset by a
 * few bytes from their own allocation's start — the SIMD tiers' loads/stores are all
 * unaligned (_mm_loadu_si128/_mm256_loadu_si256 etc.) so this should make no
 * difference, but it is what actually distinguishes "the tail math is right" from
 * "the tail math happens to be right when both pointers are naturally aligned".
 */
lh_void
memory_std_copy_exact_bytes_with_misaligned_src_and_dst(lh_test_t *test)
{
    const lh_usize_t n = 700; // past LH_MEMORY_STD_SIMD_COPY_THRESHOLD, not block-aligned
    const lh_usize_t offsets[] = {0, 1, 3, 7, 15, 17, 31};

    for (lh_usize_t i_dst_off = 0; i_dst_off < sizeof(offsets) / sizeof(offsets[0]); ++i_dst_off)
    {
        const lh_usize_t dst_off = offsets[i_dst_off];

        for (lh_usize_t i_src_off = 0; i_src_off < sizeof(offsets) / sizeof(offsets[0]);
             ++i_src_off)
        {
            const lh_usize_t src_off = offsets[i_src_off];

            lh_test_buffer_t src_buf;

            lh_test_buffer_init(&src_buf, n + 32, 0u);
            lh_test_buffer_t dst_buf;

            lh_test_buffer_init(&dst_buf, n + 32, 0xEE);
            lh_byte_t *src = src_buf.data + src_off;
            lh_byte_t *dst = dst_buf.data + dst_off;
            for (lh_usize_t i = 0; i < n; ++i)
            {
                src[i] = (lh_byte_t)((i * 37U + 11U) & 0xFFU);
            }

            lh_memory_std_copy(dst, src, n);

            for (lh_usize_t i = 0; i < n; ++i)
            {
                lh_test_at(test, dst_off);
                lh_test_at(test, src_off);
                lh_test_at(test, i);
                lh_test_require_eq(test, dst[i], src[i]);
            }
            lh_test_buffer_deinit(&src_buf);
            lh_test_buffer_deinit(&dst_buf);
        }
    }
}

/*
 * Above LH_MEMORY_STD_SIMD_COPY_STREAM_THRESHOLD (2MB), lh_memory_std_copy switches to
 * a non-temporal ("streaming store") tier — AVX2 (_mm256_stream_si256, 32-byte align)
 * when available, otherwise SSE2 (_mm_stream_si128, 16-byte align) — with its own
 * alignment-prologue (copies a short unaligned head with regular stores first, since
 * MOVNTDQ requires an aligned destination) and tail handling. Dead code below that
 * threshold, so it needs its own coverage. Sweeps destination/source misalignments
 * across that alignment boundary at a few sizes straddling the threshold itself.
 */
lh_void
memory_std_copy_streaming_tier_bytes_and_alignment_head(lh_test_t *test)
{
    const lh_usize_t stream_threshold =
        2U * 1024U * 1024U; // LH_MEMORY_STD_SIMD_COPY_STREAM_THRESHOLD
    const lh_usize_t sizes[] = {stream_threshold - 1, stream_threshold, stream_threshold + 137};
    const lh_usize_t offsets[] = {0, 1, 15, 17, 31};

    for (lh_usize_t i_size = 0; i_size < sizeof(sizes) / sizeof(sizes[0]); ++i_size)
    {
        const lh_usize_t size = sizes[i_size];

        for (lh_usize_t i_dst_off = 0; i_dst_off < sizeof(offsets) / sizeof(offsets[0]);
             ++i_dst_off)
        {
            const lh_usize_t dst_off = offsets[i_dst_off];

            for (lh_usize_t i_src_off = 0; i_src_off < sizeof(offsets) / sizeof(offsets[0]);
                 ++i_src_off)
            {
                const lh_usize_t src_off = offsets[i_src_off];

                lh_test_buffer_t src_buf;

                lh_test_buffer_init(&src_buf, size + 64, 0u);
                lh_test_buffer_t dst_buf;

                lh_test_buffer_init(&dst_buf, size + 64, 0xEE);
                lh_byte_t *src = src_buf.data + src_off;
                lh_byte_t *dst = dst_buf.data + dst_off;
                for (lh_usize_t i = 0; i < size; ++i)
                {
                    src[i] = (lh_byte_t)((i * 2654435761U) & 0xFFU);
                }

                lh_memory_std_copy(dst, src, size);

                lh_test_at(test, size);
                lh_test_at(test, dst_off);
                lh_test_at(test, src_off);
                lh_test_check_bytes_eq(test, dst, src, size);
                lh_test_buffer_deinit(&src_buf);
                lh_test_buffer_deinit(&dst_buf);
            }
        }
    }
}

lh_void
memory_std_copy_rev_reverses_order_in_destination(lh_test_t *test)
{
    lh_byte_t src[] = {1, 2, 3, 4};
    lh_byte_t dst[4] = {0};
    lh_ptr end = lh_memory_std_copy_rev(dst, src, 4);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 4));
    lh_test_check_eq(test, dst[0], 4);
    lh_test_check_eq(test, dst[1], 3);
    lh_test_check_eq(test, dst[2], 2);
    lh_test_check_eq(test, dst[3], 1);
}

/*
 * Range extended to 600 (was 256): lh_memory_std_copy_rev's own dispatch calls the
 * SSE2 tier directly below 256 bytes but goes through m_copy_rev_simd_impl at and
 * above it, which resolves to SSSE3 (or AVX2) when the CPU has it — a sweep that
 * stopped at 256 landed on that boundary exactly (256 % 64 == 0) and never
 * exercised the SSSE3/AVX2 tiers' own tail-remainder handling at all. 600 crosses
 * several 64-/128-byte block boundaries past 256 in both tiers.
 */
lh_void
memory_std_copy_rev_exact_bytes_across_every_tail_remainder(lh_test_t *test)
{
    for (lh_usize_t n = 0; n <= 600; ++n)
    {
        lh_test_buffer_t src;

        lh_test_buffer_init(&src, n == 0 ? 1 : n, 0u);
        lh_test_buffer_t dst;

        lh_test_buffer_init(&dst, n == 0 ? 1 : n, 0xEE);
        for (lh_usize_t i = 0; i < n; ++i)
        {
            src.data[i] = (lh_byte_t)((i * 131U + 7U) & 0xFFU);
        }

        lh_memory_std_copy_rev(dst.data, src.data, n);

        for (lh_usize_t i = 0; i < n; ++i)
        {
            lh_test_at(test, n);
            lh_test_at(test, i);
            lh_test_require_eq(test, dst.data[i], src.data[n - 1U - i]);
        }
        lh_test_buffer_deinit(&src);
        lh_test_buffer_deinit(&dst);
    }
}

/*
 * Same concern as lh_memory_std_copy's own misalignment sweep: every SIMD tier here
 * uses unaligned loads/stores (_mm_loadu_si128 / _mm256_loadu_si256, never the
 * aligned _mm_store_si128 family), so misalignment should never affect correctness
 * — this is what actually distinguishes "the reverse/tail math is right" from "it
 * happens to be right when both pointers are naturally aligned".
 */
lh_void
memory_std_copy_rev_exact_bytes_with_misaligned_src_and_dst(lh_test_t *test)
{
    const lh_usize_t n = 350; // past LH_MEMORY_STD_SIMD_COPY_REV_THRESHOLD, not block-aligned
    const lh_usize_t offsets[] = {0, 1, 3, 7, 15, 17, 31};

    for (lh_usize_t i_dst_off = 0; i_dst_off < sizeof(offsets) / sizeof(offsets[0]); ++i_dst_off)
    {
        const lh_usize_t dst_off = offsets[i_dst_off];

        for (lh_usize_t i_src_off = 0; i_src_off < sizeof(offsets) / sizeof(offsets[0]);
             ++i_src_off)
        {
            const lh_usize_t src_off = offsets[i_src_off];

            lh_test_buffer_t src_buf;

            lh_test_buffer_init(&src_buf, n + 32, 0u);
            lh_test_buffer_t dst_buf;

            lh_test_buffer_init(&dst_buf, n + 32, 0xEE);
            lh_byte_t *src = src_buf.data + src_off;
            lh_byte_t *dst = dst_buf.data + dst_off;
            for (lh_usize_t i = 0; i < n; ++i)
            {
                src[i] = (lh_byte_t)((i * 37U + 11U) & 0xFFU);
            }

            lh_memory_std_copy_rev(dst, src, n);

            for (lh_usize_t i = 0; i < n; ++i)
            {
                lh_test_at(test, dst_off);
                lh_test_at(test, src_off);
                lh_test_at(test, i);
                lh_test_require_eq(test, dst[i], src[n - 1U - i]);
            }
            lh_test_buffer_deinit(&src_buf);
            lh_test_buffer_deinit(&dst_buf);
        }
    }
}

lh_void
memory_std_rcopy_overlapping_backward_copy(lh_test_t *test)
{
    lh_byte_t v[] = {1, 2, 3, 4, 5};
    lh_ptr r = lh_memory_std_rcopy(v + 1, v, 4);
    lh_test_check_eq(test, r, (lh_ptr)(v + 1));
    lh_test_check_eq(test, v[0], 1);
    lh_test_check_eq(test, v[1], 1);
    lh_test_check_eq(test, v[2], 2);
    lh_test_check_eq(test, v[3], 3);
    lh_test_check_eq(test, v[4], 4);
}

/*
 * Same tail-remainder concern as memory_std_copy's sweep above, mirrored for
 * lh_memory_std_rcopy's own SIMD tier (LH_MEMORY_STD_SIMD_RCOPY_THRESHOLD, walking
 * from the end of the range down to its start in 32-/16-byte blocks, handing off the
 * remaining head to the scalar rcopy kernel). Non-overlapping buffers here — the
 * overlap-specific semantics are already covered by the test above — just to isolate
 * "is every byte in range copied correctly" from "is the overlap direction correct".
 */
lh_void
memory_std_rcopy_exact_bytes_across_every_tail_remainder(lh_test_t *test)
{
    const lh_usize_t guard = 8;

    for (lh_usize_t n = 0; n <= 200; ++n)
    {
        // Guarded the same as dst below, not just sized n: an empty (n=0) std::vector's
        // data() is permitted to be null, which lh_memory_std_rcopy's own null-pointer
        // assertion (checked regardless of n — see the memory_std_rcopy_death tests
        // below) would reject even though a zero-byte rcopy is otherwise a no-op.
        lh_test_buffer_t src;

        lh_test_buffer_init(&src, n + guard, 0u);
        lh_test_buffer_t dst;

        lh_test_buffer_init(&dst, n + guard, 0xEE);
        for (lh_usize_t i = 0; i < n; ++i)
        {
            src.data[i] = (lh_byte_t)((i * 37U + 11U) & 0xFFU);
        }

        lh_memory_std_rcopy(dst.data, src.data, n);

        for (lh_usize_t i = 0; i < n; ++i)
        {
            lh_test_at(test, n);
            lh_test_at(test, i);
            lh_test_require_eq(test, dst.data[i], src.data[i]);
        }
        for (lh_usize_t i = n; i < dst.size; ++i)
        {
            lh_test_at(test, n);
            lh_test_at(test, i);
            lh_test_require_eq(test, dst.data[i], 0xEE);
        }
        lh_test_buffer_deinit(&src);
        lh_test_buffer_deinit(&dst);
    }
}

lh_void
memory_std_move_forward_overlap_matches_memmove_example(lh_test_t *test)
{
    lh_byte_t buf[] = {1, 2, 3, 4, 5, 6, 7, 8};
    lh_ptr end = lh_memory_std_move(buf + 2, buf, 6);
    lh_test_check_eq(test, end, (lh_ptr)(buf + 8));
    lh_test_check_eq(test, buf[0], 1);
    lh_test_check_eq(test, buf[1], 2);
    lh_test_check_eq(test, buf[2], 1);
    lh_test_check_eq(test, buf[3], 2);
    lh_test_check_eq(test, buf[4], 3);
    lh_test_check_eq(test, buf[5], 4);
    lh_test_check_eq(test, buf[6], 5);
    lh_test_check_eq(test, buf[7], 6);
}

lh_void
memory_std_move_non_overlapping_acts_like_copy(lh_test_t *test)
{
    lh_byte_t dst[4] = {0};
    const lh_byte_t src[] = {9, 8, 7, 6};
    lh_ptr end = lh_memory_std_move(dst, src, 4);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 4));
    lh_test_check_eq(test, dst[0], 9);
    lh_test_check_eq(test, dst[3], 6);
}

lh_void
memory_std_move_backward_overlap_uses_reverse_path(lh_test_t *test)
{
    lh_byte_t buf[] = {1, 2, 3, 4, 5};
    lh_ptr end = lh_memory_std_move(buf + 1, buf, 4);
    lh_test_check_eq(test, end, (lh_ptr)(buf + 5));
    lh_test_check_eq(test, buf[0], 1);
    lh_test_check_eq(test, buf[1], 1);
    lh_test_check_eq(test, buf[2], 2);
    lh_test_check_eq(test, buf[3], 3);
    lh_test_check_eq(test, buf[4], 4);
}

lh_void
memory_std_set_fills_range(lh_test_t *test)
{
    lh_byte_t block[16];
    lh_ptr end = lh_memory_std_set(block, 0xAB, 16);
    lh_test_check_eq(test, end, (lh_ptr)(block + 16));
    for (lh_usize_t i = 0; i < 16; ++i)
    {
        lh_test_check_eq(test, block[i], 0xAB);
    }
}

/*
 * Same tail-remainder concern as memory_std_copy's sweep above, mirrored for
 * lh_memory_std_set's own SIMD tier (LH_MEMORY_STD_SIMD_SET_THRESHOLD, filling in
 * 128-/32-/16-byte broadcast-store blocks and handing off the remainder to
 * the scalar set kernel).
 */
lh_void
memory_std_set_fills_every_byte_across_every_tail_remainder(lh_test_t *test)
{
    const lh_usize_t guard = 8;

    for (lh_usize_t n = 0; n <= 200; ++n)
    {
        lh_test_buffer_t dst;

        lh_test_buffer_init(&dst, n + guard, 0xEE);

        lh_ptr end = lh_memory_std_set(dst.data, 0x77, n);

        lh_test_at(test, n);
        lh_test_require_eq(test, end, (lh_ptr)(dst.data + n));
        for (lh_usize_t i = 0; i < n; ++i)
        {
            lh_test_at(test, n);
            lh_test_at(test, i);
            lh_test_require_eq(test, dst.data[i], 0x77);
        }
        for (lh_usize_t i = n; i < dst.size; ++i)
        {
            lh_test_at(test, n);
            lh_test_at(test, i);
            lh_test_require_eq(test, dst.data[i], 0xEE);
        }
        lh_test_buffer_deinit(&dst);
    }
}

lh_void
memory_std_compare_equal_returns_null(lh_test_t *test)
{
    const lh_byte_t a[] = {1, 2, 3};
    const lh_byte_t b[] = {1, 2, 3};
    const lh_ptr d = lh_memory_std_compare(a, b, 3);
    lh_test_check(test, lh_null_eq(d));
}

lh_void
memory_std_compare_returns_first_mismatch_in_lhs(lh_test_t *test)
{
    const lh_byte_t a[] = {1, 2, 9, 4};
    const lh_byte_t b[] = {1, 2, 3, 4};
    const lh_ptr d = lh_memory_std_compare(a, b, 4);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a[2]);
    lh_test_check_eq(test, *(const lh_byte_t *)d, 9);
}

/*
 * lh_memory_std_compare scans LH_ALGORITHM_COMPARE_BLOCK (16) elements at a
 * time branchlessly before falling back to a precise scan of whichever block
 * turned out to differ — these cases exercise that block loop specifically
 * (equal/mismatching spans crossing and landing on block boundaries), which
 * the n=3/n=4 cases above never reach.
 */

lh_void
memory_std_compare_equal_across_multiple_blocks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 40, 0u);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 40, 0u);
    for (lh_usize_t i = 0; i < a.size; ++i)
    {
        a.data[i] = b.data[i] = (lh_byte_t)i;
    }
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_check(test, lh_null_eq(d));
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_equal_at_exact_block_boundary(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 16, 0x7A);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 16, 0x7A);
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_check(test, lh_null_eq(d));
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_at_first_byte_of_first_block(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 16, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 16, 0);
    a.data[0] = 9;
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[0]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_at_last_byte_of_first_block(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 16, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 16, 0);
    a.data[15] = 9;
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[15]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_at_first_byte_of_second_block(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 32, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 32, 0);
    a.data[16] = 9;
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[16]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_in_tail_after_full_blocks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 20, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 20, 0);
    a.data[17] = 9;
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[17]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

/*
 * lh_memory_std_compare dispatches, at runtime, to the widest tier this CPU
 * actually has: AVX2 (32 bytes/step) if available, else SSE2 (16 bytes/step) if
 * available, else the scalar LH_ALGORITHM_COMPARE_BLOCK path above — through the
 * same public entry point, so these cases exercise whichever tier this machine
 * resolves to for real. On the machine this suite was authored and last run on
 * (checked directly with __builtin_cpu_supports), that's SSE2: no AVX2, but SSE2 is
 * baseline on x86-64 and needs no runtime check at all. Either way the result must
 * be identical regardless of tier, which is the actual property under test. Sized
 * and positioned specifically to land mismatches in different lanes/chunks that the
 * <=40-byte cases above never reach: 96 bytes = three full 32-byte AVX2 chunks (and
 * six full 16-byte SSE2 chunks).
 */

lh_void
memory_std_compare_equal_across_multiple_avx2_chunks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0u);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0u);
    for (lh_usize_t i = 0; i < a.size; ++i)
    {
        a.data[i] = b.data[i] = (lh_byte_t)(i * 7);
    }
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_check(test, lh_null_eq(d));
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_at_first_lane_of_first_avx2_chunk(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0);
    a.data[0] = 9;
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[0]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_at_last_lane_of_first_avx2_chunk(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0);
    a.data[31] = 9;
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[31]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_in_middle_avx2_chunk(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0);
    a.data[50] = 9; // chunk 1 (bytes 32..63): first two chunks must compare equal first
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[50]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_compare_mismatch_in_scalar_tail_after_avx2_chunks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 100, 0); // 96 = 3 AVX2 chunks, 4-byte scalar tail
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 100, 0);
    a.data[98] = 9;
    const lh_ptr d = lh_memory_std_compare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[98]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_equal_returns_null(lh_test_t *test)
{
    const lh_byte_t a[] = {1, 2, 3};
    const lh_byte_t b[] = {1, 2, 3};
    const lh_ptr d = lh_memory_std_rcompare(a, b, 3);
    lh_test_check(test, lh_null_eq(d));
}

lh_void
memory_std_rcompare_returns_tail_mismatch_first(lh_test_t *test)
{
    const lh_byte_t a[] = {1, 2, 3, 9};
    const lh_byte_t b[] = {1, 2, 3, 4};
    const lh_ptr d = lh_memory_std_rcompare(a, b, 4);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a[3]);
    lh_test_check_eq(test, *(const lh_byte_t *)d, 9);
}

/*
 * lh_memory_std_rcompare's own SSE2/AVX2 tiers (src/lh/core/memory/std.c) scan from the
 * end: each 16-/32-byte block covers the range ending at (and including) the
 * current position, and — since the scan direction is high-to-low addresses — a
 * mismatch is resolved via a *highest*-set-bit scan within the block, not a lowest-
 * set-bit one like lh_memory_std_compare. These cases mirror the
 * lh_memory_std_compare block/tail/AVX2-chunk cases above, adapted for that: the
 * "first-scanned" block/chunk here is the one nearest the *end* of the range, and
 * the scalar tail this falls back to (after consuming whole blocks from the end)
 * sits at the *start* of the range instead of the end.
 */

lh_void
memory_std_rcompare_equal_across_multiple_blocks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 40, 0u);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 40, 0u);
    for (lh_usize_t i = 0; i < a.size; ++i)
    {
        a.data[i] = b.data[i] = (lh_byte_t)i;
    }
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_check(test, lh_null_eq(d));
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_equal_at_exact_block_boundary(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 16, 0x7A);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 16, 0x7A);
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_check(test, lh_null_eq(d));
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_at_last_byte_of_block(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 16, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 16, 0);
    a.data[15] = 9; // highest offset in the (only) block: found via the highest-set-bit scan
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[15]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_at_first_byte_of_block(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 16, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 16, 0);
    a.data[0] = 9; // lowest offset in the (only) block
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[0]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_in_second_scanned_block(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 32, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 32, 0);
    a.data[0] = 9; // block [16..31] (scanned first, nearest the end) must compare equal first
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[0]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_in_scalar_tail_after_full_blocks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 20, 0); // one full 16-byte block (scanned first) + 4-byte tail
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 20, 0);
    a.data[2] = 9; // tail sits at the *start* of the range for a reverse scan
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[2]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_equal_across_multiple_avx2_chunks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0u);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0u);
    for (lh_usize_t i = 0; i < a.size; ++i)
    {
        a.data[i] = b.data[i] = (lh_byte_t)(i * 7);
    }
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_check(test, lh_null_eq(d));
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_at_last_lane_of_first_scanned_chunk(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0);
    a.data[95] = 9; // very end of the range: highest lane of the chunk scanned first ([64..95])
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[95]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_at_first_lane_of_first_scanned_chunk(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0);
    a.data[64] = 9; // lowest offset of the chunk scanned first ([64..95])
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[64]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_in_middle_avx2_chunk(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 96, 0);
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 96, 0);
    a.data[50] = 9; // chunk [64..95] (scanned first) must compare equal first
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[50]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_rcompare_mismatch_in_scalar_tail_after_avx2_chunks(lh_test_t *test)
{
    lh_test_buffer_t a;

    lh_test_buffer_init(&a, 100, 0); // 96 = 3 AVX2 chunks (scanned first), 4-byte tail
    lh_test_buffer_t b;

    lh_test_buffer_init(&b, 100, 0);
    a.data[1] = 9; // tail sits at the *start* of the range for a reverse scan
    const lh_ptr d = lh_memory_std_rcompare(a.data, b.data, a.size);
    lh_test_require(test, lh_null_ne(d));
    lh_test_check_eq(test, d, (const lh_ptr)&a.data[1]);
    lh_test_buffer_deinit(&a);
    lh_test_buffer_deinit(&b);
}

lh_void
memory_std_copy_death_null_dst(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_copy(lh_null, src, 1));
}

lh_void
memory_std_copy_death_null_src(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_copy(dst, lh_null, 1));
}

lh_void
memory_std_copy_death_both_null(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_copy(lh_null, lh_null, 1));
}

lh_void
memory_std_copy_death_null_dst_zero_bytes(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_copy(lh_null, src, 0));
}

lh_void
memory_std_copy_death_null_src_zero_bytes(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_copy(dst, lh_null, 0));
}

lh_void
memory_std_copy_death_both_null_zero_bytes(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_copy(lh_null, lh_null, 0));
}

lh_void
memory_std_copy_rev_death_null_dst(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_copy_rev(lh_null, src, 1));
}

lh_void
memory_std_copy_rev_death_null_src(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_copy_rev(dst, lh_null, 1));
}

lh_void
memory_std_copy_rev_death_both_null(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_copy_rev(lh_null, lh_null, 1));
}

lh_void
memory_std_copy_rev_death_null_dst_zero_bytes(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_copy_rev(lh_null, src, 0));
}

lh_void
memory_std_copy_rev_death_null_src_zero_bytes(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_copy_rev(dst, lh_null, 0));
}

lh_void
memory_std_copy_rev_death_both_null_zero_bytes(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_copy_rev(lh_null, lh_null, 0));
}

lh_void
memory_std_rcopy_death_null_dst(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_rcopy(lh_null, src, 1));
}

lh_void
memory_std_rcopy_death_null_src(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_rcopy(dst, lh_null, 1));
}

lh_void
memory_std_rcopy_death_both_null(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_rcopy(lh_null, lh_null, 1));
}

lh_void
memory_std_rcopy_death_null_dst_zero_bytes(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_rcopy(lh_null, src, 0));
}

lh_void
memory_std_rcopy_death_null_src_zero_bytes(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_rcopy(dst, lh_null, 0));
}

lh_void
memory_std_rcopy_death_both_null_zero_bytes(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_rcopy(lh_null, lh_null, 0));
}

lh_void
memory_std_move_death_null_dst(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_move(lh_null, src, 1));
}

lh_void
memory_std_move_death_null_src(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_move(dst, lh_null, 1));
}

lh_void
memory_std_move_death_both_null(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_move(lh_null, lh_null, 1));
}

lh_void
memory_std_move_death_null_dst_zero_bytes(lh_test_t *test)
{
    lh_byte_t src[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_move(lh_null, src, 0));
}

lh_void
memory_std_move_death_null_src_zero_bytes(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_move(dst, lh_null, 0));
}

lh_void
memory_std_move_death_both_null_zero_bytes(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_move(lh_null, lh_null, 0));
}

lh_void
memory_std_set_death_null_dst(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_set(lh_null, 0, 1));
}

lh_void
memory_std_set_death_null_dst_zero_bytes(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_set(lh_null, 0, 0));
}

lh_void
memory_std_compare_death_null_lhs(lh_test_t *test)
{
    lh_byte_t b[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_compare(lh_null, b, 1));
}

lh_void
memory_std_compare_death_null_rhs(lh_test_t *test)
{
    lh_byte_t a[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_compare(a, lh_null, 1));
}

lh_void
memory_std_compare_death_both_null(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_compare(lh_null, lh_null, 1));
}

lh_void
memory_std_rcompare_death_null_lhs(lh_test_t *test)
{
    lh_byte_t b[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_rcompare(lh_null, b, 1));
}

lh_void
memory_std_rcompare_death_null_rhs(lh_test_t *test)
{
    lh_byte_t a[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_rcompare(a, lh_null, 1));
}

lh_void
memory_std_rcompare_death_both_null(lh_test_t *test)
{
    lh_test_check_death_of_assert(test, lh_memory_std_rcompare(lh_null, lh_null, 1));
}

lh_void
memory_std_find_death_null_haystack_with_bytes(lh_test_t *test)
{
    const lh_byte_t needle[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_find(lh_null, 1, needle, 1));
}

lh_void
memory_std_find_death_null_needle_with_bytes(lh_test_t *test)
{
    const lh_byte_t hay[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_find(hay, 1, lh_null, 1));
}

lh_void
memory_std_rfind_death_null_haystack_with_bytes(lh_test_t *test)
{
    const lh_byte_t needle[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_rfind(lh_null, 1, needle, 1));
}

lh_void
memory_std_rfind_death_null_needle_with_bytes(lh_test_t *test)
{
    const lh_byte_t hay[] = {1};
    lh_test_check_death_of_assert(test, lh_memory_std_rfind(hay, 1, lh_null, 1));
}

/* A pointer is asserted only for the bytes it is asked for: zero bytes are never
 * read, so an empty span with a null begin is a valid operand and compares equal. */
lh_void
memory_std_compare_zero_bytes_is_equal_whatever_the_pointers(lh_test_t *test)
{
    lh_byte_t a[] = {1};
    lh_byte_t b[] = {2};

    lh_test_check(test, lh_null_eq(lh_memory_std_compare(a, b, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_compare(lh_null, b, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_compare(a, lh_null, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_compare(lh_null, lh_null, 0)));
}

lh_void
memory_std_rcompare_zero_bytes_is_equal_whatever_the_pointers(lh_test_t *test)
{
    lh_byte_t a[] = {1};
    lh_byte_t b[] = {2};

    lh_test_check(test, lh_null_eq(lh_memory_std_rcompare(a, b, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_rcompare(lh_null, b, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_rcompare(a, lh_null, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_rcompare(lh_null, lh_null, 0)));
}

lh_void
memory_std_xor_combines_into_third_buffer_and_returns_end(lh_test_t *test)
{
    const lh_byte_t lhs[] = {0x0F, 0xF0, 0xAA, 0x00};
    const lh_byte_t rhs[] = {0xFF, 0xFF, 0x55, 0x00};
    lh_byte_t dst[4] = {0};
    lh_ptr end = lh_memory_std_xor(dst, lhs, rhs, 4);
    lh_test_check_eq(test, end, (lh_ptr)(dst + 4));
    lh_test_check_eq(test, dst[0], 0xF0);
    lh_test_check_eq(test, dst[1], 0x0F);
    lh_test_check_eq(test, dst[2], 0xFF);
    lh_test_check_eq(test, dst[3], 0x00);
}

lh_void
memory_std_xor_in_place_twice_restores(lh_test_t *test)
{
    lh_byte_t data[] = {1, 2, 3, 4, 5};
    const lh_byte_t key[] = {0x5A, 0xA5, 0x3C, 0xC3, 0xFF};
    lh_memory_std_xor(data, data, key, 5);
    lh_test_check_eq(test, data[0], 1 ^ 0x5A);
    lh_memory_std_xor(data, key, data, 5);
    lh_test_check_eq(test, data[0], 1);
    lh_test_check_eq(test, data[4], 5);
}

lh_void
memory_std_xor_zero_bytes_writes_nothing(lh_test_t *test)
{
    lh_byte_t dst[1] = {7};
    const lh_byte_t src[1] = {1};
    lh_test_check_eq(test, lh_memory_std_xor(dst, src, src, 0), (lh_ptr)dst);
    lh_test_check_eq(test, dst[0], 7);
}

lh_void
memory_std_xor_death_null_operand(lh_test_t *test)
{
    lh_byte_t dst[1] = {0};
    lh_test_check_death_of_assert(test, lh_memory_std_xor(dst, lh_null, dst, 1));
}

lh_void
memory_std_xor_exact_bytes_across_simd_sizes_and_misalignment(lh_test_t *test)
{
    lh_test_buffer_t lhs;

    lh_test_buffer_init(&lhs, 4200 + 3, 0u);
    lh_test_buffer_t rhs;

    lh_test_buffer_init(&rhs, 4200 + 3, 0u);
    lh_test_buffer_t dst;

    lh_test_buffer_init(&dst, 4200 + 3, 0u);
    lh_test_buffer_t inplace;

    lh_test_buffer_init(&inplace, 4200 + 3, 0u);
    for (size_t i = 0; i < lhs.size; ++i)
    {
        lhs.data[i] = (lh_byte_t)(i * 7 + 1);
        rhs.data[i] = (lh_byte_t)(i * 13 + 5);
    }
    const size_t sizes[] = {0,   1,   15,  31,  32,  33,   63,   64,   65,
                            127, 255, 256, 257, 300, 1023, 1024, 4097, 4200};
    for (size_t off = 0; off < 3; ++off)
    {
        for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
        {
            const size_t n = sizes[i_n];

            memset(dst.data, 0xEE, dst.size);
            lh_ptr end = lh_memory_std_xor(dst.data + off, lhs.data + off, rhs.data + off, n);
            lh_test_at(test, n);
            lh_test_require_eq(test, end, (lh_ptr)(dst.data + off + n));
            for (size_t i = 0; i < n; ++i)
            {
                lh_test_at(test, n);
                lh_test_at(test, off);
                lh_test_at(test, i);
                lh_test_require_eq(test, dst.data[off + i],
                                   (lh_byte_t)(lhs.data[off + i] ^ rhs.data[off + i]));
            }
            lh_test_at(test, n);
            lh_test_require_eq(test, dst.data[off + n], 0xEE);

            lh_test_buffer_resize(&inplace, 0u);
            lh_test_buffer_append(&inplace, lhs.data, lhs.size);
            lh_memory_std_xor(inplace.data + off, inplace.data + off, rhs.data + off, n);
            for (size_t i = 0; i < n; ++i)
            {
                lh_test_at(test, n);
                lh_test_at(test, i);
                lh_test_require_eq(test, inplace.data[off + i], dst.data[off + i]);
            }
        }
    }
    lh_test_buffer_deinit(&lhs);
    lh_test_buffer_deinit(&rhs);
    lh_test_buffer_deinit(&dst);
    lh_test_buffer_deinit(&inplace);
}

const lh_byte_t *
reference_find(const lh_byte_t *hay, lh_usize_t n, const lh_byte_t *needle, lh_usize_t m)
{
    if (m == 0 || m > n)
    {
        return lh_null;
    }
    for (lh_usize_t i = 0; i + m <= n; ++i)
    {
        if ((memcmp(needle, hay + i, m) == 0))
        {
            return hay + i;
        }
    }
    return lh_null;
}

lh_byte_t
memory_std_next_letter(unsigned *seed)
{
    *seed = *seed * 1103515245U + 12345U;
    return (lh_byte_t)('a' + ((*seed >> 16) % 3U));
}

// Every haystack length 0..100, needle length 1..40, the needle planted at every
// position (block boundaries and the very end included), over a small alphabet so
// first/last-byte hits without a full match are common.
lh_void
memory_std_find_matches_reference_everywhere(lh_test_t *test)
{
    lh_test_buffer_t hay = {0};
    lh_test_buffer_t needle = {0};
    unsigned seed = 12345U;

    for (lh_usize_t n = 0; n <= 100; ++n)
    {
        for (lh_usize_t m = 1; m <= 40 && m <= n + 1; ++m)
        {
            lh_test_buffer_resize(&needle, m);
            for (lh_usize_t i = 0; i < needle.size; ++i)
            {
                needle.data[i] = memory_std_next_letter(&seed);
            }
            for (lh_usize_t at = 0; at + m <= n || at == 0; ++at)
            {
                lh_test_buffer_resize(&hay, n);
                for (lh_usize_t i = 0; i < hay.size; ++i)
                {
                    hay.data[i] = memory_std_next_letter(&seed);
                }
                if (at + m <= n)
                {
                    memcpy(hay.data + at, needle.data, needle.size);
                }
                const lh_byte_t *h = (hay.size == 0u) ? needle.data : hay.data;
                const lh_byte_t *want = reference_find(h, n, needle.data, m);
                const lh_ptr got = lh_memory_std_find(h, n, needle.data, m);
                lh_test_at(test, n);
                lh_test_at(test, m);
                lh_test_at(test, at);
                lh_test_require_eq(test, got, (const lh_ptr)want);
                if (at + m > n)
                {
                    break;
                }
            }
        }
    }
    lh_test_buffer_deinit(&hay);
    lh_test_buffer_deinit(&needle);
}

lh_void
memory_std_find_first_and_last_match_but_middle_differs(lh_test_t *test)
{
    // Every 17 bytes: "a..b" shaped decoys that pass the first/last filter.
    lh_test_buffer_t hay;

    lh_test_buffer_init(&hay, 200, 'x');
    for (size_t i = 0; i + 4 <= 150; i += 17)
    {
        hay.data[i] = 'a';
        hay.data[i + 1] = 'y';
        hay.data[i + 2] = 'y';
        hay.data[i + 3] = 'b';
    }
    const lh_byte_t needle[] = {'a', 'z', 'z', 'b'};
    lh_test_check(test, lh_null_eq(lh_memory_std_find(hay.data, hay.size, needle, 4)));

    hay.data[190] = 'a';
    hay.data[191] = 'z';
    hay.data[192] = 'z';
    hay.data[193] = 'b';
    lh_test_check_eq(test, lh_memory_std_find(hay.data, hay.size, needle, 4),
                     (const lh_ptr)&hay.data[190]);
    lh_test_buffer_deinit(&hay);
}

lh_void
memory_std_find_oversized_needle_is_null_and_empty_needle_matches_at_zero(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b', 'c', 'd'};
    lh_test_check(test, lh_null_eq(lh_memory_std_find(hay, 3, needle, 4)));
    lh_test_check_eq(test, lh_memory_std_find(hay, 3, needle, 3), (const lh_ptr)hay);
    /* An empty needle matches at offset 0 of any haystack (glibc memmem). */
    lh_test_check_eq(test, lh_memory_std_find(hay, 3, needle, 0), (const lh_ptr)hay);
    lh_test_check_eq(test, lh_memory_std_find(hay, 3, lh_null, 0), (const lh_ptr)hay);
}

lh_void
memory_std_find_empty_haystack_answers_instead_of_dying(lh_test_t *test)
{
    const lh_byte_t needle[] = {'a'};

    /* An empty haystack with a null begin holds no non-empty needle... */
    lh_test_check(test, lh_null_eq(lh_memory_std_find(lh_null, 0, needle, 1)));
    lh_test_check(test, lh_null_eq(lh_memory_std_find(lh_null, 0, needle, 3)));
    /* ...and an empty needle in it matches at offset 0, which is the null begin. */
    lh_test_check(test, lh_null_eq(lh_memory_std_find(lh_null, 0, lh_null, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_find(lh_null, 0, needle, 0)));
}

lh_void
memory_std_rfind_oversized_needle_is_null_and_empty_needle_matches_at_zero(lh_test_t *test)
{
    const lh_byte_t hay[] = {'a', 'b', 'c'};
    const lh_byte_t needle[] = {'a', 'b', 'c', 'd'};
    lh_test_check(test, lh_null_eq(lh_memory_std_rfind(hay, 3, needle, 4)));
    lh_test_check_eq(test, lh_memory_std_rfind(hay, 3, needle, 3), (const lh_ptr)hay);
    /* Same contract as find: an empty needle matches at offset 0. */
    lh_test_check_eq(test, lh_memory_std_rfind(hay, 3, needle, 0), (const lh_ptr)hay);
    lh_test_check_eq(test, lh_memory_std_rfind(hay, 3, lh_null, 0), (const lh_ptr)hay);
}

lh_void
memory_std_rfind_empty_haystack_answers_instead_of_dying(lh_test_t *test)
{
    const lh_byte_t needle[] = {'a'};

    lh_test_check(test, lh_null_eq(lh_memory_std_rfind(lh_null, 0, needle, 1)));
    lh_test_check(test, lh_null_eq(lh_memory_std_rfind(lh_null, 0, needle, 3)));
    lh_test_check(test, lh_null_eq(lh_memory_std_rfind(lh_null, 0, lh_null, 0)));
    lh_test_check(test, lh_null_eq(lh_memory_std_rfind(lh_null, 0, needle, 0)));
}

// Every size 0..200 (the small-path edges 15/16, 32/33, 64/65, 128/129 and the
// large paths) at every shift -40..40 inside one buffer: overlap both ways and
// disjoint ranges, against memmove on an identical copy.
lh_void
memory_std_move_matches_memmove_for_every_size_and_shift(lh_test_t *test)
{
    const size_t pad = 48;
    for (size_t n = 0; n <= 200; ++n)
    {
        for (int shift = -40; shift <= 40; ++shift)
        {
            lh_test_buffer_t got;

            lh_test_buffer_init(&got, n + 2 * pad, 0u);
            for (size_t i = 0; i < got.size; ++i)
            {
                got.data[i] = (lh_byte_t)(i * 7 + 3);
            }
            lh_test_buffer_t want;

            lh_test_buffer_init_from(&want, got.data, got.size);

            lh_byte_t *src = got.data + pad;
            lh_byte_t *dst = src + shift;
            const lh_ptr end = lh_memory_std_move(dst, src, n);
            memmove(want.data + pad + shift, want.data + pad, n);

            lh_test_at(test, n);
            lh_test_at(test, shift);
            lh_test_require_eq(test, end, (lh_ptr)(dst + n));
            lh_test_require(test, lh_test_buffer_is_equal(&got, &want));
            lh_test_buffer_deinit(&got);
            lh_test_buffer_deinit(&want);
        }
    }
}

// Larger sizes through every copy/rcopy tier (SIMD, aligned paths, prefetch),
// at shifts that overlap by almost all of the range, part of it, and not at all.
lh_void
memory_std_move_matches_memmove_for_large_sizes(lh_test_t *test)
{
    const size_t pad = 256;
    const size_t sizes[] = {129, 255, 256, 257, 511, 512, 513, 1000, 4096, 5000};
    const int shifts[] = {-200, -100, -40, -17, -16, -7, -1, 1, 7, 16, 17, 40, 100, 200};
    for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
    {
        const size_t n = sizes[i_n];

        for (lh_usize_t i_shift = 0; i_shift < sizeof(shifts) / sizeof(shifts[0]); ++i_shift)
        {
            const int shift = shifts[i_shift];

            lh_test_buffer_t got;

            lh_test_buffer_init(&got, n + 2 * pad, 0u);
            for (size_t i = 0; i < got.size; ++i)
            {
                got.data[i] = (lh_byte_t)(i * 13 + 5);
            }
            lh_test_buffer_t want;

            lh_test_buffer_init_from(&want, got.data, got.size);

            lh_byte_t *src = got.data + pad;
            lh_byte_t *dst = src + shift;
            const lh_ptr end = lh_memory_std_move(dst, src, n);
            memmove(want.data + pad + shift, want.data + pad, n);

            lh_test_at(test, n);
            lh_test_at(test, shift);
            lh_test_require_eq(test, end, (lh_ptr)(dst + n));
            lh_test_require(test, lh_test_buffer_is_equal(&got, &want));
            lh_test_buffer_deinit(&got);
            lh_test_buffer_deinit(&want);
        }
    }
}

/* -- the portable word kernel ----------------------------------------------
 *
 * lh_memory_std_copy_words is what runs when no vector unit was compiled in: on
 * ARM, RISC-V, anything but x86 it IS the copy. It is compiled and tested here on
 * x86 too, so the path a non-x86 target takes is verified on every machine
 * instead of only on the ones that have it.
 */

lh_void
memory_std_copy_words_matches_a_plain_copy_at_every_size(lh_test_t *test)
{
    const size_t sizes[] = {0, 1, 2, 7, 8, 9, 15, 16, 17, 63, 64, 65, 1000, 4097};
    for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
    {
        const size_t n = sizes[i_n];

        lh_test_buffer_t want;

        lh_test_buffer_init(&want, n + 64, 0u);
        for (size_t i = 0; i < want.size; ++i)
        {
            want.data[i] = (lh_byte_t)(i * 31 + 7);
        }
        lh_test_buffer_t got;

        lh_test_buffer_init_from(&got, want.data, want.size);

        lh_byte_t *src = want.data + 8;
        lh_byte_t *dst = got.data + 8;
        const lh_ptr end = lh_memory_std_copy_words(dst, src, n);

        lh_test_at(test, n);
        lh_test_require_eq(test, end, (lh_ptr)(dst + n));
        lh_test_check(test, lh_test_buffer_is_equal(&got, &want));
        lh_test_buffer_deinit(&want);
        lh_test_buffer_deinit(&got);
    }
}

/* The whole reason the kernel steps a byte at a time before going word-wise: a
   target that faults on a misaligned word access. Every combination of source
   and destination offset relative to the machine word has to come out identical,
   because which combination a caller lands on is not theirs to choose. */
lh_void
memory_std_copy_words_survives_every_pair_of_misalignments(lh_test_t *test)
{
    const size_t n = 37;
    for (int src_off = 0; src_off < 16; ++src_off)
    {
        for (int dst_off = 0; dst_off < 16; ++dst_off)
        {
            lh_test_buffer_t source;

            lh_test_buffer_init(&source, 128, 0u);
            for (size_t i = 0; i < source.size; ++i)
            {
                source.data[i] = (lh_byte_t)(i * 17 + 3);
            }

            /* Three buffers, not two: the source pattern cannot double as the
               expected result, or the comparison is guaranteed to fail on the
               very range the copy was asked to write. */
            lh_test_buffer_t got;

            lh_test_buffer_init_from(&got, source.data, source.size);
            lh_test_buffer_t expect;

            lh_test_buffer_init_from(&expect, source.data, source.size);

            lh_byte_t *src = source.data + src_off;
            lh_byte_t *dst = got.data + 16 + dst_off;
            lh_memory_std_copy_words(dst, src, n);
            memcpy(expect.data + 16 + dst_off, source.data + src_off, n);

            lh_test_at(test, src_off);
            lh_test_at(test, dst_off);
            lh_test_require(test, lh_test_buffer_is_equal(&got, &expect));
            lh_test_buffer_deinit(&source);
            lh_test_buffer_deinit(&got);
            lh_test_buffer_deinit(&expect);
        }
    }
}

/* The pair ::lh_memory_std_copy_words hands over: source and destination whose
   alignments relative to the machine word differ, which no lockstep stepping can
   bring together. It copies two bytes at a time while both sides share a parity
   and one byte at a time when they do not, so every pair of offsets and every
   size has to come out identical to a plain copy. */
lh_void
memory_std_copy_mismatched_matches_a_plain_copy_at_every_size_and_offset(lh_test_t *test)
{
    const size_t sizes[] = {0, 1, 2, 3, 4, 5, 7, 8, 9, 15, 16, 17, 20, 63, 64, 65, 1000};
    for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
    {
        const size_t n = sizes[i_n];

        for (int src_off = 0; src_off < 4; ++src_off)
        {
            for (int dst_off = 0; dst_off < 4; ++dst_off)
            {
                if (src_off == dst_off)
                {
                    continue; /* not a mismatched pair: that is copy_words' own */
                }

                lh_test_buffer_t source;

                lh_test_buffer_init(&source, n + 32, 0u);
                for (size_t i = 0; i < source.size; ++i)
                {
                    source.data[i] = (lh_byte_t)(i * 13 + 5);
                }
                lh_test_buffer_t got;

                lh_test_buffer_init_from(&got, source.data, source.size);
                lh_test_buffer_t expect;

                lh_test_buffer_init_from(&expect, source.data, source.size);

                lh_byte_t *src = source.data + src_off;
                lh_byte_t *dst = got.data + 16 + dst_off;
                const lh_ptr end = lh_memory_std_copy_mismatched(dst, src, n);
                memcpy(expect.data + 16 + dst_off, source.data + src_off, n);

                lh_test_at(test, n);
                lh_test_at(test, src_off);
                lh_test_at(test, dst_off);
                lh_test_require_eq(test, end, (lh_ptr)(dst + n));
                lh_test_require(test, lh_test_buffer_is_equal(&got, &expect));
                lh_test_buffer_deinit(&source);
                lh_test_buffer_deinit(&got);
                lh_test_buffer_deinit(&expect);
            }
        }
    }
}

/* The pairs copy_words sends here are exactly the ones whose alignments differ;
   every other pair it copies itself, word by word. */
lh_void
memory_std_copy_words_hands_over_only_mismatched_pairs(lh_test_t *test)
{
    const size_t n = 20;
    for (int src_off = 0; src_off < 4; ++src_off)
    {
        for (int dst_off = 0; dst_off < 4; ++dst_off)
        {
            lh_test_buffer_t source;

            lh_test_buffer_init(&source, n + 32, 0u);
            for (size_t i = 0; i < source.size; ++i)
            {
                source.data[i] = (lh_byte_t)(i * 7 + 1);
            }
            lh_test_buffer_t got;

            lh_test_buffer_init_from(&got, source.data, source.size);
            lh_test_buffer_t expect;

            lh_test_buffer_init_from(&expect, source.data, source.size);

            lh_byte_t *src = source.data + src_off;
            lh_byte_t *dst = got.data + 16 + dst_off;
            lh_memory_std_copy_words(dst, src, n);
            memcpy(expect.data + 16 + dst_off, source.data + src_off, n);

            lh_test_at(test, src_off);
            lh_test_at(test, dst_off);
            lh_test_require(test, lh_test_buffer_is_equal(&got, &expect));
            lh_test_buffer_deinit(&source);
            lh_test_buffer_deinit(&got);
            lh_test_buffer_deinit(&expect);
        }
    }
}

/* ::lh_memory_std_rcopy_words is the same kernel walked from the high end down.
   It is what a non-x86 target's ::lh_memory_std_rcopy runs, and it is compiled
   and tested here on x86 for the same reason ::lh_memory_std_copy_words is: the
   path a non-x86 target takes is verified on every machine. Its contract is the
   backward half of memmove — dst above an overlapping src — so every case below
   is compared with memmove over the same two buffers. */

/* The shape the kernel exists for: dst above src, the ranges overlapping, both
   sides on a word boundary so the word body runs. */
lh_void
memory_std_rcopy_words_matches_memmove_for_a_word_aligned_backward_overlap(lh_test_t *test)
{
    const size_t pad = 128;
    const size_t sizes[] = {0, 1, 2, 7, 8, 9, 15, 16, 17, 63, 64, 65, 129, 1000, 4097};
    const size_t shifts[] = {1, 2, 3, 7, 8, 9, 16, 17, 40, 64, 100};
    for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
    {
        const size_t n = sizes[i_n];

        for (lh_usize_t i_shift = 0; i_shift < sizeof(shifts) / sizeof(shifts[0]); ++i_shift)
        {
            const size_t shift = shifts[i_shift];

            lh_test_buffer_t got;

            lh_test_buffer_init(&got, n + 2 * pad, 0u);
            for (size_t i = 0; i < got.size; ++i)
            {
                got.data[i] = (lh_byte_t)(i * 31 + 7);
            }
            lh_test_buffer_t want;

            lh_test_buffer_init_from(&want, got.data, got.size);

            lh_byte_t *src = got.data + pad;
            lh_byte_t *dst = src + shift;
            const lh_ptr end = lh_memory_std_rcopy_words(dst, src, n);
            memmove(want.data + pad + shift, want.data + pad, n);

            lh_test_at(test, n);
            lh_test_at(test, shift);
            lh_test_require_eq(test, end, (lh_ptr)(dst + n));
            lh_test_require(test, lh_test_buffer_is_equal(&got, &want));
            lh_test_buffer_deinit(&got);
            lh_test_buffer_deinit(&want);
        }
    }
}

/* Which pair of alignments a caller lands on is not theirs to choose, and the
   kernel's three tiers are chosen by it: the word body when both sides share an
   alignment, two bytes a step while they share a parity, one byte otherwise. */
lh_void
memory_std_rcopy_words_survives_every_pair_of_misalignments(lh_test_t *test)
{
    const size_t sizes[] = {0, 1, 2, 3, 4, 7, 8, 9, 15, 16, 17, 20, 37, 64, 65, 1000};
    for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
    {
        const size_t n = sizes[i_n];

        for (int src_off = 0; src_off < 16; ++src_off)
        {
            for (int dst_off = 0; dst_off < 16; ++dst_off)
            {
                lh_test_buffer_t source;

                lh_test_buffer_init(&source, n + 64, 0u);
                for (size_t i = 0; i < source.size; ++i)
                {
                    source.data[i] = (lh_byte_t)(i * 17 + 3);
                }

                /* Three buffers, not two: the source pattern cannot double as the
                   expected result, or the comparison is guaranteed to fail on the
                   very range the copy was asked to write. dst sits at +16 or more,
                   so it is always above src — the direction this kernel is for. */
                lh_test_buffer_t got;

                lh_test_buffer_init_from(&got, source.data, source.size);
                lh_test_buffer_t expect;

                lh_test_buffer_init_from(&expect, source.data, source.size);

                lh_byte_t *src = source.data + src_off;
                lh_byte_t *dst = got.data + 16 + dst_off;
                const lh_ptr end = lh_memory_std_rcopy_words(dst, src, n);
                memmove(expect.data + 16 + dst_off, source.data + src_off, n);

                lh_test_at(test, n);
                lh_test_at(test, src_off);
                lh_test_at(test, dst_off);
                lh_test_require_eq(test, end, (lh_ptr)(dst + n));
                lh_test_require(test, lh_test_buffer_is_equal(&got, &expect));
                lh_test_buffer_deinit(&source);
                lh_test_buffer_deinit(&got);
                lh_test_buffer_deinit(&expect);
            }
        }
    }
}

/* Nothing forces the ranges to overlap: a backward copy of two disjoint buffers
   is the same answer, and the kernel must not read or write outside either. */
lh_void
memory_std_rcopy_words_matches_memmove_for_ranges_that_do_not_overlap(lh_test_t *test)
{
    const size_t sizes[] = {0, 1, 8, 33, 64, 1000};
    for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
    {
        const size_t n = sizes[i_n];

        for (int src_off = 0; src_off < 4; ++src_off)
        {
            for (int dst_off = 0; dst_off < 4; ++dst_off)
            {
                lh_test_buffer_t source;

                lh_test_buffer_init(&source, 2 * n + 64, 0u);
                for (size_t i = 0; i < source.size; ++i)
                {
                    source.data[i] = (lh_byte_t)(i * 13 + 5);
                }
                lh_test_buffer_t got;

                lh_test_buffer_init_from(&got, source.data, source.size);
                lh_test_buffer_t expect;

                lh_test_buffer_init_from(&expect, source.data, source.size);

                lh_byte_t *src = source.data + src_off;
                lh_byte_t *dst = got.data + 32 + n + dst_off;
                const lh_ptr end = lh_memory_std_rcopy_words(dst, src, n);
                memmove(expect.data + 32 + n + dst_off, source.data + src_off, n);

                lh_test_at(test, n);
                lh_test_at(test, src_off);
                lh_test_at(test, dst_off);
                lh_test_require_eq(test, end, (lh_ptr)(dst + n));
                lh_test_require(test, lh_test_buffer_is_equal(&got, &expect));
                lh_test_buffer_deinit(&source);
                lh_test_buffer_deinit(&got);
                lh_test_buffer_deinit(&expect);
            }
        }
    }
}

lh_void
memory_std_fill_words_zero_word_zeroes_the_range(lh_test_t *test)
{
    const size_t sizes[] = {0, 1, 7, 8, 9, 33, 64, 65, 1000};
    for (lh_usize_t i_n = 0; i_n < sizeof(sizes) / sizeof(sizes[0]); ++i_n)
    {
        const size_t n = sizes[i_n];

        lh_test_buffer_t got;

        lh_test_buffer_init(&got, n + 8, 0xAB);
        lh_test_buffer_t want;

        lh_test_buffer_init_from(&want, got.data, got.size);

        lh_byte_t *dst = got.data + 3;
        const lh_ptr end = lh_memory_std_fill_words(dst, 0, n);
        memset(want.data + 3, 0, n);

        lh_test_at(test, n);
        lh_test_require_eq(test, end, (lh_ptr)(dst + n));
        lh_test_check(test, lh_test_buffer_is_equal(&got, &want));
        lh_test_buffer_deinit(&got);
        lh_test_buffer_deinit(&want);
    }
}

lh_void
memory_std_fill_words_a_word_fills_with_its_own_bytes(lh_test_t *test)
{
    lh_byte_t buf[16];
    for (size_t i = 0; i < sizeof(buf); ++i)
    {
        buf[i] = 0;
    }
    lh_memory_std_fill_words(buf, (lh_usize_t)0x0101010101010101ULL, sizeof(buf));
    for (lh_usize_t i_b = 0; i_b < sizeof(buf) / sizeof(buf[0]); ++i_b)
    {
        const lh_byte_t b = buf[i_b];

        lh_test_check_eq(test, b, 1);
    }
}

/**
 * @brief Check short-copy boundaries, valid forward overlap and the end pointer.
 */
lh_void
memory_std_copy_short_forward_overlap(lh_test_t *test)
{
    if (LH_LIBRARY_OPTION_MEMORY_STD_BACKEND_LIBC)
    {
        return;
    }
    lh_byte_t buffer[288];
    for (lh_usize_t n = 0; n <= 256; ++n)
    {
        for (lh_usize_t shift = 0; shift <= 15; ++shift)
        {
            for (lh_usize_t i = 0; i < sizeof(buffer); ++i)
            {
                buffer[i] = (lh_byte_t)(i * 37u + 13u);
            }
            lh_test_at(test, n);
            lh_test_at(test, shift);
            lh_test_require_eq(test, lh_memory_std_copy(buffer, buffer + shift, n),
                               (lh_ptr)(buffer + n));
            for (lh_usize_t i = 0; i < sizeof(buffer); ++i)
            {
                lh_usize_t original = i < n ? i + shift : i;
                lh_test_require_eq(test, buffer[i], (lh_byte_t)(original * 37u + 13u));
            }
        }
    }
}

lh_void
memory_std_compare_large_exact_mismatch(lh_test_t *test)
{
    lh_byte_t lhs[513];
    lh_byte_t rhs[513];
    for (lh_usize_t i = 0; i < sizeof(lhs); ++i)
    {
        lhs[i] = rhs[i] = (lh_byte_t)(i * 13u + 7u);
    }
    lh_test_require_eq(test, lh_memory_std_compare(lhs, rhs, sizeof(lhs)), lh_null);
    lh_test_require_eq(test, lh_memory_std_rcompare(lhs, rhs, sizeof(lhs)), lh_null);
    for (lh_usize_t i = 0; i < sizeof(lhs); ++i)
    {
        rhs[i] ^= 0x80u;
        lh_test_at(test, i);
        lh_test_require_eq(test, lh_memory_std_compare(lhs, rhs, sizeof(lhs)), (lh_ptr)(lhs + i));
        lh_test_require_eq(test, lh_memory_std_rcompare(lhs, rhs, sizeof(lhs)), (lh_ptr)(lhs + i));
        rhs[i] ^= 0x80u;
    }
}

/**
 * @brief Check every alignment of the medium and large forward-overlap prefix.
 */
lh_void
memory_std_copy_aligned_prefix_overlap(lh_test_t *test)
{
    if (LH_LIBRARY_OPTION_MEMORY_STD_BACKEND_LIBC)
    {
        return;
    }
    lh_byte_t buffer[1120];
    const lh_usize_t n = 1025;
    for (lh_usize_t offset = 0; offset < 32; ++offset)
    {
        for (lh_usize_t shift = 1; shift <= 32; ++shift)
        {
            for (lh_usize_t i = 0; i < sizeof(buffer); ++i)
            {
                buffer[i] = (lh_byte_t)(i * 37u + 13u);
            }
            lh_test_at(test, offset);
            lh_test_at(test, shift);
            lh_test_require_eq(test,
                               lh_memory_std_copy(buffer + offset, buffer + offset + shift, n),
                               (lh_ptr)(buffer + offset + n));
            for (lh_usize_t i = 0; i < sizeof(buffer); ++i)
            {
                lh_usize_t original = i >= offset && i < offset + n ? i + shift : i;
                lh_test_require_eq(test, buffer[i], (lh_byte_t)(original * 37u + 13u));
            }
        }
    }
}

/**
 * @brief Check the first differing byte at vector boundaries and overlapping tails.
 */
lh_void
memory_std_compare_medium_exact_mismatch(lh_test_t *test)
{
    const lh_usize_t sizes[] = {32, 33, 63, 64, 65, 95, 96, 97, 127, 128, 129, 159, 191, 255};
    lh_byte_t lhs[256];
    lh_byte_t rhs[256];
    for (lh_usize_t i = 0; i < sizeof(lhs); ++i)
    {
        lhs[i] = rhs[i] = (lh_byte_t)(i * 13u + 7u);
    }
    for (lh_usize_t index = 0; index < sizeof(sizes) / sizeof(sizes[0]); ++index)
    {
        const lh_usize_t n = sizes[index];
        lh_test_at(test, n);
        for (lh_usize_t offset = 0; offset <= 1; ++offset)
        {
            lh_test_require_eq(test, lh_memory_std_compare(lhs + offset, rhs + offset, n), lh_null);
            for (lh_usize_t i = 0; i < n; ++i)
            {
                rhs[offset + i] ^= 0x80u;
                lh_test_at(test, i);
                lh_test_require_eq(test, lh_memory_std_compare(lhs + offset, rhs + offset, n),
                                   (lh_ptr)(lhs + offset + i));
                rhs[offset + i] ^= 0x80u;
            }
        }
    }
}

/**
 * @brief Verify all four-byte match positions, misses and the first/last order.
 */
lh_void
memory_std_find_four_byte_positions(lh_test_t *test)
{
    const lh_byte_t needle[] = {0xA1, 0xB2, 0xC3, 0xD4};
    lh_byte_t hay[132];
    for (lh_usize_t n = 0; n <= 128; ++n)
    {
        lh_test_at(test, n);
        for (lh_usize_t i = 0; i < sizeof(hay); ++i)
        {
            hay[i] = needle[0];
        }
        lh_test_require_eq(test, lh_memory_std_find(hay, n, needle, sizeof(needle)), lh_null);
        lh_test_require_eq(test, lh_memory_std_rfind(hay, n, needle, sizeof(needle)), lh_null);
        if (n < sizeof(needle))
        {
            continue;
        }
        for (lh_usize_t pos = 0; pos <= n - sizeof(needle); ++pos)
        {
            lh_test_at(test, pos);
            for (lh_usize_t j = 0; j < sizeof(needle); ++j)
            {
                hay[pos + j] = needle[j];
            }
            lh_test_require_eq(test, lh_memory_std_find(hay, n, needle, sizeof(needle)),
                               (const lh_ptr)(hay + pos));
            lh_test_require_eq(test, lh_memory_std_rfind(hay, n, needle, sizeof(needle)),
                               (const lh_ptr)(hay + pos));
            for (lh_usize_t j = 0; j < sizeof(needle); ++j)
            {
                hay[pos + j] = needle[0];
            }
        }
        if (n >= 2 * sizeof(needle))
        {
            for (lh_usize_t j = 0; j < sizeof(needle); ++j)
            {
                hay[j] = hay[n - sizeof(needle) + j] = needle[j];
            }
            lh_test_require_eq(test, lh_memory_std_find(hay, n, needle, sizeof(needle)),
                               (const lh_ptr)hay);
            lh_test_require_eq(test, lh_memory_std_rfind(hay, n, needle, sizeof(needle)),
                               (const lh_ptr)(hay + n - sizeof(needle)));
        }
    }
}

/**
 * @brief Verify comparisons around large-span vector and dispatch boundaries.
 */
lh_void
memory_std_compare_large_boundaries(lh_test_t *test)
{
    const lh_usize_t sizes[] = {4095, 4096, 4097, 16384};
    const lh_usize_t positions[] = {0, 31, 32, 63, 64, 127, 128, 383, 384, 511, 512, 2047, 2048};
    lh_test_buffer_t lhs;
    lh_test_buffer_t rhs;
    lh_test_buffer_init(&lhs, 16385, 0u);
    lh_test_buffer_init(&rhs, 16385, 0u);
    for (lh_usize_t i = 0; i < lhs.size; ++i)
    {
        lhs.data[i] = rhs.data[i] = (lh_byte_t)(i * 13u + 7u);
    }
    for (lh_usize_t index = 0; index < sizeof(sizes) / sizeof(sizes[0]); ++index)
    {
        const lh_usize_t n = sizes[index];
        lh_test_at(test, n);
        for (lh_usize_t offset = 0; offset <= 1; ++offset)
        {
            lh_byte_t *l = lhs.data + offset;
            lh_byte_t *r = rhs.data + offset;
            lh_test_require_eq(test, lh_memory_std_compare(l, r, n), lh_null);
            r[n - 1] ^= 0x80u;
            lh_test_require_eq(test, lh_memory_std_compare(l, r, n), (lh_ptr)(l + n - 1));
            for (lh_usize_t j = 0; j < sizeof(positions) / sizeof(positions[0]); ++j)
            {
                const lh_usize_t pos = positions[j];
                lh_test_at(test, pos);
                r[pos] ^= 0x80u;
                lh_test_require_eq(test, lh_memory_std_compare(l, r, n), (lh_ptr)(l + pos));
                r[pos] ^= 0x80u;
            }
            r[n - 1] ^= 0x80u;
        }
    }
    lh_test_buffer_deinit(&lhs);
    lh_test_buffer_deinit(&rhs);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_std_copy, copies_bytes_and_returns_end),
    lh_test_entry_of(memory_std_copy, short_forward_overlap),
    lh_test_entry_of(memory_std_copy, aligned_prefix_overlap),
    lh_test_entry_of(memory_std_compare, medium_exact_mismatch),
    lh_test_entry_of(memory_std_compare, large_boundaries),
    lh_test_entry_of(memory_std_find, four_byte_positions),
    lh_test_entry_of(memory_std_copy, zero_bytes),
    lh_test_entry_of(memory_std_copy, copies_bytes_above_rep_movsb_threshold),
    lh_test_entry_of(memory_std_copy, exact_bytes_across_every_tail_remainder),
    lh_test_entry_of(memory_std_copy, exact_bytes_with_misaligned_src_and_dst),
    lh_test_entry_of(memory_std_copy, streaming_tier_bytes_and_alignment_head),
    lh_test_entry_of(memory_std_copy_rev, reverses_order_in_destination),
    lh_test_entry_of(memory_std_copy_rev, exact_bytes_across_every_tail_remainder),
    lh_test_entry_of(memory_std_copy_rev, exact_bytes_with_misaligned_src_and_dst),
    lh_test_entry_of(memory_std_rcopy, overlapping_backward_copy),
    lh_test_entry_of(memory_std_rcopy, exact_bytes_across_every_tail_remainder),
    lh_test_entry_of(memory_std_move, forward_overlap_matches_memmove_example),
    lh_test_entry_of(memory_std_move, non_overlapping_acts_like_copy),
    lh_test_entry_of(memory_std_move, backward_overlap_uses_reverse_path),
    lh_test_entry_of(memory_std_set, fills_range),
    lh_test_entry_of(memory_std_set, fills_every_byte_across_every_tail_remainder),
    lh_test_entry_of(memory_std_compare, equal_returns_null),
    lh_test_entry_of(memory_std_compare, large_exact_mismatch),
    lh_test_entry_of(memory_std_compare, returns_first_mismatch_in_lhs),
    lh_test_entry_of(memory_std_compare, equal_across_multiple_blocks),
    lh_test_entry_of(memory_std_compare, equal_at_exact_block_boundary),
    lh_test_entry_of(memory_std_compare, mismatch_at_first_byte_of_first_block),
    lh_test_entry_of(memory_std_compare, mismatch_at_last_byte_of_first_block),
    lh_test_entry_of(memory_std_compare, mismatch_at_first_byte_of_second_block),
    lh_test_entry_of(memory_std_compare, mismatch_in_tail_after_full_blocks),
    lh_test_entry_of(memory_std_compare, equal_across_multiple_avx2_chunks),
    lh_test_entry_of(memory_std_compare, mismatch_at_first_lane_of_first_avx2_chunk),
    lh_test_entry_of(memory_std_compare, mismatch_at_last_lane_of_first_avx2_chunk),
    lh_test_entry_of(memory_std_compare, mismatch_in_middle_avx2_chunk),
    lh_test_entry_of(memory_std_compare, mismatch_in_scalar_tail_after_avx2_chunks),
    lh_test_entry_of(memory_std_rcompare, equal_returns_null),
    lh_test_entry_of(memory_std_rcompare, returns_tail_mismatch_first),
    lh_test_entry_of(memory_std_rcompare, equal_across_multiple_blocks),
    lh_test_entry_of(memory_std_rcompare, equal_at_exact_block_boundary),
    lh_test_entry_of(memory_std_rcompare, mismatch_at_last_byte_of_block),
    lh_test_entry_of(memory_std_rcompare, mismatch_at_first_byte_of_block),
    lh_test_entry_of(memory_std_rcompare, mismatch_in_second_scanned_block),
    lh_test_entry_of(memory_std_rcompare, mismatch_in_scalar_tail_after_full_blocks),
    lh_test_entry_of(memory_std_rcompare, equal_across_multiple_avx2_chunks),
    lh_test_entry_of(memory_std_rcompare, mismatch_at_last_lane_of_first_scanned_chunk),
    lh_test_entry_of(memory_std_rcompare, mismatch_at_first_lane_of_first_scanned_chunk),
    lh_test_entry_of(memory_std_rcompare, mismatch_in_middle_avx2_chunk),
    lh_test_entry_of(memory_std_rcompare, mismatch_in_scalar_tail_after_avx2_chunks),
    lh_test_entry_of(memory_std_copy_death, null_dst),
    lh_test_entry_of(memory_std_copy_death, null_src),
    lh_test_entry_of(memory_std_copy_death, both_null),
    lh_test_entry_of(memory_std_copy_death, null_dst_zero_bytes),
    lh_test_entry_of(memory_std_copy_death, null_src_zero_bytes),
    lh_test_entry_of(memory_std_copy_death, both_null_zero_bytes),
    lh_test_entry_of(memory_std_copy_rev_death, null_dst),
    lh_test_entry_of(memory_std_copy_rev_death, null_src),
    lh_test_entry_of(memory_std_copy_rev_death, both_null),
    lh_test_entry_of(memory_std_copy_rev_death, null_dst_zero_bytes),
    lh_test_entry_of(memory_std_copy_rev_death, null_src_zero_bytes),
    lh_test_entry_of(memory_std_copy_rev_death, both_null_zero_bytes),
    lh_test_entry_of(memory_std_rcopy_death, null_dst),
    lh_test_entry_of(memory_std_rcopy_death, null_src),
    lh_test_entry_of(memory_std_rcopy_death, both_null),
    lh_test_entry_of(memory_std_rcopy_death, null_dst_zero_bytes),
    lh_test_entry_of(memory_std_rcopy_death, null_src_zero_bytes),
    lh_test_entry_of(memory_std_rcopy_death, both_null_zero_bytes),
    lh_test_entry_of(memory_std_move_death, null_dst),
    lh_test_entry_of(memory_std_move_death, null_src),
    lh_test_entry_of(memory_std_move_death, both_null),
    lh_test_entry_of(memory_std_move_death, null_dst_zero_bytes),
    lh_test_entry_of(memory_std_move_death, null_src_zero_bytes),
    lh_test_entry_of(memory_std_move_death, both_null_zero_bytes),
    lh_test_entry_of(memory_std_set_death, null_dst),
    lh_test_entry_of(memory_std_set_death, null_dst_zero_bytes),
    lh_test_entry_of(memory_std_compare_death, null_lhs),
    lh_test_entry_of(memory_std_compare_death, null_rhs),
    lh_test_entry_of(memory_std_compare_death, both_null),
    lh_test_entry_of(memory_std_rcompare_death, null_lhs),
    lh_test_entry_of(memory_std_rcompare_death, null_rhs),
    lh_test_entry_of(memory_std_rcompare_death, both_null),
    lh_test_entry_of(memory_std_find_death, null_haystack_with_bytes),
    lh_test_entry_of(memory_std_find_death, null_needle_with_bytes),
    lh_test_entry_of(memory_std_rfind_death, null_haystack_with_bytes),
    lh_test_entry_of(memory_std_rfind_death, null_needle_with_bytes),
    lh_test_entry_of(memory_std_compare, zero_bytes_is_equal_whatever_the_pointers),
    lh_test_entry_of(memory_std_rcompare, zero_bytes_is_equal_whatever_the_pointers),
    lh_test_entry_of(memory_std_xor, combines_into_third_buffer_and_returns_end),
    lh_test_entry_of(memory_std_xor, in_place_twice_restores),
    lh_test_entry_of(memory_std_xor, zero_bytes_writes_nothing),
    lh_test_entry_of(memory_std_xor_death, null_operand),
    lh_test_entry_of(memory_std_xor, exact_bytes_across_simd_sizes_and_misalignment),
    lh_test_entry_of(memory_std_find, matches_reference_everywhere),
    lh_test_entry_of(memory_std_find, first_and_last_match_but_middle_differs),
    lh_test_entry_of(memory_std_find, oversized_needle_is_null_and_empty_needle_matches_at_zero),
    lh_test_entry_of(memory_std_find, empty_haystack_answers_instead_of_dying),
    lh_test_entry_of(memory_std_rfind, oversized_needle_is_null_and_empty_needle_matches_at_zero),
    lh_test_entry_of(memory_std_rfind, empty_haystack_answers_instead_of_dying),
    lh_test_entry_of(memory_std_move, matches_memmove_for_every_size_and_shift),
    lh_test_entry_of(memory_std_move, matches_memmove_for_large_sizes),
    lh_test_entry_of(memory_std_copy_words, matches_a_plain_copy_at_every_size),
    lh_test_entry_of(memory_std_copy_words, survives_every_pair_of_misalignments),
    lh_test_entry_of(memory_std_copy_mismatched, matches_a_plain_copy_at_every_size_and_offset),
    lh_test_entry_of(memory_std_copy_words, hands_over_only_mismatched_pairs),
    lh_test_entry_of(memory_std_rcopy_words, matches_memmove_for_a_word_aligned_backward_overlap),
    lh_test_entry_of(memory_std_rcopy_words, survives_every_pair_of_misalignments),
    lh_test_entry_of(memory_std_rcopy_words, matches_memmove_for_ranges_that_do_not_overlap),
    lh_test_entry_of(memory_std_fill_words, zero_word_zeroes_the_range),
    lh_test_entry_of(memory_std_fill_words, a_word_fills_with_its_own_bytes),
};

const lh_test_list_t lh_core_memory_std_tests = lh_test_list_initializer(entries);
