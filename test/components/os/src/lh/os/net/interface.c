#include <lh/os/net/interface.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct seen
{
    unsigned count;
    lh_bool_t loopback;
};

typedef struct seen seen_t;

lh_void
interface_note(lh_ptr user, const lh_net_ip4_t *ip)
{
    seen_t *const s = (seen_t *)user;
    ++s->count;
    if (lh_net_ip4_is_loopback(ip))
    {
        s->loopback = lh_bool_true;
    }
}

lh_void
os_net_interface_each_ip4_lists_the_loopback(lh_test_t *test)
{
    seen_t s = {0U, lh_bool_false};

    lh_test_require(test, lh_os_net_interface_each_ip4(interface_note, &s));
    lh_test_check_gt(test, s.count, 0U);
    lh_test_check(test, s.loopback);
}

lh_void
os_net_interface_each_ip4_needs_a_callback(lh_test_t *test)
{
    lh_test_check(test, !lh_os_net_interface_each_ip4(lh_null, lh_null));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_net_interface, each_ip4_lists_the_loopback),
    lh_test_entry_of(os_net_interface, each_ip4_needs_a_callback),
};

const lh_test_list_t lh_os_net_interface_tests = lh_test_list_initializer(entries);
