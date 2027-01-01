/**
 * @file test.cpp
 * @brief The state of a running test: checks are counted and told to the report.
 */

#include <lh/test/cpp.h>

#include <vector>

#include <lh/test.h>

namespace
{

struct seen
{
    unsigned line;
    std::string expression;
    bool has_values;
};

void
remember(lh_self_ptr self, const lh_test_entry_t *, const lh_test_failure_t *failure)
{
    static_cast<std::vector<seen> *>(self)->push_back(
        {lh_test_failure_get_line(failure), lh_test_failure_get_expression(failure),
         lh_test_failure_get_left(failure) != nullptr &&
             lh_test_failure_get_right(failure) != nullptr});
}

class test_state : public lh::test::test_case
{
  protected:
    std::vector<seen> failures;
    lh_test_entry_t entry = {"suite", "name", nullptr};
    lh_test_report_t report;
    lh_test_t test;

    void
    set_up() override
    {
        lh_test_report_init(&report, nullptr, remember, nullptr, nullptr, nullptr, &failures);
        lh_test_init(&test, &entry, &report);
    }
};

} // namespace

TEST_F(test_state, a_check_that_holds_is_silent)
{
    EXPECT_TRUE(lh_test_check_at(&test, lh_bool_true, "a.c", 1, "x"));
    EXPECT_TRUE(lh_test_compare_at(&test, lh_test_relation_lt, lh_test_value_from_sint(1),
                                   lh_test_value_from_sint(2), "a.c", 2, "y"));
    EXPECT_TRUE(failures.empty());
    EXPECT_EQ(lh_test_get_outcome(&test), lh_test_outcome_passed);
}

TEST_F(test_state, every_failure_is_counted_and_told)
{
    EXPECT_FALSE(lh_test_check_at(&test, lh_bool_false, "a.c", 7, "x"));
    EXPECT_FALSE(lh_test_compare_at(&test, lh_test_relation_eq, lh_test_value_from_sint(1),
                                    lh_test_value_from_sint(2), "a.c", 8, "y"));
    ASSERT_EQ(failures.size(), 2u);
    EXPECT_EQ(failures[0].line, 7u);
    EXPECT_EQ(failures[0].expression, "x");
    EXPECT_FALSE(failures[0].has_values);
    EXPECT_EQ(failures[1].line, 8u);
    EXPECT_TRUE(failures[1].has_values);
    EXPECT_EQ(lh_test_get_failures(&test), 2u);
    EXPECT_EQ(lh_test_get_outcome(&test), lh_test_outcome_failed);
}

TEST_F(test_state, a_skip_does_not_hide_a_failure)
{
    lh_test_skip(&test, nullptr);
    EXPECT_EQ(lh_test_get_outcome(&test), lh_test_outcome_skipped);
    lh_test_check_at(&test, lh_bool_false, "a.c", 1, "x");
    EXPECT_EQ(lh_test_get_outcome(&test), lh_test_outcome_failed);
}

TEST_F(test_state, an_empty_report_is_silent)
{
    lh_test_report_init(&report, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr);
    EXPECT_FALSE(lh_test_check_at(&test, lh_bool_false, "a.c", 1, "x"));
    EXPECT_EQ(lh_test_get_failures(&test), 1u);
}
