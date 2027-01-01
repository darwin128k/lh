#include <lh/core/logger.h>
#include <lh/os/debug.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

/* What the debugger shows cannot be read back; the calls must take the text where
   the platform has the channel and refuse it where it has none. */
lh_void
os_debug_a_line_reaches_the_channel_where_there_is_one(lh_test_t *test)
{
#if defined(_WIN32)
    lh_test_check(test, lh_os_debug_print_line("lh test: a line to the debugger"));
#else
    lh_test_check(test, !lh_os_debug_print_line("lh test: a line to the debugger"));
#endif
    lh_test_check(test, !lh_os_debug_print_line(lh_null));
}

lh_void
os_debug_the_logger_sink_prints_a_record(lh_test_t *test)
{
    lh_logger_t logger;

    lh_logger_init(&logger, lh_logger_level_flags_all, lh_os_debug_log, lh_null);
#if defined(_WIN32)
    lh_test_check_gt(
        test, lh_logger_log(&logger, lh_logger_level_info, "lh test: %s=%d", "answer", 42), 0);
#else
    lh_test_check_lt(
        test, lh_logger_log(&logger, lh_logger_level_info, "lh test: %s=%d", "answer", 42), 0);
#endif
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_debug, a_line_reaches_the_channel_where_there_is_one),
    lh_test_entry_of(os_debug, the_logger_sink_prints_a_record),
};

const lh_test_list_t lh_os_debug_tests = lh_test_list_initializer(entries);
