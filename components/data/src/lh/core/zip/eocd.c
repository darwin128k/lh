/**
 * @file eocd.c
 * @brief The end of central directory record of a ZIP archive.
 */

#include <lh/core/zip/eocd.h>
#include <lh/core/assert.h>
#include <lh/core/bit/endian.h>
#include <lh/core/memory/std.h>
#include <lh/core/util/array/ptr.h>
#include <lh/core/zip/format.h>

/* The four signature bytes of an end of central directory record, low byte first. */
static const lh_byte_t m_zip_eocd_signature[] = {0x50U, 0x4BU, 0x05U, 0x06U};

/* -- accessors: level 1 ---------------------------------------------------- */

lh_usize_t
lh_zip_eocd_get_offset(const lh_zip_eocd_t *self)
{
    lh_assert_runtime_ref(self);
    return self->offset;
}

lh_void
lh_zip_eocd_set_offset(lh_zip_eocd_t *self, lh_usize_t offset)
{
    lh_assert_runtime_ref(self);
    self->offset = offset;
}

lh_u16_t
lh_zip_eocd_get_entries(const lh_zip_eocd_t *self)
{
    lh_assert_runtime_ref(self);
    return self->entries;
}

lh_void
lh_zip_eocd_set_entries(lh_zip_eocd_t *self, lh_u16_t entries)
{
    lh_assert_runtime_ref(self);
    self->entries = entries;
}

lh_u32_t
lh_zip_eocd_get_directory_size(const lh_zip_eocd_t *self)
{
    lh_assert_runtime_ref(self);
    return self->directory_size;
}

lh_void
lh_zip_eocd_set_directory_size(lh_zip_eocd_t *self, lh_u32_t directory_size)
{
    lh_assert_runtime_ref(self);
    self->directory_size = directory_size;
}

lh_u32_t
lh_zip_eocd_get_directory_offset(const lh_zip_eocd_t *self)
{
    lh_assert_runtime_ref(self);
    return self->directory_offset;
}

lh_void
lh_zip_eocd_set_directory_offset(lh_zip_eocd_t *self, lh_u32_t directory_offset)
{
    lh_assert_runtime_ref(self);
    self->directory_offset = directory_offset;
}

/* -- accessors: level 2 ---------------------------------------------------- */

lh_void
lh_zip_eocd_set(lh_zip_eocd_t *self, lh_usize_t offset, lh_u16_t entries, lh_u32_t directory_size,
                lh_u32_t directory_offset)
{
    lh_zip_eocd_set_offset(self, offset);
    lh_zip_eocd_set_entries(self, entries);
    lh_zip_eocd_set_directory_size(self, directory_size);
    lh_zip_eocd_set_directory_offset(self, directory_offset);
}

/* -- reading --------------------------------------------------------------- */

lh_bool_t
lh_zip_eocd_try_find(const lh_memory_view_t *archive, lh_zip_eocd_t *self)
{
    lh_assert_runtime_ref(archive);
    lh_assert_runtime_ref(self);

    if (!lh_memory_view_is_valid(archive))
    {
        return lh_bool_false;
    }

    const lh_usize_t size = lh_memory_view_get_size(archive);
    if (lh_math_lt(size, LH_ZIP_EOCD_SIZE))
    {
        return lh_bool_false;
    }

    const lh_byte_cptr bytes = lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(archive));

    /* The record is the last thing in the archive, so the candidates are taken
       from the end. A candidate whose comment length does not cover exactly the
       bytes after it is the same four bytes inside data or inside a comment. */
    /* A candidate must fit all fixed record bytes before any field is read. */
    lh_usize_t end = size - LH_ZIP_EOCD_SIZE + lh_array_ptr_get_size(m_zip_eocd_signature);
    for (;;)
    {
        const lh_ptr found = lh_memory_std_rfind(bytes, end, m_zip_eocd_signature,
                                                 lh_array_ptr_get_size(m_zip_eocd_signature));
        if (lh_ptr_is_null(found))
        {
            return lh_bool_false;
        }

        const lh_usize_t offset = lh_ptr_udiff(found, bytes);
        const lh_byte_cptr record = bytes + offset;
        const lh_usize_t comment = lh_bit_unpack_le16(record + LH_ZIP_EOCD_COMMENT_SIZE_OFFSET);
        if (lh_math_eq(comment, size - offset - LH_ZIP_EOCD_SIZE))
        {
            lh_zip_eocd_set(self, offset, lh_bit_unpack_le16(record + LH_ZIP_EOCD_ENTRIES_OFFSET),
                            lh_bit_unpack_le32(record + LH_ZIP_EOCD_DIRECTORY_SIZE_OFFSET),
                            lh_bit_unpack_le32(record + LH_ZIP_EOCD_DIRECTORY_OFFSET_OFFSET));
            return lh_bool_true;
        }

        end = offset;
    }
}

lh_void
lh_zip_eocd_find(const lh_memory_view_t *archive, lh_zip_eocd_t *self)
{
    lh_runtime_check_ifn(lh_zip_eocd_try_find(archive, self), lh_runtime_error_code_invalid_range,
                         "no end of central directory record");
}
