/**
 * @file failure.h
 * @brief From a check to the running ::lh_test_t: failures, skips and traces.
 */

#ifndef LH_TEST_CPP_FAILURE_H
#define LH_TEST_CPP_FAILURE_H

#include <string>

#include <lh/test.h>
#include <lh/test/cpp/message.h>
#include <lh/test/cpp/verdict.h>

namespace lh::test
{

/** @brief Whether a failed check also leaves the function it is in. */
enum class severity
{
    /** `EXPECT_*`: the test goes on. */
    expected,
    /** `ASSERT_*`: the function returns. */
    fatal
};

/** @brief Number of failed `ASSERT_*` of the calling thread so far. */
unsigned
fatal_failures();

/**
 * @brief A failed check, told when the message after it is complete.
 *
 * `check << "a" << "b"` binds weaker than the assignment of this class is written for:
 * the macro ends in `failed(...) = message()`, so the whole chain runs before it.
 */
class failed
{
  public:
    failed(severity kind, const char *file, unsigned line, const char *expression,
           const verdict *result = nullptr)
        : m_kind(kind), m_file(file), m_line(line), m_expression(expression), m_result(result)
    {
    }

    void
    operator=(const message &note) const;

  private:
    severity m_kind;
    const char *m_file;
    unsigned m_line;
    const char *m_expression;
    const verdict *m_result;
};

/** @brief A skip, told like ::failed. */
struct skipped
{
    void
    operator=(const message &reason) const;
};

/** @brief A text added to every failure of this thread as long as it lives. */
class trace
{
  public:
    explicit trace(const message &text);
    ~trace();

    trace(const trace &) = delete;
    trace &
    operator=(const trace &) = delete;
};

/** @brief The test the checks belong to; `nullptr` between two tests. */
lh_test_t *
current_test();

/** @brief Write only the running test. */
void
set_current_test(lh_test_t *test);

} // namespace lh::test

#endif /* LH_TEST_CPP_FAILURE_H */
