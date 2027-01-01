/**
 * @file main.cpp
 * @brief The command line of a test program and its exit code.
 */

#include <lh/test/cpp.h>

#include <vector>

#include <lh/test.h>
#include <lh/test/main.h>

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
    lh_test_check_at(test, lh_bool_false, "a.c", 1, "x");
}

const lh_test_entry_t tests[] = {{"a", "good", passes}, {"a", "bad", fails}};

int
run(lh::test::record &record, std::vector<std::string> arguments)
{
    std::vector<char *> argv;

    arguments.insert(arguments.begin(), "program");
    for (std::string &argument : arguments)
    {
        argv.push_back(&argument[0]);
    }
    return lh_test_main(static_cast<int>(argv.size()), argv.data(), tests, 2, record.writer());
}

} // namespace

TEST(test_main, without_arguments_everything_runs)
{
    lh::test::record record;

    EXPECT_EQ(run(record, {}), LH_TEST_MAIN_FAILED);
    EXPECT_NE(record.text.find("1 passed, 1 failed, 0 skipped\n"), std::string::npos);
}

TEST(test_main, no_command_line_at_all_runs_everything)
{
    lh::test::record record;

    EXPECT_EQ(lh_test_main(0, nullptr, tests, 1, record.writer()), LH_TEST_MAIN_PASSED);
}

TEST(test_main, a_name_chooses_the_test)
{
    lh::test::record record;

    EXPECT_EQ(run(record, {"a.good"}), LH_TEST_MAIN_PASSED);
    EXPECT_EQ(run(record, {"a.bad"}), LH_TEST_MAIN_FAILED);
    EXPECT_EQ(run(record, {"a.god"}), LH_TEST_MAIN_FAILED);
}

TEST(test_main, list_writes_the_names_and_runs_nothing)
{
    lh::test::record record;

    EXPECT_EQ(run(record, {"--list"}), LH_TEST_MAIN_PASSED);
    EXPECT_EQ(record.text, "a.good\na.bad\n");
}

TEST(test_main, trace_writes_the_name_before_the_test_runs)
{
    lh::test::record record;

    EXPECT_EQ(run(record, {"--trace", "a.bad"}), LH_TEST_MAIN_FAILED);
    EXPECT_EQ(record.text.substr(0, 14), "RUN     a.bad\n");
    EXPECT_EQ(run(record, {"--trace"}), LH_TEST_MAIN_FAILED);
}

TEST(test_main, anything_else_is_a_usage_error)
{
    lh::test::record record;

    EXPECT_EQ(run(record, {"--lists"}), LH_TEST_MAIN_USAGE);
    EXPECT_EQ(run(record, {"a.good", "a.bad"}), LH_TEST_MAIN_USAGE);
    EXPECT_EQ(run(record, {"--list", "a.bad"}), LH_TEST_MAIN_USAGE);
    EXPECT_EQ(run(record, {"--trace", "--list"}), LH_TEST_MAIN_USAGE);
}
