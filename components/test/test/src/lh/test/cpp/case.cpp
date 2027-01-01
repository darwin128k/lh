/**
 * @file case.cpp
 * @brief Steps of a test, its values, and checks that hold at the edge.
 */

#include <lh/test/cpp.h>

#include <limits>
#include <string>

namespace
{

class test_cpp_steps : public lh::test::test_case
{
  protected:
    std::string steps = "new";

    void
    set_up() override
    {
        steps += " set_up";
    }

    void
    tear_down() override
    {
        EXPECT_EQ(steps, "new set_up body");
    }
};

class test_cpp_skip : public lh::test::test_case
{
  protected:
    void
    set_up() override
    {
        TEST_SKIP() << "to see that the body does not run";
    }
};

class test_cpp_values : public lh::test::test_case_with<bool>
{
};

std::string
name(const lh::test::param_info<bool> &info)
{
    return info.param ? "yes" : "no";
}

} // namespace

TEST_F(test_cpp_steps, run_in_order)
{
    steps += " body";
}

TEST_F(test_cpp_steps, run_on_a_new_object)
{
    EXPECT_EQ(steps, "new set_up");
    steps += " body";
}

TEST_F(test_cpp_skip, leaves_out_the_body)
{
    ADD_FAILURE();
}

TEST_P(test_cpp_values, are_named_by_the_function)
{
    const std::string full = lh_test_entry_get_name(lh_test_get_entry(lh::test::current_test()));

    EXPECT_EQ(full, std::string("are_named_by_the_function/") + (get_param() ? "yes" : "no"));
}

TEST_VALUES(both, test_cpp_values, lh::test::values(false, true), name);

TEST(test_cpp_check, integers_are_numbers_whatever_their_signs)
{
    EXPECT_EQ(7, 7u);
    EXPECT_NE(-1, ~0u);
    EXPECT_LT(-1, 0u);
    EXPECT_GT(0u, -1);
    EXPECT_LE(-1, ~0ull);
    EXPECT_GE(~0ull, -1);
}

TEST(test_cpp_check, floats_are_equal_within_four_steps)
{
    const float step = std::numeric_limits<float>::epsilon();

    EXPECT_FLOAT_EQ(1.0f, 1.0f + 4.0f * step);
    EXPECT_FALSE(lh::test::check_float_eq(1.0f, 1.0f + 5.0f * step));
    EXPECT_FLOAT_EQ(0.0f, -0.0f);
    EXPECT_FLOAT_EQ(-std::numeric_limits<float>::denorm_min(),
                    std::numeric_limits<float>::denorm_min());
}

TEST(test_cpp_check, near_includes_its_distance)
{
    const double infinity = std::numeric_limits<double>::infinity();

    EXPECT_NEAR(1.0, 1.5, 0.5);
    EXPECT_NEAR(infinity, infinity, 0.0);
}

TEST(test_cpp_check, arguments_are_evaluated_once)
{
    int calls = 0;

    EXPECT_EQ(++calls, 1);
    EXPECT_TRUE(++calls == 2);
    EXPECT_EQ(calls, 2);
}

#if LH_TEST_HAS_DEATH

TEST(test_cpp_death, any_end_but_zero_is_one)
{
    EXPECT_DEATH(std::abort(), "");
    EXPECT_DEATH(std::_Exit(3), ".*");
}

TEST(test_cpp_death, the_text_is_looked_for_in_stderr)
{
    EXPECT_DEATH((std::fputs("number 42\nlast", stderr), std::fflush(stderr), std::_Exit(1)),
                 "number [0-9]+");
}

TEST(test_cpp_death, the_child_changes_nothing_here)
{
    int number = 1;

    EXPECT_DEATH((number = 2, std::_Exit(1)), "");
    EXPECT_EQ(number, 1);
}

#endif
