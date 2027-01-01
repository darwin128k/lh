#include <string.h>

#include <lh/core/net/cidr.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_bool_t
cidr_parse(const char *text, lh_net_cidr_t *out)
{
    return lh_net_cidr_try_parse(text, strlen(text), out) != lh_bool_false;
}

lh_bool_t
contains(const lh_net_cidr_t *block, lh_u8_t a, lh_u8_t b, lh_u8_t c, lh_u8_t d)
{
    lh_net_ip4_t address;

    lh_net_ip4_init(&address, a, b, c, d);
    return lh_net_cidr_contains(block, &address) != lh_bool_false;
}

lh_void
lh_net_cidr_a_block_holds_its_addresses(lh_test_t *test)
{
    lh_net_cidr_t block;

    lh_test_require(test, cidr_parse("10.1.2.3/8", &block));
    lh_test_check_eq(test, lh_net_cidr_get_net(&block), 0x0A000000U);
    lh_test_check_eq(test, lh_net_cidr_get_mask(&block), 0xFF000000U);
    lh_test_check(test, contains(&block, 10, 200, 0, 1));
    lh_test_check(test, !contains(&block, 11, 0, 0, 1));
}

lh_void
lh_net_cidr_a_bare_address_is_one_address(lh_test_t *test)
{
    lh_net_cidr_t block;

    lh_test_require(test, cidr_parse("192.168.0.7", &block));
    lh_test_check(test, contains(&block, 192, 168, 0, 7));
    lh_test_check(test, !contains(&block, 192, 168, 0, 8));
}

lh_void
lh_net_cidr_slash_zero_holds_everything(lh_test_t *test)
{
    lh_net_cidr_t block;

    lh_test_require(test, cidr_parse("0.0.0.0/0", &block));
    lh_test_check(test, contains(&block, 8, 8, 8, 8));
    lh_test_check(test, contains(&block, 255, 255, 255, 255));
}

lh_void
lh_net_cidr_malformed_text_is_refused(lh_test_t *test)
{
    lh_net_cidr_t block;

    lh_test_check(test, !cidr_parse("", &block));
    lh_test_check(test, !cidr_parse("/8", &block));
    lh_test_check(test, !cidr_parse("10.0.0.0/", &block));
    lh_test_check(test, !cidr_parse("10.0.0.0/33", &block));
    lh_test_check(test, !cidr_parse("10.0.0.0/8x", &block));
    lh_test_check(test, !cidr_parse("10.0.0/8", &block));
    lh_test_check(test, !cidr_parse("host/8", &block));
}

lh_void
lh_net_cidr_a_list_holds_what_any_block_holds(lh_test_t *test)
{
    lh_net_cidr_t list[2];

    lh_test_require(test, cidr_parse("10.0.0.0/8", &list[0]));
    lh_test_require(test, cidr_parse("127.0.0.1", &list[1]));
    lh_net_ip4_t address;
    lh_net_ip4_init(&address, 127, 0, 0, 1);
    lh_test_check(test, lh_net_cidr_list_contains(list, 2U, &address));
    lh_net_ip4_init(&address, 127, 0, 0, 2);
    lh_test_check(test, !lh_net_cidr_list_contains(list, 2U, &address));
    lh_test_check(test, !lh_net_cidr_list_contains(lh_null, 0U, &address));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_net_cidr, a_block_holds_its_addresses),
    lh_test_entry_of(lh_net_cidr, a_bare_address_is_one_address),
    lh_test_entry_of(lh_net_cidr, slash_zero_holds_everything),
    lh_test_entry_of(lh_net_cidr, malformed_text_is_refused),
    lh_test_entry_of(lh_net_cidr, a_list_holds_what_any_block_holds),
};

const lh_test_list_t lh_core_net_cidr_tests = lh_test_list_initializer(entries);
