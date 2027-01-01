#include <lh/test/report.h>

#include <lh/core/assert/runtime.h>

lh_void
lh_test_report_init(lh_test_report_t *self, lh_test_report_begin_fn *begin,
                    lh_test_report_fail_fn *fail, lh_test_report_skip_fn *skip,
                    lh_test_report_end_fn *end, lh_test_report_finish_fn *finish, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->begin = begin;
    self->fail = fail;
    self->skip = skip;
    self->end = end;
    self->finish = finish;
    self->context = context;
}

lh_void
lh_test_report_begin(const lh_test_report_t *self, const lh_test_entry_t *entry)
{
    lh_assert_runtime_ref(self);
    if (!lh_null_eq(self->begin))
    {
        self->begin(self->context, entry);
    }
}

lh_void
lh_test_report_fail(const lh_test_report_t *self, const lh_test_entry_t *entry,
                    const lh_test_failure_t *failure)
{
    lh_assert_runtime_ref(self);
    if (!lh_null_eq(self->fail))
    {
        self->fail(self->context, entry, failure);
    }
}

lh_void
lh_test_report_skip(const lh_test_report_t *self, const lh_test_entry_t *entry, lh_str_cptr reason)
{
    lh_assert_runtime_ref(self);
    if (!lh_null_eq(self->skip))
    {
        self->skip(self->context, entry, reason);
    }
}

lh_void
lh_test_report_end(const lh_test_report_t *self, const lh_test_entry_t *entry,
                   lh_test_outcome_t outcome)
{
    lh_assert_runtime_ref(self);
    if (!lh_null_eq(self->end))
    {
        self->end(self->context, entry, outcome);
    }
}

lh_void
lh_test_report_finish(const lh_test_report_t *self, const lh_test_summary_t *summary)
{
    lh_assert_runtime_ref(self);
    if (!lh_null_eq(self->finish))
    {
        self->finish(self->context, summary);
    }
}
