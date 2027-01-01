#include <stdio.h>

#include <lh/os/fs/dir.h>
#include <lh/os/logger/daily.h>
#include <lh/os/logger/queue.h>
#include <lh/os/system/fs/stat.h>
#include <lh/os/timestamp.h>
#include <lh/test/check.h>
#include <lh/test/list.h>
#include <lh/test/os/fs/file.h>
#include <lh/test/os/fs/path.h>
#include <lh/test/string.h>

#define LOG_DIR "lh-test-logger-daily"
#define OLD_DAY_FILE LOG_DIR "/2000-01-01.log"
#define OTHER_FILE LOG_DIR "/notes.txt"

/* 2025-06-15 10:00 UTC and the next day. */
static const lh_timestamp_t first_day = 1749981600;
static const lh_timestamp_t second_day = 1749981600 + 86400;

/* Local date and, when asked, time of `utc`, as they stand in a line of a log. */
lh_test_string_t
local_time(lh_timestamp_t utc, lh_bool_t has_time)
{
    lh_timestamp_t local = utc;
    char text[32];

    if (!lh_os_timestamp_try_get_local(utc, &local))
    {
        return lh_test_string_from("no local time");
    }
    snprintf(text, sizeof(text), has_time ? "%04d-%02d-%02d %02d:%02d:%02d" : "%04d-%02d-%02d",
             (int)lh_timestamp_get_year(local), (int)lh_timestamp_get_month(local),
             (int)lh_timestamp_get_day(local), (int)lh_timestamp_get_hour(local),
             (int)lh_timestamp_get_minute(local), (int)lh_timestamp_get_second(local));
    return lh_test_string_from(text);
}

lh_test_string_t
day_file(lh_timestamp_t utc)
{
    lh_test_string_t path = lh_test_string_from(LOG_DIR "/");

    lh_test_string_append_string(&path, local_time(utc, lh_bool_false));
    lh_test_string_append(&path, ".log");
    return path;
}

lh_test_string_t
read_day(lh_timestamp_t utc)
{
    return lh_test_os_fs_file_read(day_file(utc).data);
}

lh_bool_t
exists(lh_test_string_t path)
{
    lh_fs_stat_t stat;

    return lh_os_system_fs_stat(path.data, &stat);
}

/* A queue over a daily sink, torn down in order. */
struct logger
{
    lh_os_logger_daily_t *daily;
    lh_os_logger_queue_t *queue;
};

lh_void
logger_init(struct logger *self, lh_os_logger_daily_format_cb format)
{
    lh_os_logger_sink_t sink = {0};

    self->daily = lh_os_logger_daily_try_create(format, lh_null, lh_null);
    lh_os_logger_daily_copy_sink(self->daily, &sink);
    self->queue = lh_os_logger_queue_try_create(64U, 1000U, &sink);
}

lh_void
logger_deinit(struct logger *self)
{
    lh_os_logger_queue_destroy(self->queue);
    lh_os_logger_daily_destroy(self->daily);
}

lh_void
logger_open(lh_test_t *test, struct logger *self, lh_s32_t keep_days, lh_bool_t raw)
{
    lh_os_logger_record_t record = {0};
    lh_timestamp_t now = 0;

    lh_test_require(test, lh_os_timestamp_try_get_now(&now));
    lh_os_logger_record_init_open(&record, 7U, LOG_DIR, keep_days, raw, now);
    lh_test_require(test, lh_os_logger_queue_push(self->queue, &record));
}

lh_void
logger_write(lh_test_t *test, struct logger *self, lh_timestamp_t utc, const char *tag,
             const char *text)
{
    lh_os_logger_record_t record = {0};

    lh_os_logger_record_init_line(&record, 7U, lh_logger_level_warning, utc, tag, text);
    lh_test_require(test, lh_os_logger_queue_push(self->queue, &record));
}

lh_void
logger_sync(lh_test_t *test, struct logger *self)
{
    lh_test_require(test, lh_os_logger_queue_sync(self->queue, 5000U));
}

lh_void
clean(lh_void)
{
    remove(day_file(first_day).data);
    remove(day_file(second_day).data);
    remove(OLD_DAY_FILE);
    remove(OTHER_FILE);
}

