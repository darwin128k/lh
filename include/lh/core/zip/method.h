/**
 * @file method.h
 * @brief The compression methods a ZIP member may record.
 *
 * A member's local file header and its central directory record both carry a
 * 16-bit method code. These are the two this library knows: `stored` keeps the
 * bytes as they are, `deflate` holds a raw DEFLATE stream (RFC 1951, without
 * the zlib wrapper). Any other code is a method nothing here decompresses: the
 * container still reports the member, and the decompressing brick refuses it.
 */

#ifndef LH_ZIP_METHOD_H
#define LH_ZIP_METHOD_H

/** @brief Compression method code of a ZIP member. */
typedef enum lh_zip_method
{
    /** Method 0: the member's bytes are stored as they are. */
    lh_zip_method_stored = 0,

    /** Method 8: the member's bytes are a raw DEFLATE stream. */
    lh_zip_method_deflate = 8
} lh_zip_method_t;

#endif /* LH_ZIP_METHOD_H */
