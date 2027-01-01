#include <lh/core/net/modbus/health.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* -- Health: gone only after failures in a row --------------------------------- */

lh_void
lh_mb_health_a_stall_is_not_a_lost_device(lh_test_t *test)
{
    lh_mb_health_t h;

    lh_mb_health_init(&h, LH_MB_HEALTH_LIMIT);
    /* A device busy for a second: one or two requests lost, then answers again. */
    lh_mb_health_count_failure(&h);
    lh_mb_health_count_failure(&h);
    lh_test_check(test, !lh_mb_health_is_lost(&h));
    lh_mb_health_count_answer(&h);
    lh_test_check_eq(test, lh_mb_health_get_failures(&h), 0);
    for (int i = 0; i < 9; ++i)
    {
        lh_mb_health_count_failure(&h);
    }
    /* Nine in a row. */
    lh_test_check(test, !lh_mb_health_is_lost(&h));
    lh_mb_health_count_failure(&h);
    /* The tenth. */
    lh_test_check(test, lh_mb_health_is_lost(&h));
    lh_mb_health_count_failure(&h);
    /* Counted up to the limit only. */
    lh_test_check_eq(test, lh_mb_health_get_failures(&h), LH_MB_HEALTH_LIMIT);
    lh_mb_health_count_answer(&h);
    /* One answer and it is back. */
    lh_test_check(test, !lh_mb_health_is_lost(&h));
}

lh_void
lh_mb_health_a_limit_of_zero_is_one(lh_test_t *test)
{
    lh_mb_health_t h;

    lh_mb_health_init(&h, 0);
    lh_test_check_eq(test, lh_mb_health_get_limit(&h), 1);
    lh_mb_health_count_failure(&h);
    lh_test_check(test, lh_mb_health_is_lost(&h));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb_health, a_stall_is_not_a_lost_device),
    lh_test_entry_of(lh_mb_health, a_limit_of_zero_is_one),
};

const lh_test_list_t lh_core_net_modbus_health_tests = lh_test_list_initializer(entries);
