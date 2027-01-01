#include <string.h>

#include <lh/core/null.h>
#include <lh/test/core/zip/archive.h>

const lh_test_zip_member_t lh_test_zip_first = {"a.txt", "123456789", 0U};
const lh_test_zip_member_t lh_test_zip_second = {"dir/b.bin", "hello", 0U};

static const lh_test_block_t no_extra = {0};

lh_void
lh_test_zip_put16(lh_test_block_t *out, lh_u16_t value)
{
    lh_test_block_append_byte(out, (lh_byte_t)(value & 0xFFU));
    lh_test_block_append_byte(out, (lh_byte_t)((value >> 8) & 0xFFU));
}

lh_void
lh_test_zip_put32(lh_test_block_t *out, lh_u32_t value)
{
    lh_test_zip_put16(out, (lh_u16_t)(value & 0xFFFFU));
    lh_test_zip_put16(out, (lh_u16_t)((value >> 16) & 0xFFFFU));
}

lh_void
lh_test_zip_put64(lh_test_block_t *out, lh_u64_t value)
{
    lh_test_zip_put32(out, (lh_u32_t)(value & 0xFFFFFFFFU));
    lh_test_zip_put32(out, (lh_u32_t)(value >> 32));
}

lh_void
lh_test_zip_append_extra(lh_test_block_t *out, lh_u16_t id, const lh_test_block_t *payload)
{
    lh_test_zip_put16(out, id);
    lh_test_zip_put16(out, (lh_u16_t)payload->size);
    lh_test_block_append(out, payload->data, payload->size);
}

lh_test_block_t
lh_test_zip64_extra(const lh_u64_t *values, lh_usize_t count)
{
    lh_test_block_t payload = {0};
    lh_test_block_t out = {0};

    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_test_zip_put64(&payload, values[i]);
    }
    lh_test_zip_append_extra(&out, 0x0001U, &payload);
    return out;
}

lh_usize_t
lh_test_zip_append_local(lh_test_block_t *archive, const lh_test_zip_member_t *member, lh_u32_t crc,
                         lh_u32_t compressed_size, lh_u32_t uncompressed_size)
{
    return lh_test_zip_append_local_with_extra(archive, member, crc, compressed_size,
                                               uncompressed_size, &no_extra);
}

lh_usize_t
lh_test_zip_append_local_with_extra(lh_test_block_t *archive, const lh_test_zip_member_t *member,
                                    lh_u32_t crc, lh_u32_t compressed_size,
                                    lh_u32_t uncompressed_size, const lh_test_block_t *extra)
{
    const lh_usize_t offset = archive->size;

    lh_test_zip_put32(archive, 0x04034B50U);
    lh_test_zip_put16(archive, 20U);
    lh_test_zip_put16(archive, member->flags);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put32(archive, crc);
    lh_test_zip_put32(archive, compressed_size);
    lh_test_zip_put32(archive, uncompressed_size);
    lh_test_zip_put16(archive, (lh_u16_t)strlen(member->name));
    lh_test_zip_put16(archive, (lh_u16_t)extra->size);
    lh_test_block_append(archive, member->name, strlen(member->name));
    lh_test_block_append(archive, extra->data, extra->size);
    lh_test_block_append(archive, member->data, strlen(member->data));
    return offset;
}

lh_void
lh_test_zip_append_central(lh_test_block_t *archive, const lh_test_zip_member_t *member,
                           lh_u32_t crc, lh_u32_t compressed_size, lh_u32_t uncompressed_size,
                           lh_u32_t local_offset)
{
    lh_test_zip_append_central_with_extra(archive, member, crc, compressed_size, uncompressed_size,
                                          local_offset, &no_extra);
}

lh_void
lh_test_zip_append_central_with_extra(lh_test_block_t *archive, const lh_test_zip_member_t *member,
                                      lh_u32_t crc, lh_u32_t compressed_size,
                                      lh_u32_t uncompressed_size, lh_u32_t local_offset,
                                      const lh_test_block_t *extra)
{
    lh_test_zip_put32(archive, 0x02014B50U);
    lh_test_zip_put16(archive, 20U);
    lh_test_zip_put16(archive, 20U);
    lh_test_zip_put16(archive, member->flags);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put32(archive, crc);
    lh_test_zip_put32(archive, compressed_size);
    lh_test_zip_put32(archive, uncompressed_size);
    lh_test_zip_put16(archive, (lh_u16_t)strlen(member->name));
    lh_test_zip_put16(archive, (lh_u16_t)extra->size);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put32(archive, 0U);
    lh_test_zip_put32(archive, local_offset);
    lh_test_block_append(archive, member->name, strlen(member->name));
    lh_test_block_append(archive, extra->data, extra->size);
}

lh_void
lh_test_zip_append_eocd(lh_test_block_t *archive, lh_u16_t entries, lh_usize_t directory_size,
                        lh_usize_t directory_offset, lh_str_cptr comment)
{
    lh_test_zip_put32(archive, 0x06054B50U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, 0U);
    lh_test_zip_put16(archive, entries);
    lh_test_zip_put16(archive, entries);
    lh_test_zip_put32(archive, (lh_u32_t)directory_size);
    lh_test_zip_put32(archive, (lh_u32_t)directory_offset);
    lh_test_zip_put16(archive, (lh_u16_t)strlen(comment));
    lh_test_block_append(archive, comment, strlen(comment));
}
