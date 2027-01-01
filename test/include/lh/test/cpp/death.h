/**
 * @file death.h
 * @brief Run a statement that has to end the process, in a process of its own.
 *
 * POSIX forks. Windows starts the program again with the name of the test and the number
 * of the check in it; the second program runs the test up to that check. Either way the
 * child ends with 0 when the statement comes back, so any other end is a death.
 */

#ifndef LH_TEST_CPP_DEATH_H
#define LH_TEST_CPP_DEATH_H

#include <string>

#if defined(_WIN32) || defined(__unix__) || defined(__APPLE__)
#    define LH_TEST_HAS_DEATH 1
#else
#    define LH_TEST_HAS_DEATH 0
#endif

namespace lh::test
{

/** @brief One `EXPECT_DEATH`. */
class death
{
  public:
    /** @brief Start the child and, in the parent, wait for it and judge its end. */
    death(const char *statement, const char *pattern, const char *file, unsigned line);

    /** @brief In the child: the statement came back, by its end or by a `return`. */
    ~death();

    death(const death &) = delete;
    death &
    operator=(const death &) = delete;

    /** @brief Whether the statement has to run here. */
    bool
    is_child() const
    {
        return m_is_child;
    }

  private:
    bool m_is_child = false;
};

/** @brief How a child ended. */
struct ending
{
    /** False when there was no child to watch. */
    bool started;
    /** 0 when the statement came back. */
    long status;
    /** What the child wrote to stderr. */
    std::string output;
};

/**
 * @brief The system's part: run check number @p index of the running test in a child.
 *
 * @param index    Number of the check in its test, from 0.
 * @param is_child Set where the statement has to run.
 * @param end      Filled in the parent.
 */
void
start_child(unsigned index, bool &is_child, ending &end);

/** @brief Prepare the process: a crash must not wait for somebody to close a window. */
void
prepare_process();

/** @brief In a program started as a child: run only check @p index of a test. */
void
set_child_index(unsigned index);

/** @brief A new test starts: count its checks from 0. */
void
restart_death_index();

} // namespace lh::test

#endif /* LH_TEST_CPP_DEATH_H */
