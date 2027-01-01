/**
 * @file ws.c
 * @brief WebSocket frames: ping/pong, close, mask, size, continuation.
 */

#include <string.h>

#include <lh/core/web/ws.h>
#include <lh/test/buffer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
web_ws_text_roundtrip_unmasked(lh_test_t *test)
{
    const char *hi = "hi";
    unsigned char buf[64];
    const lh_usize_t n = lh_web_ws_write(buf, sizeof(buf), LH_WEB_WS_TEXT, lh_bool_true, hi, 2u);
    unsigned opcode = 99;
    lh_bool_t fin = lh_bool_false;
    const unsigned char *payload = lh_null;
    lh_usize_t plen = 0;
    const unsigned char *mask = (const unsigned char *)1;

    lh_test_require_eq(test, n, 4u);
    lh_test_require_eq(test,
                       lh_web_ws_read(buf, n, lh_addr_of(opcode), lh_addr_of(fin),
                                      lh_addr_of(payload), lh_addr_of(plen), lh_addr_of(mask)),
                       n);
    lh_test_check_eq(test, opcode, LH_WEB_WS_TEXT);
    lh_test_check_eq(test, fin, lh_bool_true);
    lh_test_check_eq(test, plen, 2u);
    lh_test_check_eq(test, mask, (const unsigned char *)lh_null);
    lh_test_check_chars_eq(test, (const char *)payload, 2, "hi");
}

lh_void
web_ws_masked_client_frame_unmasks(lh_test_t *test)
{
    unsigned char frame[] = {0x81,
                             0x83,
                             0x01,
                             0x02,
                             0x03,
                             0x04,
                             (unsigned char)('a' ^ 1),
                             (unsigned char)('b' ^ 2),
                             (unsigned char)('c' ^ 3)};
    unsigned opcode = 0;
    lh_bool_t fin = lh_bool_false;
    const unsigned char *payload = lh_null;
    lh_usize_t plen = 0;
    const unsigned char *mask = lh_null;

    lh_test_require_eq(test,
                       lh_web_ws_read(frame, sizeof(frame), lh_addr_of(opcode), lh_addr_of(fin),
                                      lh_addr_of(payload), lh_addr_of(plen), lh_addr_of(mask)),
                       sizeof(frame));
    lh_test_require_eq(test, plen, 3u);
    lh_test_require_ne(test, mask, (const unsigned char *)lh_null);
    unsigned char copy[3];
    memcpy(copy, payload, 3);
    lh_web_ws_unmask(copy, 3, mask);
    lh_test_check_eq(test, copy[0], 'a');
    lh_test_check_eq(test, copy[1], 'b');
    lh_test_check_eq(test, copy[2], 'c');
}

lh_void
web_ws_length_126_and_prefix_is_zero(lh_test_t *test)
{
    lh_test_buffer_t payload;
    lh_test_buffer_t buf;

    lh_test_buffer_init(&payload, 200U, 'x');
    lh_test_buffer_init(&buf, lh_web_ws_frame_size(payload.size), 0U);
    const lh_usize_t n = lh_web_ws_write(buf.data, buf.size, LH_WEB_WS_BIN, lh_bool_true,
                                         payload.data, payload.size);
    unsigned opcode = 0;
    lh_usize_t plen = 0;
    const unsigned char *body = lh_null;

    lh_test_require_eq(test, n, 4u + 200u);
    lh_test_check_eq(test,
                     lh_web_ws_read(buf.data, 3u, lh_null, lh_null, lh_null, lh_null, lh_null), 0u);
    lh_test_require_eq(test,
                       lh_web_ws_read(buf.data, n, lh_addr_of(opcode), lh_null, lh_addr_of(body),
                                      lh_addr_of(plen), lh_null),
                       n);
    lh_test_check_eq(test, opcode, LH_WEB_WS_BIN);
    lh_test_check_eq(test, plen, 200u);
    lh_test_buffer_deinit(&buf);
    lh_test_buffer_deinit(&payload);
}

lh_void
web_ws_length_127_rejects_over_max(lh_test_t *test)
{
    unsigned char hdr[10] = {0x81, 127, 0, 0, 0, 0, 0, 0x20, 0, 0};

    lh_test_check_eq(test,
                     lh_web_ws_read(hdr, sizeof(hdr), lh_null, lh_null, lh_null, lh_null, lh_null),
                     (lh_usize_t)-1);
}

