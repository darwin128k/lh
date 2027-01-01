#include <string.h>

#include <lh/core/net/modbus.h>
#include <lh/core/net/modbus/batch.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* A device that serves the jobs of a batch, and what a device does wrong is a field. */
/* Registers a device has, and requests it remembers. */
enum
{
    registers_max = 512,
    asked_max = 32
};

struct request
{
    lh_u8_t fc;
    lh_u16_t address;
    lh_u16_t count;
};

typedef struct request request_t;

struct device
{
    lh_u16_t registers[registers_max];
    /* A write that covers it is refused with this code. */
    lh_u8_t refuse_at[registers_max];
    /* A write that covers it goes unanswered. */
    lh_bool_t lose_write_at[registers_max];
    /* The first write that covers it is answered and not applied. */
    lh_bool_t ignore_first_write_at[registers_max];
    /* Added to every word written. */
    lh_u16_t bias;
    /* No read is answered. */
    lh_bool_t lose_reads;
    struct request asked[asked_max];
    lh_usize_t asked_count;
};

typedef struct device device_t;

/* The requests with this function code. */
int
device_count(const struct device *self, lh_u8_t fc)
{
    int n = 0;

    for (lh_usize_t i = 0; i < self->asked_count; ++i)
    {
        n += self->asked[i].fc == fc ? 1 : 0;
    }
    return n;
}

int
device_writes(const struct device *self)
{
    return device_count(self, LH_MB_FC_WRITE_ONE) + device_count(self, LH_MB_FC_WRITE_MANY);
}

/* The job as the device would answer it, put into the batch. */
lh_void
device_serve(struct device *self, lh_mb_batch_t *batch, const lh_mb_job_t *job)
{
    const lh_u16_t address = lh_mb_job_get_address(job);
    const lh_u16_t count = lh_mb_job_get_count(job);
    struct request *asked = &self->asked[self->asked_count++];

    asked->fc = lh_mb_job_get_fc(job);
    asked->address = address;
    asked->count = count;
    if (!lh_mb_job_is_write(job))
    {
        lh_mb_batch_settle(batch, self->lose_reads ? lh_mb_status_short : lh_mb_status_ok, 0,
                           &self->registers[address], count);
        return;
    }
    for (lh_u16_t at = address; at < address + count; ++at)
    {
        if (self->lose_write_at[at])
        {
            lh_mb_batch_settle(batch, lh_mb_status_short, 0, lh_null, 0);
            return;
        }
        if (self->refuse_at[at] != 0)
        {
            lh_mb_batch_settle(batch, lh_mb_status_exception, self->refuse_at[at], lh_null, 0);
            return;
        }
    }
    for (lh_u16_t i = 0; i < count; ++i)
    {
        if (self->ignore_first_write_at[address + i])
        {
            self->ignore_first_write_at[address + i] = lh_bool_false;
            continue;
        }
        self->registers[address + i] = (lh_u16_t)(lh_mb_job_get_values(job)[i] + self->bias);
    }
    lh_mb_batch_settle(batch, lh_mb_status_ok, 0, lh_null, 0);
}

/* Every step of the batch, until none is left. */
lh_void
device_run(struct device *self, lh_mb_batch_t *batch)
{
    lh_mb_job_t job;

    while (self->asked_count < asked_max && lh_mb_batch_try_next(batch, &job))
    {
        device_serve(self, batch, &job);
    }
}

lh_mb_batch_item_t
item(const lh_mb_batch_t *batch, lh_u16_t index)
{
    return (lh_mb_batch_item_t)(lh_mb_batch_get_items(batch)[index]);
}

/* The values of a batch, as a list in braces. */
#define words_of(...) ((const lh_u16_t[]){__VA_ARGS__})

/* The batch, the device and a job to make, which a test needs and does not want to declare. */
struct lh_mb_batch_test
{
    lh_mb_batch_t batch;
    lh_mb_job_t job;
    struct device dev;
};

typedef struct lh_mb_batch_test lh_mb_batch_test_t;

lh_void
lh_mb_batch_test_init(lh_mb_batch_test_t *self)
{
    const lh_mb_batch_test_t zero = {0};

    *self = zero;
    memset(&self->dev, 0, sizeof(self->dev));
}

