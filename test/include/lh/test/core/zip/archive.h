/**
 * @file archive.h
 * @brief Test helper: build a ZIP archive in memory, record by record.
 *
 * The readers under `lh/core/zip/` borrow archive bytes, so a test that reads a
 * member needs an archive to read it from. This helper writes one: a local file
 * header with the member's bytes after it (`append_local`, or
 * `append_local_with_extra` when the header carries an extra field), a central
 * directory record (`append_central`, `append_central_with_extra`) and the end
 * of central directory record that closes the archive (`append_eocd`). Every
 * number goes in little endian, the way the format fixes it.
 *
 * A `member` is what a test puts into an archive: a name, the bytes the member
 * holds and its general purpose flags. `first_member` and `second_member` are
 * the two the reader tests share, with `first_crc` and `second_crc` as their
 * CRC-32, and `zip64_extra` builds the extra field of a record that defers a
 * value to it. `view_of` hands the bytes to LH as an `lh_memory_view_t`; `text_of`
 * and `bytes_of` turn what a reader hands back into a `std::string` an
 * expectation can compare with a literal.
 *
 * The bytes are the test's own data, written as the format says and not through
 * LH, so a reader that reads them wrong is caught by the tests that use this.
 */

#ifndef LH_TEST_CORE_ZIP_ARCHIVE_H
#define LH_TEST_CORE_ZIP_ARCHIVE_H

/* Everything this helper names — lh_str_view_t, lh_memory_view_t, lh_byte_t,
   lh_usize_t and the fixed widths — comes with the string view. */
#include <lh/core/str/view.h>

#include <string>
#include <vector>

namespace lh::test
{
namespace zip
{

/* One member of the archive a test builds: its name, its bytes, its general purpose flags. */
struct member
{
    std::string name;
    std::string data;
    lh_u16_t flags;
};

inline const member first_member{"a.txt", "123456789", 0U};
inline const member second_member{"dir/b.bin", "hello", 0U};

/* CRC-32 of the two payloads. */
inline const lh_u32_t first_crc = 0xCBF43926U;
inline const lh_u32_t second_crc = 0x3610A686U;

inline void
put16(std::vector<lh_byte_t> &out, lh_u16_t value)
{
    out.push_back(static_cast<lh_byte_t>(value & 0xFFU));
    out.push_back(static_cast<lh_byte_t>((value >> 8) & 0xFFU));
}

inline void
put32(std::vector<lh_byte_t> &out, lh_u32_t value)
{
    put16(out, static_cast<lh_u16_t>(value & 0xFFFFU));
    put16(out, static_cast<lh_u16_t>((value >> 16) & 0xFFFFU));
}

inline void
put64(std::vector<lh_byte_t> &out, lh_u64_t value)
{
    put32(out, static_cast<lh_u32_t>(value & 0xFFFFFFFFU));
    put32(out, static_cast<lh_u32_t>(value >> 32));
}

/* A ZIP64 extra field: the values the record defers, in the order the format fixes. */
inline std::vector<lh_byte_t>
zip64_extra(const std::vector<lh_u64_t> &values)
{
    std::vector<lh_byte_t> out;
    std::vector<lh_byte_t> payload;

    for (const lh_u64_t value : values)
    {
        put64(payload, value);
    }
    put16(out, 0x0001U);
    put16(out, static_cast<lh_u16_t>(payload.size()));
    out.insert(out.end(), payload.begin(), payload.end());
    return out;
}

/* A local file header and the member's bytes after it; returns the header offset. */
inline lh_usize_t
append_local_with_extra(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
                        lh_u32_t compressed_size, lh_u32_t uncompressed_size,
                        const std::vector<lh_byte_t> &extra)
{
    const lh_usize_t offset = archive.size();

    put32(archive, 0x04034B50U);
    put16(archive, 20U);
    put16(archive, m.flags);
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, 0U);
    put32(archive, crc);
    put32(archive, compressed_size);
    put32(archive, uncompressed_size);
    put16(archive, static_cast<lh_u16_t>(m.name.size()));
    put16(archive, static_cast<lh_u16_t>(extra.size()));
    archive.insert(archive.end(), m.name.begin(), m.name.end());
    archive.insert(archive.end(), extra.begin(), extra.end());
    archive.insert(archive.end(), m.data.begin(), m.data.end());
    return offset;
}

inline lh_usize_t
append_local(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
             lh_u32_t compressed_size, lh_u32_t uncompressed_size)
{
    return append_local_with_extra(archive, m, crc, compressed_size, uncompressed_size, {});
}

inline void
append_central_with_extra(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
                          lh_u32_t compressed_size, lh_u32_t uncompressed_size,
                          lh_u32_t local_offset, const std::vector<lh_byte_t> &extra)
{
    put32(archive, 0x02014B50U);
    put16(archive, 20U);
    put16(archive, 20U);
    put16(archive, m.flags);
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, 0U);
    put32(archive, crc);
    put32(archive, compressed_size);
    put32(archive, uncompressed_size);
    put16(archive, static_cast<lh_u16_t>(m.name.size()));
    put16(archive, static_cast<lh_u16_t>(extra.size()));
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, 0U);
    put32(archive, 0U);
    put32(archive, local_offset);
    archive.insert(archive.end(), m.name.begin(), m.name.end());
    archive.insert(archive.end(), extra.begin(), extra.end());
}

inline void
append_central(std::vector<lh_byte_t> &archive, const member &m, lh_u32_t crc,
               lh_u32_t compressed_size, lh_u32_t uncompressed_size, lh_u32_t local_offset)
{
    append_central_with_extra(archive, m, crc, compressed_size, uncompressed_size, local_offset,
                              {});
}

inline void
append_eocd(std::vector<lh_byte_t> &archive, lh_u16_t entries, lh_u32_t directory_size,
            lh_u32_t directory_offset)
{
    put32(archive, 0x06054B50U);
    put16(archive, 0U);
    put16(archive, 0U);
    put16(archive, entries);
    put16(archive, entries);
    put32(archive, directory_size);
    put32(archive, directory_offset);
    put16(archive, 0U);
}

inline lh_memory_view_t
view_of(const std::vector<lh_byte_t> &bytes)
{
    lh_memory_view_t view;

    lh_memory_view_set(&view, bytes.data(), bytes.size());
    return view;
}

inline std::string
text_of(lh_str_view_t view)
{
    const lh_usize_t size = lh_str_view_get_size(&view);

    return size == 0U ? std::string() : std::string(lh_str_view_get_data(&view), size);
}

inline std::string
bytes_of(lh_memory_view_t view)
{
    const lh_usize_t size = lh_memory_view_get_size(&view);

    return size == 0U ? std::string()
                      : std::string(static_cast<const char *>(lh_memory_view_get_begin(&view)),
                                    size);
}

} // namespace zip
} // namespace lh::test

#endif // LH_TEST_CORE_ZIP_ARCHIVE_H
