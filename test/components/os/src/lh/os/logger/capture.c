#include <stdarg.h>
#include <string.h>

#include <lh/os/logger/capture.h>
#include <lh/os/thread.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/string.h>

/* What a replay saw: each line's target, context, level and text, and whether
   capture was suspended while it ran. */
struct replay_log
{
    lh_test_string_t texts[4];
    lh_usize_t count;
    lh_logger_level_t levels[4];
    const lh_void *targets[4];
    lh_ptr contexts[4];
    lh_bool_t suspended;
};

typedef struct replay_log replay_log_t;

lh_void
replay_log_replay(lh_ptr user, const lh_os_logger_capture_line_t *line)
{
    replay_log_t *self = (replay_log_t *)user;
    const lh_os_logger_record_t *record = lh_os_logger_capture_line_get_record(line);

    self->texts[self->count] = lh_test_string_from(lh_os_logger_record_get_text(record));
    self->levels[self->count] = lh_os_logger_record_get_level(record);
    self->targets[self->count] = lh_os_logger_capture_line_get_target(line);
    self->contexts[self->count] = lh_os_logger_capture_line_get_context(line);
    ++self->count;
    self->suspended = self->suspended && lh_os_logger_capture_get_current() == lh_null;
}

lh_void
replay_log_init(replay_log_t *self)
{
    const replay_log_t zero = {0};

    *self = zero;
    self->suspended = lh_bool_true;
}

lh_bool_t
push(lh_os_logger_capture_t *capture, const lh_void *target, lh_ptr context,
     lh_logger_level_t level, const char *fmt, ...)
{
    va_list args;

    va_start(args, fmt);
    const lh_bool_t pushed =
        lh_os_logger_capture_try_push_v(capture, target, context, level, fmt, args);
    va_end(args);
    return pushed;
}

lh_void
lh_os_logger_capture_holds_lines_in_order_with_their_target(lh_test_t *test)
{
    int target = 0;
    int context = 0;

    lh_os_logger_capture_line_t lines[4];
    lh_os_logger_capture_t capture;
    lh_os_logger_capture_init(&capture, lines, 4U);
    lh_test_check(test, push(&capture, &target, &context, lh_logger_level_info, "a %d", 1));
    lh_test_check(test, push(&capture, &target, lh_null, lh_logger_level_error, "%s", "b"));
    lh_test_check_eq(test, lh_os_logger_capture_get_count(&capture), 2U);
    lh_test_check_eq(test, lh_os_logger_capture_get_line(&capture, 2U), lh_null);

    replay_log_t log;

    replay_log_init(&log);
    lh_os_logger_capture_replay(&capture, replay_log_replay, &log);
    lh_test_require_eq(test, log.count, 2U);
    lh_test_check_string_eq(test, log.texts[0], "a 1");
    lh_test_check_string_eq(test, log.texts[1], "b");
    lh_test_check_eq(test, log.levels[0], lh_logger_level_info);
    lh_test_check_eq(test, log.levels[1], lh_logger_level_error);
    lh_test_check_eq(test, log.targets[0], &target);
    lh_test_check_eq(test, log.contexts[0], &context);
    lh_test_check_eq(test, log.contexts[1], lh_null);
    /* Replay leaves the lines held; clear forgets them. */
    lh_test_check_eq(test, lh_os_logger_capture_get_count(&capture), 2U);
    lh_os_logger_capture_clear(&capture);
    lh_test_check_eq(test, lh_os_logger_capture_get_count(&capture), 0U);
}

lh_void
lh_os_logger_capture_full_buffer_drops_and_counts(lh_test_t *test)
{
    lh_os_logger_capture_line_t lines[1];
    lh_os_logger_capture_t capture;

    lh_os_logger_capture_init(&capture, lines, 1U);
    lh_test_check(test, push(&capture, lh_null, lh_null, lh_logger_level_info, "kept"));
    lh_test_check(test, !push(&capture, lh_null, lh_null, lh_logger_level_info, "lost"));
    lh_test_check(test, !push(&capture, lh_null, lh_null, lh_logger_level_info, "lost"));
    lh_test_check_eq(test, lh_os_logger_capture_get_count(&capture), 1U);
    lh_test_check_eq(test, lh_os_logger_capture_get_dropped(&capture), 2U);
    lh_os_logger_capture_clear(&capture);
    lh_test_check_eq(test, lh_os_logger_capture_get_dropped(&capture), 0U);
}

