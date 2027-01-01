#include <lh/test.h>

#include <lh/core/assert/runtime.h>

lh_void
lh_test_init(lh_test_t *self, const lh_test_entry_t *entry, const lh_test_report_t *report)
{
    lh_assert_runtime_ref(self);
    self->entry = entry;
    self->report = report;
    self->failures = 0u;
    self->skipped = lh_bool_false;
    self->places_count = 0u;
}

lh_void
lh_test_enter(lh_test_t *self, lh_str_cptr label, lh_test_value_t value)
{
    lh_usize_t index = 0u;

    lh_assert_runtime_ref(self);
    while (index < self->places_count && !lh_test_place_has_label(&self->places[index], label))
    {
        ++index;
    }
    if (index < LH_TEST_PLACES_MAX)
    {
        lh_test_place_init(&self->places[index], label, value);
        self->places_count = index + 1u;
    }
}

lh_void
lh_test_leave(lh_test_t *self)
{
    lh_assert_runtime_ref(self);
    self->places_count = 0u;
}

const lh_test_entry_t *
lh_test_get_entry(const lh_test_t *self)
{
    lh_assert_runtime_ref(self);
    return self->entry;
}

lh_usize_t
lh_test_get_failures(const lh_test_t *self)
{
    lh_assert_runtime_ref(self);
    return self->failures;
}

lh_bool_t
lh_test_is_skipped(const lh_test_t *self)
{
    lh_assert_runtime_ref(self);
    return self->skipped;
}

lh_void
lh_test_fail(lh_test_t *self, const lh_test_failure_t *failure)
{
    lh_assert_runtime_ref(self);
    ++self->failures;
    lh_test_report_fail(self->report, self->entry, failure);
}

lh_void
lh_test_skip(lh_test_t *self, lh_str_cptr reason)
{
    lh_assert_runtime_ref(self);
    self->skipped = lh_bool_true;
    lh_test_report_skip(self->report, self->entry, reason);
}

lh_bool_t
lh_test_check_at(lh_test_t *self, lh_bool_t holds, lh_str_cptr file, lh_uint_t line,
                 lh_str_cptr expression)
{
    if (!holds)
    {
        lh_test_failure_t failure;

        lh_test_failure_init(&failure, file, line, expression, lh_null, lh_null);
        lh_test_failure_set_places(&failure, self->places, self->places_count);
        lh_test_fail(self, &failure);
    }
    return holds;
}

lh_bool_t
lh_test_compare_at(lh_test_t *self, lh_test_relation_t relation, lh_test_value_t left,
                   lh_test_value_t right, lh_str_cptr file, lh_uint_t line, lh_str_cptr expression)
{
    const lh_bool_t holds = lh_test_relation_holds(relation, &left, &right);

    if (!holds)
    {
        lh_test_failure_t failure;

        lh_test_failure_init(&failure, file, line, expression, &left, &right);
        lh_test_failure_set_places(&failure, self->places, self->places_count);
        lh_test_fail(self, &failure);
    }
    return holds;
}

lh_test_outcome_t
lh_test_get_outcome(const lh_test_t *self)
{
    if (lh_test_get_failures(self) != 0u)
    {
        return lh_test_outcome_failed;
    }
    return lh_test_is_skipped(self) ? lh_test_outcome_skipped : lh_test_outcome_passed;
}
