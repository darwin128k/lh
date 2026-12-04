/**
 * @file central.c
 * @brief Read one central directory record of a ZIP archive.
 */

#include <lh/core/zip/central.h>
#include <lh/core/assert.h>
#include <lh/core/bit/endian.h>
#include <lh/core/zip/extra.h>
#include <lh/core/zip/format.h>
#include <lh/core/zip/local.h>

lh_bool_t
lh_zip_central_try_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                        lh_usize_t *next)
{
    lh_assert_runtime_ref(archive);
    lh_assert_runtime_ref(entry);
    lh_assert_runtime_ref(next);

    if (!lh_memory_view_is_valid(archive))
    {
        return lh_bool_false;
    }

    const lh_usize_t total = lh_memory_view_get_size(archive);
    if (lh_math_gt(offset, total) ||
        lh_math_lt(lh_math_sub(total, offset), LH_ZIP_CENTRAL_HEADER_SIZE))
    {
        return lh_bool_false;
    }

    const lh_byte_cptr bytes = lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(archive));
    const lh_byte_cptr record = bytes + offset;
    if (lh_math_ne(lh_bit_unpack_le32(record), LH_ZIP_CENTRAL_SIGNATURE))
    {
        return lh_bool_false;
    }

    const lh_u16_t method = lh_bit_unpack_le16(record + LH_ZIP_CENTRAL_METHOD_OFFSET);
    const lh_u32_t crc = lh_bit_unpack_le32(record + LH_ZIP_CENTRAL_CRC_OFFSET);
    const lh_u32_t raw_compressed_size =
        lh_bit_unpack_le32(record + LH_ZIP_CENTRAL_COMPRESSED_SIZE_OFFSET);
    const lh_u32_t raw_uncompressed_size =
        lh_bit_unpack_le32(record + LH_ZIP_CENTRAL_UNCOMPRESSED_SIZE_OFFSET);
    const lh_usize_t name_size = lh_bit_unpack_le16(record + LH_ZIP_CENTRAL_NAME_SIZE_OFFSET);
    const lh_usize_t extra_size = lh_bit_unpack_le16(record + LH_ZIP_CENTRAL_EXTRA_SIZE_OFFSET);
    const lh_usize_t comment_size = lh_bit_unpack_le16(record + LH_ZIP_CENTRAL_COMMENT_SIZE_OFFSET);
    const lh_u32_t raw_local_offset =
        lh_bit_unpack_le32(record + LH_ZIP_CENTRAL_LOCAL_OFFSET_OFFSET);

    const lh_usize_t end = lh_math_add(
        lh_math_add(offset, LH_ZIP_CENTRAL_HEADER_SIZE),
        lh_math_add(lh_math_add(name_size, extra_size), comment_size));
    if (lh_math_gt(end, total))
    {
        return lh_bool_false;
    }

    lh_usize_t compressed_size = lh_cast_static(lh_usize_t, raw_compressed_size);
    lh_usize_t uncompressed_size = lh_cast_static(lh_usize_t, raw_uncompressed_size);
    lh_usize_t local_offset = lh_cast_static(lh_usize_t, raw_local_offset);

    /* A size or an offset this record states as unknown lives in the ZIP64 extra field. */
    const lh_bool_t needs_uncompressed_size = lh_cast_static(
        lh_bool_t, lh_math_eq(raw_uncompressed_size, LH_ZIP_SIZE_UNKNOWN));
    const lh_bool_t needs_compressed_size = lh_cast_static(
        lh_bool_t, lh_math_eq(raw_compressed_size, LH_ZIP_SIZE_UNKNOWN));
    const lh_bool_t needs_local_offset =
        lh_cast_static(lh_bool_t, lh_math_eq(raw_local_offset, LH_ZIP_SIZE_UNKNOWN));

    if (lh_math_ne(needs_uncompressed_size, lh_bool_false) ||
        lh_math_ne(needs_compressed_size, lh_bool_false) ||
        lh_math_ne(needs_local_offset, lh_bool_false))
    {
        const lh_usize_t extra_offset =
            lh_math_add(lh_math_add(offset, LH_ZIP_CENTRAL_HEADER_SIZE), name_size);
        lh_memory_view_t extra;

        lh_memory_view_set(lh_addr_of(extra), bytes + extra_offset, extra_size);

        if (!lh_zip_extra_try_read(lh_addr_of(extra), needs_uncompressed_size,
                                   needs_compressed_size, needs_local_offset,
                                   lh_addr_of(uncompressed_size), lh_addr_of(compressed_size),
                                   lh_addr_of(local_offset)))
        {
            return lh_bool_false;
        }
    }

    /* The record does not hold the data: it starts where the member's local file
       header ends, and this record's size is the authoritative one. */
    lh_zip_entry_t local;
    lh_usize_t data_offset = 0U;
    lh_usize_t local_next = 0U;
    if (!lh_zip_local_try_read(archive, local_offset, lh_addr_of(local), lh_addr_of(data_offset),
                               lh_addr_of(local_next)))
    {
        return lh_bool_false;
    }

    if (lh_math_gt(compressed_size, lh_math_sub(total, data_offset)))
    {
        return lh_bool_false;
    }

    lh_str_view_t name;
    lh_memory_view_t data;

    lh_memory_view_set(lh_addr_of(name), record + LH_ZIP_CENTRAL_HEADER_SIZE, name_size);
    lh_memory_view_set(lh_addr_of(data), bytes + data_offset, compressed_size);

    lh_zip_entry_set(entry, name, method, crc, compressed_size, uncompressed_size, local_offset,
                     data, lh_bool_false);
    *next = end;
    return lh_bool_true;
}

lh_void
lh_zip_central_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                    lh_usize_t *next)
{
    lh_runtime_check_ifn(lh_zip_central_try_read(archive, offset, entry, next),
                         lh_runtime_error_code_invalid_range, "no whole central directory record");
}
