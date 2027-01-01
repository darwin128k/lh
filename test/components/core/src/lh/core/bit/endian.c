#include <lh/core/bit/endian.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
util_bit_endian_pack_be16_writes_high_byte_first(lh_test_t *test)
{
    lh_byte_t bytes[2];
    lh_bit_pack_be16(0x1234u, bytes);
    lh_test_check_eq(test, bytes[0], 0x12u);
    lh_test_check_eq(test, bytes[1], 0x34u);
}

lh_void
util_bit_endian_pack_be16_handles_zero_and_max(lh_test_t *test)
{
    lh_byte_t bytes[2];

    lh_bit_pack_be16(0x0000u, bytes);
    lh_test_check_eq(test, bytes[0], 0x00u);
    lh_test_check_eq(test, bytes[1], 0x00u);

    lh_bit_pack_be16(0xFFFFu, bytes);
    lh_test_check_eq(test, bytes[0], 0xFFu);
    lh_test_check_eq(test, bytes[1], 0xFFu);
}

lh_void
util_bit_endian_unpack_be16_reads_high_byte_first(lh_test_t *test)
{
    const lh_byte_t bytes[2] = {0x12u, 0x34u};
    lh_test_check_eq(test, lh_bit_unpack_be16(bytes), 0x1234u);
}

lh_void
util_bit_endian_pack_and_unpack_be16_round_trip(lh_test_t *test)
{
    for (lh_u32_t v = 0U; v <= 0xFFFFU; v += 4099U)
    {
        lh_byte_t bytes[2];
        const lh_u16_t value = (lh_u16_t)v;

        lh_bit_pack_be16(value, bytes);
        lh_test_check_eq(test, lh_bit_unpack_be16(bytes), value);
    }
}

lh_void
util_bit_endian_pack_be16_aligned_writes_high_byte_first(lh_test_t *test)
{
    lh_u16_t cell = 0U;
    lh_bit_pack_be16_aligned(0x1234u, &cell);

    const lh_byte_t *bytes = (const lh_byte_t *)&cell;
    lh_test_check_eq(test, bytes[0], 0x12u);
    lh_test_check_eq(test, bytes[1], 0x34u);
    lh_test_check_eq(test, lh_bit_unpack_be16_aligned(&cell), 0x1234u);
}

lh_void
util_bit_endian_pack_and_unpack_be16_aligned_round_trip(lh_test_t *test)
{
    for (lh_u32_t v = 0U; v <= 0xFFFFU; v += 4099U)
    {
        lh_u16_t cell = 0U;
        const lh_u16_t value = (lh_u16_t)v;

        lh_bit_pack_be16_aligned(value, &cell);
        lh_test_check_eq(test, lh_bit_unpack_be16_aligned(&cell), value);
    }
}

lh_void
util_bit_endian_pack_and_unpack_le16_round_trip(lh_test_t *test)
{
    lh_byte_t bytes[2];
    lh_bit_pack_le16(0x1234u, bytes);
    lh_test_check_eq(test, bytes[0], 0x34u);
    lh_test_check_eq(test, bytes[1], 0x12u);
    lh_test_check_eq(test, lh_bit_unpack_le16(bytes), 0x1234u);
}

lh_void
util_bit_endian_pack_and_unpack_be32_round_trip(lh_test_t *test)
{
    lh_byte_t bytes[4];
    lh_bit_pack_be32(0x12345678u, bytes);
    lh_test_check_eq(test, bytes[0], 0x12u);
    lh_test_check_eq(test, bytes[1], 0x34u);
    lh_test_check_eq(test, bytes[2], 0x56u);
    lh_test_check_eq(test, bytes[3], 0x78u);
    lh_test_check_eq(test, lh_bit_unpack_be32(bytes), 0x12345678u);
}

