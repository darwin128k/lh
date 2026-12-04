/**
 * @file local.c
 * @brief Read one local file header of a ZIP archive.
 */

#include <lh/core/zip/local.h>
#include <lh/core/assert.h>
#include <lh/core/bit/endian.h>
#include <lh/core/zip/extra.h>
#include <lh/core/zip/format.h>

lh_bool_t
lh_zip_local_try_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                      lh_usize_t *data_offset, lh_usize_t *next)
{
    lh_assert_runtime_ref(archive);
    lh_assert_runtime_ref(entry);
    lh_assert_runtime_ref(data_offset);
    lh_assert_runtime_ref(next);

    if (!lh_memory_view_is_valid(archive))
    {
        return lh_bool_false;
    }

    const lh_usize_t total = lh_memory_view_get_size(archive);
    if (lh_math_gt(offset, total) ||
        lh_math_lt(lh_math_sub(total, offset), LH_ZIP_LOCAL_HEADER_SIZE))
    {
        return lh_bool_false;
    }

    const lh_byte_cptr bytes = lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(archive));
    const lh_byte_cptr header = bytes + offset;
    if (lh_math_ne(lh_bit_unpack_le32(header), LH_ZIP_LOCAL_SIGNATURE))
    {
        return lh_bool_false;
    }

    const lh_u16_t flags = lh_bit_unpack_le16(header + LH_ZIP_LOCAL_FLAGS_OFFSET);
    const lh_u16_t method = lh_bit_unpack_le16(header + LH_ZIP_LOCAL_METHOD_OFFSET);
    const lh_u32_t crc = lh_bit_unpack_le32(header + LH_ZIP_LOCAL_CRC_OFFSET);
    const lh_u32_t raw_compressed_size =
        lh_bit_unpack_le32(header + LH_ZIP_LOCAL_COMPRESSED_SIZE_OFFSET);
    const lh_u32_t raw_uncompressed_size =
        lh_bit_unpack_le32(header + LH_ZIP_LOCAL_UNCOMPRESSED_SIZE_OFFSET);
    const lh_usize_t name_size = lh_bit_unpack_le16(header + LH_ZIP_LOCAL_NAME_SIZE_OFFSET);
    const lh_usize_t extra_size = lh_bit_unpack_le16(header + LH_ZIP_LOCAL_EXTRA_SIZE_OFFSET);

    const lh_usize_t name_offset = lh_math_add(offset, LH_ZIP_LOCAL_HEADER_SIZE);
    const lh_usize_t start = lh_math_add(name_offset, lh_math_add(name_size, extra_size));
    if (lh_math_gt(start, total))
    {
        return lh_bool_false;
    }

    /* Bit 3 of the general purpose flags: the sizes and the CRC-32 are not in this
       header, they follow the data, so nothing here says where the member ends. */
    const lh_bool_t needs_descriptor = lh_cast_static(
        lh_bool_t, !lh_math_is_zero(lh_bit_and(flags, LH_ZIP_FLAG_DATA_DESCRIPTOR)));

    lh_usize_t compressed_size = lh_cast_static(lh_usize_t, raw_compressed_size);
    lh_usize_t uncompressed_size = lh_cast_static(lh_usize_t, raw_uncompressed_size);
    lh_usize_t end = total;

    if (lh_math_eq(needs_descriptor, lh_bool_false))
    {
        /* A size this header states as unknown lives in the ZIP64 extra field. */
        const lh_bool_t needs_uncompressed_size = lh_cast_static(
            lh_bool_t, lh_math_eq(raw_uncompressed_size, LH_ZIP_SIZE_UNKNOWN));
        const lh_bool_t needs_compressed_size = lh_cast_static(
            lh_bool_t, lh_math_eq(raw_compressed_size, LH_ZIP_SIZE_UNKNOWN));

        if (lh_math_ne(needs_uncompressed_size, lh_bool_false) ||
            lh_math_ne(needs_compressed_size, lh_bool_false))
        {
            const lh_usize_t extra_offset = lh_math_add(name_offset, name_size);
            lh_memory_view_t extra;
            lh_usize_t deferred_local_offset = 0U; /* a local file header defers no offset */

            lh_memory_view_set(lh_addr_of(extra), bytes + extra_offset, extra_size);

            if (!lh_zip_extra_try_read(lh_addr_of(extra), needs_uncompressed_size,
                                       needs_compressed_size, lh_bool_false,
                                       lh_addr_of(uncompressed_size),
                                       lh_addr_of(compressed_size),
                                       lh_addr_of(deferred_local_offset)))
            {
                return lh_bool_false;
            }
        }

        if (lh_math_gt(compressed_size, lh_math_sub(total, start)))
        {
            return lh_bool_false;
        }
        end = lh_math_add(start, compressed_size);
    }

    lh_str_view_t name;
    lh_memory_view_t data;

    lh_memory_view_set(lh_addr_of(name), header + LH_ZIP_LOCAL_HEADER_SIZE, name_size);
    lh_memory_view_set(lh_addr_of(data), bytes + start, lh_math_sub(end, start));

    lh_zip_entry_set(entry, name, method, crc, compressed_size, uncompressed_size, offset, data,
                     needs_descriptor);
    *data_offset = start;
    *next = end;
    return lh_bool_true;
}

lh_void
lh_zip_local_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                  lh_usize_t *data_offset, lh_usize_t *next)
{
    lh_runtime_check_ifn(lh_zip_local_try_read(archive, offset, entry, data_offset, next),
                         lh_runtime_error_code_invalid_range, "no whole local file header");
}
