#include <lh/core/crypto/sha.h>
#include <lh/core/str/format/bytes.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
digest_hex(lh_crypto_sha_kind_t kind, const char *text)
{
    lh_byte_t digest[LH_CRYPTO_SHA_DIGEST_SIZE_MAX];
    lh_usize_t n =
        lh_crypto_sha_hash(kind, (char *)text, lh_test_text_get_size(text), digest, sizeof(digest));
    lh_char_t hex[LH_CRYPTO_SHA_DIGEST_SIZE_MAX * 2U];
    lh_usize_t hex_n = lh_str_ptr_format_bytes_hex(digest, n, lh_bool_false, hex, sizeof(hex));
    return lh_test_string_from_bytes(hex, hex_n);
}

lh_void
crypto_sha_digest_size_matches_kind(lh_test_t *test)
{
    lh_test_check_eq(test, lh_crypto_sha_digest_size(lh_crypto_sha_kind_1), 20U);
    lh_test_check_eq(test, lh_crypto_sha_digest_size(lh_crypto_sha_kind_224), 28U);
    lh_test_check_eq(test, lh_crypto_sha_digest_size(lh_crypto_sha_kind_256), 32U);
    lh_test_check_eq(test, lh_crypto_sha_digest_size(lh_crypto_sha_kind_384), 48U);
    lh_test_check_eq(test, lh_crypto_sha_digest_size(lh_crypto_sha_kind_512), 64U);
}

lh_void
crypto_sha_sha1_abc(lh_test_t *test)
{
    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_1, "abc"),
                            "a9993e364706816aba3e25717850c26c9cd0d89d");
}

lh_void
crypto_sha_sha256_abc(lh_test_t *test)
{
    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_256, "abc"),
                            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
}

lh_void
crypto_sha_sha256_empty(lh_test_t *test)
{
    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_256, ""),
                            "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
}

lh_void
crypto_sha_sha224_abc(lh_test_t *test)
{
    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_224, "abc"),
                            "23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7");
}

lh_void
crypto_sha_sha384_abc(lh_test_t *test)
{
    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_384, "abc"),
                            "cb00753f45a35e8bb5a03d699ac65007272c32ab0eded1631a8b605a43ff5bed"
                            "8086072ba1e7cc2358baeca134c825a7");
}

lh_void
crypto_sha_sha512_abc(lh_test_t *test)
{
    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_512, "abc"),
                            "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
                            "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f");
}

lh_void
crypto_sha_incremental_matches_oneshot(lh_test_t *test)
{
    const char *text = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";
    lh_byte_t a[32];

    lh_test_require_eq(
        test, lh_crypto_sha_hash(lh_crypto_sha_kind_256, (char *)text, 56, a, sizeof(a)), 32U);

    lh_crypto_sha_t hasher;
    lh_crypto_sha_init(lh_addr_of(hasher), lh_crypto_sha_kind_256);
    lh_crypto_sha_update(lh_addr_of(hasher), (char *)text, 10);
    lh_crypto_sha_update(lh_addr_of(hasher), (char *)text + 10, 46);
    lh_byte_t b[32];
    lh_test_require_eq(test, lh_crypto_sha_finish(lh_addr_of(hasher), b, sizeof(b)), 32U);
    lh_test_check_strings_eq(test, lh_test_string_from_bytes((char *)a, 32),
                             lh_test_string_from_bytes((char *)b, 32));
}

/* 56 bytes leave no room for the 8-byte length in a 64-byte block: the padding
   spills into a second block (FIPS 180-2 examples). */
lh_void
crypto_sha_padding_that_spills_into_a_second_block(lh_test_t *test)
{
    const char *text = "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq";

    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_1, text),
                            "84983e441c3bd26ebaae4aa1f95129e5e54670f1");
    lh_test_check_string_eq(test, digest_hex(lh_crypto_sha_kind_256, text),
                            "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}

/* 112 bytes leave no room for the 16-byte length in a 128-byte block. */
lh_void
crypto_sha_sha512_padding_that_spills_into_a_second_block(lh_test_t *test)
{
    lh_test_check_string_eq(test,
                            digest_hex(lh_crypto_sha_kind_512,
                                       "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
                                       "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu"),
                            "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018"
                            "501d289e4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909");
}

lh_void
crypto_sha_add_state_word_32_wraps_at_32_bits(lh_test_t *test)
{
    lh_crypto_sha_t hasher;

    lh_crypto_sha_init(lh_addr_of(hasher), lh_crypto_sha_kind_256);
    lh_crypto_sha_set_state_word(lh_addr_of(hasher), 0, 0xFFFFFFFFU);
    lh_crypto_sha_add_state_word_32(lh_addr_of(hasher), 0, 2U);
    lh_test_check_eq(test, lh_crypto_sha_get_state_word(lh_addr_of(hasher), 0), 1U);

    lh_crypto_sha_set_state_word(lh_addr_of(hasher), 1, 0xFFFFFFFFU);
    lh_crypto_sha_add_state_word(lh_addr_of(hasher), 1, 2U);
    lh_test_check_eq(test, lh_crypto_sha_get_state_word(lh_addr_of(hasher), 1), 0x100000001ULL);
}

lh_void
crypto_sha_fill_block_appends_and_moves_the_fill(lh_test_t *test)
{
    const lh_byte_t bytes[3] = {1, 2, 3};

    lh_crypto_sha_t hasher;
    lh_crypto_sha_init(lh_addr_of(hasher), lh_crypto_sha_kind_256);
    lh_crypto_sha_fill_block(lh_addr_of(hasher), bytes, 2);
    lh_crypto_sha_fill_block(lh_addr_of(hasher), bytes + 2, 1);
    lh_test_check_eq(test, lh_crypto_sha_get_block_fill(lh_addr_of(hasher)), 3U);
    lh_test_check_eq(test, lh_crypto_sha_get_block(lh_addr_of(hasher))[2], 3U);
    lh_test_check_eq(test, lh_crypto_sha_get_block_tail_mut(lh_addr_of(hasher)),
                     lh_crypto_sha_get_block_mut(lh_addr_of(hasher)) + 3);

    lh_crypto_sha_zero_block_to(lh_addr_of(hasher), 8);
    lh_test_check_eq(test, lh_crypto_sha_get_block(lh_addr_of(hasher))[7], 0U);
    /* Zeroing does not move the fill. */
    lh_test_check_eq(test, lh_crypto_sha_get_block_fill(lh_addr_of(hasher)), 3U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(crypto_sha, digest_size_matches_kind),
    lh_test_entry_of(crypto_sha, sha1_abc),
    lh_test_entry_of(crypto_sha, sha256_abc),
    lh_test_entry_of(crypto_sha, sha256_empty),
    lh_test_entry_of(crypto_sha, sha224_abc),
    lh_test_entry_of(crypto_sha, sha384_abc),
    lh_test_entry_of(crypto_sha, sha512_abc),
    lh_test_entry_of(crypto_sha, incremental_matches_oneshot),
    lh_test_entry_of(crypto_sha, padding_that_spills_into_a_second_block),
    lh_test_entry_of(crypto_sha, sha512_padding_that_spills_into_a_second_block),
    lh_test_entry_of(crypto_sha, add_state_word_32_wraps_at_32_bits),
    lh_test_entry_of(crypto_sha, fill_block_appends_and_moves_the_fill),
};

const lh_test_list_t lh_core_crypto_sha_tests = lh_test_list_initializer(entries);
