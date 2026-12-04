/**
 * @file descriptor.h
 * @brief The data descriptor a ZIP member may carry after its data.
 *
 * A writer that streams a member does not know its sizes or its CRC-32 before
 * the data is out, so it sets bit 3 of the general purpose flags, leaves those
 * three fields zero in the local file header and writes them after the data: a
 * data descriptor, optionally preceded by its own four-byte signature.
 *
 * ::lh_zip_descriptor_try_read reads one out of borrowed bytes. It is the reader
 * for the case the container cannot resolve by itself: ::lh_zip_t hands the
 * member out with ::lh_zip_entry_needs_descriptor, and whoever knows where the
 * data ended — ::lh_zip_inflate_try_entry, which decoded the stream — asks this
 * brick for the values.
 */

#ifndef LH_ZIP_DESCRIPTOR_H
#define LH_ZIP_DESCRIPTOR_H

#include <lh/core/memory/view.h>

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Read the data descriptor that starts at @p offset of @p data.
 *
 * Both shapes are accepted: the descriptor with its signature in front, and the
 * bare twelve bytes an older writer leaves. The four bytes at @p offset decide
 * which one it is, so a bare descriptor whose CRC-32 happens to equal the
 * signature is read as a signed one.
 *
 * @param data Borrowed bytes that hold the descriptor; nothing is retained.
 * @param offset Where the descriptor starts, in bytes from the begin of @p data.
 * @param crc Receives the CRC-32 of the uncompressed member on success.
 * @param compressed_size Receives the compressed size on success.
 * @param uncompressed_size Receives the uncompressed size on success.
 * @param size Receives how many bytes the descriptor occupies, on success.
 * @return ::lh_bool_true when a whole descriptor was read; ::lh_bool_false when
 *         @p data is not a valid view, @p offset is past its end, or fewer bytes
 *         than a descriptor needs are left. Every output is untouched on failure.
 *
 * @pre None of the arguments is ::lh_null.
 *
 * @fails ::lh_runtime_error_code_null_pointer
 *        @p data, @p crc, @p compressed_size, @p uncompressed_size or @p size is
 *        ::lh_null.
 */
lh_bool_t
lh_zip_descriptor_try_read(const lh_memory_view_t *data, lh_usize_t offset, lh_u32_t *crc,
                           lh_usize_t *compressed_size, lh_usize_t *uncompressed_size,
                           lh_usize_t *size);

/**
 * @brief Checked form of ::lh_zip_descriptor_try_read.
 * @copydetails lh_zip_descriptor_try_read
 * @fails ::lh_runtime_error_code_invalid_range
 *        @p data holds no whole data descriptor at @p offset.
 */
lh_void
lh_zip_descriptor_read(const lh_memory_view_t *data, lh_usize_t offset, lh_u32_t *crc,
                       lh_usize_t *compressed_size, lh_usize_t *uncompressed_size,
                       lh_usize_t *size);

LH_COMPILER_EXTERN_C_END

#endif /* LH_ZIP_DESCRIPTOR_H */
