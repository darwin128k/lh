/**
 * @file record.c
 * @brief A writer that keeps what it gets, and refuses what it cannot keep.
 */

#include <lh/core/attribute/unused.h>
#include <lh/test/list.h>
#include <lh/test/record.h>

lh_void
test_record_keeps_the_text_until_it_is_checked(lh_test_t *test)
{
    lh_char_t text[16];
    lh_test_record_t record;
    lh_io_writer_t *writer;

    lh_test_record_init(&record, text, sizeof(text));
    writer = lh_test_record_get_writer(&record);
    lh_test_check_eq(test, lh_io_writer_write(writer, "ab", 2U), 2);
    lh_test_check_eq(test, lh_io_writer_write(writer, "c", 1U), 1);
    lh_test_check_text_eq(test, lh_test_record_get_text(&record), "abc");
    lh_test_check_eq(test, lh_test_record_get_writes(&record), 2U);
    lh_test_check_record(test, &record, "abc");
    lh_test_check_eq(test, lh_test_record_get_size(&record), 0U);
    lh_test_check_record(test, &record, "");
}

lh_void
test_record_refuses_what_does_not_fit(lh_test_t *test)
{
    lh_char_t text[4];
    lh_test_record_t record;
    lh_io_writer_t *writer;

    lh_test_record_init(&record, text, sizeof(text));
    writer = lh_test_record_get_writer(&record);
    lh_test_check_eq(test, lh_io_writer_write(writer, "abcd", 4U), LH_IO_ERROR);
    lh_test_check_eq(test, lh_io_writer_write(writer, "abc", 3U), 3);
    lh_test_check_eq(test, lh_io_writer_write(writer, "d", 1U), LH_IO_ERROR);
    lh_test_check_record(test, &record, "abc");
}

lh_void
test_record_a_broken_one_takes_nothing(lh_test_t *test)
{
    lh_char_t text[8];
    lh_test_record_t record;
    lh_io_writer_t *writer;

    lh_test_record_init(&record, text, sizeof(text));
    writer = lh_test_record_get_writer(&record);
    lh_test_record_set_broken(&record, lh_bool_true);
    lh_test_check_eq(test, lh_io_writer_write(writer, "a", 1U), LH_IO_ERROR);
    lh_test_record_set_broken(&record, lh_bool_false);
    lh_test_check_eq(test, lh_io_writer_write(writer, "b", 1U), 1);
    lh_test_check_record(test, &record, "b");
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_record, keeps_the_text_until_it_is_checked),
    lh_test_entry_of(test_record, refuses_what_does_not_fit),
    lh_test_entry_of(test_record, a_broken_one_takes_nothing),
};

const lh_test_list_t lh_test_record_tests = lh_test_list_initializer(entries);
