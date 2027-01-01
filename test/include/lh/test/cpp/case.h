/**
 * @file case.h
 * @brief What a test starts with: an object made for it alone.
 */

#ifndef LH_TEST_CPP_CASE_H
#define LH_TEST_CPP_CASE_H

#include <cstddef>

namespace lh::test
{

/**
 * @brief Base of every test.
 *
 * A new object is made for every test. ::set_up runs before the body; when it fails
 * fatally or skips, the body does not run. ::tear_down runs in any case.
 */
class test_case
{
  public:
    test_case() = default;
    virtual ~test_case() = default;

    test_case(const test_case &) = delete;
    test_case &
    operator=(const test_case &) = delete;

  protected:
    virtual void
    set_up()
    {
    }

    virtual void
    tear_down()
    {
    }

    /** @brief The test itself, written by the macro; its name keeps out of the test's way. */
    virtual void
    lh_test_body() = 0;

  private:
    friend void
    run_test_case(test_case &test);
};

/** @brief Prepare @p test, run it if that went well, and clean up. */
void
run_test_case(test_case &test);

/** @brief Base of tests that run once for every value of a list (`TEST_P`). */
template <typename T> class test_case_with : public test_case
{
  public:
    using param_type = T;

    /** @brief The value of this run. */
    static const T &
    get_param()
    {
        return *s_param;
    }

    /** @brief Write only the value of the next run. */
    static void
    set_param(const T *param)
    {
        s_param = param;
    }

  private:
    static inline const T *s_param = nullptr;
};

/** @brief A value and its place in the list, for a function that names the runs. */
template <typename T> struct param_info
{
    T param;
    std::size_t index;
};

} // namespace lh::test

#endif /* LH_TEST_CPP_CASE_H */
