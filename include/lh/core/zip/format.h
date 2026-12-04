/**
 * @file format.h
 * @brief Fixed signatures, sizes and field offsets of the ZIP record format.
 *
 * A ZIP archive is a chain of records, each opening with a four-byte
 * little-endian signature, and every number inside them is little endian too.
 * This header names those numbers once: the readers under `lh/core/zip/` check
 * the signatures and read their fields from here, and a caller that looks at a
 * record itself — a data descriptor, a header it does not parse — finds the
 * offsets here as well.
 *
 * The ZIP64 extra field of a record is read: a size or an offset that the record
 * states as ::LH_ZIP_SIZE_UNKNOWN is taken from the extra field with the id
 * ::LH_ZIP_EXTRA_ZIP64_ID, eight bytes per value, in the order the format fixes
 * — uncompressed size, compressed size, offset of the local file header.
 *
 * The ZIP64 end of central directory record (`PK\6\6`) and its locator
 * (`PK\6\7`) are not read. An archive whose central directory exists only in
 * that form cannot be opened through its central directory: the classic end of
 * central directory record states ::LH_ZIP_SIZE_UNKNOWN for the directory
 * itself, and nothing here resolves that. Such an archive is still readable by
 * walking its local file headers, for as long as they are whole and no member
 * defers its sizes to a data descriptor.
 */

#ifndef LH_ZIP_FORMAT_H
#define LH_ZIP_FORMAT_H

/* -- signatures ------------------------------------------------------------ */

/** Signature of a local file header: `PK\3\4` read as a little-endian value. */
#define LH_ZIP_LOCAL_SIGNATURE 0x04034B50U

/** Signature of a central directory record: `PK\1\2`. */
#define LH_ZIP_CENTRAL_SIGNATURE 0x02014B50U

/** Signature of the end of central directory record: `PK\5\6`. */
#define LH_ZIP_EOCD_SIGNATURE 0x06054B50U

/** Optional signature in front of a data descriptor: `PK\7\8`. */
#define LH_ZIP_DESCRIPTOR_SIGNATURE 0x08074B50U

/* -- record sizes ---------------------------------------------------------- */

/** Size of the fixed part of a local file header, before the name. */
#define LH_ZIP_LOCAL_HEADER_SIZE 30U

/** Size of the fixed part of a central directory record, before the name. */
#define LH_ZIP_CENTRAL_HEADER_SIZE 46U

/** Size of the fixed part of an end of central directory record. */
#define LH_ZIP_EOCD_SIZE 22U

/** Size of a data descriptor without its optional signature. */
#define LH_ZIP_DESCRIPTOR_SIZE 12U

/** Size of the optional signature in front of a data descriptor. */
#define LH_ZIP_DESCRIPTOR_SIGNATURE_SIZE 4U

/* -- local file header fields ---------------------------------------------- */

/** Offset of the general purpose bit flags, 16 bits. */
#define LH_ZIP_LOCAL_FLAGS_OFFSET 6U

/** Offset of the compression method, 16 bits. */
#define LH_ZIP_LOCAL_METHOD_OFFSET 8U

/** Offset of the CRC-32 of the uncompressed member, 32 bits. */
#define LH_ZIP_LOCAL_CRC_OFFSET 14U

/** Offset of the compressed size, 32 bits; zero when a data descriptor follows. */
#define LH_ZIP_LOCAL_COMPRESSED_SIZE_OFFSET 18U

/** Offset of the uncompressed size, 32 bits; zero when a data descriptor follows. */
#define LH_ZIP_LOCAL_UNCOMPRESSED_SIZE_OFFSET 22U

/** Offset of the length of the member name, 16 bits. */
#define LH_ZIP_LOCAL_NAME_SIZE_OFFSET 26U

/** Offset of the length of the extra field, 16 bits. */
#define LH_ZIP_LOCAL_EXTRA_SIZE_OFFSET 28U

/* -- central directory record fields --------------------------------------- */

/** Offset of the compression method, 16 bits. */
#define LH_ZIP_CENTRAL_METHOD_OFFSET 10U

/** Offset of the CRC-32 of the uncompressed member, 32 bits. */
#define LH_ZIP_CENTRAL_CRC_OFFSET 16U

/** Offset of the compressed size, 32 bits. */
#define LH_ZIP_CENTRAL_COMPRESSED_SIZE_OFFSET 20U

/** Offset of the uncompressed size, 32 bits. */
#define LH_ZIP_CENTRAL_UNCOMPRESSED_SIZE_OFFSET 24U

/** Offset of the length of the member name, 16 bits. */
#define LH_ZIP_CENTRAL_NAME_SIZE_OFFSET 28U

/** Offset of the length of the extra field, 16 bits. */
#define LH_ZIP_CENTRAL_EXTRA_SIZE_OFFSET 30U

/** Offset of the length of the record comment, 16 bits. */
#define LH_ZIP_CENTRAL_COMMENT_SIZE_OFFSET 32U

/** Offset of the member's local file header, 32 bits, from the archive start. */
#define LH_ZIP_CENTRAL_LOCAL_OFFSET_OFFSET 42U

/* -- end of central directory record fields -------------------------------- */

/** Offset of the number of central directory records, 16 bits. */
#define LH_ZIP_EOCD_ENTRIES_OFFSET 10U

/** Offset of the size of the central directory, 32 bits. */
#define LH_ZIP_EOCD_DIRECTORY_SIZE_OFFSET 12U

/** Offset of the central directory, 32 bits, from the archive start. */
#define LH_ZIP_EOCD_DIRECTORY_OFFSET_OFFSET 16U

/** Offset of the length of the archive comment, 16 bits. */
#define LH_ZIP_EOCD_COMMENT_SIZE_OFFSET 20U

/* -- data descriptor fields ------------------------------------------------ */

/** Offset of the CRC-32 of the uncompressed member, 32 bits. */
#define LH_ZIP_DESCRIPTOR_CRC_OFFSET 0U

/** Offset of the compressed size, 32 bits. */
#define LH_ZIP_DESCRIPTOR_COMPRESSED_SIZE_OFFSET 4U

/** Offset of the uncompressed size, 32 bits. */
#define LH_ZIP_DESCRIPTOR_UNCOMPRESSED_SIZE_OFFSET 8U

/* -- extra fields ---------------------------------------------------------- */

/** Value a 32-bit size or offset field holds when the real one is in a ZIP64 extra field. */
#define LH_ZIP_SIZE_UNKNOWN 0xFFFFFFFFU

/** Size of the header of one extra field: a 16-bit id and a 16-bit size. */
#define LH_ZIP_EXTRA_HEADER_SIZE 4U

/** Id of the ZIP64 extra field. */
#define LH_ZIP_EXTRA_ZIP64_ID 0x0001U

/** Size of one 64-bit value inside the ZIP64 extra field. */
#define LH_ZIP_ZIP64_FIELD_SIZE 8U

/* -- general purpose bit flags --------------------------------------------- */

/**
 * @brief Bit 3 of the general purpose flags: the sizes and the CRC-32 are not
 *        in the local file header, they follow the data in a data descriptor.
 */
#define LH_ZIP_FLAG_DATA_DESCRIPTOR 0x0008U

#endif /* LH_ZIP_FORMAT_H */
