#include <string.h>

#include <lh/core/crypto/rijndael.h>
#include <lh/core/str/format/bytes.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
bytes_hex(const lh_byte_t *data, lh_usize_t n)
{
    lh_char_t hex[128];
    lh_usize_t written =
        lh_str_ptr_format_bytes_hex((lh_byte_t *)data, n, lh_bool_false, hex, sizeof(hex));
    return lh_test_string_from_bytes(hex, written);
}

lh_void
crypto_rijndael_xtime_word_doubles_each_byte_alone(lh_test_t *test)
{
    for (unsigned x = 0; x < 256U; ++x)
    {
        const lh_byte_t b = (lh_byte_t)x;
        const lh_byte_t want = lh_crypto_rijndael_xtime(b);
        lh_test_check_eq(test, want,
                         (lh_byte_t)(((x << 1) ^ ((x & 0x80U) != 0U ? 0x1BU : 0U)) & 0xFFU));
        const lh_u32_t w = x | ((x ^ 0x5AU) << 8) | ((255U - x) << 16) | (((x * 7U) & 0xFFU) << 24);
        const lh_u32_t got = lh_crypto_rijndael_xtime_word(w);
        for (unsigned i = 0; i < 4U; ++i)
        {
            lh_test_check_eq(test, (got >> (8U * i)) & 0xFFU,
                             lh_crypto_rijndael_xtime((lh_byte_t)(w >> (8U * i))));
        }
    }
}

lh_void
crypto_rijndael_mix_column_words_match_the_gf_products(lh_test_t *test)
{
    lh_u32_t state = 0x9E3779B9U;
    for (int round = 0; round < 4096; ++round)
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        lh_byte_t a[4];
        for (unsigned i = 0; i < 4U; ++i)
        {
            a[i] = (lh_byte_t)(state >> (8U * i));
        }
        const lh_u32_t forward = lh_crypto_rijndael_mix_column_word(state);
        const lh_u32_t inverse = lh_crypto_rijndael_inv_mix_column_word(state);
        static const lh_byte_t m[4] = {2U, 3U, 1U, 1U};
        static const lh_byte_t im[4] = {0x0EU, 0x0BU, 0x0DU, 0x09U};
        for (unsigned row = 0; row < 4U; ++row)
        {
            lh_byte_t f = 0U;
            lh_byte_t g = 0U;
            for (unsigned k = 0; k < 4U; ++k)
            {
                f ^= lh_crypto_rijndael_gf_mul(a[(row + k) % 4U], m[k]);
                g ^= lh_crypto_rijndael_gf_mul(a[(row + k) % 4U], im[k]);
            }
            lh_test_at(test, state);
            lh_test_at(test, row);
            lh_test_require_eq(test, (forward >> (8U * row)) & 0xFFU, f);
            lh_test_at(test, state);
            lh_test_require_eq(test, (inverse >> (8U * row)) & 0xFFU, g);
        }
        lh_test_check_eq(test, lh_crypto_rijndael_inv_mix_column_word(forward), state);
    }
}

lh_void
crypto_rijndael_aes128_ecb_fips197(lh_test_t *test)
{
    const lh_byte_t key[16] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                               0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F};
    const lh_byte_t pt[16] = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                              0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF};
    lh_byte_t ct[16] = {0};
    lh_byte_t back[16] = {0};
    lh_crypto_rijndael_t aes;

    lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(aes), (lh_byte_t *)key, 16, lh_null, 0,
                                                  16, lh_crypto_rijndael_mode_ecb));
    lh_test_require(test, lh_crypto_rijndael_encrypt_block(lh_addr_of(aes), (lh_byte_t *)pt, ct));
    lh_test_check_string_eq(test, bytes_hex(ct, 16), "69c4e0d86a7b0430d8cdb78070b4c55a");

    lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(aes), (lh_byte_t *)key, 16, lh_null, 0,
                                                  16, lh_crypto_rijndael_mode_ecb));
    lh_test_require(test, lh_crypto_rijndael_decrypt_block(lh_addr_of(aes), ct, back));
    lh_test_check_eq(test, memcmp(back, pt, 16), 0);
}

lh_void
crypto_rijndael_aes256_ecb_round_trip(lh_test_t *test)
{
    lh_byte_t key[32];

    for (lh_usize_t i = 0; i < 32U; ++i)
    {
        key[i] = (lh_byte_t)i;
    }
    lh_byte_t pt[16];
    for (lh_usize_t i = 0; i < 16U; ++i)
    {
        pt[i] = (lh_byte_t)(0xA0U + i);
    }

    lh_crypto_rijndael_t aes;
    lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(aes), key, 32, lh_null, 0, 16,
                                                  lh_crypto_rijndael_mode_ecb));
    lh_byte_t ct[16];
    lh_test_require(test, lh_crypto_rijndael_encrypt_block(lh_addr_of(aes), pt, ct));
    lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(aes), key, 32, lh_null, 0, 16,
                                                  lh_crypto_rijndael_mode_ecb));
    lh_byte_t back[16];
    lh_test_require(test, lh_crypto_rijndael_decrypt_block(lh_addr_of(aes), ct, back));
    lh_test_check_eq(test, memcmp(back, pt, 16), 0);
}

