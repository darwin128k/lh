/**
 * @file descriptor.c
 * @brief The data descriptor a ZIP member may carry after its data.
 */

#include <lh/core/zip/descriptor.h>
#include <lh/core/assert.h>
#include <lh/core/bit/endian.h>
#include <lh/core/zip/format.h>

lh_bool_t
lh_zip_descriptor_try_read(const lh_memory_view_t *data, lh_usize_t offset, lh_u32_t *crc,
                           lh_usize_t *compressed_size, lh_usize_t *uncompressed_size,
                           lh_usize_t *size)
{
    lh_assert_runtime_ref(data);
    lh_assert_runtime_ref(crc);
    lh_assert_runtime_ref(compressed_size);
    lh_assert_runtime_ref(uncompressed_size);
    lh_assert_runtime_ref(size);

    if (!lh_memory_view_is_valid(data))
    {
        return lh_bool_false;
    }

    const lh_usize_t total = lh_memory_view_get_size(data);
    if (lh_math_gt(offset, total))
    {
        return lh_bool_false;
    }

    const lh_byte_cptr bytes = lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(data));

    /* The signature is optional: the bytes at the offset say which shape it is. */
    lh_usize_t at = offset;
    lh_usize_t consumed = LH_ZIP_DESCRIPTOR_SIZE;
    if (lh_math_ge(lh_math_sub(total, offset), LH_ZIP_DESCRIPTOR_SIZE) &&
        lh_math_eq(lh_bit_unpack_le32(bytes + offset), LH_ZIP_DESCRIPTOR_SIGNATURE))
    {
        at = lh_math_add(offset, LH_ZIP_DESCRIPTOR_SIGNATURE_SIZE);
        consumed = lh_math_add(LH_ZIP_DESCRIPTOR_SIGNATURE_SIZE, LH_ZIP_DESCRIPTOR_SIZE);
    }

    if (lh_math_lt(lh_math_sub(total, at), LH_ZIP_DESCRIPTOR_SIZE))
    {
        return lh_bool_false;
    }

    const lh_byte_cptr record = bytes + at;

    *crc = lh_bit_unpack_le32(record + LH_ZIP_DESCRIPTOR_CRC_OFFSET);
    *compressed_size = lh_bit_unpack_le32(record + LH_ZIP_DESCRIPTOR_COMPRESSED_SIZE_OFFSET);
    *uncompressed_size = lh_bit_unpack_le32(record + LH_ZIP_DESCRIPTOR_UNCOMPRESSED_SIZE_OFFSET);
    *size = consumed;
    return lh_bool_true;
}

lh_void
lh_zip_descriptor_read(const lh_memory_view_t *data, lh_usize_t offset, lh_u32_t *crc,
                       lh_usize_t *compressed_size, lh_usize_t *uncompressed_size, lh_usize_t *size)
{
    lh_runtime_check_ifn(
        lh_zip_descriptor_try_read(data, offset, crc, compressed_size, uncompressed_size, size),
        lh_runtime_error_code_invalid_range, "no whole data descriptor");
}
