/**
 * @file inflate.h
 * @brief Decompress one member of a ZIP archive into caller-owned bytes.
 *
 * The container hands out the member's raw bytes; this brick turns them into the
 * member's own bytes. A stored member is copied, a deflated member goes through
 * the LH DEFLATE decoder (`lh/core/compress/deflate.h`), and every other method is
 * refused — this brick decompresses, it does not guess.
 *
 * ::lh_zip_inflate_try_data gives the bytes alone. ::lh_zip_inflate_try_entry also
 * checks them against what the archive says about the member: the sizes and the
 * CRC-32 from the record, or from the data descriptor that follows the data when
 * the record has none. Nothing is allocated and no memory is retained: the output
 * buffer belongs to the caller, and it must not overlap the archive.
 *
 * The container (`lh/core/zip.h`) does not depend on this brick, so a build
 * without the compression option still lists and reads stored members.
 */

#ifndef LH_ZIP_INFLATE_H
#define LH_ZIP_INFLATE_H

#include <lh/core/zip/entry.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Decompress the member @p entry holds into @p output.
 *
 * A stored member is copied; a deflated one is decoded as a raw DEFLATE stream,
 * which ends where the stream ends, so a member whose extent is unknown — the
 * sizes are in a data descriptor — is still read. A stored member whose extent is
 * unknown cannot be located and is refused.
 *
 * @param entry Member to decompress; its data view must be valid.
 * @param output Borrowed writable buffer, valid for @p capacity bytes; it must
 *        not overlap the archive the entry points into.
 * @param capacity Number of writable bytes in @p output.
 * @param consumed Receives how many raw member bytes were used, on success.
 * @param written Receives how many bytes were written to @p output, on success.
 * @return ::lh_bool_true on success; ::lh_bool_false for a method this brick does
 *         not know, a stored member of unknown extent, a broken or truncated
 *         DEFLATE stream, or too small an output. @p output may have been written
 *         on failure; both counts are untouched.
 *
 * @pre None of the arguments is ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p entry, @p output, @p consumed or @p written is ::lh_null.
 */
lh_bool_t
lh_zip_inflate_try_data(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                        lh_usize_t *consumed, lh_usize_t *written);

/**
 * @brief Checked form of ::lh_zip_inflate_try_data.
 * @copydetails lh_zip_inflate_try_data
 * @fails ::lh_runtime_error_code_invalid_range
 *        The member could not be decompressed into @p output.
 */
lh_void
lh_zip_inflate_data(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                    lh_usize_t *consumed, lh_usize_t *written);

/**
 * @brief Decompress the member @p entry holds and check it against the archive.
 *
 * Decompresses with ::lh_zip_inflate_try_data, then compares what came out with
 * what the archive records: the compressed size against the raw bytes used, the
 * uncompressed size against the bytes written, and the CRC-32 of those bytes
 * against the recorded one. A member whose sizes and CRC-32 are in a data
 * descriptor is checked against the descriptor that follows its data, which is
 * why this form needs no separate call for it.
 *
 * @param entry Member to decompress; its data view must be valid.
 * @param output Borrowed writable buffer, valid for @p capacity bytes; it must
 *        not overlap the archive the entry points into.
 * @param capacity Number of writable bytes in @p output.
 * @param written Receives how many bytes were written to @p output, on success.
 * @return ::lh_bool_true when the member decompressed and every check passed;
 *         ::lh_bool_false when it did not decompress, when a size or the CRC-32
 *         does not match, or when a member that needs a data descriptor has none
 *         after its data. @p output may have been written on failure; @p written
 *         is untouched.
 *
 * @pre None of the arguments is ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p entry, @p output or @p written is ::lh_null.
 */
lh_bool_t
lh_zip_inflate_try_entry(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                         lh_usize_t *written);

/**
 * @brief Checked form of ::lh_zip_inflate_try_entry.
 * @copydetails lh_zip_inflate_try_entry
 * @fails ::lh_runtime_error_code_invalid_range
 *        The member did not decompress, or it does not match what the archive records.
 */
lh_void
lh_zip_inflate_entry(const lh_zip_entry_t *entry, lh_byte_t *output, lh_usize_t capacity,
                     lh_usize_t *written);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_INFLATE_H */
