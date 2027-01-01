/**
 * @file run.cpp
 * @brief A whole run: order, choice, counts, and the text of the report.
 */

#include <lh/test/cpp.h>

#include <lh/test.h>
#include <lh/test/report/text.h>
#include <lh/test/run.h>

#include "../../record.h"

namespace
{

void
passes(lh_test_t *)
{
}

void
fails(lh_test_t *test)
{
    lh_test_compare_at(test, lh_test_relation_eq, lh_test_value_from_sint(365),
                       lh_test_value_from_sint(366), "date.c", 41, "days == 366");
    lh_test_check_at(test, lh_bool_false, "date.c", 42, "is_leap");
}

void
skips(lh_test_t *test)
{
    lh_test_skip(test, "no clock");
}

const lh_test_entry_t tests[] = {
    {"date", "good", passes},
    {"date", "bad", fails},
    {"clock", "absent", skips},
};

} // namespace

TEST(test_run, counts_and_reports_every_test)
{
    lh::test::record record;
    lh_test_report_t report;

    lh_test_report_text_init(&report, record.writer(), lh_bool_false);

    const lh_test_summary_t summary = lh_test_run(tests, 3, nullptr, &report);

    EXPECT_EQ(lh_test_summary_get_passed(&summary), 1u);
    EXPECT_EQ(lh_test_summary_get_failed(&summary), 1u);
    EXPECT_EQ(lh_test_summary_get_skipped(&summary), 1u);
    EXPECT_FALSE(lh_test_summary_is_success(&summary));
    EXPECT_EQ(record.text, "date.c:41: date.bad: days == 366\n"
                           "    left:  365\n"
                           "    right: 366\n"
                           "date.c:42: date.bad: is_leap\n"
                           "FAILED  date.bad\n"
                           "SKIPPED clock.absent: no clock\n"
                           "1 passed, 1 failed, 1 skipped\n");
}

TEST(test_run, a_pattern_chooses_what_runs)
{
    lh_test_report_t report;

    lh_test_report_init(&report, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);

    const lh_test_summary_t good = lh_test_run(tests, 3, "*.good", &report);
    const lh_test_summary_t skipped = lh_test_run(tests, 3, "clock.*", &report);

    EXPECT_EQ(lh_test_summary_get_passed(&good), 1u);
    EXPECT_TRUE(lh_test_summary_is_success(&good));
    EXPECT_EQ(lh_test_summary_get_skipped(&skipped), 1u);
    EXPECT_TRUE(lh_test_summary_is_success(&skipped));
}

TEST(test_run, a_run_without_tests_is_no_success)
{
    lh_test_report_t report;

    lh_test_report_init(&report, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);

    const lh_test_summary_t unknown = lh_test_run(tests, 3, "date.god", &report);
    const lh_test_summary_t empty = lh_test_run(nullptr, 0, nullptr, &report);

    EXPECT_FALSE(lh_test_summary_is_success(&unknown));
    EXPECT_FALSE(lh_test_summary_is_success(&empty));
}
