/**
 * @file copy.c
 * @brief Legacy adaptive copy entry, retained for compatibility and measurements.
 */

#include <lh/core/memory/std/backend/legacy/copy.h>
#include <lh/core/assert.h>
#include <lh/core/addr.h>

lh_ptr
lh_memory_std_copy(lh_ptr dst, const lh_ptr src, lh_usize_t n)
{
    lh_assert_runtime_ref(dst);
    lh_assert_runtime_ref(src);
    /* The original overlapping SIMD tail cannot re-read a source range
     * already overwritten by a preceding block. The ordinary forward word
     * kernel handles that case without touching out-of-range bytes. */
    if (lh_ptr_to_uaddr(dst) < lh_ptr_to_uaddr(src) &&
        lh_ptr_to_uaddr(src) - lh_ptr_to_uaddr(dst) < n)
    {
        return lh_memory_std_copy_words(dst, src, n);
    }
    return lh_memory_std_backend_copy(dst, src, n);
}
