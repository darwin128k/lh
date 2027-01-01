/**
 * @file main.h
 * @brief What a test program does with its command line.
 *
 * The program itself stays with the host: it owns `main`, and the writer over `printf`, a
 * serial port or whatever the target has.
 *
 * @code{.c}
 * int
 * main(int argc, char **argv)
 * {
 *     lh_io_writer_t writer;
 *
 *     lh_io_writer_init(&writer, host_write, lh_null);
 *     return lh_test_main(argc, argv, tests, sizeof(tests) / sizeof(tests[0]), &writer);
 * }
 * @endcode
 */

#ifndef LH_TEST_MAIN_H
#define LH_TEST_MAIN_H

#include <lh/core/io/writer.h>
#include <lh/test/list.h>

/**
 * @def LH_TEST_MAIN_PASSED
 * @brief Exit code: at least one test ran and none failed.
 */
#define LH_TEST_MAIN_PASSED 0

/**
 * @def LH_TEST_MAIN_FAILED
 * @brief Exit code: a test failed, or no test has the given name.
 */
#define LH_TEST_MAIN_FAILED 1

/**
 * @def LH_TEST_MAIN_USAGE
 * @brief Exit code: the command line was not understood.
 */
#define LH_TEST_MAIN_USAGE 2

LH_COMPILER_EXTERN_C_BEGIN

/** @brief Write the full names of @p count @p entries, one in a line. */
lh_void
lh_test_main_list(const lh_test_entry_t *entries, lh_usize_t count, lh_io_writer_t *writer);

/** @brief Whether @p argument of a command line is the word @p option. */
lh_bool_t
lh_test_main_is_option(lh_str_cptr argument, lh_str_cptr option);

/**
 * @brief Run a list of tests as the command line says.
 *
 * Without an argument all tests run. One argument is a full name or a pattern
 * (`lh/test/filter.h`). `--list` writes the names instead, for a build system. `--trace`,
 * before the name if there is one, writes the name of every test as it starts.
 *
 * @param argc    As `main` got it; 0 where there is no command line.
 * @param argv    As `main` got it; not read beyond @p argc.
 * @param entries The tests.
 * @param count   Number of @p entries.
 * @param writer  Where the report goes.
 * @return ::LH_TEST_MAIN_PASSED, ::LH_TEST_MAIN_FAILED or ::LH_TEST_MAIN_USAGE.
 */
lh_sint_t
lh_test_main(lh_sint_t argc, lh_char_t **argv, const lh_test_entry_t *entries, lh_usize_t count,
             lh_io_writer_t *writer);

/**
 * @brief ::lh_test_main over @p count lists, for a program made of several files.
 */
lh_sint_t
lh_test_main_lists(lh_sint_t argc, lh_char_t **argv, const lh_test_list_t *const *lists,
                   lh_usize_t count, lh_io_writer_t *writer);

LH_COMPILER_EXTERN_C_END

#endif /* LH_TEST_MAIN_H */
