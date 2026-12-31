/**
 * @file local.h
 * @brief Read one local file header of a ZIP archive (::lh_zip_local_try_read).
 *
 * A local file header stands in front of every member's data: 30 fixed bytes,
 * then the member's name, then an extra field. It carries everything the
 * container needs to hand out a member — name, method, sizes, CRC-32 — which is
 * why an archive whose central directory is missing, or was never written, can
 * still be listed and read by walking these headers one after another.
 *
 * The reader borrows the archive and fills an entry the caller owns; nothing is
 * allocated and nothing is copied out of the archive.
 */

#ifndef LH_ZIP_LOCAL_H
#define LH_ZIP_LOCAL_H

#include <lh/core/zip/entry.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the local file header at @p offset of @p archive into @p entry.
 *
 * The entry's name and data are views into @p archive, so @p archive must
 * outlive the entry. The data view is the member's `compressed_size` bytes; when
 * the header's general purpose bit 3 says that the sizes and the CRC-32 follow
 * the data in a data descriptor, the extent is unknown and the view runs from
 * the member's data to the end of the archive.
 *
 * A size this header states as ::LH_ZIP_SIZE_UNKNOWN is read from its ZIP64 extra
 * field (::lh_zip_extra_try_read): a header that defers a size its extra field
 * does not hold is a failure, not a member with a `0xFFFFFFFF` size. When bit 3
 * says that the sizes follow the data, nothing is read from the extra field.
 *
 * @param archive Borrowed archive bytes; nothing is retained.
 * @param offset Where the header starts, in bytes from the begin of @p archive.
 * @param entry Receives the member on success, and is left untouched on failure.
 * @param data_offset Receives where the member's data starts, on success.
 * @param next Receives where the next local file header starts, on success; the
 *        end of the archive when the member needs a data descriptor, because its
 *        extent is unknown.
 * @return ::lh_bool_true when a whole member was read; ::lh_bool_false when
 *         @p archive is not a valid view, @p offset holds no local file header,
 *         the name or the extra field runs past the archive, the extra field does
 *         not hold a size this header states as unknown, or the member's data
 *         does. @p entry and both offsets are untouched on failure.
 *
 * @pre None of the arguments is ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p archive, @p entry, @p data_offset or @p next is ::lh_null.
 */
lh_bool_t
lh_zip_local_try_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                      lh_usize_t *data_offset, lh_usize_t *next);

/**
 * @brief Checked form of ::lh_zip_local_try_read.
 * @copydetails lh_zip_local_try_read
 * @fails ::lh_runtime_error_code_invalid_range
 *        @p archive holds no whole local file header at @p offset.
 */
lh_void
lh_zip_local_read(const lh_memory_view_t *archive, lh_usize_t offset, lh_zip_entry_t *entry,
                  lh_usize_t *data_offset, lh_usize_t *next);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_LOCAL_H */
