#include <lh/test/run.h>

#include <lh/test.h>
#include <lh/test/filter.h>

lh_test_outcome_t
lh_test_run_one(const lh_test_entry_t *entry, const lh_test_report_t *report)
{
    lh_test_t test;

    lh_test_init(&test, entry, report);
    lh_test_report_begin(report, entry);
    lh_test_entry_get_fn(entry)(&test);

    const lh_test_outcome_t outcome = lh_test_get_outcome(&test);

    lh_test_report_end(report, entry, outcome);
    return outcome;
}

lh_test_summary_t
lh_test_run(const lh_test_entry_t *entries, lh_usize_t count, lh_str_cptr pattern,
            const lh_test_report_t *report)
{
    lh_test_summary_t summary;

    lh_test_summary_init(&summary);
    for (lh_usize_t i = 0u; i < count; ++i)
    {
        if (lh_test_filter_matches(pattern, &entries[i]))
        {
            lh_test_summary_add(&summary, lh_test_run_one(&entries[i], report));
        }
    }
    lh_test_report_finish(report, &summary);
    return summary;
}