/* -- Taking a batch ----------------------------------------------------------- */

lh_void
lh_mb_batch_test_a_batch_takes_ascending_addresses_and_one_batch_at_a_time(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_check(test, lh_mb_batch_is_idle(&self.batch));
    /* The same register twice. */
    lh_test_check(test,
                  !lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 10), words_of(1, 2), 2));
    /* Descending. */
    lh_test_check(test,
                  !lh_mb_batch_try_begin(&self.batch, 1, words_of(11, 10), words_of(1, 2), 2));
    /* A refused batch is not taken. */
    lh_test_check(test, lh_mb_batch_is_idle(&self.batch));
    lh_mb_batch_try_begin(&self.batch, 1, (const lh_u16_t *)&self.batch,
                          (const lh_u16_t *)&self.batch, 0);
    /* No values at all. */
    lh_test_check(test, lh_mb_batch_is_idle(&self.batch));
    lh_u16_t many[LH_MB_BATCH_MAX + 1];

    for (lh_usize_t i = 0; i < LH_MB_BATCH_MAX + 1; ++i)
    {
        many[i] = (lh_u16_t)i;
    }
    /* More than a batch holds. */
    lh_test_check(test, !lh_mb_batch_try_begin(&self.batch, 1, many, many, LH_MB_BATCH_MAX + 1));
    lh_test_check(test, lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 11), words_of(1, 2), 2));
    lh_test_check(test, !lh_mb_batch_is_idle(&self.batch));
    /* One batch at a time. */
    lh_test_check(test, !lh_mb_batch_try_begin(&self.batch, 1, words_of(20), words_of(3), 1));
    lh_mb_batch_release(&self.batch);
    /* Free again once released. */
    lh_test_check(test, lh_mb_batch_try_begin(&self.batch, 1, words_of(20), words_of(3), 1));
}

/* -- The writes --------------------------------------------------------------- */

lh_void
lh_mb_batch_test_consecutive_values_go_in_one_write_and_a_lone_value_in_a_write_one(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_require(test, lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 11, 12, 20, 30, 31),
                                                words_of(1, 2, 3, 4, 5, 6), 6));
    device_run(&self.dev, &self.batch);
    /* Three writes and three read-backs. */
    lh_test_require_eq(test, self.dev.asked_count, 6U);
    lh_test_check_eq(test, self.dev.asked[0].fc, LH_MB_FC_WRITE_MANY);
    lh_test_check_eq(test, self.dev.asked[0].address, 10);
    lh_test_check_eq(test, self.dev.asked[0].count, 3);
    lh_test_check_eq(test, self.dev.asked[1].fc, LH_MB_FC_WRITE_ONE);
    lh_test_check_eq(test, self.dev.asked[1].address, 20);
    lh_test_check_eq(test, self.dev.asked[2].fc, LH_MB_FC_WRITE_MANY);
    lh_test_check_eq(test, self.dev.asked[2].address, 30);
    lh_test_check_eq(test, self.dev.asked[2].count, 2);
    lh_test_check_eq(test, self.dev.registers[12], 3);
    lh_test_check_eq(test, self.dev.registers[31], 6);
    lh_test_check(test, lh_mb_batch_is_finished(&self.batch));
    lh_test_check_eq(test, lh_mb_batch_count_items(&self.batch, lh_mb_batch_item_confirmed), 6);
}

lh_void
lh_mb_batch_test_the_step_says_which_values_it_covers(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_require(test, lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 11, 20, 30),
                                                words_of(1, 2, 3, 4), 4));
    lh_test_require(test, lh_mb_batch_try_next(&self.batch, &self.job));
    lh_test_check_eq(test, lh_mb_batch_get_first(&self.batch), 0);
    lh_test_check_eq(test, lh_mb_batch_get_span(&self.batch), 2);
    lh_test_require(test, lh_mb_batch_try_next(&self.batch, &self.job));
    lh_test_check_eq(test, lh_mb_batch_get_first(&self.batch), 2);
    lh_test_check_eq(test, lh_mb_batch_get_span(&self.batch), 1);
}

