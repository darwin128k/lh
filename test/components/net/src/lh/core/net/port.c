#include <lh/core/net/port.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

lh_void
net_port_parse_parses_valid_port(lh_test_t *test)
{
    lh_net_port_t port = 0;
    lh_test_require(test, lh_net_port_parse("27015", 5, &port));
    lh_test_check_eq(test, port, 27015U);
}

lh_void
net_port_parse_parses_zero_and_max(lh_test_t *test)
{
    lh_net_port_t port = 0;
    lh_test_require(test, lh_net_port_parse("0", 1, &port));
    lh_test_check_eq(test, port, 0U);

    lh_test_require(test, lh_net_port_parse("65535", 5, &port));
    lh_test_check_eq(test, port, 65535U);
}

lh_void
net_port_parse_rejects_above_max(lh_test_t *test)
{
    lh_net_port_t port = 0;
    lh_test_check(test, !lh_net_port_parse("65536", 5, &port));
}

lh_void
net_port_parse_rejects_leading_zero(lh_test_t *test)
{
    lh_net_port_t port = 0;
    lh_test_check(test, !lh_net_port_parse("0080", 4, &port));
}

lh_void
net_port_parse_rejects_empty_input(lh_test_t *test)
{
    lh_net_port_t port = 0;
    lh_test_check(test, !lh_net_port_parse("", 0, &port));
}

lh_void
net_port_compare_suite(lh_test_t *test)
{
    lh_test_check_eq(test, lh_net_port_equals(80, 80), lh_bool_true);
    lh_test_check_eq(test, lh_net_port_equals(80, 81), lh_bool_false);
    lh_test_check_eq(test, lh_net_port_is_at_least(81, 80), lh_bool_true);
    lh_test_check_eq(test, lh_net_port_is_less(80, 81), lh_bool_true);
    lh_test_check_eq(test, lh_net_port_is_greater(81, 80), lh_bool_true);
}

lh_void
net_port_parse_rejects_non_digit(lh_test_t *test)
{
    lh_net_port_t port = 0;
    lh_test_check(test, !lh_net_port_parse("80a", 3, &port));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(net_port_parse, parses_valid_port),
    lh_test_entry_of(net_port_parse, parses_zero_and_max),
    lh_test_entry_of(net_port_parse, rejects_above_max),
    lh_test_entry_of(net_port_parse, rejects_leading_zero),
    lh_test_entry_of(net_port_parse, rejects_empty_input),
    lh_test_entry_of(net_port_compare, suite),
    lh_test_entry_of(net_port_parse, rejects_non_digit),
};

const lh_test_list_t lh_core_net_port_tests = lh_test_list_initializer(entries);