lh_void
shout(lh_ptr user, const lh_os_logger_record_t *record, lh_timestamp_t local, lh_str_t *out)
{
    (lh_void) user;
    (lh_void) local;
    lh_os_logger_daily_append_text(out, "!");
    lh_os_logger_daily_append_text(out, lh_os_logger_record_get_text(record));
}

lh_void
os_logger_daily_lines_go_to_the_file_of_their_local_day(lh_test_t *test)
{
    struct logger log;
    lh_test_string_t want = lh_test_string_from(lh_null);

    clean();
    logger_init(&log, lh_null);
    lh_test_require_ne(test, log.queue, lh_null);
    logger_open(test, &log, 0, lh_bool_false);
    logger_write(test, &log, first_day, "core", "first");
    logger_write(test, &log, first_day, lh_null, "second\n");
    logger_write(test, &log, second_day, lh_null, "next day");
    logger_sync(test, &log);
    logger_deinit(&log);

    lh_test_string_append_string(&want, local_time(first_day, lh_bool_true));
    lh_test_string_append(&want, " [warning] [core] first\n");
    lh_test_string_append_string(&want, local_time(first_day, lh_bool_true));
    lh_test_string_append(&want, " [warning] second\n");
    lh_test_check_strings_eq(test, read_day(first_day), want);

    want = local_time(second_day, lh_bool_true);
    lh_test_string_append(&want, " [warning] next day\n");
    lh_test_check_strings_eq(test, read_day(second_day), want);
    clean();
}

lh_void
os_logger_daily_a_reopened_file_is_appended_to(lh_test_t *test)
{
    static const char *const texts[] = {"one", "two"};

    clean();
    for (int i = 0; i < 2; ++i)
    {
        struct logger log;

        logger_init(&log, lh_null);
        logger_open(test, &log, 0, lh_bool_true);
        logger_write(test, &log, first_day, lh_null, texts[i]);
        logger_sync(test, &log);
        logger_deinit(&log);
    }
    lh_test_check_string_eq(test, read_day(first_day), "one\ntwo\n");
    clean();
}

lh_void
os_logger_daily_a_custom_format_writes_the_line(lh_test_t *test)
{
    struct logger log;

    clean();
    logger_init(&log, shout);
    logger_open(test, &log, 0, lh_bool_false);
    logger_write(test, &log, first_day, lh_null, "hey");
    logger_sync(test, &log);
    logger_deinit(&log);
    lh_test_check_string_eq(test, read_day(first_day), "!\nhey\n");
    clean();
}

lh_void
os_logger_daily_opening_a_channel_deletes_old_day_files_only(lh_test_t *test)
{
    struct logger log;
    lh_fs_path_t dir;

    lh_test_os_fs_path_init(&dir, LOG_DIR);
    lh_test_require(test, lh_os_fs_dir_create_tree(&dir));
    lh_fs_path_deinit(&dir);
    clean();
    lh_test_require(test, lh_test_os_fs_file_write(OLD_DAY_FILE, "old\n"));
    lh_test_require(test, lh_test_os_fs_file_write(OTHER_FILE, "old\n"));
    logger_init(&log, lh_null);
    logger_open(test, &log, 3, lh_bool_false);
    logger_sync(test, &log);
    logger_deinit(&log);
    lh_test_check(test, !exists(lh_test_string_from(OLD_DAY_FILE)));
    lh_test_check(test, exists(lh_test_string_from(OTHER_FILE)));
    clean();
}

lh_void
os_logger_daily_a_line_of_an_unknown_channel_is_dropped(lh_test_t *test)
{
    struct logger log;

    clean();
    logger_init(&log, lh_null);
    logger_write(test, &log, first_day, lh_null, "nobody");
    logger_sync(test, &log);
    logger_deinit(&log);
    lh_test_check(test, !exists(day_file(first_day)));
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(os_logger_daily, lines_go_to_the_file_of_their_local_day),
    lh_test_entry_of(os_logger_daily, a_reopened_file_is_appended_to),
    lh_test_entry_of(os_logger_daily, a_custom_format_writes_the_line),
    lh_test_entry_of(os_logger_daily, opening_a_channel_deletes_old_day_files_only),
    lh_test_entry_of(os_logger_daily, a_line_of_an_unknown_channel_is_dropped),
};

const lh_test_list_t lh_os_logger_daily_tests = lh_test_list_initializer(entries);
