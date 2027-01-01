#include <lh/test/main.h>

#include <lh/core/char/map.h>
#include <lh/test/report/text.h>
#include <lh/test/run.h>
#include <lh/test/text.h>

lh_void
lh_test_main_list(const lh_test_entry_t *entries, lh_usize_t count, lh_io_writer_t *writer)
{
    for (lh_usize_t i = 0u; i < count; ++i)
    {
        lh_test_report_text_put_entry(writer, &entries[i]);
        (lh_void) lh_test_text_write(writer, "\n");
    }
}

lh_bool_t
lh_test_main_is_option(lh_str_cptr argument, lh_str_cptr option)
{
    const lh_test_value_t left = lh_test_value_from_text(argument);
    const lh_test_value_t right = lh_test_value_from_text(option);

    return lh_test_value_is_equal(&left, &right);
}

lh_sint_t
lh_test_main(lh_sint_t argc, lh_char_t **argv, const lh_test_entry_t *entries, lh_usize_t count,
             lh_io_writer_t *writer)
{
    const lh_test_list_t list = lh_test_list_initializer_by_count(entries, count);
    const lh_test_list_t *lists[] = {&list};

    return lh_test_main_lists(argc, argv, lists, 1u, writer);
}

lh_sint_t
lh_test_main_lists(lh_sint_t argc, lh_char_t **argv, const lh_test_list_t *const *lists,
                   lh_usize_t count, lh_io_writer_t *writer)
{
    lh_sint_t index = 1;
    const lh_bool_t traced = argc > index && lh_test_main_is_option(argv[index], "--trace");

    if (traced)
    {
        ++index;
    }
    else if (argc == index + 1 && lh_test_main_is_option(argv[index], "--list"))
    {
        for (lh_usize_t i = 0u; i < count; ++i)
        {
            lh_test_main_list(lists[i]->entries, lh_test_list_get_count(lists[i]), writer);
        }
        return LH_TEST_MAIN_PASSED;
    }

    lh_str_cptr pattern = argc > index ? argv[index] : lh_null;

    if (argc > index + 1 || (!lh_null_eq(pattern) && pattern[0] == lh_char_map_minus))
    {
        (lh_void) lh_test_text_write(writer, "usage: --list | [--trace] [suite.name | pattern*]\n");
        return LH_TEST_MAIN_USAGE;
    }

    lh_test_report_t report;

    lh_test_report_text_init(&report, writer, traced);

    const lh_test_summary_t summary = lh_test_run_lists(lists, count, pattern, &report);

    return lh_test_summary_is_success(&summary) ? LH_TEST_MAIN_PASSED : LH_TEST_MAIN_FAILED;
}
