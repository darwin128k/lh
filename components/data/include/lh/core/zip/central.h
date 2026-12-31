/**
 * @file central.h
 * @brief Read one central directory record of a ZIP archive (::lh_zip_central_try_read).
 *
 * A complete archive ends with a central directory: one record per member, with
 * the name, the method, the sizes, the CRC-32 and the offset of the member's
 * local file header. The record does not hold the data, so the reader resolves
 * where the member's bytes start through that local file header.
 *
 * A central directory record always carries the sizes and the CRC-32, even for a
 * member whose local file header defers them to a data descriptor, so the entry
 * this reader hands out never needs one. The reader borrows the archive and fills
 * an entry the caller owns; nothing is allocated and nothing is copied out of the
 * archive.
 */

#ifndef LH_ZIP_CENTRAL_H
#define LH_ZIP_CENTRAL_H

#include <lh/core/zip/entry.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the central directory record at @p offset of @p archive into @p entry.
 *
 * The entry's name and data are views into @p archive, so @p archive must
 * outlive the entry. The data view is the member's `compressed_size` bytes as
 * this record states them, starting where the member's local file header ends.
 *
 * A size, or the offset of the member's local file header, that this record
 * states as ::LH_ZIP_SIZE_UNKNOWN is read from its ZIP64 extra field
 * (::lh_zip_extra_try_read): a record that defers a value its extra field does
 * not hold is a failure, not a member with a `0xFFFFFFFF` size or offset.
 *
 * @param archive Borrowed archive bytes; nothing is retained.
 * @param offset Where the record starts, in bytes from the begin of @p archive.
 * @param entry Receives the member on success, and is left untouched on failure.
 * @param next Receives where the next central directory record starts, on success.
 * @return ::lh_bool_true when a whole member was read; ::lh_bool_false when
 *         @p archive is not a valid view, @p offset holds no central directory
 *         record, the record runs past the archive, the extra field does not hold
 *         a value this record states as unknown, the member's local file header
 *         is missing or broken, or the member's data does not fit. @p entry and
 *         @p next are untouched on failure.
 *
 * @pre None of the arguments is ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p archive, @p entry or @p next is ::lh_null.
 */
lh_bool_t
lh_zip_central_try_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                        lh_usize_t *next);

/**
 * @brief Checked form of ::lh_zip_central_try_read.
 * @copydetails lh_zip_central_try_read
 * @fails ::lh_runtime_error_code_invalid_range
 *        @p archive holds no whole central directory record at @p offset.
 */
lh_void
lh_zip_central_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                    lh_usize_t *next);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_CENTRAL_H */
