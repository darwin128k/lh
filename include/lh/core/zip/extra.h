/**
 * @file extra.h
 * @brief Read the ZIP64 extra field of a ZIP record (::lh_zip_extra_try_read).
 *
 * The fixed part of a ZIP record — a local file header, a central directory
 * record — is followed by the member's name and then by a chain of extra
 * fields: a 16-bit id, a 16-bit size, then that many bytes. A size or an offset
 * above four gigabytes does not fit the 32-bit field of the record, so the
 * record states ::LH_ZIP_SIZE_UNKNOWN there and the real value lives in the
 * extra field with the id ::LH_ZIP_EXTRA_ZIP64_ID, eight bytes per value.
 *
 * This brick reads that one field out of a record's extra field. It takes the
 * three fields the format can defer — uncompressed size, compressed size,
 * offset of the local file header — in the order the format lays them out, and
 * hands out one 64-bit value for each one the caller says the record states as
 * unknown. A field that is not there, a field that is shorter than the values
 * asked for, a chain that breaks, and a value that does not fit ::lh_usize_t
 * are all a failure and not a truncated read: the call reports ::lh_bool_false
 * and writes nothing, so ::LH_ZIP_SIZE_UNKNOWN never survives as a size.
 *
 * The ZIP64 end of central directory record and its locator are not read here.
 *
 * The reader borrows the extra field and writes into values the caller owns;
 * nothing is allocated and nothing is copied out of the extra field.
 */

#ifndef LH_ZIP_EXTRA_H
#define LH_ZIP_EXTRA_H

#include <lh/core/memory/view.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the ZIP64 extra field out of @p extra into the values asked for.
 *
 * The chain of extra fields is walked from its first field, and the first field
 * with the id ::LH_ZIP_EXTRA_ZIP64_ID is the one read; the walk stops there and
 * whatever follows is not examined. Its values come in the order the format
 * fixes — uncompressed size, compressed size, offset of the local file header —
 * one 64-bit little-endian value for each of @p needs_uncompressed_size,
 * @p needs_compressed_size and @p needs_local_offset that is ::lh_bool_true,
 * taken in that order.
 *
 * @param extra Borrowed bytes of a record's extra field; nothing is retained.
 * @param needs_uncompressed_size ::lh_bool_true when the record states
 *        ::LH_ZIP_SIZE_UNKNOWN for the uncompressed size.
 * @param needs_compressed_size ::lh_bool_true when the record states
 *        ::LH_ZIP_SIZE_UNKNOWN for the compressed size.
 * @param needs_local_offset ::lh_bool_true when the record states
 *        ::LH_ZIP_SIZE_UNKNOWN for the offset of the local file header.
 * @param uncompressed_size Receives the uncompressed size, when it was asked for.
 * @param compressed_size Receives the compressed size, when it was asked for.
 * @param local_offset Receives the offset of the local file header, when it was
 *        asked for.
 * @return ::lh_bool_true when every value asked for was read, and when no value
 *         was asked for; ::lh_bool_false when @p extra is not a valid view, the
 *         chain breaks, it holds no field with the id ::LH_ZIP_EXTRA_ZIP64_ID,
 *         that field is shorter than the values asked for, or one of them does
 *         not fit ::lh_usize_t. Only the values that were asked for are written,
 *         and nothing at all is written on failure.
 *
 * @pre None of the arguments is ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p extra, @p uncompressed_size, @p compressed_size or @p local_offset
 *        is ::lh_null.
 */
lh_bool_t
lh_zip_extra_try_read(const lh_memory_view_t *extra,
                      lh_bool_t needs_uncompressed_size, lh_bool_t needs_compressed_size,
                      lh_bool_t needs_local_offset, lh_usize_t *uncompressed_size,
                      lh_usize_t *compressed_size, lh_usize_t *local_offset);

/**
 * @brief Checked form of ::lh_zip_extra_try_read.
 * @copydetails lh_zip_extra_try_read
 * @fails ::lh_runtime_error_code_invalid_range
 *        @p extra does not hold the ZIP64 values that were asked for.
 */
lh_void
lh_zip_extra_read(const lh_memory_view_t *extra,
                  lh_bool_t needs_uncompressed_size, lh_bool_t needs_compressed_size,
                  lh_bool_t needs_local_offset, lh_usize_t *uncompressed_size,
                  lh_usize_t *compressed_size, lh_usize_t *local_offset);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_EXTRA_H */
