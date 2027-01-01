#include <string.h>

#include <lh/core/logger.h>
#include <lh/core/str/format/text.h>
#include <lh/test/check.h>
#include <lh/test/list.h>

struct memory_sink
{
    char data[128];
    lh_usize_t size;
    lh_logger_level_t last_level;
};

typedef struct memory_sink memory_sink_t;

lh_ssize_t
memory_sink_emit(lh_self_ptr self, lh_logger_level_t level, lh_str_cptr fmt, va_list args)
{
    memory_sink_t *sink = (memory_sink_t *)self;
    char buf[128];
    lh_usize_t written = lh_str_ptr_format_text_v(buf, sizeof(buf), fmt, args);

    memcpy(sink->data + sink->size, buf, written);
    sink->size += written;
    sink->last_level = level;
    return (lh_ssize_t)written;
}

lh_void
logger_set_roundtrip_via_getters(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_logger_t logger = {0};
    lh_logger_init(&logger, lh_logger_level_flags_all, &memory_sink_emit, &sink);

    lh_test_check_eq(test, lh_logger_get_flags(&logger), lh_logger_level_flags_all);
    lh_test_check_eq(test, lh_logger_get_emit_cb(&logger, lh_logger_level_error),
                     &memory_sink_emit);
    lh_test_check_eq(test, lh_logger_get_emit_cb(&logger, lh_logger_level_debug),
                     &memory_sink_emit);
    lh_test_check_eq(test, lh_logger_get_context(&logger), (lh_ptr)&sink);
}

lh_void
logger_log_formats_and_emits_when_level_enabled(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_logger_t logger = {0};
    lh_logger_init(&logger, lh_logger_level_flags_error, &memory_sink_emit, &sink);

    lh_ssize_t n = lh_logger_error(&logger, "n=%d", 7);
    lh_test_require_eq(test, n, 3);
    lh_test_check_chars_eq(test, sink.data, sink.size, "n=7");
    lh_test_check_eq(test, sink.last_level, lh_logger_level_error);
}

lh_void
logger_log_filter_skips_callback(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_logger_t logger = {0};
    lh_logger_init(&logger, lh_logger_level_flags_error, &memory_sink_emit, &sink);

    lh_test_check_eq(test, lh_logger_debug(&logger, "secret %s", "x"), 0);
    lh_test_check_eq(test, sink.size, 0U);
}

lh_void
logger_log_null_callback_is_noop(lh_test_t *test)
{
    lh_logger_t logger = {0};
    lh_logger_init(&logger, lh_logger_level_flags_all, lh_null, lh_null);
    lh_test_check_eq(test, lh_logger_info(&logger, "hello"), 0);
}

lh_void
logger_log_null_slot_skips_even_when_flag_set(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_logger_t logger = {0};

    lh_logger_init_of(&logger, lh_logger_level_flags_all, &memory_sink_emit, &memory_sink_emit,
                      &memory_sink_emit, &memory_sink_emit, &memory_sink_emit, &memory_sink_emit,
                      &memory_sink_emit, lh_null, &sink);

    lh_test_check_eq(test, lh_logger_debug(&logger, "nope"), 0);
    lh_test_check_eq(test, lh_logger_error(&logger, "ok"), 2);
    lh_test_check_chars_eq(test, sink.data, sink.size, "ok");
}

lh_void
logger_log_umbrella_takes_explicit_level(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_logger_t logger = {0};
    lh_logger_init(&logger, lh_logger_level_flags_warning, &memory_sink_emit, &sink);

    lh_test_check_eq(test, lh_logger_log(&logger, lh_logger_level_info, "skip"), 0);
    lh_test_check_eq(test, lh_logger_log(&logger, lh_logger_level_warning, "go"), 2);
    lh_test_check_chars_eq(test, sink.data, sink.size, "go");
}

lh_void
logger_deinit_clears_callback_and_flags(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_logger_t logger = {0};
    lh_logger_init(&logger, lh_logger_level_flags_all, &memory_sink_emit, &sink);
    lh_logger_deinit(&logger);

    lh_test_check_eq(test, lh_logger_get_flags(&logger), lh_logger_level_flags_none);
    lh_test_check_eq(test, lh_logger_get_emit_cb(&logger, lh_logger_level_info), lh_null);
    lh_test_check_eq(test, lh_logger_get_context(&logger), lh_null);
}

lh_void
logger_assign_copies_state(lh_test_t *test)
{
    memory_sink_t sink = {0};
    lh_logger_t a = {0};
    lh_logger_t b = {0};
    lh_logger_init(&a, lh_logger_level_flags_info, &memory_sink_emit, &sink);
    lh_logger_assign(&b, &a);

    lh_test_check_eq(test, lh_logger_info(&b, "xyz"), 3);
    lh_test_check_chars_eq(test, sink.data, sink.size, "xyz");
}

lh_void
logger_level_names_round_trip_and_short_forms_parse(lh_test_t *test)
{
    lh_logger_level_t level = lh_logger_level_debug;

    lh_test_check_text_eq(test, lh_logger_level_get_name(lh_logger_level_error), "error");
    lh_test_check_text_eq(test, lh_logger_level_get_name(lh_logger_level_debug), "debug");
    lh_test_check_text_eq(test, lh_logger_level_get_name(42), "?");
    for (lh_logger_level_t i = lh_logger_level_emergency; i <= lh_logger_level_debug; ++i)
    {
        lh_test_require(test, lh_logger_level_try_parse(lh_logger_level_get_name(i), &level));
        lh_test_check_eq(test, level, i);
    }
    lh_test_check(test, lh_logger_level_try_parse("WARN", &level));
    lh_test_check_eq(test, level, lh_logger_level_warning);
    lh_test_check(test, !lh_logger_level_try_parse("loud", &level));
    lh_test_check(test, !lh_logger_level_try_parse(lh_null, &level));
    lh_test_check_eq(test, level, lh_logger_level_warning);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(logger_set, roundtrip_via_getters),
    lh_test_entry_of(logger_log, formats_and_emits_when_level_enabled),
    lh_test_entry_of(logger_log, filter_skips_callback),
    lh_test_entry_of(logger_log, null_callback_is_noop),
    lh_test_entry_of(logger_log, null_slot_skips_even_when_flag_set),
    lh_test_entry_of(logger_log, umbrella_takes_explicit_level),
    lh_test_entry_of(logger_deinit, clears_callback_and_flags),
    lh_test_entry_of(logger_assign, copies_state),
    lh_test_entry_of(logger_level, names_round_trip_and_short_forms_parse),
};

const lh_test_list_t lh_core_logger_tests = lh_test_list_initializer(entries);
