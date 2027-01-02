/**
 * @file kernel.c
 * @brief Independent byte-level conformance checks for every raw memory operation.
 *
 * The oracle reads and writes individual bytes. It never uses the memory kernel
 * being checked, and none of these checks depend on benchmark timings.
 */

#include <lh/core/memory/std.h>
#include <lh/core/null.h>
#include <lh/core/numeric/fixed/types.h>
#include <lh/core/util/ptr.h>
#include <lh/test/buffer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/pages.h>

enum
{
    MEMORY_STD_KERNEL_PAD = 64,
    MEMORY_STD_KERNEL_MAX = 65537,
    MEMORY_STD_KERNEL_CAPACITY = MEMORY_STD_KERNEL_MAX + 2 * MEMORY_STD_KERNEL_PAD
};

/**
 * @brief Fixed edge sizes crossing every small, vector, page and loop threshold.
 */
static const lh_usize_t memory_std_kernel_edges[] = {
    0,    1,    2,    3,    4,     7,     8,     9,     15,    16,   17,  31,   32,
    33,   63,   64,   65,   95,    96,    97,    127,   128,   129,  159, 160,  191,
    192,  193,  223,  224,  225,   255,   256,   257,   511,   512,  513, 1023, 1024,
    1025, 4095, 4096, 4097, 16383, 16384, 16385, 65535, 65536, 65537};

/** @brief Small deterministic pseudo-random byte source, independent of LH memory. */
static lh_byte_t
memory_std_kernel_byte(lh_u32_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return (lh_byte_t)(*state >> 8);
}

/** @brief Write independent deterministic byte data into a buffer. */
static lh_void
memory_std_kernel_pattern(lh_byte_t *bytes, lh_usize_t size, lh_u32_t seed)
{
    for (lh_usize_t i = 0; i < size; ++i)
    {
        bytes[i] = memory_std_kernel_byte(&seed);
    }
}

/** @brief Check every byte, reporting the exact first incorrect offset. */
static lh_void
memory_std_kernel_expect(lh_test_t *test, const lh_byte_t *got, const lh_byte_t *want,
                         lh_usize_t size)
{
    lh_usize_t i = 0;
    while (i < size && got[i] == want[i])
    {
        ++i;
    }
    lh_test_at(test, i);
    lh_test_require_eq(test, i, size);
}

/** @brief Check that a read-only operand still matches the independent stream. */
static lh_void
memory_std_kernel_expect_pattern(lh_test_t *test, const lh_byte_t *got, lh_usize_t size,
                                 lh_u32_t seed)
{
    lh_usize_t i = 0;
    while (i < size && got[i] == memory_std_kernel_byte(&seed))
    {
        ++i;
    }
    lh_test_at(test, i);
    lh_test_require_eq(test, i, size);
}

/** @brief Check a complete filled buffer against a byte-by-byte expected value. */
static lh_void
memory_std_kernel_expect_value(lh_test_t *test, const lh_byte_t *got, lh_usize_t size,
                               lh_byte_t value)
{
    lh_usize_t i = 0;
    while (i < size && got[i] == value)
    {
        ++i;
    }
    lh_test_at(test, i);
    lh_test_require_eq(test, i, size);
}

/**
 * @brief Copy, reverse-copy, move and XOR compared to an independent scalar oracle.
 *
 * Every size is run at several different source and destination alignments.
 * The entire destination including both canary regions is checked, and sources
 * are checked against their original pseudo-random stream after the operation.
 */
