/**
 * @file death.h
 * @brief Check that a statement ends the program, in a process of its own.
 *
 * POSIX forks. Windows starts the program again with the name of the test and the number of
 * the check in it; the second program runs the test up to that check. Either way the child
 * ends with 0 when the statement comes back, so any other end is a death.
 *
 * lh ends a program through lh_runtime_terminate(). The core starts without a handler, and
 * the runner (`test/src/main.c`) gives it one that calls abort(). A test that puts its own
 * in has to put this one back.
 *
 * Where there are no processes (::LH_TEST_HAS_DEATH) the statement is compiled and not run.
 */

#ifndef LH_TEST_DEATH_H
#define LH_TEST_DEATH_H

#include <lh/core/runtime/assert.h>
#include <lh/test.h>

/**
 * @def LH_TEST_HAS_DEATH
 * @brief `1` where a statement can be watched while it ends a process.
 */
#if defined(_WIN32) || defined(__unix__) || defined(__APPLE__)
#    define LH_TEST_HAS_DEATH 1
#else
#    define LH_TEST_HAS_DEATH 0
#endif

/**
 * @def LH_TEST_HAS_DEATH_OF_ASSERT
 * @brief `1` where a broken contract ends the program too: the asserts are compiled in.
 */
#define LH_TEST_HAS_DEATH_OF_ASSERT (LH_TEST_HAS_DEATH && LH_RUNTIME_ASSERT_ENABLED)

LH_COMPILER_EXTERN_C_BEGIN

/**
 * @brief Run the next statement in a child, or judge how it ended there.
 *
 * @param test       The running test, which is told when the child came back, or died
 *                   without @p text.
 * @param text       What the child has to write to its error output; empty for anything.
 * @param file       Where the check is.
 * @param line       Line in @p file.
 * @param expression The statement as it is written.
 * @return Whether this is the child: it runs the statement and ::lh_test_death_survive.
 */
lh_bool_t
lh_test_death_begin(lh_test_t *test, lh_str_cptr text, lh_str_cptr file, lh_uint_t line,
                    lh_str_cptr expression);

/** @brief In the child: the statement came back. Ends the process. */
lh_void lh_test_death_survive(lh_void);

/** @brief In a program started as a child: run only check @p index of the test. */
lh_void
lh_test_death_set_child(lh_uint_t index);

LH_COMPILER_EXTERN_C_END

/**
 * @def lh_test_death_run(test, text, run, statement)
 * @brief The checks below; @p run is whether this build runs the statement at all.
 */
#define lh_test_death_run(test, text, run, statement)                                              \
    do                                                                                             \
    {                                                                                              \
        if ((run) && lh_test_death_begin((test), (text), __FILE__, __LINE__, #statement))          \
        {                                                                                          \
            (lh_void)(statement);                                                                  \
            lh_test_death_survive();                                                               \
        }                                                                                          \
    } while (0)

/**
 * @def lh_test_check_death(test, statement)
 * @brief @p statement ends the program, in every build: a check that is never left out.
 */
#define lh_test_check_death(test, statement)                                                       \
    lh_test_death_run(test, "", LH_TEST_HAS_DEATH, statement)

/**
 * @def lh_test_check_death_with(test, statement, text)
 * @brief ::lh_test_check_death, and the program writes @p text to its error output.
 */
#define lh_test_check_death_with(test, statement, text)                                            \
    lh_test_death_run(test, text, LH_TEST_HAS_DEATH, statement)

/**
 * @def lh_test_check_death_of_assert(test, statement)
 * @brief @p statement breaks a contract and ends the program where asserts are compiled in.
 *
 * Without them it is undefined behaviour, and is not run.
 */
#define lh_test_check_death_of_assert(test, statement)                                             \
    lh_test_death_run(test, "", LH_TEST_HAS_DEATH_OF_ASSERT, statement)

#endif /* LH_TEST_DEATH_H */
