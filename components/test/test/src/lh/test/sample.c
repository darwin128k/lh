/**
 * @file sample.c
 * @brief A test program as a user of lh_test writes it: in C, without the C++ over it.
 *
 * CTest runs the suite `sample`, which has to pass, and the suite `broken`, whose failure
 * has to reach the exit code.
 */

#include <stdio.h>

#include <lh/test/check.h>
#include <lh/test/entry/initializer.h>
#include <lh/test/main.h>

lh_ssize_t
sample_write(lh_self_ptr self, const lh_ptr buf, lh_usize_t size)
{
    (lh_void) self;
    return (lh_ssize_t)fwrite(buf, 1u, size, stdout);
}

lh_void
sample_checks_every_type(lh_test_t *test)
{
    const lh_byte_t byte = 200u;
    const lh_char_t *text = "text";
    const lh_char_t copy[] = "text";

    lh_test_check(test, byte);
    lh_test_check(test, text);
    lh_test_check_eq(test, byte, 200);
    lh_test_check_ne(test, -1, ~0ull);
    lh_test_check_lt(test, -1, 0u);
    lh_test_check_le(test, 2, 2L);
    lh_test_check_gt(test, 'b', 'a');
    lh_test_check_ge(test, sizeof(byte), 1);
    lh_test_check_eq(test, text, &text[0]);
    lh_test_check_ne(test, text, lh_null);
    lh_test_check_text_eq(test, text, copy);
}

lh_void
sample_evaluates_once(lh_test_t *test)
{
    lh_sint_t calls = 0;

    lh_test_check_eq(test, ++calls, 1);
    lh_test_check(test, ++calls == 2);
    lh_test_require(test, ++calls == 3);
    lh_test_require_eq(test, ++calls, 4);
    lh_test_check_eq(test, calls, 4);
}

lh_void
broken_check(lh_test_t *test)
{
    lh_test_check_eq(test, 365, 366);
}

/** One failure and not two: a requirement leaves the test. */
lh_void
broken_requirement(lh_test_t *test)
{
    lh_test_require(test, test == lh_null);
    lh_test_check(test, 0);
}

static const lh_test_entry_t tests[] = {
    lh_test_entry_initializer("sample", "checks_every_type", sample_checks_every_type),
    lh_test_entry_initializer("sample", "evaluates_once", sample_evaluates_once),
    lh_test_entry_initializer("broken", "check", broken_check),
    lh_test_entry_initializer("broken", "requirement", broken_requirement),
};

int
main(int argc, char **argv)
{
    lh_io_writer_t writer;

    lh_io_writer_init(&writer, sample_write, lh_null);
    return lh_test_main(argc, argv, tests, sizeof(tests) / sizeof(tests[0]), &writer);
}
