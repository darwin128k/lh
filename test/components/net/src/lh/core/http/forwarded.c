#include <string.h>

#include <lh/core/http/forwarded.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* The client of a request from `proxy` with these X-Forwarded-For fields, up to a null,
   trusting 10.0.0.0/8, is `expected` as text. */
lh_void
check_client(lh_test_t *test, const char *proxy, const char *first, const char *second,
             const char *expected)
{
    const char *fields[] = {first, second};
    lh_str_view_t views[2];
    const lh_str_view_t *values[2];
    lh_usize_t count = 0U;
    char text[16] = {0};

    lh_net_cidr_t trusted;
    lh_test_check(test, lh_net_cidr_try_parse("10.0.0.0/8", 10U, &trusted));
    lh_net_ip4_t from;
    lh_test_check(test, lh_net_ip4_parse(proxy, strlen(proxy), &from));
    for (; count < 2U && fields[count] != lh_null; ++count)
    {
        lh_str_view_init(&views[count], fields[count]);
        values[count] = &views[count];
    }
    lh_net_ip4_t client;
    lh_http_forwarded_copy_client(values, count, &from, &trusted, 1U, &client);
    lh_net_ip4_format(&client, text, sizeof(text) - 1U);
    lh_test_check_text_eq(test, text, expected);
}

lh_void
lh_http_forwarded_the_rightmost_untrusted_hop_is_the_client(lh_test_t *test)
{
    check_client(test, "10.0.0.1", "1.2.3.4, 10.0.0.2", lh_null, "1.2.3.4");
    check_client(test, "10.0.0.1", "5.5.5.5, 1.2.3.4", lh_null, "1.2.3.4");
    check_client(test, "10.0.0.1", "1.2.3.4", "10.0.0.3", "1.2.3.4");
}

lh_void
lh_http_forwarded_no_header_leaves_the_proxy(lh_test_t *test)
{
    check_client(test, "10.0.0.1", lh_null, lh_null, "10.0.0.1");
}

lh_void
lh_http_forwarded_all_trusted_leaves_the_leftmost_hop(lh_test_t *test)
{
    check_client(test, "10.0.0.1", "10.0.0.9, 10.0.0.2", lh_null, "10.0.0.9");
}

lh_void
lh_http_forwarded_a_malformed_entry_ends_the_walk(lh_test_t *test)
{
    check_client(test, "10.0.0.1", "1.2.3.4, junk, 10.0.0.2", lh_null, "10.0.0.2");
    check_client(test, "10.0.0.1", "junk", lh_null, "10.0.0.1");
    check_client(test, "10.0.0.1", "1.2.3.4,", lh_null, "10.0.0.1");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_http_forwarded, the_rightmost_untrusted_hop_is_the_client),
    lh_test_entry_of(lh_http_forwarded, no_header_leaves_the_proxy),
    lh_test_entry_of(lh_http_forwarded, all_trusted_leaves_the_leftmost_hop),
    lh_test_entry_of(lh_http_forwarded, a_malformed_entry_ends_the_walk),
};

const lh_test_list_t lh_core_http_forwarded_tests = lh_test_list_initializer(entries);
