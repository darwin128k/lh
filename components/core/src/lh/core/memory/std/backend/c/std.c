/**
 * @file std.c
 * @brief Complete portable C11 memory operations.
 *
 * Only character accesses are used, so object representation and unaligned
 * buffers are valid on any target. The compiler may optimize the loops;
 * no native instruction or hosted memory routine is selected here.
 */

#include <lh/core/memory/std.h>
#include <lh/core/assert.h>
#include <lh/core/byte/ptr.h>
#include <lh/core/bit/swar.h>
#include <lh/core/util/ptr.h>

lh_ptr
lh_memory_std_copy_words(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    lh_byte_ptr d = lh_ptr_cast(lh_byte_t, dst);
    lh_byte_cptr s = lh_ptr_ccast(lh_byte_t, src);
    for (lh_usize_t i = 0; i < n; ++i)
    {
        d[i] = s[i];
    }
    return lh_ptr_cast(lh_void, d + n);
}

lh_ptr
lh_memory_std_copy_mismatched(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    return lh_memory_std_copy_words(dst, src, n);
}

lh_ptr
lh_memory_std_copy(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    lh_assert_runtime_ref(dst);
    lh_assert_runtime_ref(src);
    return lh_memory_std_copy_words(dst, src, n);
}

lh_ptr
lh_memory_std_rcopy_words(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    lh_byte_ptr d = lh_ptr_cast(lh_byte_t, dst);
    lh_byte_cptr s = lh_ptr_ccast(lh_byte_t, src);
    lh_usize_t remaining = n;
    while (remaining >= sizeof(lh_usize_t))
    {
        lh_byte_t block[sizeof(lh_usize_t)];
        remaining -= sizeof(block);
        for (lh_usize_t i = 0; i < sizeof(block); ++i)
        {
            block[i] = s[remaining + i];
        }
        for (lh_usize_t i = 0; i < sizeof(block); ++i)
        {
            d[remaining + i] = block[i];
        }
    }
    while (remaining)
    {
        --remaining;
        d[remaining] = s[remaining];
    }
    return lh_ptr_cast(lh_void, d + n);
}

lh_ptr
lh_memory_std_rcopy(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    lh_assert_runtime_ref(dst);
    lh_assert_runtime_ref(src);
    (void)lh_memory_std_rcopy_words(dst, src, n);
    return dst;
}

lh_ptr
lh_memory_std_move(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    lh_assert_runtime_ref(dst);
    lh_assert_runtime_ref(src);
    if (lh_ptr_to_uaddr(dst) > lh_ptr_to_uaddr(src) &&
        lh_ptr_to_uaddr(dst) - lh_ptr_to_uaddr(src) < n)
    {
        return lh_memory_std_rcopy_words(dst, src, n);
    }
    return lh_memory_std_copy_words(dst, src, n);
}

lh_ptr
lh_memory_std_copy_rev(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    lh_assert_runtime_ref(dst);
    lh_assert_runtime_ref(src);
    lh_byte_ptr d = lh_ptr_cast(lh_byte_t, dst);
    lh_byte_cptr s = lh_ptr_ccast(lh_byte_t, src);
    for (lh_usize_t i = 0; i < n; ++i)
    {
        d[n - 1u - i] = s[i];
    }
    return lh_ptr_cast(lh_void, d + n);
}

lh_ptr
lh_memory_std_set(lh_ptr dst, lh_byte_t val, lh_usize_t n)
{
    lh_assert_runtime_ref(dst);
    lh_byte_ptr d = lh_ptr_cast(lh_byte_t, dst);
    for (lh_usize_t i = 0; i < n; ++i)
    {
        d[i] = val;
    }
    return lh_ptr_cast(lh_void, d + n);
}