lh_void
web_ws_ping_pong_close_opcodes(lh_test_t *test)
{
    unsigned opcode = 0;
    const char *pay = "xy";

    unsigned char buf[16];
    lh_test_require_gt(
        test, lh_web_ws_write(buf, sizeof(buf), LH_WEB_WS_PING, lh_bool_true, pay, 2u), 0u);
    lh_test_require_eq(
        test, lh_web_ws_read(buf, 16u, lh_addr_of(opcode), lh_null, lh_null, lh_null, lh_null) > 0u,
        lh_bool_true);
    lh_test_check_eq(test, opcode, LH_WEB_WS_PING);
    lh_test_require_gt(
        test, lh_web_ws_write(buf, sizeof(buf), LH_WEB_WS_PONG, lh_bool_true, pay, 2u), 0u);
    lh_test_require_eq(
        test, lh_web_ws_read(buf, 16u, lh_addr_of(opcode), lh_null, lh_null, lh_null, lh_null) > 0u,
        lh_bool_true);
    lh_test_check_eq(test, opcode, LH_WEB_WS_PONG);
    lh_test_require_gt(
        test, lh_web_ws_write(buf, sizeof(buf), LH_WEB_WS_CLOSE, lh_bool_true, lh_null, 0u), 0u);
    lh_test_require_eq(
        test, lh_web_ws_read(buf, 16u, lh_addr_of(opcode), lh_null, lh_null, lh_null, lh_null) > 0u,
        lh_bool_true);
    lh_test_check_eq(test, opcode, LH_WEB_WS_CLOSE);
}

lh_void
web_ws_length_127_roundtrip_over_64k(lh_test_t *test)
{
    lh_test_buffer_t payload;
    lh_test_buffer_t buf;

    lh_test_buffer_init(&payload, 70000U, 'z');
    lh_test_buffer_init(&buf, lh_web_ws_frame_size(payload.size), 0U);
    const lh_usize_t n = lh_web_ws_write(buf.data, buf.size, LH_WEB_WS_BIN, lh_bool_true,
                                         payload.data, payload.size);
    unsigned opcode = 0;
    lh_usize_t plen = 0;
    const unsigned char *body = lh_null;

    lh_test_require_eq(test, n, 10u + 70000u);
    lh_test_require_eq(test,
                       lh_web_ws_read(buf.data, n, lh_addr_of(opcode), lh_null, lh_addr_of(body),
                                      lh_addr_of(plen), lh_null),
                       n);
    lh_test_check_eq(test, opcode, LH_WEB_WS_BIN);
    lh_test_check_eq(test, plen, 70000u);
    lh_test_check_eq(test, body[0], 'z');
    lh_test_check_eq(test, body[69999], 'z');
    lh_test_buffer_deinit(&buf);
    lh_test_buffer_deinit(&payload);
}

lh_void
web_ws_bad_opcode_is_error(lh_test_t *test)
{
    unsigned char bad[] = {0x83, 0x00};

    lh_test_check_eq(test,
                     lh_web_ws_read(bad, sizeof(bad), lh_null, lh_null, lh_null, lh_null, lh_null),
                     (lh_usize_t)-1);
}

lh_void
web_ws_continuation_second_frame_has_cont_opcode(lh_test_t *test)
{
    unsigned opcode = 0;
    lh_bool_t fin = lh_bool_true;

    unsigned char a[16];
    lh_test_require_gt(test, lh_web_ws_write(a, sizeof(a), LH_WEB_WS_TEXT, lh_bool_false, "ab", 2u),
                       0u);
    unsigned char b[16];
    lh_test_require_gt(test, lh_web_ws_write(b, sizeof(b), LH_WEB_WS_CONT, lh_bool_true, "cd", 2u),
                       0u);
    lh_test_require_eq(test,
                       lh_web_ws_read(a, sizeof(a), lh_addr_of(opcode), lh_addr_of(fin), lh_null,
                                      lh_null, lh_null) > 0u,
                       lh_bool_true);
    lh_test_check_eq(test, opcode, LH_WEB_WS_TEXT);
    lh_test_check_eq(test, fin, lh_bool_false);
    lh_test_require_eq(test,
                       lh_web_ws_read(b, sizeof(b), lh_addr_of(opcode), lh_addr_of(fin), lh_null,
                                      lh_null, lh_null) > 0u,
                       lh_bool_true);
    lh_test_check_eq(test, opcode, LH_WEB_WS_CONT);
    lh_test_check_eq(test, fin, lh_bool_true);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(web_ws, text_roundtrip_unmasked),
    lh_test_entry_of(web_ws, masked_client_frame_unmasks),
    lh_test_entry_of(web_ws, length_126_and_prefix_is_zero),
    lh_test_entry_of(web_ws, length_127_rejects_over_max),
    lh_test_entry_of(web_ws, ping_pong_close_opcodes),
    lh_test_entry_of(web_ws, length_127_roundtrip_over_64k),
    lh_test_entry_of(web_ws, bad_opcode_is_error),
    lh_test_entry_of(web_ws, continuation_second_frame_has_cont_opcode),
};

const lh_test_list_t lh_core_web_ws_tests = lh_test_list_initializer(entries);