lh_void
memory_std_kernel_disjoint_writes(lh_test_t *test)
{
    lh_test_buffer_t source;
    lh_test_buffer_t other;
    lh_test_buffer_t output;
    lh_test_buffer_t expected;
    lh_test_buffer_t snapshot;
    lh_test_buffer_init(&source, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&other, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&output, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&expected, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&snapshot, MEMORY_STD_KERNEL_CAPACITY, 0);

    const lh_usize_t offsets[] = {0, 1, 3, 7, 15, 16, 31};
    for (lh_usize_t k = 0; k < sizeof(memory_std_kernel_edges) / sizeof(memory_std_kernel_edges[0]);
         ++k)
    {
        const lh_usize_t n = memory_std_kernel_edges[k];
        const lh_usize_t extent = n + 2 * MEMORY_STD_KERNEL_PAD;
        for (lh_usize_t a = 0; a < sizeof(offsets) / sizeof(offsets[0]); ++a)
        {
            const lh_usize_t d = MEMORY_STD_KERNEL_PAD / 2 + offsets[a];
            const lh_usize_t s = MEMORY_STD_KERNEL_PAD / 2 + offsets[(a + 3) % 7];
            const lh_usize_t r = MEMORY_STD_KERNEL_PAD / 2 + offsets[(a + 5) % 7];
            memory_std_kernel_pattern(source.data, extent, 0x13579BDFu);
            memory_std_kernel_pattern(other.data, extent, 0x2468ACE1u);
            lh_test_at(test, n);
            lh_test_at(test, d);
            lh_test_at(test, s);
            for (lh_usize_t op = 0; op < 8; ++op)
            {
                lh_test_at(test, op);
                memory_std_kernel_pattern(output.data, extent, 0xC001D00Du);
                memory_std_kernel_pattern(expected.data, extent, 0xC001D00Du);
                for (lh_usize_t i = 0; i < n; ++i)
                {
                    if (op == 5)
                    {
                        expected.data[d + i] = source.data[s + n - 1 - i];
                    }
                    else if (op == 6)
                    {
                        expected.data[d + i] = (lh_byte_t)(source.data[s + i] ^ other.data[r + i]);
                    }
                    else
                    {
                        expected.data[d + i] = source.data[s + i];
                    }
                }
                lh_ptr result;
                switch (op)
                {
                case 0:
                    result = lh_memory_std_copy(output.data + d, source.data + s, n);
                    break;
                case 1:
                    result = lh_memory_std_copy_words(output.data + d, source.data + s, n);
                    break;
                case 2:
                    result = lh_memory_std_copy_mismatched(output.data + d, source.data + s, n);
                    break;
                case 3:
                    result = lh_memory_std_rcopy(output.data + d, source.data + s, n);
                    break;
                case 4:
                    result = lh_memory_std_rcopy_words(output.data + d, source.data + s, n);
                    break;
                case 5:
                    result = lh_memory_std_copy_rev(output.data + d, source.data + s, n);
                    break;
                case 6:
                    result = lh_memory_std_xor(output.data + d, source.data + s, other.data + r, n);
                    break;
                default:
                    result = lh_memory_std_move(output.data + d, source.data + s, n);
                    break;
                }
                lh_test_require_eq(test, result, (lh_ptr)(output.data + d + (op == 3 ? 0 : n)));
                memory_std_kernel_expect(test, output.data, expected.data, extent);
                memory_std_kernel_pattern(snapshot.data, extent, 0x13579BDFu);
                memory_std_kernel_expect(test, source.data, snapshot.data, extent);
                memory_std_kernel_pattern(snapshot.data, extent, 0x2468ACE1u);
                memory_std_kernel_expect(test, other.data, snapshot.data, extent);
            }
        }
    }
    lh_test_buffer_deinit(&source);
    lh_test_buffer_deinit(&other);
    lh_test_buffer_deinit(&output);
    lh_test_buffer_deinit(&expected);
    lh_test_buffer_deinit(&snapshot);
}

/** @brief Valid overlapping copy directions and move in both directions. */
lh_void
memory_std_kernel_overlap_snapshot(lh_test_t *test)
{
    lh_test_buffer_t data;
    lh_test_buffer_t original;
    lh_test_buffer_t expected;
    lh_test_buffer_init(&data, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&original, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&expected, MEMORY_STD_KERNEL_CAPACITY, 0);
    const int shifts[] = {-33, -16, -7, -1, 0, 1, 7, 16, 33};
    for (lh_usize_t k = 0; k < sizeof(memory_std_kernel_edges) / sizeof(memory_std_kernel_edges[0]);
         ++k)
    {
        const lh_usize_t n = memory_std_kernel_edges[k];
        const lh_usize_t extent = n + 2 * MEMORY_STD_KERNEL_PAD;
        for (lh_usize_t j = 0; j < sizeof(shifts) / sizeof(shifts[0]); ++j)
        {
            const int shift = shifts[j];
            const lh_usize_t s = MEMORY_STD_KERNEL_PAD;
            const lh_usize_t d = (lh_usize_t)(MEMORY_STD_KERNEL_PAD + shift);
            memory_std_kernel_pattern(original.data, extent, 0x9E3779B9u);
            for (lh_usize_t i = 0; i < extent; ++i)
            {
                expected.data[i] = original.data[i];
            }
            for (lh_usize_t i = 0; i < n; ++i)
            {
                expected.data[d + i] = original.data[s + i];
            }
            lh_test_at(test, n);
            lh_test_at(test, shift);
            for (lh_usize_t op = 0; op < 6; ++op)
            {
                if ((op < 3 && shift > 0) || (op >= 3 && op < 5 && shift < 0))
                {
                    continue;
                }
                for (lh_usize_t i = 0; i < extent; ++i)
                {
                    data.data[i] = original.data[i];
                }
                lh_test_at(test, op);
                lh_ptr result;
                switch (op)
                {
                case 0:
                    result = lh_memory_std_copy(data.data + d, data.data + s, n);
                    break;
                case 1:
                    result = lh_memory_std_copy_words(data.data + d, data.data + s, n);
                    break;
                case 2:
                    result = lh_memory_std_copy_mismatched(data.data + d, data.data + s, n);
                    break;
                case 3:
                    result = lh_memory_std_rcopy(data.data + d, data.data + s, n);
                    break;
                case 4:
                    result = lh_memory_std_rcopy_words(data.data + d, data.data + s, n);
                    break;
                default:
                    result = lh_memory_std_move(data.data + d, data.data + s, n);
                    break;
                }
                lh_test_require_eq(test, result, (lh_ptr)(data.data + d + (op == 3 ? 0 : n)));
                memory_std_kernel_expect(test, data.data, expected.data, extent);
            }
        }
    }
    lh_test_buffer_deinit(&data);
    lh_test_buffer_deinit(&original);
    lh_test_buffer_deinit(&expected);
}

