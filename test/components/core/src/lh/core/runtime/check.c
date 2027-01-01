#include <stdio.h>

#include <lh/config.h>
#include <lh/core/library/fallback.h>
#include <lh/core/runtime/assert.h>
#include <lh/core/runtime/check/handler/initializer.h>
#include <lh/test/check.h>
#include <lh/test/death.h>
#include <lh/test/list.h>
#include <lh/test/thread.h>

LH_COMPILER_EXTERN_C_BEGIN

lh_void
test_check_handler_noop(lh_self_ptr self, const lh_exception_t *exception)
{
    (lh_void) self;
    (lh_void) exception;
}

lh_void
test_check_handler_prints(lh_self_ptr self, const lh_exception_t *exception)
{
    (lh_void) self;
    const lh_exception_origin_t *origin = lh_exception_get_origin(exception);
    const char *desc = lh_runtime_error_get_desc(lh_exception_get_error(exception));
    const lh_bool_t has_desc = desc != lh_null && *desc != '\0';

    /* "known"/"none" rather than the number: the death-test patterns below
       stay readable. */
    fprintf(stderr, "custom handler saw error %d line %s message %s\n",
            lh_exception_get_code(exception),
            origin != lh_null && lh_exception_origin_get_line(origin) != 0u ? "known" : "none",
            has_desc ? desc : "none");
    fflush(stderr);
}

LH_COMPILER_EXTERN_C_END

/* Installs @p fail_cb on the calling thread's handler. */
lh_void
install_on_this_thread(lh_runtime_check_fail_cb fail_cb)
{
    lh_runtime_check_handler_init(lh_runtime_check_get_mut(), fail_cb, lh_null);
}

lh_void
look_up_fail_cb(lh_ptr context)
{
    lh_runtime_check_fail_cb *seen = context;

    *seen = lh_runtime_check_handler_get_fail_cb(lh_runtime_check_get());
}

/* The report call a fresh thread finds in its own handler. */
lh_runtime_check_fail_cb
fail_cb_on_new_thread(lh_void)
{
    lh_runtime_check_fail_cb seen = lh_null;

    lh_test_thread_run(look_up_fail_cb, &seen);
    return seen;
}

lh_void
runtime_check_get_starts_as_the_default_report(lh_test_t *test)
{
    lh_test_check_eq(test, lh_runtime_check_handler_get_fail_cb(lh_runtime_check_get()),
                     lh_runtime_check_fail_default);
}

lh_void
runtime_check_get_is_the_same_object_read_only(lh_test_t *test)
{
    lh_test_check_eq(test, lh_runtime_check_get(), lh_runtime_check_get_mut());
}

/* One object for the whole program: a change on one thread is seen on all. */
lh_void
runtime_check_get_mut_is_one_handler_for_every_thread(lh_test_t *test)
{
    lh_runtime_check_handler_t saved;
    lh_runtime_check_handler_assign(&saved, lh_runtime_check_get());
    install_on_this_thread(test_check_handler_noop);
    lh_test_check_eq(test, fail_cb_on_new_thread(), test_check_handler_noop);
    lh_runtime_check_handler_assign(lh_runtime_check_get_mut(), &saved);
}

lh_void
runtime_check_passing_check_does_nothing(lh_test_t *test)
{
    lh_runtime_check_if(1 == 2, lh_runtime_error_code_invalid_argument);
    lh_runtime_check_ifn(1 == 1, lh_runtime_error_code_invalid_argument, "never shown");
}

/* The failing statements live in functions: macro arguments cannot carry
   the commas of a check call directly into EXPECT_DEATH. */
lh_void
fail_two_plus_two(lh_void)
{
    lh_runtime_check_if(2 + 2 == 4, lh_runtime_error_code_invalid_argument, "math still works");
}

lh_void
fail_with_code_only(lh_void)
{
    install_on_this_thread(test_check_handler_prints);
    lh_runtime_check_if(1 == 1, lh_runtime_error_code_invalid_range);
}

lh_void
fail_with_message(lh_void)
{
    install_on_this_thread(test_check_handler_prints);
    lh_runtime_check_if(1 == 1, lh_runtime_error_code_overflow, "too big");
}

lh_void
fail_with_computed_code(lh_runtime_error_code_t code)
{
    install_on_this_thread(test_check_handler_prints);
    lh_runtime_check_if(code != lh_runtime_error_code_ok, code);
}

/* The default report goes to the runtime logger, which the runner bound to
   stderr. */
#if (LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT == LH_RUNTIME_CHECK_REPORT_FULL)
lh_void
runtime_check_death_default_handler_reports_error_condition_and_file(lh_test_t *test)
{
    lh_test_check_death_with(test, fail_two_plus_two(),
                             "runtime check failed: error 9, math still works");
    lh_test_check_death_with(test, fail_two_plus_two(), "condition: 2 + 2 == 4");
    lh_test_check_death_with(test, fail_two_plus_two(), "check.c:");
    lh_test_check_death_with(test, fail_two_plus_two(), " in fail_two_plus_two");
}
#endif

/* The code reaches the handler at every report level; the message at all
   but NONE; the line only where the level keeps a origin. */
lh_void
runtime_check_death_custom_handler_gets_the_code_then_terminates(lh_test_t *test)
{
#if (LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT == LH_RUNTIME_CHECK_REPORT_NONE)
    lh_test_check_death_with(test, fail_with_code_only(),
                             "custom handler saw error 6 line none message none");
    lh_test_check_death_with(test, fail_with_message(),
                             "custom handler saw error 13 line none message none");
#else
    lh_test_check_death_with(test, fail_with_code_only(),
                             "custom handler saw error 6 line known message none");
    lh_test_check_death_with(test, fail_with_message(),
                             "custom handler saw error 13 line known message too big");
#endif
}

lh_void
runtime_check_death_code_computed_at_run_time_reaches_the_handler(lh_test_t *test)
{
    lh_test_check_death_with(test, fail_with_computed_code(lh_runtime_error_code_underflow),
                             "custom handler saw error 14 ");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(runtime_check_get, starts_as_the_default_report),
    lh_test_entry_of(runtime_check_get, is_the_same_object_read_only),
    lh_test_entry_of(runtime_check_get_mut, is_one_handler_for_every_thread),
    lh_test_entry_of(runtime_check, passing_check_does_nothing),
#if (LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT == LH_RUNTIME_CHECK_REPORT_FULL)
    lh_test_entry_of(runtime_check_death, default_handler_reports_error_condition_and_file),
#endif /* LH_LIBRARY_OPTION_RUNTIME_CHECK_REPORT == LH_RUNTIME_CHECK_REPORT_FULL */
    lh_test_entry_of(runtime_check_death, custom_handler_gets_the_code_then_terminates),
    lh_test_entry_of(runtime_check_death, code_computed_at_run_time_reaches_the_handler),
};

const lh_test_list_t lh_core_runtime_check_tests = lh_test_list_initializer(entries);
