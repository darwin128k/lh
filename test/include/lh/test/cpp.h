/**
 * @file cpp.h
 * @brief Tests and checks in C++ over lh_test.
 *
 * `TEST` and its relatives define a test and add it to the program. `EXPECT_*` tells a
 * failure and goes on; `ASSERT_*` also returns from the function it is in, which therefore
 * returns `void`. A text may follow any check: `EXPECT_EQ(a, b) << "round " << i`.
 *
 * The names are those of GoogleTest, which ran these tests before. The list, the choice of
 * tests, the report and the exit code are lh_test's own (`lh/test/main.h`).
 */

#ifndef LH_TEST_CPP_H
#define LH_TEST_CPP_H

#include <lh/test/cpp/compare.h>
#include <lh/test/cpp/death.h>
#include <lh/test/cpp/failure.h>
#include <lh/test/cpp/case.h>
#include <lh/test/cpp/registry.h>

/* -- tests ----------------------------------------------------------------- */

/** The class behind a test. */
#define LH_TEST_CLASS(suite, name) suite##_##name##_test

/** Defines the class of a test and, at the end, the head of its body. */
#define LH_TEST_DEFINE(suite, name, base, added)                                                   \
    class LH_TEST_CLASS(suite, name) : public base                                                 \
    {                                                                                              \
      protected:                                                                                   \
        void                                                                                       \
        lh_test_body() override;                                                                   \
    };                                                                                             \
    [[maybe_unused]] static const bool suite##_##name##_added = added;                             \
    void LH_TEST_CLASS(suite, name)::lh_test_body()