lh_ptr
lh_memory_std_fill_words(lh_ptr dst, lh_usize_t word, lh_usize_t n)
{
    lh_byte_ptr d = lh_ptr_cast(lh_byte_t, dst);
    lh_byte_cptr pattern = lh_ptr_ccast(lh_byte_t, &word);
    const lh_usize_t w = sizeof(word);
    lh_usize_t remaining = n;
    while (remaining && !lh_ptr_is_aligned(d, w))
    {
        *d++ = (lh_byte_t)word;
        --remaining;
    }
    while (remaining >= w)
    {
        d = lh_memory_std_copy_words(d, pattern, w);
        remaining -= w;
    }
    while (remaining)
    {
        *d++ = (lh_byte_t)word;
        --remaining;
    }
    return lh_ptr_cast(lh_void, d);
}

lh_ptr
lh_memory_std_xor(lh_ptr dst, const lh_ptr lhs, const lh_ptr rhs, lh_usize_t n)
{
    lh_assert_runtime_ref(dst);
    lh_assert_runtime_ref(lhs);
    lh_assert_runtime_ref(rhs);
    lh_byte_ptr d = lh_ptr_cast(lh_byte_t, dst);
    lh_byte_cptr l = lh_ptr_ccast(lh_byte_t, lhs);
    lh_byte_cptr r = lh_ptr_ccast(lh_byte_t, rhs);
    for (lh_usize_t i = 0; i < n; ++i)
    {
        d[i] = l[i] ^ r[i];
    }
    return lh_ptr_cast(lh_void, d + n);
}

const lh_ptr
lh_memory_std_compare(const lh_ptr lhs, const lh_ptr rhs, lh_usize_t n)
{
    if (!n)
    {
        return lh_null;
    }
    lh_assert_runtime_ref(lhs);
    lh_assert_runtime_ref(rhs);
    lh_byte_cptr l = lh_ptr_ccast(lh_byte_t, lhs);
    lh_byte_cptr r = lh_ptr_ccast(lh_byte_t, rhs);
    lh_usize_t i = 0;
    while (n - i >= sizeof(lh_usize_t))
    {
        lh_usize_t a;
        lh_usize_t b;
        (void)lh_memory_std_copy_words(&a, l + i, sizeof(a));
        (void)lh_memory_std_copy_words(&b, r + i, sizeof(b));
        if (a != b)
        {
            break;
        }
        i += sizeof(lh_usize_t);
    }
    for (; i < n; ++i)
    {
        if (l[i] != r[i])
        {
            return lh_ptr_cast(lh_void, l + i);
        }
    }
    return lh_null;
}

const lh_ptr
lh_memory_std_rcompare(const lh_ptr lhs, const lh_ptr rhs, lh_usize_t n)
{
    if (!n)
    {
        return lh_null;
    }
    lh_assert_runtime_ref(lhs);
    lh_assert_runtime_ref(rhs);
    lh_byte_cptr l = lh_ptr_ccast(lh_byte_t, lhs);
    lh_byte_cptr r = lh_ptr_ccast(lh_byte_t, rhs);
    lh_usize_t i = n;
    while (i >= sizeof(lh_usize_t))
    {
        lh_usize_t a;
        lh_usize_t b;
        (void)lh_memory_std_copy_words(&a, l + i - sizeof(a), sizeof(a));
        (void)lh_memory_std_copy_words(&b, r + i - sizeof(b), sizeof(b));
        if (a != b)
        {
            break;
        }
        i -= sizeof(lh_usize_t);
    }
    for (; i != 0; --i)
    {
        if (l[i - 1u] != r[i - 1u])
        {
            return lh_ptr_cast(lh_void, l + i - 1u);
        }
    }
    return lh_null;
}

/**
 * @brief Find the first matching byte in a bounded C backend candidate span.
 * @param data Readable bytes.
 * @param size Exact byte extent.
 * @param value Byte to locate.
 * @return Candidate offset or size if none.
 */