/** @brief Every short backward overlap length, alignment and byte tail. */
lh_void
memory_std_kernel_short_overlap(lh_test_t *test)
{
    lh_byte_t data[192];
    lh_byte_t original[192];
    lh_byte_t expected[192];
    for (lh_usize_t n = 0; n <= 136; ++n)
    {
        for (lh_usize_t align = 0; align < 4; ++align)
        {
            const lh_usize_t src = 16 + align;
            for (lh_usize_t shift = 1; shift <= 15; ++shift)
            {
                const lh_usize_t dst = src + shift;
                memory_std_kernel_pattern(original, sizeof(original), (lh_u32_t)(n + shift));
                for (lh_usize_t i = 0; i < sizeof(original); ++i)
                {
                    expected[i] = original[i];
                }
                for (lh_usize_t i = 0; i < n; ++i)
                {
                    expected[dst + i] = original[src + i];
                }
                lh_test_at(test, n);
                lh_test_at(test, align);
                lh_test_at(test, shift);
                for (lh_usize_t op = 0; op < 3; ++op)
                {
                    for (lh_usize_t i = 0; i < sizeof(data); ++i)
                    {
                        data[i] = original[i];
                    }
                    lh_test_at(test, op);
                    lh_ptr result;
                    switch (op)
                    {
                    case 0:
                        result = lh_memory_std_rcopy(data + dst, data + src, n);
                        break;
                    case 1:
                        result = lh_memory_std_rcopy_words(data + dst, data + src, n);
                        break;
                    default:
                        result = lh_memory_std_move(data + dst, data + src, n);
                        break;
                    }
                    lh_test_require_eq(test, result, (lh_ptr)(data + dst + (op == 0 ? 0 : n)));
                    memory_std_kernel_expect(test, data, expected, sizeof(data));
                }
            }
        }
    }
}

