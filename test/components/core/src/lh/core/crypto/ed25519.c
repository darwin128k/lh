#include <stdio.h>
#include <string.h>

#include <lh/core/crypto/ed25519.h>
#include <lh/core/crypto/wipe.h>
#include <lh/core/str/format/bytes.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
hex(const lh_byte_t *bytes, lh_usize_t size)
{
    lh_char_t text[LH_CRYPTO_ED25519_SIGNATURE_SIZE * 2U];
    lh_usize_t n =
        lh_str_ptr_format_bytes_hex((lh_byte_t *)bytes, size, lh_bool_false, text, sizeof(text));
    return lh_test_string_from_bytes(text, n);
}

lh_void
unhex(lh_test_t *test, const char *text, lh_byte_t *out, lh_usize_t size)
{
    for (lh_usize_t i = 0U; i < size; ++i)
    {
        unsigned value = 0U;
        lh_test_require_eq(test, sscanf(text + i * 2U, "%2x", &value), 1);
        out[i] = (lh_byte_t)value;
    }
}

/* RFC 8032, section 7.1: seed, public key, message, signature. */
struct vector
{
    const char *seed;
    const char *public_key;
    const char *message;
    const char *signature;
};

typedef struct vector vector_t;

static const vector_t rfc8032[] = {
    {"9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60",
     "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a", "",
     "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e065224901555fb8821590a33bacc61e39701cf9b"
     "46b"
     "d25bf5f0595bbe24655141438e7a100b"},
    {"4ccd089b28ff96da9db6c346ec114e0f5b8a319f35aba624da8cf6ed4fb8a6fb",
     "3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c", "72",
     "92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da085ac1e43e15996e458f3613d0f11"
     "d8c"
     "387b2eaeb4302aeeb00d291612bb0c00"},
    {"c5aa8df43f9f837bedb7442f31dcb7b166d38535076f094b85ce3a2e0b4458f7",
     "fc51cd8e6218a1a38da47ed00230f0580816ed13ba3303ac5deb911548908025", "af82",
     "6291d657deec24024827e69c3abe01a30ce548a284743a445e3680d7db5ac3ac18ff9b538d16f290ae67f760984dc"
     "659"
     "4a7c15e9716ed28dc027beceea1ec40a"},
};

lh_void
crypto_ed25519_rfc8032_vectors(lh_test_t *test)
{
    for (lh_usize_t i_v = 0; i_v < sizeof(rfc8032) / sizeof(rfc8032[0]); ++i_v)
    {
        const vector_t *v = &rfc8032[i_v];

        lh_byte_t seed[LH_CRYPTO_ED25519_SEED_SIZE];
        lh_byte_t secret_key[LH_CRYPTO_ED25519_SECRET_KEY_SIZE];
        lh_byte_t public_key[LH_CRYPTO_ED25519_PUBLIC_KEY_SIZE];
        lh_byte_t signature[LH_CRYPTO_ED25519_SIGNATURE_SIZE];
        lh_byte_t message[8];
        lh_usize_t message_size = (lh_usize_t)(strlen(v->message) / 2U);

        unhex(test, v->seed, seed, sizeof(seed));
        unhex(test, v->message, message, message_size);
        lh_crypto_ed25519_key_pair(secret_key, public_key, seed);
        lh_test_check_string_eq(test, hex(public_key, sizeof(public_key)), v->public_key);

        lh_crypto_ed25519_sign(signature, secret_key, message_size > 0U ? message : lh_null,
                               message_size);
        lh_test_check_string_eq(test, hex(signature, sizeof(signature)), v->signature);
        lh_test_check(test,
                      lh_crypto_ed25519_check(signature, public_key,
                                              message_size > 0U ? message : lh_null, message_size));
    }
}