/** A test that needs nothing prepared. */
#define TEST(suite, name)                                                                          \
    LH_TEST_DEFINE(                                                                                \
        suite, name, ::lh::test::test_case,                                                        \
        ::lh::test::add(#suite, #name, ::lh::test::make_new<LH_TEST_CLASS(suite, name)>))

/** A test on a fixture, a class over `lh::test::test_case`. */
#define TEST_F(suite, name)                                                                        \
    LH_TEST_DEFINE(                                                                                \
        suite, name, suite,                                                                        \
        ::lh::test::add(#suite, #name, ::lh::test::make_new<LH_TEST_CLASS(suite, name)>))

/** A test on a fixture over `lh::test::test_case_with`, once for every value. */
#define TEST_P(suite, name)                                                                        \
    LH_TEST_DEFINE(                                                                                \
        suite, name, suite,                                                                        \
        ::lh::test::add_param<suite>(#name, ::lh::test::make_new<LH_TEST_CLASS(suite, name)>))

/** The values of a fixture, and a function that names them if the number is not enough. */
#define TEST_VALUES(prefix, suite, ...)                                                            \
    [[maybe_unused]] static const bool prefix##_##suite##_added =                                  \
        ::lh::test::instantiate<suite>(#prefix, #suite, __VA_ARGS__)

/** Leave a test that cannot run here; say why with `<<`. */
#define TEST_SKIP() return ::lh::test::skipped() = ::lh::test::message()

/* -- checks ---------------------------------------------------------------- */

/** Every check: nothing when it holds, otherwise a failure and the message after it. */
#define LH_TEST_JUDGE(result, kind, leave, expression)                                             \
    switch (0)                                                                                     \
    case 0:                                                                                        \
    default:                                                                                       \
        if (const ::lh::test::verdict lh_test_verdict = (result); lh_test_verdict)                 \
        {                                                                                          \
        }                                                                                          \
        else                                                                                       \
            leave ::lh::test::failed(::lh::test::severity::kind, __FILE__, __LINE__, expression,   \
                                     &lh_test_verdict) = ::lh::test::message()

#define LH_TEST_EXPECT(result, expression) LH_TEST_JUDGE(result, expected, , expression)
#define LH_TEST_ASSERT(result, expression) LH_TEST_JUDGE(result, fatal, return, expression)

#define EXPECT_TRUE(condition) LH_TEST_EXPECT(::lh::test::verdict(condition), #condition)
#define ASSERT_TRUE(condition) LH_TEST_ASSERT(::lh::test::verdict(condition), #condition)
#define EXPECT_FALSE(condition)                                                                    \
    LH_TEST_EXPECT(::lh::test::verdict(!static_cast<bool>(condition)), "!(" #condition ")")
#define ASSERT_FALSE(condition)                                                                    \
    LH_TEST_ASSERT(::lh::test::verdict(!static_cast<bool>(condition)), "!(" #condition ")")

#define EXPECT_EQ(left, right)                                                                     \
    LH_TEST_EXPECT(::lh::test::check_eq(left, right), #left " == " #right)
#define ASSERT_EQ(left, right)                                                                     \
    LH_TEST_ASSERT(::lh::test::check_eq(left, right), #left " == " #right)
#define EXPECT_NE(left, right)                                                                     \
    LH_TEST_EXPECT(::lh::test::check_ne(left, right), #left " != " #right)
#define ASSERT_NE(left, right)                                                                     \
    LH_TEST_ASSERT(::lh::test::check_ne(left, right), #left " != " #right)
#define EXPECT_LT(left, right) LH_TEST_EXPECT(::lh::test::check_lt(left, right), #left " < " #right)
#define ASSERT_LT(left, right) LH_TEST_ASSERT(::lh::test::check_lt(left, right), #left " < " #right)
#define EXPECT_LE(left, right)                                                                     \
    LH_TEST_EXPECT(::lh::test::check_le(left, right), #left " <= " #right)
#define ASSERT_LE(left, right)                                                                     \
    LH_TEST_ASSERT(::lh::test::check_le(left, right), #left " <= " #right)
#define EXPECT_GT(left, right) LH_TEST_EXPECT(::lh::test::check_gt(left, right), #left " > " #right)
#define ASSERT_GT(left, right) LH_TEST_ASSERT(::lh::test::check_gt(left, right), #left " > " #right)
#define EXPECT_GE(left, right)                                                                     \
    LH_TEST_EXPECT(::lh::test::check_ge(left, right), #left " >= " #right)
#define ASSERT_GE(left, right)                                                                     \
    LH_TEST_ASSERT(::lh::test::check_ge(left, right), #left " >= " #right)

/** Two NUL-terminated texts. */
#define EXPECT_STREQ(left, right)                                                                  \
    LH_TEST_EXPECT(::lh::test::check_text_eq(left, right), #left " == " #right)

/** Two `float`s, four steps apart at most. */
#define EXPECT_FLOAT_EQ(left, right)                                                               \
    LH_TEST_EXPECT(::lh::test::check_float_eq(left, right), #left " == " #right)

/** Two numbers, @p distance apart at most. */
#define EXPECT_NEAR(left, right, distance)                                                         \
    LH_TEST_EXPECT(::lh::test::check_near(left, right, distance),                                  \
                   "|" #left " - " #right "| <= " #distance)
#define ASSERT_NEAR(left, right, distance)                                                         \
    LH_TEST_ASSERT(::lh::test::check_near(left, right, distance),                                  \
                   "|" #left " - " #right "| <= " #distance)

/** A failure without a condition. */
#define ADD_FAILURE()                                                                              \
    ::lh::test::failed(::lh::test::severity::expected, __FILE__, __LINE__, "failure") =            \
        ::lh::test::message()

/** Return when an `ASSERT_*` failed inside @p statement, which is a call. */
#define ASSERT_NO_FATAL_FAILURE(statement)                                                         \
    LH_TEST_ASSERT(::lh::test::verdict(                                                            \
                       [&]                                                                         \
                       {                                                                           \
                           const unsigned lh_test_before = ::lh::test::fatal_failures();           \
                           statement;                                                              \
                           return ::lh::test::fatal_failures() == lh_test_before;                  \
                       }()),                                                                       \
                   #statement)

#define LH_TEST_JOIN_EXPANDED(a, b) a##b
#define LH_TEST_JOIN(a, b) LH_TEST_JOIN_EXPANDED(a, b)

/** Add @p text to every failure until the end of the block. */
#define SCOPED_TRACE(text)                                                                         \
    const ::lh::test::trace LH_TEST_JOIN(lh_test_trace_, __LINE__)(::lh::test::message() << text)

/**
 * @p statement ends the process with a signal or a code other than 0, and what it writes
 * to stderr contains the regular expression @p pattern.
 */
#define EXPECT_DEATH(statement, pattern)                                                           \
    do                                                                                             \
    {                                                                                              \
        ::lh::test::death lh_test_death(#statement, pattern, __FILE__, __LINE__);                  \
        if (lh_test_death.is_child())                                                              \
        {                                                                                          \
            statement;                                                                             \
        }                                                                                          \
    } while (false)

#endif /* LH_TEST_CPP_H */
