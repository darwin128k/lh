/**
 * @file main.c
 * @brief The command line of a test program and its exit code.
 */

#include <string.h>

#include <lh/core/attribute/unused.h>
#include <lh/test/list.h>
#include <lh/test/main.h>
#include <lh/test/record.h>

lh_void
test_main_sample_passes(lh_test_t *test)
{
    LH_ATTRIBUTE_UNUSED(test);
}

lh_void
test_main_sample_fails(lh_test_t *test)
{
    LH_ATTRIBUTE_UNUSED(lh_test_check_at(test, lh_bool_false, "a.c", 1, "x"));
}

static const lh_test_entry_t sample[] = {{"a", "good", test_main_sample_passes},
                                         {"a", "bad", test_main_sample_fails}};

/* What a program wrote, and its run with up to two arguments. */
struct test_main_run
{
    lh_test_record_t record;
    lh_char_t text[512];
};

typedef struct test_main_run test_main_run_t;

lh_sint_t
test_main_run(test_main_run_t *self, lh_char_t *first, lh_char_t *second)
{
    lh_char_t *argv[] = {"program", first, second};
    const lh_sint_t argc = 1 + (first != lh_null ? 1 : 0) + (second != lh_null ? 1 : 0);

    lh_test_record_init(&self->record, self->text, sizeof(self->text));
    return lh_test_main(argc, argv, sample, 2U, lh_test_record_get_writer(&self->record));
}

lh_void
test_main_without_arguments_everything_runs(lh_test_t *test)
{
    test_main_run_t run;

    lh_test_check_eq(test, test_main_run(&run, lh_null, lh_null), LH_TEST_MAIN_FAILED);
    lh_test_check_ne(test, strstr(run.text, "1 passed, 1 failed, 0 skipped\n"), lh_null);
}

lh_void
test_main_no_command_line_at_all_runs_everything(lh_test_t *test)
{
    lh_char_t text[256];
    lh_test_record_t record;

    lh_test_record_init(&record, text, sizeof(text));
    lh_test_check_eq(test, lh_test_main(0, lh_null, sample, 1U, lh_test_record_get_writer(&record)),
                     LH_TEST_MAIN_PASSED);
}

lh_void
test_main_a_name_chooses_the_test(lh_test_t *test)
{
    test_main_run_t run;

    lh_test_check_eq(test, test_main_run(&run, "a.good", lh_null), LH_TEST_MAIN_PASSED);
    lh_test_check_eq(test, test_main_run(&run, "a.bad", lh_null), LH_TEST_MAIN_FAILED);
    lh_test_check_eq(test, test_main_run(&run, "a.god", lh_null), LH_TEST_MAIN_FAILED);
}

lh_void
test_main_list_writes_the_names_and_runs_nothing(lh_test_t *test)
{
    test_main_run_t run;

    lh_test_check_eq(test, test_main_run(&run, "--list", lh_null), LH_TEST_MAIN_PASSED);
    lh_test_check_text_eq(test, run.text, "a.good\na.bad\n");
}

lh_void
test_main_trace_writes_the_name_before_the_test_runs(lh_test_t *test)
{
    test_main_run_t run;

    lh_test_check_eq(test, test_main_run(&run, "--trace", "a.bad"), LH_TEST_MAIN_FAILED);
    lh_test_check_chars_eq(test, run.text, 14U, "RUN     a.bad\n");
    lh_test_check_eq(test, test_main_run(&run, "--trace", lh_null), LH_TEST_MAIN_FAILED);
}

lh_void
test_main_anything_else_is_a_usage_error(lh_test_t *test)
{
    test_main_run_t run;

    lh_test_check_eq(test, test_main_run(&run, "--lists", lh_null), LH_TEST_MAIN_USAGE);
    lh_test_check_eq(test, test_main_run(&run, "a.good", "a.bad"), LH_TEST_MAIN_USAGE);
    lh_test_check_eq(test, test_main_run(&run, "--list", "a.bad"), LH_TEST_MAIN_USAGE);
    lh_test_check_eq(test, test_main_run(&run, "--trace", "--list"), LH_TEST_MAIN_USAGE);
}

lh_void
test_main_several_lists_are_one_run(lh_test_t *test)
{
    static const lh_test_list_t whole = lh_test_list_initializer(sample);
    static const lh_test_list_t none = lh_test_list_initializer_by_count(lh_null, 0U);
    static const lh_test_list_t *const lists[] = {&whole, &none, &whole};
    lh_char_t text[512];
    lh_test_record_t record;
    lh_char_t *names[] = {"program", "--list"};

    lh_test_record_init(&record, text, sizeof(text));
    lh_test_check_eq(test,
                     lh_test_main_lists(2, names, lists, 3U, lh_test_record_get_writer(&record)),
                     LH_TEST_MAIN_PASSED);
    lh_test_check_record(test, &record, "a.good\na.bad\na.good\na.bad\n");
    lh_test_check_eq(test,
                     lh_test_main_lists(1, names, lists, 3U, lh_test_record_get_writer(&record)),
                     LH_TEST_MAIN_FAILED);
    lh_test_check_ne(test, strstr(text, "2 passed, 2 failed, 0 skipped\n"), lh_null);
}

static const lh_test_entry_t entries[] = {
    lh_test_entry_of(test_main, without_arguments_everything_runs),
    lh_test_entry_of(test_main, no_command_line_at_all_runs_everything),
    lh_test_entry_of(test_main, a_name_chooses_the_test),
    lh_test_entry_of(test_main, list_writes_the_names_and_runs_nothing),
    lh_test_entry_of(test_main, trace_writes_the_name_before_the_test_runs),
    lh_test_entry_of(test_main, anything_else_is_a_usage_error),
    lh_test_entry_of(test_main, several_lists_are_one_run),
};

const lh_test_list_t lh_test_main_tests = lh_test_list_initializer(entries);