lh_void
crypto_rijndael_rijndael_32_byte_block_round_trip(lh_test_t *test)
{
    lh_byte_t key[32];
    lh_byte_t pt[32];

    for (lh_usize_t i = 0; i < 32U; ++i)
    {
        key[i] = (lh_byte_t)(i + 1U);
        pt[i] = (lh_byte_t)(0x40U + i);
    }

    lh_crypto_rijndael_t cipher;
    lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(cipher), key, 32, lh_null, 0, 32,
                                                  lh_crypto_rijndael_mode_ecb));
    lh_byte_t ct[32];
    lh_test_require(test, lh_crypto_rijndael_encrypt_block(lh_addr_of(cipher), pt, ct));
    lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(cipher), key, 32, lh_null, 0, 32,
                                                  lh_crypto_rijndael_mode_ecb));
    lh_byte_t back[32];
    lh_test_require(test, lh_crypto_rijndael_decrypt_block(lh_addr_of(cipher), ct, back));
    lh_test_check_eq(test, memcmp(back, pt, 32), 0);
    lh_test_check_ne(test, memcmp(ct, pt, 32), 0);
}

lh_void
crypto_rijndael_cbc_round_trip(lh_test_t *test)
{
    const lh_byte_t key[16] = {0x2B, 0x7E, 0x15, 0x16, 0x28, 0xAE, 0xD2, 0xA6,
                               0xAB, 0xF7, 0x15, 0x88, 0x09, 0xCF, 0x4F, 0x3C};
    const lh_byte_t iv[16] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                              0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F};
    const lh_byte_t pt[16] = {0x6B, 0xC1, 0xBE, 0xE2, 0x2E, 0x40, 0x9F, 0x96,
                              0xE9, 0x3D, 0x7E, 0x11, 0x73, 0x93, 0x17, 0x2A};
    lh_crypto_rijndael_t aes;

    lh_test_require(test,
                    lh_crypto_rijndael_init(lh_addr_of(aes), (lh_byte_t *)key, 16, (lh_byte_t *)iv,
                                            16, 16, lh_crypto_rijndael_mode_cbc));
    lh_byte_t ct[16];
    lh_test_require(test, lh_crypto_rijndael_encrypt_block(lh_addr_of(aes), (lh_byte_t *)pt, ct));

    lh_test_require(test,
                    lh_crypto_rijndael_init(lh_addr_of(aes), (lh_byte_t *)key, 16, (lh_byte_t *)iv,
                                            16, 16, lh_crypto_rijndael_mode_cbc));
    lh_byte_t back[16];
    lh_test_require(test, lh_crypto_rijndael_decrypt_block(lh_addr_of(aes), ct, back));
    lh_test_check_eq(test, memcmp(back, pt, 16), 0);
}

/* FIPS-197 appendix C: one known answer per AES key size, both directions. On a CPU
   with AES-NI these run the hardware path, so they pin it to the standard rather than
   to the table path it replaced. */
lh_void
crypto_rijndael_aes_ecb_fips197_all_key_sizes(lh_test_t *test)
{
    static const struct
    {
        lh_usize_t key_size;
        const char *ct;
    } cases[] = {
        {16, "69c4e0d86a7b0430d8cdb78070b4c55a"},
        {24, "dda97ca4864cdfe06eaf70a0ec0d7191"},
        {32, "8ea2b7ca516745bfeafc49904b496089"},
    };

    lh_byte_t key[32];

    for (lh_usize_t i = 0; i < 32U; ++i)
    {
        key[i] = (lh_byte_t)i;
    }
    lh_byte_t pt[16];
    for (lh_usize_t i = 0; i < 16U; ++i)
    {
        pt[i] = (lh_byte_t)(i * 0x11U);
    }

    for (lh_usize_t i_c = 0; i_c < sizeof(cases) / sizeof(cases[0]); ++i_c)
    {
        lh_byte_t ct[16] = {0};
        lh_byte_t back[16] = {0};
        lh_crypto_rijndael_t aes;

        lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(aes), key, cases[i_c].key_size,
                                                      lh_null, 0, 16, lh_crypto_rijndael_mode_ecb));
        lh_test_require(test, lh_crypto_rijndael_encrypt_block(lh_addr_of(aes), pt, ct));
        lh_test_at(test, cases[i_c].key_size);
        lh_test_check_string_eq(test, bytes_hex(ct, 16), cases[i_c].ct);
        lh_test_require(test, lh_crypto_rijndael_decrypt_block(lh_addr_of(aes), ct, back));
        lh_test_at(test, cases[i_c].key_size);
        lh_test_check_strings_eq(test, bytes_hex(back, 16), bytes_hex(pt, 16));
    }
}