lh_void
lh_mb_batch_test_registers_between_two_values_are_never_written(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    self.dev.registers[15] = 777;
    lh_mb_batch_init(&self.batch, 2, 10);
    lh_test_require(test,
                    lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 20), words_of(1, 2), 2));
    device_run(&self.dev, &self.batch);
    lh_test_check_eq(test, self.dev.registers[15], 777);
    /* One write for each, a gap is crossed by a read only. */
    lh_test_check_eq(test, device_writes(&self.dev), 2);
}

/* -- The read-backs ----------------------------------------------------------- */

lh_void
lh_mb_batch_test_a_read_back_crosses_a_gap_when_it_may(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    lh_mb_batch_init(&self.batch, 2, 10);
    lh_test_require(test, lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 11, 12, 20, 30, 31),
                                                words_of(1, 2, 3, 4, 5, 6), 6));
    device_run(&self.dev, &self.batch);
    /* Three writes and one read-back. */
    lh_test_require_eq(test, self.dev.asked_count, 4U);
    lh_test_check_eq(test, self.dev.asked[3].fc, LH_MB_FC_READ_HOLDING);
    lh_test_check_eq(test, self.dev.asked[3].address, 10);
    lh_test_check_eq(test, self.dev.asked[3].count, 22);
    lh_test_check_eq(test, lh_mb_batch_count_items(&self.batch, lh_mb_batch_item_confirmed), 6);
}

lh_void
lh_mb_batch_test_a_read_back_does_not_cross_a_gap_wider_than_it_may(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    lh_mb_batch_init(&self.batch, 2, 7);
    lh_test_require(
        test, lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 18, 30), words_of(1, 2, 3), 3));
    device_run(&self.dev, &self.batch);
    /* 10 and 18 are seven registers apart: one read; 30 is eleven past 18: another. */
    lh_test_require_eq(test, device_count(&self.dev, LH_MB_FC_READ_HOLDING), 2);
    lh_test_check_eq(test, self.dev.asked[3].address, 10);
    lh_test_check_eq(test, self.dev.asked[3].count, 9);
    lh_test_check_eq(test, self.dev.asked[4].address, 30);
}

lh_void
lh_mb_batch_test_a_read_back_is_no_wider_than_a_read_may_be(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    lh_mb_batch_init(&self.batch, 2, 1000);
    lh_test_require(
        test, lh_mb_batch_try_begin(&self.batch, 1, words_of(0, 100, 200), words_of(1, 2, 3), 3));
    device_run(&self.dev, &self.batch);
    lh_test_require_eq(test, device_count(&self.dev, LH_MB_FC_READ_HOLDING), 2);
    lh_test_check_eq(test, self.dev.asked[3].address, 0);
    lh_test_check_eq(test, self.dev.asked[3].count, 101);
    lh_test_check_eq(test, self.dev.asked[4].address, 200);
    lh_test_check_eq(test, lh_mb_batch_count_items(&self.batch, lh_mb_batch_item_confirmed), 3);
}

/* -- What happened to each ---------------------------------------------------- */

lh_void
lh_mb_batch_test_a_group_of_three_with_the_second_refused_says_so_for_that_one_only(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    self.dev.registers[200] = 55;
    self.dev.refuse_at[200] = 2;
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_require(
        test, lh_mb_batch_try_begin(&self.batch, 1, words_of(100, 200, 300), words_of(1, 2, 3), 3));
    device_run(&self.dev, &self.batch);
    lh_test_check_eq(test, item(&self.batch, 0), lh_mb_batch_item_confirmed);
    lh_test_check_eq(test, item(&self.batch, 1), lh_mb_batch_item_refused);
    lh_test_check_eq(test, item(&self.batch, 2), lh_mb_batch_item_confirmed);
    lh_test_check_eq(test, lh_mb_batch_get_exceptions(&self.batch)[1], 2);
    /* The refused value did not land. */
    lh_test_check_eq(test, self.dev.registers[200], 55);
    lh_test_check_eq(test, self.dev.registers[100], 1);
    lh_test_check_eq(test, self.dev.registers[300], 3);
    /* A refused value is not read back. */
    lh_test_check_eq(test, device_count(&self.dev, LH_MB_FC_READ_HOLDING), 2);
    /* And not written again. */
    lh_test_check_eq(test, device_writes(&self.dev), 3);
    lh_test_check(test, lh_mb_batch_is_finished(&self.batch));
}

