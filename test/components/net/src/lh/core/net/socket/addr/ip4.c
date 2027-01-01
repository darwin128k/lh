#include <lh/core/net/socket/addr/ip4.h>
#include <lh/core/net/socket/addr/ip4/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
net_ip4_socket_addr_make_roundtrip_via_getters(lh_test_t *test)
{
    lh_net_ip4_t ip;

    lh_net_ip4_init(lh_addr_of(ip), 192, 168, 0, 1);
    lh_net_ip4_socket_addr_t addr;

    lh_net_ip4_socket_addr_init(lh_addr_of(addr), &ip, 27015);

    lh_net_ip4_t got_ip;

    lh_net_ip4_socket_addr_get_ip(&addr, &got_ip);
    lh_test_check(test, lh_net_ip4_equals(&got_ip, &ip));
    lh_test_check_eq(test, lh_net_ip4_socket_addr_get_port(&addr), 27015U);
}

lh_void
net_ip4_socket_addr_set_port_replaces_only_port(lh_test_t *test)
{
    lh_net_ip4_t ip;

    lh_net_ip4_init(lh_addr_of(ip), 1, 2, 3, 4);
    lh_net_ip4_socket_addr_t addr;

    lh_net_ip4_socket_addr_init(lh_addr_of(addr), &ip, 80);
    lh_net_ip4_socket_addr_set_port(&addr, 443);

    lh_net_ip4_t got_ip;

    lh_net_ip4_socket_addr_get_ip(&addr, &got_ip);
    lh_test_check(test, lh_net_ip4_equals(&got_ip, &ip));
    lh_test_check_eq(test, lh_net_ip4_socket_addr_get_port(&addr), 443U);
}

lh_void
net_ip4_socket_addr_set_ip_replaces_only_ip(lh_test_t *test)
{
    lh_net_ip4_t ip;

    lh_net_ip4_init(lh_addr_of(ip), 1, 2, 3, 4);
    lh_net_ip4_socket_addr_t addr;

    lh_net_ip4_socket_addr_init(lh_addr_of(addr), &ip, 80);

    lh_net_ip4_t new_ip;

    lh_net_ip4_init(lh_addr_of(new_ip), 5, 6, 7, 8);
    lh_net_ip4_socket_addr_set_ip(&addr, &new_ip);

    lh_net_ip4_t got_ip;

    lh_net_ip4_socket_addr_get_ip(&addr, &got_ip);
    lh_test_check(test, lh_net_ip4_equals(&got_ip, &new_ip));
    lh_test_check_eq(test, lh_net_ip4_socket_addr_get_port(&addr), 80U);
}

lh_void
net_ip4_socket_addr_assign_copies_ip_and_port(lh_test_t *test)
{
    lh_net_ip4_t ip;

    lh_net_ip4_init(lh_addr_of(ip), 9, 9, 9, 9);
    lh_net_ip4_socket_addr_t src;

    lh_net_ip4_socket_addr_init(lh_addr_of(src), &ip, 1234);
    lh_net_ip4_socket_addr_t dst = {0};
    lh_net_ip4_socket_addr_assign(&dst, &src);
    lh_test_check(test, lh_net_ip4_socket_addr_equals(&dst, &src));
}

lh_void
net_ip4_socket_addr_parse_parses_valid_address(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t addr = {0};
    lh_test_require(test, lh_net_ip4_socket_addr_parse("192.168.0.1:27015", 17, &addr));
    lh_net_ip4_t ip;

    lh_net_ip4_socket_addr_get_ip(&addr, &ip);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&ip, LH_NET_IP4_OCTET_INDEX_0), 192);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&ip, LH_NET_IP4_OCTET_INDEX_3), 1);
    lh_test_check_eq(test, lh_net_ip4_socket_addr_get_port(&addr), 27015U);
}

lh_void
net_ip4_socket_addr_parse_rejects_missing_colon(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t addr = {0};
    lh_test_check(test, !lh_net_ip4_socket_addr_parse("192.168.0.1", 11, &addr));
}

lh_void
net_ip4_socket_addr_parse_rejects_invalid_ip(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t addr = {0};
    lh_test_check(test, !lh_net_ip4_socket_addr_parse("256.168.0.1:80", 14, &addr));
}

lh_void
net_ip4_socket_addr_parse_rejects_invalid_port(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t addr = {0};
    lh_test_check(test, !lh_net_ip4_socket_addr_parse("192.168.0.1:99999", 17, &addr));
}

lh_void
net_ip4_socket_addr_parse_rejects_empty_port(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t addr = {0};
    lh_test_check(test, !lh_net_ip4_socket_addr_parse("192.168.0.1:", 12, &addr));
}