lh_void
util_bit_endian_pack_and_unpack_le32_round_trip(lh_test_t *test)
{
    lh_byte_t bytes[4];
    lh_bit_pack_le32(0x12345678u, bytes);
    lh_test_check_eq(test, bytes[0], 0x78u);
    lh_test_check_eq(test, bytes[1], 0x56u);
    lh_test_check_eq(test, bytes[2], 0x34u);
    lh_test_check_eq(test, bytes[3], 0x12u);
    lh_test_check_eq(test, lh_bit_unpack_le32(bytes), 0x12345678u);
}

lh_void
util_bit_endian_unpack_le24_reads_exactly_three_bytes(lh_test_t *test)
{
    /* The fourth byte lies past the field: it must not count. */
    const lh_byte_t bytes[4] = {0x56u, 0x34u, 0x12u, 0xffu};
    lh_test_check_eq(test, lh_bit_unpack_le24(bytes), 0x123456u);
    const lh_byte_t top[3] = {0xffu, 0xffu, 0xffu};
    lh_test_check_eq(test, lh_bit_unpack_le24(top), 0xffffffu);
}

lh_void
util_bit_endian_le32_words_round_trip_lowest_word_first(lh_test_t *test)
{
    const lh_byte_t bytes[8] = {0x01u, 0x02u, 0x03u, 0x04u, 0x05u, 0x06u, 0x07u, 0x08u};
    lh_u32_t words[2] = {0u, 0u};
    lh_bit_unpack_le32_words(words, bytes, 2u);
    lh_test_check_eq(test, words[0], 0x04030201u);
    lh_test_check_eq(test, words[1], 0x08070605u);
    lh_byte_t back[8] = {0};
    lh_bit_pack_le32_words(words, 2u, back);
    for (int i = 0; i < 8; ++i)
    {
        lh_test_at(test, i);
        lh_test_check_eq(test, back[i], bytes[i]);
    }
}

lh_void
util_bit_endian_pack_and_unpack_be64_round_trip(lh_test_t *test)
{
    const lh_u64_t value = 0x0123456789ABCDEFULL;
    lh_byte_t bytes[8];
    lh_bit_pack_be64(value, bytes);
    lh_test_check_eq(test, bytes[0], 0x01u);
    lh_test_check_eq(test, bytes[7], 0xEFu);
    lh_test_check_eq(test, lh_bit_unpack_be64(bytes), value);
}

lh_void
util_bit_endian_pack_and_unpack_le64_round_trip(lh_test_t *test)
{
    const lh_u64_t value = 0x0123456789ABCDEFULL;
    lh_byte_t bytes[8];
    lh_bit_pack_le64(value, bytes);
    lh_test_check_eq(test, bytes[0], 0xEFu);
    lh_test_check_eq(test, bytes[7], 0x01u);
    lh_test_check_eq(test, lh_bit_unpack_le64(bytes), value);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(util_bit_endian, pack_be16_writes_high_byte_first),
    lh_test_entry_of(util_bit_endian, pack_be16_handles_zero_and_max),
    lh_test_entry_of(util_bit_endian, unpack_be16_reads_high_byte_first),
    lh_test_entry_of(util_bit_endian, pack_and_unpack_be16_round_trip),
    lh_test_entry_of(util_bit_endian, pack_be16_aligned_writes_high_byte_first),
    lh_test_entry_of(util_bit_endian, pack_and_unpack_be16_aligned_round_trip),
    lh_test_entry_of(util_bit_endian, pack_and_unpack_le16_round_trip),
    lh_test_entry_of(util_bit_endian, pack_and_unpack_be32_round_trip),
    lh_test_entry_of(util_bit_endian, pack_and_unpack_le32_round_trip),
    lh_test_entry_of(util_bit_endian, unpack_le24_reads_exactly_three_bytes),
    lh_test_entry_of(util_bit_endian, le32_words_round_trip_lowest_word_first),
    lh_test_entry_of(util_bit_endian, pack_and_unpack_be64_round_trip),
    lh_test_entry_of(util_bit_endian, pack_and_unpack_le64_round_trip),
};

const lh_test_list_t lh_core_bit_endian_tests = lh_test_list_initializer(entries);
