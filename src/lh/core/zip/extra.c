/**
 * @file extra.c
 * @brief Read the ZIP64 extra field of a ZIP record.
 */

#include <lh/core/zip/extra.h>
#include <lh/core/assert.h>
#include <lh/core/bit/endian.h>
#include <lh/core/size/limits.h>
#include <lh/core/util/array/ptr.h>
#include <lh/core/zip/format.h>

lh_bool_t
lh_zip_extra_try_read(const lh_memory_view_t *extra,
                      lh_bool_t needs_uncompressed_size, lh_bool_t needs_compressed_size,
                      lh_bool_t needs_local_offset, lh_usize_t *uncompressed_size,
                      lh_usize_t *compressed_size, lh_usize_t *local_offset)
{
    lh_assert_runtime_ref(extra);
    lh_assert_runtime_ref(uncompressed_size);
    lh_assert_runtime_ref(compressed_size);
    lh_assert_runtime_ref(local_offset);

    if (!lh_memory_view_is_valid(extra))
    {
        return lh_bool_false;
    }

    /* No field of the record says that its value lives here: there is nothing to read. */
    if (lh_math_eq(needs_uncompressed_size, lh_bool_false) &&
        lh_math_eq(needs_compressed_size, lh_bool_false) &&
        lh_math_eq(needs_local_offset, lh_bool_false))
    {
        return lh_bool_true;
    }

    const lh_usize_t total = lh_memory_view_get_size(extra);
    const lh_byte_cptr bytes = lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(extra));

    lh_usize_t position = 0U;
    while (lh_math_lt(position, total))
    {
        /* A chain that stops in the middle of a header, or a field that runs past
           the end of the extra field, says nothing about what follows it. */
        if (lh_math_lt(lh_math_sub(total, position), LH_ZIP_EXTRA_HEADER_SIZE))
        {
            return lh_bool_false;
        }

        const lh_byte_cptr field = bytes + position;
        const lh_usize_t id = lh_bit_unpack_le16(field);
        const lh_usize_t field_size = lh_bit_unpack_le16(field + 2U);
        const lh_usize_t payload = lh_math_add(position, LH_ZIP_EXTRA_HEADER_SIZE);

        if (lh_math_lt(lh_math_sub(total, payload), field_size))
        {
            return lh_bool_false;
        }

        if (lh_math_ne(id, LH_ZIP_EXTRA_ZIP64_ID))
        {
            position = lh_math_add(payload, field_size);
            continue;
        }

        /* One value per deferred field, in the order the format fixes; a field the
           record does not defer is skipped, so every value lands in its own slot. */
        const lh_bool_t needed[] = {needs_uncompressed_size, needs_compressed_size,
                                    needs_local_offset};
        lh_usize_t *const targets[] = {uncompressed_size, compressed_size, local_offset};
        lh_usize_t values[lh_array_ptr_get_size(targets)] = {0U, 0U, 0U};
        lh_usize_t taken = 0U;

        for (lh_usize_t i = 0U; lh_math_lt(i, lh_array_ptr_get_size(targets));
             i = lh_math_add_one(i))
        {
            if (lh_math_eq(needed[i], lh_bool_false))
            {
                continue;
            }
            if (lh_math_lt(lh_math_sub(field_size, taken), LH_ZIP_ZIP64_FIELD_SIZE))
            {
                return lh_bool_false;
            }

            const lh_u64_t value = lh_bit_unpack_le64(field + LH_ZIP_EXTRA_HEADER_SIZE + taken);
            if (lh_math_gt(value, LH_USIZE_T_MAX))
            {
                return lh_bool_false;
            }

            values[i] = lh_cast_static(lh_usize_t, value);
            taken = lh_math_add(taken, LH_ZIP_ZIP64_FIELD_SIZE);
        }

        /* Nothing is written before every value asked for is known to be there. */
        for (lh_usize_t i = 0U; lh_math_lt(i, lh_array_ptr_get_size(targets));
             i = lh_math_add_one(i))
        {
            if (lh_math_ne(needed[i], lh_bool_false))
            {
                *targets[i] = values[i];
            }
        }
        return lh_bool_true;
    }

    return lh_bool_false;
}

lh_void
lh_zip_extra_read(const lh_memory_view_t *extra,
                  lh_bool_t needs_uncompressed_size, lh_bool_t needs_compressed_size,
                  lh_bool_t needs_local_offset, lh_usize_t *uncompressed_size,
                  lh_usize_t *compressed_size, lh_usize_t *local_offset)
{
    lh_runtime_check_ifn(lh_zip_extra_try_read(extra, needs_uncompressed_size,
                                               needs_compressed_size, needs_local_offset,
                                               uncompressed_size, compressed_size,
                                               local_offset),
                         lh_runtime_error_code_invalid_range,
                         "no ZIP64 extra field for the values asked for");
}
