#include <string.h>

#include <lh/core/net/authority.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* "host|port" or "fail", for one call. */
lh_test_string_t
split(const char *text)
{
    lh_net_port_t port = 7U;
    lh_bool_t has_port = lh_bool_false;

    lh_str_view_t host;
    if (!lh_net_authority_try_split(text, strlen(text), &host, &port, &has_port))
    {
        return lh_test_string_from("fail");
    }
    lh_test_string_t result =
        lh_test_string_from_bytes(lh_str_view_get_data(&host), lh_str_view_get_size(&host));
    lh_test_string_append(&result, "|");
    if (has_port)
    {
        lh_test_string_append_number(&result, port);
    }
    else
    {
        lh_test_string_append(&result, "-");
    }
    return result;
}

lh_void
net_authority_splits_the_forms_an_address_takes(lh_test_t *test)
{
    lh_test_check_string_eq(test, split("192.0.2.10:27015"), "192.0.2.10|27015");
    lh_test_check_string_eq(test, split("example.org"), "example.org|-");
    lh_test_check_string_eq(test, split("example.org:80"), "example.org|80");
    lh_test_check_string_eq(test, split("2001:db8::1"), "2001:db8::1|-");
    lh_test_check_string_eq(test, split("[2001:db8::1]:443"), "2001:db8::1|443");
    lh_test_check_string_eq(test, split("[::1]"), "::1|-");
}

lh_void
net_authority_refuses_malformed_text(lh_test_t *test)
{
    lh_test_check_string_eq(test, split(""), "fail");
    lh_test_check_string_eq(test, split("[::1"), "fail");
    lh_test_check_string_eq(test, split("[::1]x"), "fail");
    lh_test_check_string_eq(test, split("[]:80"), "fail");
    lh_test_check_string_eq(test, split(":80"), "fail");
    lh_test_check_string_eq(test, split("a:"), "fail");
    lh_test_check_string_eq(test, split("a:65536"), "fail");
    lh_test_check_string_eq(test, split("a:abc"), "fail");
    lh_test_check_string_eq(test, split("a b:80"), "fail");
    lh_test_check_string_eq(test, split("a\r\nb"), "fail");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(net_authority, splits_the_forms_an_address_takes),
    lh_test_entry_of(net_authority, refuses_malformed_text),
};

const lh_test_list_t lh_core_net_authority_tests = lh_test_list_initializer(entries);