lh_void
crypto_ed25519_key_pair_wipes_the_seed(lh_test_t *test)
{
    lh_byte_t zero[LH_CRYPTO_ED25519_SEED_SIZE] = {0};

    lh_byte_t seed[LH_CRYPTO_ED25519_SEED_SIZE];
    memset(seed, 0x5A, sizeof(seed));
    lh_byte_t secret_key[LH_CRYPTO_ED25519_SECRET_KEY_SIZE];
    lh_byte_t public_key[LH_CRYPTO_ED25519_PUBLIC_KEY_SIZE];
    lh_crypto_ed25519_key_pair(secret_key, public_key, seed);
    lh_test_check_eq(test, memcmp(seed, zero, sizeof(seed)), 0);
}

lh_void
crypto_ed25519_check_rejects_tampering(lh_test_t *test)
{
    lh_byte_t message[] = {'l', 'h'};

    lh_byte_t seed[LH_CRYPTO_ED25519_SEED_SIZE];
    memset(seed, 0x11, sizeof(seed));
    lh_byte_t secret_key[LH_CRYPTO_ED25519_SECRET_KEY_SIZE];
    lh_byte_t public_key[LH_CRYPTO_ED25519_PUBLIC_KEY_SIZE];
    lh_crypto_ed25519_key_pair(secret_key, public_key, seed);
    lh_byte_t signature[LH_CRYPTO_ED25519_SIGNATURE_SIZE];
    lh_crypto_ed25519_sign(signature, secret_key, message, sizeof(message));
    lh_test_require(test, lh_crypto_ed25519_check(signature, public_key, message, sizeof(message)));

    message[0] ^= 1U;
    lh_test_check(test, !lh_crypto_ed25519_check(signature, public_key, message, sizeof(message)));
    message[0] ^= 1U;
    signature[0] ^= 1U;
    lh_test_check(test, !lh_crypto_ed25519_check(signature, public_key, message, sizeof(message)));
    signature[0] ^= 1U;
    public_key[0] ^= 1U;
    lh_test_check(test, !lh_crypto_ed25519_check(signature, public_key, message, sizeof(message)));
}

lh_void
crypto_ed25519_null_arguments(lh_test_t *test)
{
    lh_byte_t secret_key[LH_CRYPTO_ED25519_SECRET_KEY_SIZE] = {0};
    lh_byte_t public_key[LH_CRYPTO_ED25519_PUBLIC_KEY_SIZE] = {0};
    lh_byte_t signature[LH_CRYPTO_ED25519_SIGNATURE_SIZE];

    memset(signature, 0xA5, sizeof(signature));
    lh_byte_t untouched[LH_CRYPTO_ED25519_SIGNATURE_SIZE];
    memcpy(untouched, signature, sizeof(signature));
    lh_crypto_ed25519_key_pair(lh_null, public_key, lh_null);
    lh_crypto_ed25519_sign(signature, secret_key, lh_null, 1U);
    lh_test_check_eq(test, memcmp(signature, untouched, sizeof(signature)), 0);
    lh_test_check(test, !lh_crypto_ed25519_check(lh_null, public_key, lh_null, 0U));
    lh_test_check(test, !lh_crypto_ed25519_check(signature, public_key, lh_null, 1U));
}

lh_void
crypto_wipe_zeroes_the_bytes(lh_test_t *test)
{
    lh_byte_t zero[17] = {0};

    lh_byte_t secret[17];
    memset(secret, 0xFF, sizeof(secret));
    lh_crypto_wipe(secret, sizeof(secret));
    lh_test_check_eq(test, memcmp(secret, zero, sizeof(secret)), 0);
    lh_crypto_wipe(lh_null, 4U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(crypto_ed25519, rfc8032_vectors),
    lh_test_entry_of(crypto_ed25519, key_pair_wipes_the_seed),
    lh_test_entry_of(crypto_ed25519, check_rejects_tampering),
    lh_test_entry_of(crypto_ed25519, null_arguments),
    lh_test_entry_of(crypto_wipe, zeroes_the_bytes),
};

const lh_test_list_t lh_core_crypto_ed25519_tests = lh_test_list_initializer(entries);
