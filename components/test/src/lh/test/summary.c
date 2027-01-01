#include <lh/test/summary.h>

#include <lh/core/assert/runtime.h>

lh_void
lh_test_summary_init(lh_test_summary_t *self)
{
    lh_assert_runtime_ref(self);
    self->passed = 0u;
    self->failed = 0u;
    self->skipped = 0u;
}

lh_void
lh_test_summary_add(lh_test_summary_t *self, lh_test_outcome_t outcome)
{
    lh_assert_runtime_ref(self);
    switch (outcome)
    {
    case lh_test_outcome_passed:
        ++self->passed;
        break;
    case lh_test_outcome_skipped:
        ++self->skipped;
        break;
    default:
        ++self->failed;
        break;
    }
}

lh_usize_t
lh_test_summary_get_passed(const lh_test_summary_t *self)
{
    lh_assert_runtime_ref(self);
    return self->passed;
}

lh_usize_t
lh_test_summary_get_failed(const lh_test_summary_t *self)
{
    lh_assert_runtime_ref(self);
    return self->failed;
}

lh_usize_t
lh_test_summary_get_skipped(const lh_test_summary_t *self)
{
    lh_assert_runtime_ref(self);
    return self->skipped;
}

lh_bool_t
lh_test_summary_is_success(const lh_test_summary_t *self)
{
    return lh_test_summary_get_failed(self) == 0u &&
           (lh_test_summary_get_passed(self) != 0u || lh_test_summary_get_skipped(self) != 0u);
}