lh_void
net_ip4_socket_addr_format_formats_roundtrip(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t addr = {0};
    lh_test_require(test, lh_net_ip4_socket_addr_parse("10.20.30.40:8080", 16, &addr));

    lh_char_t buf[LH_NET_IP4_SOCKET_ADDR_TEXT_MAX];
    lh_usize_t written = lh_net_ip4_socket_addr_format(&addr, buf, sizeof(buf));
    lh_test_require_eq(test, written, 16U);
    lh_test_check_chars_eq(test, buf, written, "10.20.30.40:8080");
}

lh_void
net_ip4_socket_addr_format_returns_zero_when_buffer_too_small(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t addr = {0};
    lh_test_require(test, lh_net_ip4_socket_addr_parse("255.255.255.255:65535", 21, &addr));

    lh_char_t buf[LH_NET_IP4_SOCKET_ADDR_TEXT_MAX];
    lh_test_check_eq(test, lh_net_ip4_socket_addr_format(&addr, buf, 16), 0U);
}

lh_void
net_ip4_socket_addr_equals_compares_ip_and_port(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t a = {0};
    lh_net_ip4_socket_addr_t b = {0};
    lh_test_require(test, lh_net_ip4_socket_addr_parse("1.2.3.4:80", 10, &a));
    lh_test_require(test, lh_net_ip4_socket_addr_parse("1.2.3.4:80", 10, &b));
    lh_test_check(test, lh_net_ip4_socket_addr_equals(&a, &b));

    lh_test_require(test, lh_net_ip4_socket_addr_parse("1.2.3.4:81", 10, &b));
    lh_test_check(test, !lh_net_ip4_socket_addr_equals(&a, &b));
}

lh_void
net_ip4_socket_addr_compare_ip_then_port(lh_test_t *test)
{
    lh_net_ip4_socket_addr_t a = {0};
    lh_net_ip4_socket_addr_t b = {0};
    lh_net_ip4_socket_addr_t c = {0};

    lh_test_require(test, lh_net_ip4_socket_addr_parse("1.2.3.4:80", 10, &a));
    lh_test_require(test, lh_net_ip4_socket_addr_parse("1.2.3.4:81", 10, &b));
    lh_test_require(test, lh_net_ip4_socket_addr_parse("1.2.3.5:1", 9, &c));

    lh_test_check_eq(test, lh_net_ip4_socket_addr_is_less(&a, &b), lh_bool_true);
    lh_test_check_eq(test, lh_net_ip4_socket_addr_is_less(&a, &c), lh_bool_true);
    lh_test_check_eq(test, lh_net_ip4_socket_addr_is_greater(&c, &a), lh_bool_true);
    lh_test_check_eq(test, lh_net_ip4_socket_addr_is_at_least(&b, &a), lh_bool_true);
}

lh_void
net_ip4_socket_addr_initializer_fills_ip_then_port(lh_test_t *test)
{
    const lh_net_ip4_socket_addr_t addr =
        lh_net_ip4_socket_addr_initializer(lh_initializer(lh_initializer(127, 0, 0, 1)), 502);

    lh_test_check_eq(test, addr.ip.octets[0], 127);
    lh_test_check_eq(test, addr.ip.octets[3], 1);
    lh_test_check_eq(test, addr.port, 502);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(net_ip4_socket_addr_make, roundtrip_via_getters),
    lh_test_entry_of(net_ip4_socket_addr_set_port, replaces_only_port),
    lh_test_entry_of(net_ip4_socket_addr_set_ip, replaces_only_ip),
    lh_test_entry_of(net_ip4_socket_addr_assign, copies_ip_and_port),
    lh_test_entry_of(net_ip4_socket_addr_parse, parses_valid_address),
    lh_test_entry_of(net_ip4_socket_addr_parse, rejects_missing_colon),
    lh_test_entry_of(net_ip4_socket_addr_parse, rejects_invalid_ip),
    lh_test_entry_of(net_ip4_socket_addr_parse, rejects_invalid_port),
    lh_test_entry_of(net_ip4_socket_addr_parse, rejects_empty_port),
    lh_test_entry_of(net_ip4_socket_addr_format, formats_roundtrip),
    lh_test_entry_of(net_ip4_socket_addr_format, returns_zero_when_buffer_too_small),
    lh_test_entry_of(net_ip4_socket_addr_equals, compares_ip_and_port),
    lh_test_entry_of(net_ip4_socket_addr_compare, ip_then_port),
    lh_test_entry_of(net_ip4_socket_addr_initializer, fills_ip_then_port),
};

const lh_test_list_t lh_core_net_socket_addr_ip4_tests = lh_test_list_initializer(entries);
