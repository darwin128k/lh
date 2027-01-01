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
    const lh_test_list_t list = lh_test_list_initializer_by_count(entries, count);
    const lh_test_list_t *lists[] = {&list};

    return lh_test_run_lists(lists, 1u, pattern, report);
}

lh_test_summary_t
lh_test_run_lists(const lh_test_list_t *const *lists, lh_usize_t count, lh_str_cptr pattern,
                  const lh_test_report_t *report)
{
    lh_test_summary_t summary;

    lh_test_summary_init(&summary);
    for (lh_usize_t i = 0u; i < count; ++i)
    {
        for (lh_usize_t k = 0u; k < lh_test_list_get_count(lists[i]); ++k)
        {
            const lh_test_entry_t *entry = lh_test_list_get_entry(lists[i], k);

            if (lh_test_filter_matches(pattern, entry))
            {
                lh_test_summary_add(&summary, lh_test_run_one(entry, report));
            }
        }
    }
    lh_test_report_finish(report, &summary);
    return summary;
}
