#include <string.h>

#include <lh/core/net/ip.h>
#include <lh/core/net/ip/initializer.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
net_ip4_make_roundtrip_via_get_octet(lh_test_t *test)
{
    lh_net_ip4_t addr;

    lh_net_ip4_init(lh_addr_of(addr), 192, 168, 0, 1);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_0), 192);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_1), 168);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_2), 0);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_3), 1);
}

lh_void
net_ip4_set_octet_replaces_single_octet(lh_test_t *test)
{
    lh_net_ip4_t addr;

    lh_net_ip4_init(lh_addr_of(addr), 1, 2, 3, 4);
    lh_net_ip4_set_octet(&addr, LH_NET_IP4_OCTET_INDEX_2, 99);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_0), 1);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_2), 99);
}

lh_void
net_ip4_assign_copies_all_octets(lh_test_t *test)
{
    lh_net_ip4_t src;

    lh_net_ip4_init(lh_addr_of(src), 10, 20, 30, 40);
    lh_net_ip4_t dst;

    lh_net_ip4_init(lh_addr_of(dst), 0, 0, 0, 0);
    lh_net_ip4_assign(&dst, &src);
    lh_test_check(test, lh_net_ip4_equals(&dst, &src));
}

lh_void
net_ip4_parse_parses_valid_address(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_require(test, lh_net_ip4_parse("192.168.0.1", 11, &addr));
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_0), 192);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_1), 168);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_2), 0);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_3), 1);
}

lh_void
net_ip4_parse_parses_all_zero_and_all_max(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_require(test, lh_net_ip4_parse("0.0.0.0", 7, &addr));
    lh_test_check(test, lh_net_ip4_equals(&addr, &addr));

    lh_test_require(test, lh_net_ip4_parse("255.255.255.255", 15, &addr));
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_0), 255);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&addr, LH_NET_IP4_OCTET_INDEX_3), 255);
}

lh_void
net_ip4_parse_rejects_octet_above_255(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_check(test, !lh_net_ip4_parse("256.0.0.1", 9, &addr));
}

lh_void
net_ip4_parse_rejects_leading_zero_octet(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_check(test, !lh_net_ip4_parse("192.168.001.1", 13, &addr));
}

lh_void
net_ip4_parse_rejects_missing_octet(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_check(test, !lh_net_ip4_parse("192.168.1", 9, &addr));
}

lh_void
net_ip4_parse_rejects_trailing_garbage(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_check(test, !lh_net_ip4_parse("192.168.0.1x", 12, &addr));
}

lh_void
net_ip4_parse_rejects_empty_octet(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_check(test, !lh_net_ip4_parse("192..0.1", 8, &addr));
}

lh_void
net_ip4_format_formats_roundtrip(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_require(test, lh_net_ip4_parse("10.20.30.40", 11, &addr));

    lh_char_t buf[LH_NET_IP4_TEXT_MAX];
    lh_usize_t written = lh_net_ip4_format(&addr, buf, sizeof(buf));
    lh_test_require_eq(test, written, 11U);
    lh_test_check_chars_eq(test, buf, written, "10.20.30.40");
}

lh_void
net_ip4_format_returns_zero_when_buffer_too_small(lh_test_t *test)
{
    lh_net_ip4_t addr = {0};
    lh_test_require(test, lh_net_ip4_parse("255.255.255.255", 15, &addr));

    lh_char_t buf[LH_NET_IP4_TEXT_MAX];
    lh_test_check_eq(test, lh_net_ip4_format(&addr, buf, 5), 0U);
}

lh_void
net_ip4_equals_compares_octets(lh_test_t *test)
{
    lh_net_ip4_t a = {0};
    lh_net_ip4_t b = {0};
    lh_test_require(test, lh_net_ip4_parse("1.2.3.4", 7, &a));
    lh_test_require(test, lh_net_ip4_parse("1.2.3.4", 7, &b));
    lh_test_check(test, lh_net_ip4_equals(&a, &b));

    lh_test_require(test, lh_net_ip4_parse("1.2.3.5", 7, &b));
    lh_test_check(test, !lh_net_ip4_equals(&a, &b));
}

lh_void
net_ip4_is_loopback_matches_127_net(lh_test_t *test)
{
    lh_net_ip4_t loop;

    lh_net_ip4_init(lh_addr_of(loop), 127, 0, 0, 1);
    lh_net_ip4_t public_addr;

    lh_net_ip4_init(lh_addr_of(public_addr), 8, 8, 8, 8);
    lh_test_check(test, lh_net_ip4_is_loopback(&loop));
    lh_test_check(test, !lh_net_ip4_is_loopback(&public_addr));
}

lh_void
net_ip4_compare_lexicographic_octets(lh_test_t *test)
{
    lh_net_ip4_t a;

    lh_net_ip4_init(lh_addr_of(a), 10, 0, 0, 1);
    lh_net_ip4_t b;
    lh_net_ip4_init(lh_addr_of(b), 10, 0, 0, 2);
    lh_net_ip4_t c;
    lh_net_ip4_init(lh_addr_of(c), 11, 0, 0, 0);

    lh_test_check_eq(test, lh_net_ip4_equals(lh_addr_of(a), lh_addr_of(a)), lh_bool_true);
    lh_test_check_eq(test, lh_net_ip4_is_less(lh_addr_of(a), lh_addr_of(b)), lh_bool_true);
    lh_test_check_eq(test, lh_net_ip4_is_less(lh_addr_of(a), lh_addr_of(c)), lh_bool_true);
    lh_test_check_eq(test, lh_net_ip4_is_greater(lh_addr_of(c), lh_addr_of(a)), lh_bool_true);
    lh_test_check_eq(test, lh_net_ip4_is_at_least(lh_addr_of(b), lh_addr_of(a)), lh_bool_true);
}

