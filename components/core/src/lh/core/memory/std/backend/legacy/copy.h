/**
 * @file copy.h
 * @brief Internal copy backend entry points.
 *
 * The legacy public copy entry validates pointers
 * and uses the original adaptive kernel. The independent backends do not link it.
 */

#ifndef LH_MEMORY_STD_BACKEND_COPY_H
#define LH_MEMORY_STD_BACKEND_COPY_H

#include <lh/core/memory/std.h>

/**
 * @brief Original adaptive copy kernel, used only by the legacy entry.
 * @param dst Destination; the original assertion contract applies.
 * @param src Source; the original assertion contract applies.
 * @param n Number of bytes.
 * @return Pointer one past the destination.
 */
lh_ptr
lh_memory_std_backend_copy(lh_ptr dst, const lh_ptr src, lh_usize_t n);

#endif /* LH_MEMORY_STD_BACKEND_COPY_H */
