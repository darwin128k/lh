/**
 * @file broken.cpp
 * @brief Tests that have to fail, every one of them.
 *
 * A check that cannot fail would pass everywhere and say nothing. broken.cmake runs each of
 * these alone and wants the exit code of a failure and the text given in the name's list.
 */

#include <lh/test/cpp.h>

#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

/* The body went on behind a fatal check: end with a code the script does not accept. */
#define NOT_REACHED() std::_Exit(99)

TEST(broken, expect_true)
{
    EXPECT_TRUE(1 == 2);
}

TEST(broken, expect_false)
{
    EXPECT_FALSE(1 == 1);
}

TEST(broken, expect_eq)
{
    EXPECT_EQ(1, 2);
}

TEST(broken, expect_eq_of_texts)
{
    EXPECT_EQ(std::string("a"), "b");
}

TEST(broken, expect_eq_of_a_negative_and_the_largest)
{
    EXPECT_EQ(-1, ~0ull);
}

TEST(broken, expect_ne)
{
    EXPECT_NE(2, 2u);
}

TEST(broken, expect_lt)
{
    EXPECT_LT(2, 2);
}

TEST(broken, expect_lt_of_different_signs)
{
    EXPECT_LT(0u, -1);
}

TEST(broken, expect_le)
{
    EXPECT_LE(3, 2);
}

TEST(broken, expect_le_of_a_nan)
{
    EXPECT_LE(std::nan(""), 1.0);
}

TEST(broken, expect_gt)
{
    EXPECT_GT(2, 2);
}

TEST(broken, expect_ge)
{
    EXPECT_GE(1, 2u);
}

TEST(broken, expect_streq)
{
    EXPECT_STREQ("a", "ab");
}

TEST(broken, expect_streq_of_none)
{
    EXPECT_STREQ("", nullptr);
}

TEST(broken, expect_float_eq)
{
    EXPECT_FLOAT_EQ(1.0f, 1.000001f);
}

TEST(broken, expect_float_eq_of_nans)
{
    EXPECT_FLOAT_EQ(std::nanf(""), std::nanf(""));
}

TEST(broken, expect_near)
{
    EXPECT_NEAR(1.0, 1.2, 0.1);
}

TEST(broken, expect_near_of_a_nan)
{
    EXPECT_NEAR(std::nan(""), 1.0, 10.0);
}

TEST(broken, add_failure)
{
    ADD_FAILURE() << "said so";
}

TEST(broken, one_of_many)
{
    for (int i = 0; i < 100; ++i)
    {
        EXPECT_NE(i, 57) << "round " << i;
    }
}

TEST(broken, assert_true_leaves)
{
    ASSERT_TRUE(false);
    NOT_REACHED();
}

TEST(broken, assert_false_leaves)
{
    ASSERT_FALSE(true);
    NOT_REACHED();
}

TEST(broken, assert_eq_leaves)
{
    ASSERT_EQ(1, 2);
    NOT_REACHED();
}

TEST(broken, assert_ne_leaves)
{
    ASSERT_NE(nullptr, nullptr);
    NOT_REACHED();
}

TEST(broken, assert_orders_leave)
{
    []
    {
        ASSERT_LT(1, 1);
        NOT_REACHED();
    }();
    []
    {
        ASSERT_LE(1, 0);
        NOT_REACHED();
    }();
    []
    {
        ASSERT_GT(1, 1);
        NOT_REACHED();
    }();
    []
    {
        ASSERT_GE(0, 1);
        NOT_REACHED();
    }();
    []
    {
        ASSERT_NEAR(0, 1, 0.5);
        NOT_REACHED();
    }();
}

TEST(broken, assert_no_fatal_failure_leaves)
{
    ASSERT_NO_FATAL_FAILURE([] { ASSERT_TRUE(false); }());
    NOT_REACHED();
}

TEST(broken, in_an_else)
{
    if (false)
    {
        EXPECT_TRUE(true);
    }
    else
    {
        EXPECT_TRUE(false);
    }
}

TEST(broken, in_a_thread)
{
    std::thread([] { EXPECT_EQ(1, 2); }).join();
}

TEST(broken, in_many_threads)
{
    std::vector<std::thread> threads;

    for (int i = 0; i < 8; ++i)
    {
        threads.emplace_back([i] { EXPECT_EQ(i, -1); });
    }
    for (std::thread &thread : threads)
    {
        thread.join();
    }
}

TEST(broken, exception)
{
    throw std::runtime_error("lost");
}

TEST(broken, exception_of_another_kind)
{
    throw 1;
}

TEST(broken, skipped_after_a_failure)
{
    EXPECT_TRUE(false);
    TEST_SKIP() << "too late";
}

TEST(broken, trace)
{
    SCOPED_TRACE("outer");
    {
        SCOPED_TRACE(std::string("gone"));
    }
    EXPECT_TRUE(false);
}

TEST(broken, verdict_with_a_reason)
{
    EXPECT_TRUE(lh::test::verdict(false) << "because " << 7);
}

#if LH_TEST_HAS_DEATH

TEST(broken, death_of_a_statement_that_comes_back)
{
    EXPECT_DEATH((void)0, "");
}

TEST(broken, death_of_a_statement_that_returns)
{
    EXPECT_DEATH(return, "");
}

TEST(broken, death_of_a_statement_that_throws)
{
    EXPECT_DEATH(throw 1, "");
}

TEST(broken, death_without_the_text)
{
    EXPECT_DEATH(std::abort(), "never written");
}

TEST(broken, death_of_the_second)
{
    EXPECT_DEATH(std::abort(), "");
    EXPECT_DEATH((void)0, "");
    EXPECT_DEATH(std::abort(), "");
}

#endif

class broken_set_up : public lh::test::test_case
{
  protected:
    void
    set_up() override
    {
        ASSERT_TRUE(false);
    }
};

TEST_F(broken_set_up, keeps_the_body_from_running)
{
    NOT_REACHED();
}

class broken_tear_down : public lh::test::test_case
{
  protected:
    void
    tear_down() override
    {
        ADD_FAILURE() << "left open";
    }
};

TEST_F(broken_tear_down, runs_after_a_fatal_failure)
{
    ASSERT_TRUE(false);
}

TEST_F(broken_tear_down, runs_after_a_good_body)
{
}

class broken_values : public lh::test::test_case_with<int>
{
};

TEST_P(broken_values, every_value_runs)
{
    EXPECT_EQ(get_param(), 0);
}

TEST_VALUES(some, broken_values, lh::test::values(1, 2, 3));
