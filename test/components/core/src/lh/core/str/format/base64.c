#include <lh/core/str/format/base64.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

lh_test_string_t
base64(const char *text)
{
    const char *const in = text;
    char out[64];
    const lh_usize_t n =
        lh_str_ptr_format_base64((char *)in, lh_test_text_get_size(in), out, sizeof(out));
    return lh_test_string_from_bytes(out, n);
}

/* The RFC 4648 section 10 test vectors. */
lh_void
str_ptr_format_base64_rfc4648_vectors(lh_test_t *test)
{
    lh_test_check_string_eq(test, base64(""), "");
    lh_test_check_string_eq(test, base64("f"), "Zg==");
    lh_test_check_string_eq(test, base64("fo"), "Zm8=");
    lh_test_check_string_eq(test, base64("foo"), "Zm9v");
    lh_test_check_string_eq(test, base64("foob"), "Zm9vYg==");
    lh_test_check_string_eq(test, base64("fooba"), "Zm9vYmE=");
    lh_test_check_string_eq(test, base64("foobar"), "Zm9vYmFy");
}

lh_void
str_ptr_format_base64_size_and_no_room(lh_test_t *test)
{
    lh_test_check_eq(test, lh_str_ptr_format_base64_size(0U), 0U);
    lh_test_check_eq(test, lh_str_ptr_format_base64_size(1U), 4U);
    lh_test_check_eq(test, lh_str_ptr_format_base64_size(20U), 28U);
    char out[4];
    lh_test_check_eq(test, lh_str_ptr_format_base64((char *)("foob"), 4U, out, sizeof(out)), 0U);
}

/* The RFC 6455 handshake example: the accept key of "dGhlIHNhbXBsZSBub25jZQ==". */
lh_void
str_ptr_format_base64_websocket_accept_digest(lh_test_t *test)
{
    const lh_byte_t digest[20] = {0xb3, 0x7a, 0x4f, 0x2c, 0xc0, 0x62, 0x4f, 0x16, 0x90, 0xf6,
                                  0x46, 0x06, 0xcf, 0x38, 0x59, 0x45, 0xb2, 0xbe, 0xc4, 0xea};
    char out[28];
    lh_test_require_eq(test, lh_str_ptr_format_base64((lh_byte_t *)digest, 20U, out, sizeof(out)),
                       28U);
    lh_test_check_chars_eq(test, out, 28, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(str_ptr_format_base64, rfc4648_vectors),
    lh_test_entry_of(str_ptr_format_base64, size_and_no_room),
    lh_test_entry_of(str_ptr_format_base64, websocket_accept_digest),
};

const lh_test_list_t lh_core_str_format_base64_tests = lh_test_list_initializer(entries);
