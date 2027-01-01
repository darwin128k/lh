/**
 * @file archive.h
 * @brief A ZIP archive put together record by record: `lh_test_zip_*`.
 *
 * The readers under `lh/core/zip/` borrow archive bytes, so a test that reads a
 * member needs an archive to read it from. Every number goes in little endian,
 * the way the format fixes it. The bytes are written as the format says and not
 * through LH, so a reader that reads them wrong is caught by the tests that use this.
 */

#ifndef LH_TEST_CORE_ZIP_ARCHIVE_H
#define LH_TEST_CORE_ZIP_ARCHIVE_H

#include <lh/test/block.h>
#include <lh/test/core/zip/member.h>

/** @brief CRC-32 of the bytes of ::lh_test_zip_first. */
#define LH_TEST_ZIP_FIRST_CRC 0xCBF43926U

/** @brief CRC-32 of the bytes of ::lh_test_zip_second. */
#define LH_TEST_ZIP_SECOND_CRC 0x3610A686U

/** @brief Member `a.txt` with the bytes `123456789`. */
extern const lh_test_zip_member_t lh_test_zip_first;

/** @brief Member `dir/b.bin` with the bytes `hello`. */
extern const lh_test_zip_member_t lh_test_zip_second;

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Add a 16-bit number. */
lh_void
lh_test_zip_put16(lh_test_block_t *out, lh_u16_t value);

/** @brief Add a 32-bit number. */
lh_void
lh_test_zip_put32(lh_test_block_t *out, lh_u32_t value);

/** @brief Add a 64-bit number. */
lh_void
lh_test_zip_put64(lh_test_block_t *out, lh_u64_t value);

/** @brief Add an extra field: its id, its size and then @p payload. */
lh_void
lh_test_zip_append_extra(lh_test_block_t *out, lh_u16_t id, const lh_test_block_t *payload);

/** @brief A ZIP64 extra field of the @p count values a record defers, in the order of the format. */
lh_test_block_t
lh_test_zip64_extra(const lh_u64_t *values, lh_usize_t count);

/**
 * @brief Add a local file header and the bytes of the member after it.
 * @return Offset of the header.
 */
lh_usize_t
lh_test_zip_append_local(lh_test_block_t *archive, const lh_test_zip_member_t *member, lh_u32_t crc,
                         lh_u32_t compressed_size, lh_u32_t uncompressed_size);

/** @brief ::lh_test_zip_append_local with an extra field in the header. */
lh_usize_t
lh_test_zip_append_local_with_extra(lh_test_block_t *archive, const lh_test_zip_member_t *member,
                                    lh_u32_t crc, lh_u32_t compressed_size,
                                    lh_u32_t uncompressed_size, const lh_test_block_t *extra);

/** @brief Add a record of the central directory. */
lh_void
lh_test_zip_append_central(lh_test_block_t *archive, const lh_test_zip_member_t *member,
                           lh_u32_t crc, lh_u32_t compressed_size, lh_u32_t uncompressed_size,
                           lh_u32_t local_offset);

/** @brief ::lh_test_zip_append_central with an extra field in the record. */
lh_void
lh_test_zip_append_central_with_extra(lh_test_block_t *archive, const lh_test_zip_member_t *member,
                                      lh_u32_t crc, lh_u32_t compressed_size,
                                      lh_u32_t uncompressed_size, lh_u32_t local_offset,
                                      const lh_test_block_t *extra);

/** @brief Add the end of central directory record and the @p comment after it. */
lh_void
lh_test_zip_append_eocd(lh_test_block_t *archive, lh_u16_t entries, lh_usize_t directory_size,
                        lh_usize_t directory_offset, lh_str_cptr comment);

LH_COMPILER_EXTERN_C_END

/** @brief ::lh_test_zip64_extra of the values listed. */
#define lh_test_zip64_extra_of(...)                                                                \
    lh_test_zip64_extra((const lh_u64_t[]){__VA_ARGS__},                                           \
                        sizeof((const lh_u64_t[]){__VA_ARGS__}) / sizeof(lh_u64_t))

#endif /* LH_TEST_CORE_ZIP_ARCHIVE_H */