/* NIST SP 800-38A F.2.1 / F.2.2 (CBC-AES128) and F.3.13 / F.3.14 (CFB128-AES128),
   first block. */
lh_void
crypto_rijndael_aes128_cbc_cfb_sp800_38a(lh_test_t *test)
{
    const lh_byte_t key[16] = {0x2B, 0x7E, 0x15, 0x16, 0x28, 0xAE, 0xD2, 0xA6,
                               0xAB, 0xF7, 0x15, 0x88, 0x09, 0xCF, 0x4F, 0x3C};
    const lh_byte_t iv[16] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                              0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F};
    const lh_byte_t pt[16] = {0x6B, 0xC1, 0xBE, 0xE2, 0x2E, 0x40, 0x9F, 0x96,
                              0xE9, 0x3D, 0x7E, 0x11, 0x73, 0x93, 0x17, 0x2A};

    static const struct
    {
        lh_crypto_rijndael_mode_t mode;
        const char *ct;
    } cases[] = {
        {lh_crypto_rijndael_mode_cbc, "7649abac8119b246cee98e9b12e9197d"},
        {lh_crypto_rijndael_mode_cfb, "3b3fd92eb72dad20333449f8e83cfb4a"},
    };

    for (lh_usize_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
    {
        lh_byte_t ct[16] = {0};
        lh_byte_t back[16] = {0};
        lh_crypto_rijndael_t aes;

        lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(aes), (lh_byte_t *)key, 16,
                                                      (lh_byte_t *)iv, 16, 16, cases[i].mode));
        lh_test_require(test,
                        lh_crypto_rijndael_encrypt_block(lh_addr_of(aes), (lh_byte_t *)pt, ct));
        lh_test_at(test, (int)cases[i].mode);
        lh_test_check_string_eq(test, bytes_hex(ct, 16), cases[i].ct);

        lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(aes), (lh_byte_t *)key, 16,
                                                      (lh_byte_t *)iv, 16, 16, cases[i].mode));
        lh_test_require(test, lh_crypto_rijndael_decrypt_block(lh_addr_of(aes), ct, back));
        lh_test_at(test, (int)cases[i].mode);
        lh_test_check_strings_eq(test, bytes_hex(back, 16), bytes_hex(pt, 16));
    }
}

lh_void
crypto_rijndael_rejects_bad_sizes(lh_test_t *test)
{
    lh_byte_t key[16] = {0};
    lh_crypto_rijndael_t aes;
    lh_test_check(test, !lh_crypto_rijndael_init(lh_addr_of(aes), key, 15, lh_null, 0, 16,
                                                 lh_crypto_rijndael_mode_ecb));
}

lh_void
crypto_rijndael_round_key_is_one_block_per_round(lh_test_t *test)
{
    lh_byte_t key[32] = {0};
    lh_crypto_rijndael_t cipher;

    lh_test_require(test, lh_crypto_rijndael_init(lh_addr_of(cipher), key, 32, lh_null, 0, 24,
                                                  lh_crypto_rijndael_mode_ecb));
    lh_test_check_eq(test, lh_crypto_rijndael_get_block_size(lh_addr_of(cipher)), 24U);
    /* Max(8, 6) + 6. */
    lh_test_check_eq(test, lh_crypto_rijndael_get_round_count(lh_addr_of(cipher)), 14U);
    lh_test_check_eq(test, lh_crypto_rijndael_get_round_key(lh_addr_of(cipher), 0),
                     lh_crypto_rijndael_get_expanded_key(lh_addr_of(cipher)));
    lh_test_check_eq(test, lh_crypto_rijndael_get_round_key(lh_addr_of(cipher), 3),
                     lh_crypto_rijndael_get_expanded_key(lh_addr_of(cipher)) + 3 * 24);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(crypto_rijndael, xtime_word_doubles_each_byte_alone),
    lh_test_entry_of(crypto_rijndael, mix_column_words_match_the_gf_products),
    lh_test_entry_of(crypto_rijndael, aes128_ecb_fips197),
    lh_test_entry_of(crypto_rijndael, aes256_ecb_round_trip),
    lh_test_entry_of(crypto_rijndael, rijndael_32_byte_block_round_trip),
    lh_test_entry_of(crypto_rijndael, cbc_round_trip),
    lh_test_entry_of(crypto_rijndael, aes_ecb_fips197_all_key_sizes),
    lh_test_entry_of(crypto_rijndael, aes128_cbc_cfb_sp800_38a),
    lh_test_entry_of(crypto_rijndael, rejects_bad_sizes),
    lh_test_entry_of(crypto_rijndael, round_key_is_one_block_per_round),
};

const lh_test_list_t lh_core_crypto_rijndael_tests = lh_test_list_initializer(entries);