/** @brief Byte fill, nonuniform native word fill and in-place XOR. */
lh_void
memory_std_kernel_fill_and_in_place(lh_test_t *test)
{
    lh_test_buffer_t output;
    lh_test_buffer_t expected;
    lh_test_buffer_t key;
    lh_test_buffer_init(&output, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&expected, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&key, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_usize_t word = 0;
    lh_byte_t *word_bytes = (lh_byte_t *)&word;
    for (lh_usize_t i = 0; i < sizeof(word); ++i)
    {
        word_bytes[i] = (lh_byte_t)(0x17u + 19u * i);
    }
    const lh_usize_t offsets[] = {0, 1, 3, 7, 15, 16, 31};
    for (lh_usize_t k = 0; k < sizeof(memory_std_kernel_edges) / sizeof(memory_std_kernel_edges[0]);
         ++k)
    {
        const lh_usize_t n = memory_std_kernel_edges[k];
        const lh_usize_t extent = n + 2 * MEMORY_STD_KERNEL_PAD;
        for (lh_usize_t a = 0; a < sizeof(offsets) / sizeof(offsets[0]); ++a)
        {
            const lh_usize_t d = MEMORY_STD_KERNEL_PAD / 2 + offsets[a];
            const lh_usize_t r = MEMORY_STD_KERNEL_PAD / 2 + offsets[(a + 3) % 7];
            for (lh_usize_t op = 0; op < 5; ++op)
            {
                lh_test_at(test, n);
                lh_test_at(test, d);
                lh_test_at(test, op);
                memory_std_kernel_pattern(output.data, extent, 0x3C6EF372u);
                memory_std_kernel_pattern(expected.data, extent, 0x3C6EF372u);
                memory_std_kernel_pattern(key.data, extent, 0xBB67AE85u);
                lh_byte_t *dst = output.data + d;
                lh_ptr result;
                if (op == 0 || op == 1)
                {
                    const lh_byte_t value = op == 0 ? 0 : (lh_byte_t)(n ^ (a * 53u));
                    for (lh_usize_t i = 0; i < n; ++i)
                    {
                        expected.data[d + i] = value;
                    }
                    result = lh_memory_std_set(dst, value, n);
                }
                else if (op == 2)
                {
                    lh_usize_t i = 0;
                    while (i < n && lh_ptr_to_uaddr(dst + i) % sizeof(word))
                    {
                        expected.data[d + i++] = (lh_byte_t)word;
                    }
                    while (n - i >= sizeof(word))
                    {
                        for (lh_usize_t j = 0; j < sizeof(word); ++j)
                        {
                            expected.data[d + i + j] = word_bytes[j];
                        }
                        i += sizeof(word);
                    }
                    while (i < n)
                    {
                        expected.data[d + i++] = (lh_byte_t)word;
                    }
                    result = lh_memory_std_fill_words(dst, word, n);
                }
                else
                {
                    for (lh_usize_t i = 0; i < n; ++i)
                    {
                        expected.data[d + i] ^= key.data[r + i];
                    }
                    result = op == 3 ? lh_memory_std_xor(dst, dst, key.data + r, n)
                                     : lh_memory_std_xor(dst, key.data + r, dst, n);
                }
                lh_test_require_eq(test, result, (lh_ptr)(dst + n));
                memory_std_kernel_expect(test, output.data, expected.data, extent);
                memory_std_kernel_expect_pattern(test, key.data, extent, 0xBB67AE85u);
            }
        }
    }
    lh_test_buffer_deinit(&output);
    lh_test_buffer_deinit(&expected);
    lh_test_buffer_deinit(&key);
}

/** @brief Simple scalar first/last mismatch oracle. */
static const lh_ptr
memory_std_kernel_compare_reference(const lh_byte_t *lhs, const lh_byte_t *rhs, lh_usize_t n,
                                    lh_bool_t reverse)
{
    for (lh_usize_t i = 0; i < n; ++i)
    {
        const lh_usize_t k = reverse ? n - 1u - i : i;
        if (lhs[k] != rhs[k])
        {
            return (const lh_ptr)(lhs + k);
        }
    }
    return lh_null;
}

/** @brief Simple scalar first/last sequence match oracle. */
static const lh_ptr
memory_std_kernel_find_reference(const lh_byte_t *hay, lh_usize_t n, const lh_byte_t *needle,
                                 lh_usize_t m, lh_bool_t reverse)
{
    if (!m)
    {
        return (const lh_ptr)hay;
    }
    if (m > n)
    {
        return lh_null;
    }
    for (lh_usize_t pos = 0; pos <= n - m; ++pos)
    {
        const lh_usize_t k = reverse ? n - m - pos : pos;
        lh_usize_t i = 0;
        while (i < m && hay[k + i] == needle[i])
        {
            ++i;
        }
        if (i == m)
        {
            return (const lh_ptr)(hay + k);
        }
    }
    return lh_null;
}

/** @brief Verify comparison did not alter either operand. */
static lh_void
memory_std_kernel_compare_unchanged(lh_test_t *test, const lh_byte_t *lhs, const lh_byte_t *rhs,
                                    lh_usize_t n, lh_usize_t first, lh_usize_t last)
{
    lh_u32_t seed = 0xA341316Cu;
    lh_usize_t i = 0;
    while (i < n)
    {
        const lh_byte_t original = memory_std_kernel_byte(&seed);
        lh_byte_t changed = original;
        if (i == first)
        {
            changed ^= 0x80u;
        }
        if (i == last)
        {
            changed ^= 0x01u;
        }
        if (lhs[i] != original || rhs[i] != changed)
        {
            break;
        }
        ++i;
    }
    lh_test_at(test, i);
    lh_test_require_eq(test, i, n);
}

/** @brief Check independent compare pointers for equal spans and multiple differences. */
lh_void
memory_std_kernel_compare_reference_cases(lh_test_t *test)
{
    lh_test_buffer_t lhs;
    lh_test_buffer_t rhs;
    lh_test_buffer_init(&lhs, MEMORY_STD_KERNEL_CAPACITY, 0);
    lh_test_buffer_init(&rhs, MEMORY_STD_KERNEL_CAPACITY, 0);
    const lh_usize_t offsets[] = {0, 1, 7, 15, 31};
    for (lh_usize_t k = 0; k < sizeof(memory_std_kernel_edges) / sizeof(memory_std_kernel_edges[0]);
         ++k)
    {
        const lh_usize_t n = memory_std_kernel_edges[k];
        for (lh_usize_t a = 0; a < sizeof(offsets) / sizeof(offsets[0]); ++a)
        {
            lh_byte_t *l = lhs.data + offsets[a];
            lh_byte_t *r = rhs.data + offsets[(a + 2) % 5];
            const lh_usize_t positions[] = {0, 1, 15, 16, 31, 32, 63, 64, 127, 128, n / 2};
            memory_std_kernel_pattern(l, n, 0xA341316Cu);
            memory_std_kernel_pattern(r, n, 0xA341316Cu);
            lh_test_at(test, n);
            lh_test_at(test, a);
            lh_test_require_eq(test, lh_memory_std_compare(l, r, n), lh_null);
            lh_test_require_eq(test, lh_memory_std_rcompare(l, r, n), lh_null);
            memory_std_kernel_compare_unchanged(test, l, r, n, n, n);
            if (n)
            {
                r[n - 1] ^= 0x01u;
                for (lh_usize_t j = 0; j < sizeof(positions) / sizeof(positions[0]); ++j)
                {
                    const lh_usize_t pos = positions[j];
                    if (pos >= n || pos == n - 1)
                    {
                        continue;
                    }
                    r[pos] ^= 0x80u;
                    lh_test_at(test, pos);
                    const lh_ptr first =
                        memory_std_kernel_compare_reference(l, r, n, lh_bool_false);
                    const lh_ptr last = memory_std_kernel_compare_reference(l, r, n, lh_bool_true);
                    lh_test_require_eq(test, lh_memory_std_compare(l, r, n), first);
                    lh_test_require_eq(test, lh_memory_std_rcompare(l, r, n), last);
                    memory_std_kernel_compare_unchanged(test, l, r, n, pos, n - 1);
                    r[pos] ^= 0x80u;
                }
                lh_test_require_eq(test, lh_memory_std_compare(l, r, n), (const lh_ptr)(l + n - 1));
                lh_test_require_eq(test, lh_memory_std_rcompare(l, r, n),
                                   (const lh_ptr)(l + n - 1));
                memory_std_kernel_compare_unchanged(test, l, r, n, n, n - 1);
            }
        }
    }
    lh_test_require_eq(test, lh_memory_std_compare(lh_null, lh_null, 0), lh_null);
    lh_test_require_eq(test, lh_memory_std_rcompare(lh_null, lh_null, 0), lh_null);
    lh_test_buffer_deinit(&lhs);
    lh_test_buffer_deinit(&rhs);
}

/** @brief Dense candidates, missing needles, two matches, partial matches and zero lengths. */
lh_void
memory_std_kernel_find_reference_cases(lh_test_t *test)
{
    lh_byte_t hay[288];
    lh_byte_t needle[288];
    lh_byte_t old_hay[288];
    lh_byte_t old_needle[288];
    const lh_usize_t widths[] = {0, 1, 2, 3, 4, 7, 8, 15, 16, 17, 31, 32, 63, 64, 127, 128, 257};
    for (lh_usize_t n = 0; n <= 256; ++n)
    {
        for (lh_usize_t w = 0; w < sizeof(widths) / sizeof(widths[0]); ++w)
        {
            const lh_usize_t m = widths[w];
            for (lh_usize_t mode = 0; mode < 4; ++mode)
            {
                memory_std_kernel_pattern(hay, sizeof(hay), (lh_u32_t)(n + 0x31415927u));
                memory_std_kernel_pattern(needle, sizeof(needle), (lh_u32_t)(m + 0x27182818u));
                if (mode == 1 || mode == 2)
                {
                    for (lh_usize_t i = 0; i < n; ++i)
                    {
                        hay[i] = 0xA5u;
                    }
                    for (lh_usize_t i = 0; i < m; ++i)
                    {
                        needle[i] = 0xA5u;
                    }
                    if (mode == 2 && m > 2)
                    {
                        needle[m / 2] = 0x5Au;
                    }
                }
                else if (mode == 3 && m && m <= n)
                {
                    for (lh_usize_t i = 0; i < m; ++i)
                    {
                        hay[i] = needle[i];
                        hay[n - m + i] = needle[i];
                    }
                }
                lh_test_at(test, n);
                lh_test_at(test, m);
                lh_test_at(test, mode);
                for (lh_usize_t i = 0; i < sizeof(hay); ++i)
                {
                    old_hay[i] = hay[i];
                    old_needle[i] = needle[i];
                }
                const lh_ptr first =
                    memory_std_kernel_find_reference(hay, n, needle, m, lh_bool_false);
                const lh_ptr last =
                    memory_std_kernel_find_reference(hay, n, needle, m, lh_bool_true);
                lh_test_require_eq(test, lh_memory_std_find(hay, n, needle, m), first);
                lh_test_require_eq(test, lh_memory_std_rfind(hay, n, needle, m), last);
                memory_std_kernel_expect(test, hay, old_hay, sizeof(hay));
                memory_std_kernel_expect(test, needle, old_needle, sizeof(needle));
            }
        }
    }
    lh_test_require_eq(test, lh_memory_std_find(lh_null, 0, lh_null, 0), lh_null);
    lh_test_require_eq(test, lh_memory_std_rfind(lh_null, 0, lh_null, 0), lh_null);
}

/** @brief Search resolves every lane, including vector and word boundaries. */
lh_void
memory_std_kernel_find_lanes(lh_test_t *test)
{
    lh_byte_t storage[272];
    lh_byte_t needle[17];
    const lh_usize_t widths[] = {1, 2, 4, 8, 17};
    const lh_usize_t offsets[] = {0, 1, 3, 7};
    const lh_usize_t n = 256;
    for (lh_usize_t a = 0; a < sizeof(offsets) / sizeof(offsets[0]); ++a)
    {
        lh_byte_t *hay = storage + offsets[a];
        for (lh_usize_t w = 0; w < sizeof(widths) / sizeof(widths[0]); ++w)
        {
            const lh_usize_t m = widths[w];
            for (lh_usize_t i = 0; i < m; ++i)
            {
                needle[i] = (lh_byte_t)(0x40u + i);
            }
            for (lh_usize_t pos = 0; pos <= n - m; ++pos)
            {
                for (lh_usize_t i = 0; i < sizeof(storage); ++i)
                {
                    storage[i] = 0xA5u;
                }
                for (lh_usize_t i = 0; i < m; ++i)
                {
                    hay[pos + i] = needle[i];
                }
                lh_test_at(test, offsets[a]);
                lh_test_at(test, m);
                lh_test_at(test, pos);
                lh_test_require_eq(test, lh_memory_std_find(hay, n, needle, m),
                                   (const lh_ptr)(hay + pos));
                lh_test_require_eq(test, lh_memory_std_rfind(hay, n, needle, m),
                                   (const lh_ptr)(hay + pos));
                hay[pos + m / 2] ^= 0x80u;
                lh_test_require_eq(test, lh_memory_std_find(hay, n, needle, m), lh_null);
                lh_test_require_eq(test, lh_memory_std_rfind(hay, n, needle, m), lh_null);
            }
        }
    }
}

/**
 * @brief Access must remain inside guarded pages, even at unaligned ends.
 */
lh_void
memory_std_kernel_guard_pages(lh_test_t *test)
{
    lh_test_pages_t pages[3];
    for (lh_usize_t p = 0; p < 3; ++p)
    {
        lh_test_pages_init(&pages[p], 3);
        lh_test_require(test, pages[p].begin != lh_null);
        lh_test_require(test, lh_test_pages_protect(&pages[p], 0));
        lh_test_require(test, lh_test_pages_protect(&pages[p], 2));
    }
    const lh_usize_t page = pages[0].page_size;
    lh_test_require(test, page == pages[1].page_size && page == pages[2].page_size);
    lh_test_buffer_t expected;
    lh_test_buffer_init(&expected, page, 0);
    for (lh_usize_t k = 0; k < sizeof(memory_std_kernel_edges) / sizeof(memory_std_kernel_edges[0]);
         ++k)
    {
        const lh_usize_t n = memory_std_kernel_edges[k];
        if (n > page)
        {
            continue;
        }
        for (lh_usize_t side = 0; side < 2; ++side)
        {
            const lh_usize_t d = side ? page - n : 0;
            const lh_usize_t s = side ? 0 : page - n;
            lh_byte_t *dst = pages[0].begin + page + d;
            lh_byte_t *src = pages[1].begin + page + s;
            lh_byte_t *key = pages[2].begin + page + d;
            memory_std_kernel_pattern(src, n, 0x1234ABCDu);
            memory_std_kernel_pattern(key, n, 0x5678EF01u);
            lh_test_at(test, n);
            lh_test_at(test, side);
            for (lh_usize_t op = 0; op < 9; ++op)
            {
                lh_test_at(test, op);
                for (lh_usize_t i = 0; i < page; ++i)
                {
                    pages[0].begin[page + i] = 0xC7u;
                    expected.data[i] = 0xC7u;
                }
                for (lh_usize_t i = 0; i < n; ++i)
                {
                    expected.data[d + i] = op == 6   ? src[n - 1 - i]
                                           : op == 7 ? (lh_byte_t)(src[i] ^ key[i])
                                           : op == 8 ? 0x5Au
                                                     : src[i];
                }
                lh_ptr result;
                switch (op)
                {
                case 0:
                    result = lh_memory_std_copy(dst, src, n);
                    break;
                case 1:
                    result = lh_memory_std_copy_words(dst, src, n);
                    break;
                case 2:
                    result = lh_memory_std_copy_mismatched(dst, src, n);
                    break;
                case 3:
                    result = lh_memory_std_move(dst, src, n);
                    break;
                case 4:
                    result = lh_memory_std_rcopy(dst, src, n);
                    break;
                case 5:
                    result = lh_memory_std_rcopy_words(dst, src, n);
                    break;
                case 6:
                    result = lh_memory_std_copy_rev(dst, src, n);
                    break;
                case 7:
                    result = lh_memory_std_xor(dst, src, key, n);
                    break;
                default:
                    result = lh_memory_std_set(dst, 0x5Au, n);
                    break;
                }
                lh_test_require_eq(test, result, (lh_ptr)(dst + (op == 4 ? 0 : n)));
                memory_std_kernel_expect(test, pages[0].begin + page, expected.data, page);
            }
            lh_test_require_eq(test, lh_memory_std_fill_words(dst, 0, n), (lh_ptr)(dst + n));
            memory_std_kernel_expect_value(test, dst, n, 0);
            for (lh_usize_t i = 0; i < n; ++i)
            {
                expected.data[d + i] = 0;
            }
            memory_std_kernel_expect(test, pages[0].begin + page, expected.data, page);
            for (lh_usize_t i = 0; i < n; ++i)
            {
                dst[i] = src[i];
            }
            lh_test_require_eq(test, lh_memory_std_compare(dst, src, n), lh_null);
            lh_test_require_eq(test, lh_memory_std_rcompare(dst, src, n), lh_null);
            if (n)
            {
                dst[n - 1] ^= 1u;
                lh_test_require_eq(test, lh_memory_std_compare(dst, src, n),
                                   (const lh_ptr)(dst + n - 1));
                lh_test_require_eq(test, lh_memory_std_rcompare(dst, src, n),
                                   (const lh_ptr)(dst + n - 1));
            }
            const lh_usize_t m = n < 17 ? n : 17;
            lh_byte_t *needle = side ? pages[2].begin + page * 2 - m : pages[2].begin + page;
            for (lh_usize_t i = 0; i < m; ++i)
            {
                needle[i] = src[n - m + i];
            }
            lh_test_require_eq(test, lh_memory_std_find(src, n, needle, m),
                               memory_std_kernel_find_reference(src, n, needle, m, lh_bool_false));
            lh_test_require_eq(test, lh_memory_std_rfind(src, n, needle, m),
                               memory_std_kernel_find_reference(src, n, needle, m, lh_bool_true));
        }
    }
    lh_test_buffer_deinit(&expected);
    for (lh_usize_t p = 0; p < 3; ++p)
    {
        lh_test_pages_deinit(&pages[p]);
    }
}

/** @brief Snapshot-based overlapping operations with their window against a guard page. */
lh_void
memory_std_kernel_guard_overlap(lh_test_t *test)
{
    lh_test_pages_t pages;
    lh_test_pages_init(&pages, 3);
    lh_test_require(test, pages.begin != lh_null);
    lh_test_require(test, lh_test_pages_protect(&pages, 0));
    lh_test_require(test, lh_test_pages_protect(&pages, 2));
    const lh_usize_t page = pages.page_size;
    lh_byte_t *data = pages.begin + page;
    lh_test_buffer_t original;
    lh_test_buffer_t expected;
    lh_test_buffer_init(&original, page, 0);
    lh_test_buffer_init(&expected, page, 0);
    const lh_usize_t shifts[] = {1, 7, 31};
    for (lh_usize_t k = 0; k < sizeof(memory_std_kernel_edges) / sizeof(memory_std_kernel_edges[0]);
         ++k)
    {
        const lh_usize_t n = memory_std_kernel_edges[k];
        for (lh_usize_t j = 0; j < sizeof(shifts) / sizeof(shifts[0]); ++j)
        {
            const lh_usize_t shift = shifts[j];
            if (n > page - shift)
            {
                continue;
            }
            for (lh_usize_t side = 0; side < 2; ++side)
            {
                const lh_usize_t begin = side ? page - n - shift : 0;
                for (lh_usize_t op = 0; op < 7; ++op)
                {
                    const lh_bool_t backward = op >= 3 && op <= 5;
                    const lh_usize_t d = begin + (backward ? shift : 0);
                    const lh_usize_t s = begin + (backward ? 0 : shift);
                    memory_std_kernel_pattern(original.data, page, 0xD1B54A35u);
                    for (lh_usize_t i = 0; i < page; ++i)
                    {
                        data[i] = expected.data[i] = original.data[i];
                    }
                    for (lh_usize_t i = 0; i < n; ++i)
                    {
                        expected.data[d + i] = original.data[s + i];
                    }
                    lh_test_at(test, n);
                    lh_test_at(test, shift);
                    lh_test_at(test, side);
                    lh_test_at(test, op);
                    lh_ptr result;
                    switch (op)
                    {
                    case 0:
                        result = lh_memory_std_copy(data + d, data + s, n);
                        break;
                    case 1:
                        result = lh_memory_std_copy_words(data + d, data + s, n);
                        break;
                    case 2:
                        result = lh_memory_std_copy_mismatched(data + d, data + s, n);
                        break;
                    case 3:
                        result = lh_memory_std_rcopy(data + d, data + s, n);
                        break;
                    case 4:
                        result = lh_memory_std_rcopy_words(data + d, data + s, n);
                        break;
                    default:
                        result = lh_memory_std_move(data + d, data + s, n);
                        break;
                    }
                    lh_test_require_eq(test, result, (lh_ptr)(data + d + (op == 3 ? 0 : n)));
                    memory_std_kernel_expect(test, data, expected.data, page);
                }
            }
        }
    }
    lh_test_buffer_deinit(&original);
    lh_test_buffer_deinit(&expected);
    lh_test_pages_deinit(&pages);
}

/**
 * @brief Verify actual bytes for large working sets, including the 8 MiB benchmark size.
 */
lh_void
memory_std_kernel_large_blocks(lh_test_t *test)
{
    const lh_usize_t sizes[] = {1024u * 1024u, 8u * 1024u * 1024u};
    const lh_usize_t padding = 64;
    lh_test_buffer_t source;
    lh_test_buffer_t output;
    lh_test_buffer_t expected;
    lh_test_buffer_init(&source, sizes[1] + 2 * padding, 0);
    lh_test_buffer_init(&output, sizes[1] + 2 * padding, 0);
    lh_test_buffer_init(&expected, sizes[1] + 2 * padding, 0);
    for (lh_usize_t k = 0; k < sizeof(sizes) / sizeof(sizes[0]); ++k)
    {
        const lh_usize_t n = sizes[k];
        const lh_usize_t extent = n + 2 * padding;
        lh_byte_t *src = source.data + 1;
        lh_byte_t *dst = output.data + 31;
        lh_byte_t *want = expected.data + 31;
        lh_test_at(test, n);
        memory_std_kernel_pattern(source.data, extent, 0xE7037ED1u);
        for (lh_usize_t i = 0; i < extent; ++i)
        {
            output.data[i] = expected.data[i] = 0xCCu;
        }
        for (lh_usize_t i = 0; i < n; ++i)
        {
            want[i] = src[i];
        }
        lh_test_require_eq(test, lh_memory_std_copy(dst, src, n), (lh_ptr)(dst + n));
        memory_std_kernel_expect(test, output.data, expected.data, extent);
        lh_test_require_eq(test, lh_memory_std_compare(dst, src, n), lh_null);
        lh_test_require_eq(test, lh_memory_std_rcompare(dst, src, n), lh_null);
        dst[0] ^= 0x80u;
        dst[n - 1] ^= 1u;
        lh_test_require_eq(test, lh_memory_std_compare(dst, src, n), (const lh_ptr)dst);
        lh_test_require_eq(test, lh_memory_std_rcompare(dst, src, n), (const lh_ptr)(dst + n - 1));
        dst[0] ^= 0x80u;
        dst[n - 1] ^= 1u;
        for (lh_usize_t i = 0; i < n; ++i)
        {
            want[i + 1] = src[i];
        }
        lh_test_require_eq(test, lh_memory_std_move(dst + 1, dst, n), (lh_ptr)(dst + n + 1));
        memory_std_kernel_expect(test, output.data, expected.data, extent);
        for (lh_usize_t i = 0; i < n; ++i)
        {
            want[i] = src[n - 1 - i];
        }
        lh_test_require_eq(test, lh_memory_std_copy_rev(dst, src, n), (lh_ptr)(dst + n));
        memory_std_kernel_expect(test, output.data, expected.data, extent);
        for (lh_usize_t i = 0; i < n; ++i)
        {
            want[i] = 0xA5u;
        }
        lh_test_require_eq(test, lh_memory_std_set(dst, 0xA5u, n), (lh_ptr)(dst + n));
        memory_std_kernel_expect(test, output.data, expected.data, extent);
        const lh_byte_t needle[] = {0xA5u, 0x33u, 0xA5u, 0x7Eu};
        lh_test_require_eq(test, lh_memory_std_find(dst, n, needle, sizeof(needle)), lh_null);
        lh_test_require_eq(test, lh_memory_std_rfind(dst, n, needle, sizeof(needle)), lh_null);
        for (lh_usize_t i = 0; i < sizeof(needle); ++i)
        {
            dst[i] = dst[n - sizeof(needle) + i] = needle[i];
            want[i] = want[n - sizeof(needle) + i] = needle[i];
        }
        lh_test_require_eq(test, lh_memory_std_find(dst, n, needle, sizeof(needle)),
                           (const lh_ptr)dst);
        lh_test_require_eq(test, lh_memory_std_rfind(dst, n, needle, sizeof(needle)),
                           (const lh_ptr)(dst + n - sizeof(needle)));
        for (lh_usize_t i = 0; i < n; ++i)
        {
            want[i] ^= src[i];
        }
        lh_test_require_eq(test, lh_memory_std_xor(dst, dst, src, n), (lh_ptr)(dst + n));
        memory_std_kernel_expect(test, output.data, expected.data, extent);
    }
    lh_test_buffer_deinit(&source);
    lh_test_buffer_deinit(&output);
    lh_test_buffer_deinit(&expected);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(memory_std_kernel, disjoint_writes),
    lh_test_entry_of(memory_std_kernel, overlap_snapshot),
    lh_test_entry_of(memory_std_kernel, short_overlap),
    lh_test_entry_of(memory_std_kernel, fill_and_in_place),
    lh_test_entry_of(memory_std_kernel, compare_reference_cases),
    lh_test_entry_of(memory_std_kernel, find_reference_cases),
    lh_test_entry_of(memory_std_kernel, find_lanes),
    lh_test_entry_of(memory_std_kernel, guard_pages),
    lh_test_entry_of(memory_std_kernel, guard_overlap),
    lh_test_entry_of(memory_std_kernel, large_blocks),
};

const lh_test_list_t lh_core_memory_std_kernel_tests = lh_test_list_initializer(entries);
