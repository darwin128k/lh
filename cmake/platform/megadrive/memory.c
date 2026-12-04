/**
 * @file memory.c
 * @brief The Mega Drive cartridge's C runtime: the memory functions a
 *        freestanding build has no C library for.
 *
 * A cartridge is linked with -nostdlib (cmake/toolchain/m68k-elf.cmake): there
 * is no C library behind it. The compiler still calls the four memory
 * functions by their standard names — for what it cannot inline, such as
 * copying a struct by value or clearing an array — so the target has to
 * supply them, the way an ARM firmware does
 * (cmake/toolchain/cortex-m0.cmake).
 *
 * Each one delegates: the copy is lh's word kernel, the fill is lh's fill,
 * the move is lh's move (it picks the direction that survives an overlap),
 * the compare is lh's compare. The logic is not written twice — it is
 * lh_memory_std_* (src/lh/core/memory/std.c) under the names the compiler
 * expects.
 *
 * The names are the C library's, not lh's: the compiler emits the calls by
 * those names, and a freestanding target is expected to provide them. The
 * prototypes are spelled out here because <string.h> is a hosted header and a
 * freestanding build has none.
 */

#include <stddef.h>

#include <lh/core/byte.h>
#include <lh/core/cast/static.h>
#include <lh/core/memory/std.h>
#include <lh/core/null.h>
#include <lh/core/util/byte/ptr.h>
#include <lh/core/util/ptr.h>

/**
 * @brief Keep a runtime function global for the linker.
 *
 * The cartridge links with LTO, and the plugin takes a definition whose name is
 * a compiler builtin — memcpy, memset — for a local one: the symbol is renamed
 * and the program's own calls to it stay unresolved at link time.
 * ::externally_visible is the attribute for that; ::used keeps the definition
 * even where nothing in this file calls it.
 *
 * GCC and Clang spell it; the cartridge is built with the m68k-elf toolchain,
 * which is one of them.
 */
#define LH_MEGADRIVE_CRT_GLOBAL __attribute__((used, externally_visible))

/**
 * @brief Copy @p n bytes from @p src to @p dst.
 *
 * @param dst Where the bytes go.
 * @param src Where the bytes come from; must not overlap @p dst.
 * @param n   How many bytes to copy.
 *
 * @return @p dst.
 */
LH_MEGADRIVE_CRT_GLOBAL void *
memcpy(void *dst, const void *src, size_t n);

/**
 * @brief Move @p n bytes from @p src to @p dst, overlapping ranges included.
 *
 * @param dst Where the bytes go.
 * @param src Where the bytes come from; may overlap @p dst.
 * @param n   How many bytes to move.
 *
 * @return @p dst.
 */
LH_MEGADRIVE_CRT_GLOBAL void *
memmove(void *dst, const void *src, size_t n);

/**
 * @brief Set @p n bytes at @p dst to @p val.
 *
 * @param dst Where the bytes go.
 * @param val The value every byte takes, its low eight bits.
 * @param n   How many bytes to write.
 *
 * @return @p dst.
 */
LH_MEGADRIVE_CRT_GLOBAL void *
memset(void *dst, int val, size_t n);

/**
 * @brief Compare @p n bytes at @p lhs and @p rhs.
 *
 * @param lhs The first buffer.
 * @param rhs The second buffer.
 * @param n   How many bytes to compare.
 *
 * @return Zero when the bytes match; otherwise the difference of the first
 *         pair that does not, as a signed number.
 */
LH_MEGADRIVE_CRT_GLOBAL int
memcmp(const void *lhs, const void *rhs, size_t n);

void *
memcpy(void *dst, const void *src, size_t n)
{
    lh_memory_std_copy_words(dst, src, lh_cast_static(lh_usize_t, n));
    return dst;
}

void *
memmove(void *dst, const void *src, size_t n)
{
    lh_memory_std_move(dst, src, lh_cast_static(lh_usize_t, n));
    return dst;
}

void *
memset(void *dst, int val, size_t n)
{
    lh_memory_std_set(dst, lh_cast_static(lh_byte_t, val), lh_cast_static(lh_usize_t, n));
    return dst;
}

int
memcmp(const void *lhs, const void *rhs, size_t n)
{
    const lh_ptr diff = lh_memory_std_compare(lhs, rhs, lh_cast_static(lh_usize_t, n));

    if (lh_ptr_is_null(diff))
    {
        return 0;
    }

    const lh_byte_cptr left = lh_ptr_ccast(lh_byte_t, diff);
    const lh_byte_cptr right = lh_ptr_ccast(lh_byte_t, rhs);
    const lh_usize_t offset = lh_ptr_udiff(diff, lhs);

    return lh_cast_static(int, left[0]) - lh_cast_static(int, right[offset]);
}
