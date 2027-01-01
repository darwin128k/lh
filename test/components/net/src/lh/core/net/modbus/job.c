#include <lh/core/net/modbus/job.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* -- A job: one request written down ------------------------------------------ */

lh_void
lh_mb_job_a_read_is_owned_by_nobody_and_writes_nothing(lh_test_t *test)
{
    lh_mb_job_t job;

    lh_mb_job_init_read(&job, 3, LH_MB_FC_READ_INPUT, 65000, 13);
    lh_test_check_eq(test, lh_mb_job_get_unit(&job), 3);
    lh_test_check_eq(test, lh_mb_job_get_fc(&job), LH_MB_FC_READ_INPUT);
    lh_test_check_eq(test, lh_mb_job_get_address(&job), 65000);
    lh_test_check_eq(test, lh_mb_job_get_count(&job), 13);
    lh_test_check_eq(test, lh_mb_job_get_owner(&job), 0U);
    lh_test_check_eq(test, lh_mb_job_get_ticket(&job), 0U);
    lh_test_check(test, !lh_mb_job_is_write(&job));
}

lh_void
lh_mb_job_a_write_keeps_a_copy_of_its_words(lh_test_t *test)
{
    lh_u16_t words[2] = {0xA120, 0x0007};
    lh_mb_job_t job;

    lh_mb_job_init_write(&job, 1, LH_MB_FC_WRITE_MANY, 32772, words, 2);
    words[0] = 0;
    lh_test_check(test, lh_mb_job_is_write(&job));
    /* The caller may reuse its buffer. */
    lh_test_check_eq(test, lh_mb_job_get_values(&job)[0], 0xA120);
    lh_test_check_eq(test, lh_mb_job_get_values(&job)[1], 0x0007);
}

lh_void
lh_mb_job_a_write_longer_than_the_protocol_allows_is_cut(lh_test_t *test)
{
    lh_u16_t words[200] = {0};
    lh_mb_job_t job;

    lh_mb_job_init_write(&job, 1, LH_MB_FC_WRITE_MANY, 0, words, 200);
    lh_test_check_eq(test, lh_mb_job_get_count(&job), LH_MB_WRITE_MAX);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb_job, a_read_is_owned_by_nobody_and_writes_nothing),
    lh_test_entry_of(lh_mb_job, a_write_keeps_a_copy_of_its_words),
    lh_test_entry_of(lh_mb_job, a_write_longer_than_the_protocol_allows_is_cut),
};

const lh_test_list_t lh_core_net_modbus_job_tests = lh_test_list_initializer(entries);