lh_void
lh_mb_batch_test_a_write_that_goes_unanswered_is_failed_and_not_read_back(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    self.dev.lose_write_at[200] = lh_bool_true;
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_require(test,
                    lh_mb_batch_try_begin(&self.batch, 1, words_of(100, 200), words_of(1, 2), 2));
    device_run(&self.dev, &self.batch);
    lh_test_check_eq(test, item(&self.batch, 0), lh_mb_batch_item_confirmed);
    lh_test_check_eq(test, item(&self.batch, 1), lh_mb_batch_item_failed);
    lh_test_check_eq(test, device_count(&self.dev, LH_MB_FC_READ_HOLDING), 1);
    /* A silence is the line's to retry, not the batch's. */
    lh_test_check_eq(test, device_writes(&self.dev), 2);
}

lh_void
lh_mb_batch_test_a_read_back_that_goes_unanswered_leaves_the_values_unverified(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    self.dev.lose_reads = lh_bool_true;
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_require(test,
                    lh_mb_batch_try_begin(&self.batch, 1, words_of(100, 200), words_of(1, 2), 2));
    device_run(&self.dev, &self.batch);
    lh_test_check_eq(test, item(&self.batch, 0), lh_mb_batch_item_unverified);
    lh_test_check_eq(test, item(&self.batch, 1), lh_mb_batch_item_unverified);
    /* Written, and not written again for want of a verdict. */
    lh_test_check_eq(test, device_writes(&self.dev), 2);
    lh_test_check(test, lh_mb_batch_is_finished(&self.batch));
}

lh_void
lh_mb_batch_test_a_read_back_that_stops_short_leaves_the_values_past_it_unverified(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    const lh_u16_t words[1] = {1};

    lh_mb_batch_init(&self.batch, 2, 10);
    lh_test_require(test,
                    lh_mb_batch_try_begin(&self.batch, 1, words_of(10, 12), words_of(1, 2), 2));
    lh_test_require(test, lh_mb_batch_try_next(&self.batch, &self.job));
    lh_mb_batch_settle(&self.batch, lh_mb_status_ok, 0, lh_null, 0);
    lh_test_require(test, lh_mb_batch_try_next(&self.batch, &self.job));
    lh_mb_batch_settle(&self.batch, lh_mb_status_ok, 0, lh_null, 0);
    lh_test_require(test, lh_mb_batch_try_next(&self.batch, &self.job));
    lh_test_check_eq(test, lh_mb_job_get_count(&self.job), 3);
    lh_mb_batch_settle(&self.batch, lh_mb_status_ok, 0, words, 1);
    lh_test_check_eq(test, item(&self.batch, 0), lh_mb_batch_item_confirmed);
    lh_test_check_eq(test, item(&self.batch, 1), lh_mb_batch_item_unverified);
}

/* -- Another try -------------------------------------------------------------- */

lh_void
lh_mb_batch_test_a_value_that_reads_back_as_another_word_is_written_once_more_alone(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    self.dev.ignore_first_write_at[200] = lh_bool_true;
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_require(test,
                    lh_mb_batch_try_begin(&self.batch, 1, words_of(100, 200), words_of(1, 2), 2));
    device_run(&self.dev, &self.batch);
    lh_test_check_eq(test, item(&self.batch, 0), lh_mb_batch_item_confirmed);
    lh_test_check_eq(test, item(&self.batch, 1), lh_mb_batch_item_confirmed);
    lh_test_check_eq(test, lh_mb_batch_get_tries(&self.batch), 2);
    /* The two, and the one that did not take. */
    lh_test_require_eq(test, device_writes(&self.dev), 3);
    lh_test_check_eq(test, self.dev.asked[4].fc, LH_MB_FC_WRITE_ONE);
    lh_test_check_eq(test, self.dev.asked[4].address, 200);
    lh_test_require_eq(test, device_count(&self.dev, LH_MB_FC_READ_HOLDING), 3);
    /* And only that one read again. */
    lh_test_check_eq(test, self.dev.asked[5].address, 200);
    lh_test_check_eq(test, self.dev.asked[5].count, 1);
}

