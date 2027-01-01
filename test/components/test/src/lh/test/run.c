/**
 * @file run.c
 * @brief A whole run: order, choice, counts, and the text of the report.
 */

#include <lh/core/attribute/unused.h>
#include <lh/test/list.h>
#include <lh/test/record.h>
#include <lh/test/report/text.h>
#include <lh/test/run.h>

lh_void
test_run_sample_passes(lh_test_t *test)
{
    LH_ATTRIBUTE_UNUSED(test);
}

lh_void
test_run_sample_fails(lh_test_t *test)
{
    LH_ATTRIBUTE_UNUSED(lh_test_compare_at(test, lh_test_relation_eq, lh_test_value_from_sint(365),
                                           lh_test_value_from_sint(366), "date.c", 41,
                                           "days == 366"));
    LH_ATTRIBUTE_UNUSED(lh_test_check_at(test, lh_bool_false, "date.c", 42, "is_leap"));
}

lh_void
test_run_sample_skips(lh_test_t *test)
{
    lh_test_skip(test, "no clock");
}

lh_void
test_run_sample_fails_at_a_place(lh_test_t *test)
{
    lh_test_enter(test, "year", lh_test_value_from_sint(1900));
    lh_test_enter(test, "name", lh_test_value_from_text("May"));
    LH_ATTRIBUTE_UNUSED(lh_test_check_at(test, lh_bool_false, "date.c", 50, "is_leap"));
}

static const lh_test_entry_t sample[] = {
    {"date", "good", test_run_sample_passes},
    {"date", "bad", test_run_sample_fails},
    {"clock", "absent", test_run_sample_skips},
    {"place", "bad", test_run_sample_fails_at_a_place},
};

lh_void
test_run_counts_and_reports_every_test(lh_test_t *test)
{
    lh_char_t text[512];
    lh_test_record_t record;
    lh_test_report_t report;

    lh_test_record_init(&record, text, sizeof(text));
    lh_test_report_text_init(&report, lh_test_record_get_writer(&record), lh_bool_false);

    const lh_test_summary_t summary = lh_test_run(sample, 3U, lh_null, &report);

    lh_test_check_eq(test, lh_test_summary_get_passed(&summary), 1U);
    lh_test_check_eq(test, lh_test_summary_get_failed(&summary), 1U);
    lh_test_check_eq(test, lh_test_summary_get_skipped(&summary), 1U);
    lh_test_check(test, !lh_test_summary_is_success(&summary));
    lh_test_check_record(test, &record,
                         "date.c:41: date.bad: days == 366\n"
                         "    left:  365\n"
                         "    right: 366\n"
                         "date.c:42: date.bad: is_leap\n"
                         "FAILED  date.bad\n"
                         "SKIPPED clock.absent: no clock\n"
                         "1 passed, 1 failed, 1 skipped\n");
}

lh_void
test_run_a_failure_shows_where_the_test_was(lh_test_t *test)
{
    lh_char_t text[512];
    lh_test_record_t record;
    lh_test_report_t report;

    lh_test_record_init(&record, text, sizeof(text));
    lh_test_report_text_init(&report, lh_test_record_get_writer(&record), lh_bool_true);
    LH_ATTRIBUTE_UNUSED(lh_test_run(sample, 4U, "place.*", &report));
    lh_test_check_record(test, &record,
                         "RUN     place.bad\n"
                         "date.c:50: place.bad: is_leap\n"
                         "    at:    year = 1900\n"
                         "    at:    name = \"May\"\n"
                         "FAILED  place.bad\n"
                         "0 passed, 1 failed, 0 skipped\n");
}

lh_void
test_run_a_pattern_chooses_what_runs(lh_test_t *test)
{
    lh_test_report_t report;

    lh_test_report_init(&report, lh_null, lh_null, lh_null, lh_null, lh_null, lh_null);

    const lh_test_summary_t good = lh_test_run(sample, 3U, "*.good", &report);
    const lh_test_summary_t skipped = lh_test_run(sample, 3U, "clock.*", &report);

    lh_test_check_eq(test, lh_test_summary_get_passed(&good), 1U);
    lh_test_check(test, lh_test_summary_is_success(&good));
    lh_test_check_eq(test, lh_test_summary_get_skipped(&skipped), 1U);
    lh_test_check(test, lh_test_summary_is_success(&skipped));
}

lh_void
test_run_a_run_without_tests_is_no_success(lh_test_t *test)
{
    lh_test_report_t report;

    lh_test_report_init(&report, lh_null, lh_null, lh_null, lh_null, lh_null, lh_null);

    const lh_test_summary_t unknown = lh_test_run(sample, 3U, "date.god", &report);
    const lh_test_summary_t empty = lh_test_run(lh_null, 0U, lh_null, &report);

    lh_test_check(test, !lh_test_summary_is_success(&unknown));
    lh_test_check(test, !lh_test_summary_is_success(&empty));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_run, counts_and_reports_every_test),
    lh_test_entry_of(test_run, a_failure_shows_where_the_test_was),
    lh_test_entry_of(test_run, a_pattern_chooses_what_runs),
    lh_test_entry_of(test_run, a_run_without_tests_is_no_success),
};

const lh_test_list_t lh_test_run_tests = lh_test_list_initializer(entries);
