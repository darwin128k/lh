/**
 * @file inflate.c
 * @brief Decompress one member of a ZIP archive into caller-owned bytes.
 */

#include <lh/core/zip/inflate.h>
#include <lh/core/assert.h>
#include <lh/core/compress/deflate.h>
#include <lh/core/hash/crc.h>
#include <lh/core/memory/std.h>
#include <lh/core/zip/descriptor.h>

lh_bool_t
lh_zip_inflate_try_data(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                        lh_usize_t *consumed, lh_usize_t *written)
{
    lh_assert_runtime_ref(entry);
    lh_assert_runtime_ref(output);
    lh_assert_runtime_ref(consumed);
    lh_assert_runtime_ref(written);

    const lh_memory_view_t data = lh_zip_entry_get_data(entry);
    if (!lh_memory_view_is_valid(lh_addr_of(data)))
    {
        return lh_bool_false;
    }

    const lh_usize_t size = lh_memory_view_get_size(lh_addr_of(data));
    const lh_byte_cptr bytes =
        lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(lh_addr_of(data)));

    if (lh_zip_entry_is_stored(entry))
    {
        /* A stored member whose sizes are in a data descriptor cannot be located:
           nothing says where its data stops. */
        if (lh_zip_entry_needs_descriptor(entry) || lh_math_gt(size, capacity))
        {
            return lh_bool_false;
        }

        lh_memory_std_copy(output, bytes, size);
        *consumed = size;
        *written = size;
        return lh_bool_true;
    }

    if (lh_zip_entry_is_deflated(entry))
    {
        /* A DEFLATE stream ends where its last block ends, so the member's extent
           does not have to be known. */
        return lh_compress_deflate_try_decode(bytes, size, output, capacity, consumed, written);
    }

    return lh_bool_false;
}

lh_void
lh_zip_inflate_data(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                    lh_usize_t *consumed, lh_usize_t *written)
{
    lh_runtime_check_ifn(lh_zip_inflate_try_data(entry, output, capacity, consumed, written),
                         lh_runtime_error_code_invalid_range, "member does not decompress");
}

lh_bool_t
lh_zip_inflate_try_entry(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                         lh_usize_t *written)
{
    lh_assert_runtime_ref(entry);
    lh_assert_runtime_ref(output);
    lh_assert_runtime_ref(written);

    lh_usize_t consumed = 0U;
    lh_usize_t produced = 0U;
    if (!lh_zip_inflate_try_data(entry, output, capacity, lh_addr_of(consumed),
                                 lh_addr_of(produced)))
    {
        return lh_bool_false;
    }

    lh_u32_t crc = lh_zip_entry_get_crc(entry);
    lh_usize_t compressed_size = lh_zip_entry_get_compressed_size(entry);
    lh_usize_t uncompressed_size = lh_zip_entry_get_uncompressed_size(entry);

    if (lh_zip_entry_needs_descriptor(entry))
    {
        /* The record has no sizes: the descriptor right after the data does. */
        const lh_memory_view_t data = lh_zip_entry_get_data(entry);
        lh_usize_t descriptor_size = 0U;
        if (!lh_zip_descriptor_try_read(lh_addr_of(data), consumed, lh_addr_of(crc),
                                        lh_addr_of(compressed_size), lh_addr_of(uncompressed_size),
                                        lh_addr_of(descriptor_size)))
        {
            return lh_bool_false;
        }
    }

    if (lh_math_ne(consumed, compressed_size) || lh_math_ne(produced, uncompressed_size) ||
        lh_math_ne(lh_hash_crc32(output, produced), crc))
    {
        return lh_bool_false;
    }

    *written = produced;
    return lh_bool_true;
}

lh_void
lh_zip_inflate_entry(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                     lh_usize_t *written)
{
    lh_runtime_check_ifn(lh_zip_inflate_try_entry(entry, output, capacity, written),
                         lh_runtime_error_code_invalid_range,
                         "member does not decompress or does not match the archive");
}