lh_void
lh_mb_batch_test_a_value_that_never_holds_is_a_mismatch_with_the_word_the_device_holds(
    lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    self.dev.bias = 1;
    lh_mb_batch_init(&self.batch, 2, 0);
    lh_test_require(test, lh_mb_batch_try_begin(&self.batch, 1, words_of(100), words_of(7), 1));
    device_run(&self.dev, &self.batch);
    lh_test_check_eq(test, item(&self.batch, 0), lh_mb_batch_item_mismatch);
    lh_test_check_eq(test, lh_mb_batch_get_held(&self.batch)[0], 8);
    /* As many writes as the batch may make. */
    lh_test_check_eq(test, device_writes(&self.dev), 2);
}

lh_void
lh_mb_batch_test_one_try_writes_every_value_once_and_a_mismatch_stays_one(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    self.dev.bias = 1;
    lh_mb_batch_init(&self.batch, 1, 0);
    lh_test_require(test,
                    lh_mb_batch_try_begin(&self.batch, 1, words_of(100, 200), words_of(7, 8), 2));
    device_run(&self.dev, &self.batch);
    lh_test_check_eq(test, lh_mb_batch_count_items(&self.batch, lh_mb_batch_item_mismatch), 2);
    lh_test_check_eq(test, device_writes(&self.dev), 2);
}

/* -- Finished ----------------------------------------------------------------- */

lh_void
lh_mb_batch_test_a_finished_batch_makes_no_step_and_is_free_after_release(lh_test_t *test)
{
    lh_mb_batch_test_t self;

    lh_mb_batch_test_init(&self);
    lh_mb_batch_init(&self.batch, 2, 0);
    /* Nothing taken. */
    lh_test_check(test, !lh_mb_batch_try_next(&self.batch, &self.job));
    lh_test_require(test, lh_mb_batch_try_begin(&self.batch, 1, words_of(100), words_of(1), 1));
    lh_test_check(test, !lh_mb_batch_is_finished(&self.batch));
    device_run(&self.dev, &self.batch);
    lh_test_check(test, lh_mb_batch_is_finished(&self.batch));
    lh_test_check(test, !lh_mb_batch_try_next(&self.batch, &self.job));
    /* The outcome is still there to be read. */
    lh_test_check(test, !lh_mb_batch_is_idle(&self.batch));
    lh_mb_batch_release(&self.batch);
    lh_test_check(test, lh_mb_batch_is_idle(&self.batch));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_mb_batch_test, a_batch_takes_ascending_addresses_and_one_batch_at_a_time),
    lh_test_entry_of(lh_mb_batch_test,
                     consecutive_values_go_in_one_write_and_a_lone_value_in_a_write_one),
    lh_test_entry_of(lh_mb_batch_test, the_step_says_which_values_it_covers),
    lh_test_entry_of(lh_mb_batch_test, registers_between_two_values_are_never_written),
    lh_test_entry_of(lh_mb_batch_test, a_read_back_crosses_a_gap_when_it_may),
    lh_test_entry_of(lh_mb_batch_test, a_read_back_does_not_cross_a_gap_wider_than_it_may),
    lh_test_entry_of(lh_mb_batch_test, a_read_back_is_no_wider_than_a_read_may_be),
    lh_test_entry_of(lh_mb_batch_test,
                     a_group_of_three_with_the_second_refused_says_so_for_that_one_only),
    lh_test_entry_of(lh_mb_batch_test, a_write_that_goes_unanswered_is_failed_and_not_read_back),
    lh_test_entry_of(lh_mb_batch_test,
                     a_read_back_that_goes_unanswered_leaves_the_values_unverified),
    lh_test_entry_of(lh_mb_batch_test,
                     a_read_back_that_stops_short_leaves_the_values_past_it_unverified),
    lh_test_entry_of(lh_mb_batch_test,
                     a_value_that_reads_back_as_another_word_is_written_once_more_alone),
    lh_test_entry_of(lh_mb_batch_test,
                     a_value_that_never_holds_is_a_mismatch_with_the_word_the_device_holds),
    lh_test_entry_of(lh_mb_batch_test, one_try_writes_every_value_once_and_a_mismatch_stays_one),
    lh_test_entry_of(lh_mb_batch_test, a_finished_batch_makes_no_step_and_is_free_after_release),
};

const lh_test_list_t lh_core_net_modbus_batch_tests = lh_test_list_initializer(entries);