lh_void
lh_os_logger_capture_long_text_is_cut(lh_test_t *test)
{
    lh_char_t text[LH_OS_LOGGER_RECORD_TEXT_SIZE + 11U];

    lh_os_logger_capture_line_t lines[1];
    lh_os_logger_capture_t capture;

    memset(text, 'x', sizeof(text) - 1U);
    text[sizeof(text) - 1U] = '\0';
    lh_os_logger_capture_init(&capture, lines, 1U);
    lh_test_check(test, push(&capture, lh_null, lh_null, lh_logger_level_info, "%s", text));
    const lh_os_logger_record_t *record =
        lh_os_logger_capture_line_get_record(lh_os_logger_capture_get_line(&capture, 0U));
    lh_test_check_eq(test, lh_test_text_get_size(lh_os_logger_record_get_text(record)),
                     LH_OS_LOGGER_RECORD_TEXT_SIZE - 1U);
}

lh_void
lh_os_logger_capture_scope_nests_and_replay_suspends_it(lh_test_t *test)
{
    lh_os_logger_capture_line_t lines[1];
    lh_os_logger_capture_t outer;

    lh_os_logger_capture_init(&outer, lines, 1U);
    lh_os_logger_capture_t inner;
    lh_os_logger_capture_init(&inner, lines, 1U);
    lh_test_check_eq(test, lh_os_logger_capture_get_current(), lh_null);

    lh_os_logger_capture_t *const none = lh_os_logger_capture_begin(&outer);
    lh_test_check_eq(test, none, lh_null);

    lh_os_logger_capture_t *const previous = lh_os_logger_capture_begin(&inner);
    lh_test_check_eq(test, previous, &outer);
    lh_test_check_eq(test, lh_os_logger_capture_get_current(), &inner);
    lh_test_check(test, push(&inner, lh_null, lh_null, lh_logger_level_info, "x"));
    replay_log_t log;

    replay_log_init(&log);
    lh_os_logger_capture_replay(&inner, replay_log_replay, &log);
    lh_test_check(test, log.suspended);
    lh_test_check_eq(test, lh_os_logger_capture_get_current(), &inner);
    lh_os_logger_capture_end(previous);
    lh_test_check_eq(test, lh_os_logger_capture_get_current(), &outer);
    lh_os_logger_capture_end(none);
    lh_test_check_eq(test, lh_os_logger_capture_get_current(), lh_null);
}

lh_void
note_current_capture(lh_ptr user)
{
    *(lh_os_logger_capture_t **)user = lh_os_logger_capture_get_current();
}

lh_void
lh_os_logger_capture_scope_is_per_thread(lh_test_t *test)
{
    lh_os_logger_capture_t capture;
    lh_os_logger_capture_t *seen = &capture;

    lh_os_logger_capture_line_t lines[1];
    lh_os_logger_capture_init(&capture, lines, 1U);
    lh_os_thread_t thread;
    lh_os_thread_init(&thread);
    lh_os_logger_capture_t *const previous = lh_os_logger_capture_begin(&capture);
    lh_test_require(test, lh_os_thread_start(&thread, note_current_capture, &seen, -1, 0U));
    lh_test_require(test, lh_os_thread_join(&thread));
    lh_os_logger_capture_end(previous);
    lh_test_check_eq(test, seen, lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(lh_os_logger_capture, holds_lines_in_order_with_their_target),
    lh_test_entry_of(lh_os_logger_capture, full_buffer_drops_and_counts),
    lh_test_entry_of(lh_os_logger_capture, long_text_is_cut),
    lh_test_entry_of(lh_os_logger_capture, scope_nests_and_replay_suspends_it),
    lh_test_entry_of(lh_os_logger_capture, scope_is_per_thread),
};

const lh_test_list_t lh_os_logger_capture_tests = lh_test_list_initializer(entries);