lh_void
net_ip4_is_private_matches_rfc1918(lh_test_t *test)
{
    lh_net_ip4_t ten;

    lh_net_ip4_init(lh_addr_of(ten), 10, 1, 2, 3);
    lh_net_ip4_t one_seventy_two;

    lh_net_ip4_init(lh_addr_of(one_seventy_two), 172, 16, 0, 1);
    lh_net_ip4_t one_ninety_two;

    lh_net_ip4_init(lh_addr_of(one_ninety_two), 192, 168, 1, 1);
    lh_net_ip4_t public_addr;

    lh_net_ip4_init(lh_addr_of(public_addr), 8, 8, 8, 8);
    lh_net_ip4_t loop;

    lh_net_ip4_init(lh_addr_of(loop), 127, 0, 0, 1);

    lh_test_check(test, lh_net_ip4_is_private(&ten));
    lh_test_check(test, lh_net_ip4_is_private(&one_seventy_two));
    lh_test_check(test, lh_net_ip4_is_private(&one_ninety_two));
    lh_test_check(test, !lh_net_ip4_is_private(&public_addr));
    lh_test_check(test, !lh_net_ip4_is_private(&loop));
}

lh_void
net_ip4_initializer_takes_octets_in_dotted_order(lh_test_t *test)
{
    const lh_net_ip4_t ip = lh_net_ip4_initializer(192, 168, 0, 1);

    lh_test_check_eq(test, ip.octets[0], 192);
    lh_test_check_eq(test, ip.octets[1], 168);
    lh_test_check_eq(test, ip.octets[2], 0);
    lh_test_check_eq(test, ip.octets[3], 1);
}

lh_void
net_ip4_public_excludes_every_special_purpose_block(lh_test_t *test)
{
    const char *special[] = {"0.1.2.3",     "10.0.0.1",   "100.64.0.1",     "127.0.0.1",
                             "169.254.1.1", "172.16.0.1", "192.0.0.5",      "192.168.1.1",
                             "198.18.0.1",  "224.0.0.1",  "255.255.255.255"};
    lh_net_ip4_t ip;

    for (lh_usize_t i_text = 0; i_text < sizeof(special) / sizeof(special[0]); ++i_text)
    {
        const char *text = special[i_text];

        lh_test_at(test, text);
        lh_test_require(test, lh_net_ip4_parse(text, strlen(text), &ip));
        lh_test_at(test, text);
        lh_test_check(test, !lh_net_ip4_is_public(&ip));
    }
    lh_test_require(test, lh_net_ip4_parse("8.8.8.8", 7, &ip));
    lh_test_check(test, lh_net_ip4_is_public(&ip));
    lh_test_require(test, lh_net_ip4_parse("100.128.0.1", 11, &ip));
    lh_test_check(test, lh_net_ip4_is_public(&ip));
}

lh_void
net_ip4_round_trips_through_a_host_order_number(lh_test_t *test)
{
    lh_net_ip4_t ip;

    lh_net_ip4_init_by_u32(&ip, 0x01020304U);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&ip, 0), 1U);
    lh_test_check_eq(test, lh_net_ip4_get_octet(&ip, 3), 4U);
    lh_test_check_eq(test, lh_net_ip4_to_u32(&ip), 0x01020304U);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(net_ip4_make, roundtrip_via_get_octet),
    lh_test_entry_of(net_ip4_set_octet, replaces_single_octet),
    lh_test_entry_of(net_ip4_assign, copies_all_octets),
    lh_test_entry_of(net_ip4_parse, parses_valid_address),
    lh_test_entry_of(net_ip4_parse, parses_all_zero_and_all_max),
    lh_test_entry_of(net_ip4_parse, rejects_octet_above_255),
    lh_test_entry_of(net_ip4_parse, rejects_leading_zero_octet),
    lh_test_entry_of(net_ip4_parse, rejects_missing_octet),
    lh_test_entry_of(net_ip4_parse, rejects_trailing_garbage),
    lh_test_entry_of(net_ip4_parse, rejects_empty_octet),
    lh_test_entry_of(net_ip4_format, formats_roundtrip),
    lh_test_entry_of(net_ip4_format, returns_zero_when_buffer_too_small),
    lh_test_entry_of(net_ip4_equals, compares_octets),
    lh_test_entry_of(net_ip4_is_loopback, matches_127_net),
    lh_test_entry_of(net_ip4_compare, lexicographic_octets),
    lh_test_entry_of(net_ip4_is_private, matches_rfc1918),
    lh_test_entry_of(net_ip4_initializer, takes_octets_in_dotted_order),
    lh_test_entry_of(net_ip4, public_excludes_every_special_purpose_block),
    lh_test_entry_of(net_ip4, round_trips_through_a_host_order_number),
};

const lh_test_list_t lh_core_net_ip_tests = lh_test_list_initializer(entries);