lh_usize_t
lh_memory_std_backend_c_first(lh_byte_cptr data, lh_usize_t size, lh_byte_t value)
{
    const lh_usize_t pattern = lh_bit_swar_broadcast(value);
    lh_usize_t i = 0;
    while (size - i >= sizeof(lh_usize_t))
    {
        lh_usize_t word;
        (void)lh_memory_std_copy_words(&word, data + i, sizeof(word));
        if (lh_bit_swar_zero_mask(word ^ pattern))
        {
            break;
        }
        i += sizeof(lh_usize_t);
    }

    for (; i < size; ++i)
    {
        if (data[i] == value)
        {
            return i;
        }
    }
    return size;
}

/**
 * @brief Find the last matching byte in a bounded C backend candidate span.
 * @param data Readable bytes.
 * @param size Exact byte extent.
 * @param value Byte to locate.
 * @return Candidate offset or size if none.
 */
lh_usize_t
lh_memory_std_backend_c_last(lh_byte_cptr data, lh_usize_t size, lh_byte_t value)
{
    const lh_usize_t pattern = lh_bit_swar_broadcast(value);
    lh_usize_t i = size;
    while (i >= sizeof(lh_usize_t))
    {
        lh_usize_t word;
        (void)lh_memory_std_copy_words(&word, data + i - sizeof(word), sizeof(word));
        if (lh_bit_swar_zero_mask(word ^ pattern))
        {
            break;
        }
        i -= sizeof(lh_usize_t);
    }

    for (; i != 0; --i)
    {
        if (data[i - 1U] == value)
        {
            return i - 1U;
        }
    }
    return size;
}

const lh_ptr
lh_memory_std_find(const lh_ptr lhs, lh_usize_t lhs_size, const lh_ptr rhs, lh_usize_t rhs_size)
{
    if (lhs_size)
    {
        lh_assert_runtime_ref(lhs);
    }
    if (rhs_size)
    {
        lh_assert_runtime_ref(rhs);
    }
    if (!rhs_size)
    {
        return lhs;
    }
    if (lhs_size < rhs_size)
    {
        return lh_null;
    }
    lh_byte_cptr l = lh_ptr_ccast(lh_byte_t, lhs);
    lh_byte_cptr r = lh_ptr_ccast(lh_byte_t, rhs);
    const lh_usize_t candidates = lhs_size - rhs_size + 1U;
    lh_usize_t off = 0;
    while (off < candidates)
    {
        lh_usize_t hit = lh_memory_std_backend_c_first(l + off, candidates - off, r[0]);
        if (hit == candidates - off)
        {
            break;
        }
        off += hit;
        if (rhs_size == 1U || !lh_memory_std_compare(l + off, r, rhs_size))
        {
            return lh_ptr_cast(lh_void, l + off);
        }
        ++off;
    }
    return lh_null;
}

const lh_ptr
lh_memory_std_rfind(const lh_ptr lhs, lh_usize_t lhs_size, const lh_ptr rhs, lh_usize_t rhs_size)
{
    if (lhs_size)
    {
        lh_assert_runtime_ref(lhs);
    }
    if (rhs_size)
    {
        lh_assert_runtime_ref(rhs);
    }
    if (!rhs_size)
    {
        return lhs;
    }
    if (lhs_size < rhs_size)
    {
        return lh_null;
    }
    lh_byte_cptr l = lh_ptr_ccast(lh_byte_t, lhs);
    lh_byte_cptr r = lh_ptr_ccast(lh_byte_t, rhs);
    lh_usize_t candidates = lhs_size - rhs_size + 1U;
    while (candidates)
    {
        lh_usize_t hit = lh_memory_std_backend_c_last(l, candidates, r[0]);
        if (hit == candidates)
        {
            break;
        }
        if (rhs_size == 1U || !lh_memory_std_compare(l + hit, r, rhs_size))
        {
            return lh_ptr_cast(lh_void, l + hit);
        }
        candidates = hit;
    }
    return lh_null;
}
