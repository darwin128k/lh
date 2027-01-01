#include <lh/test/main.h>

#include <lh/core/char/map.h>
#include <lh/core/util/return.h>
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

lh_sint_t
lh_test_main(lh_sint_t argc, lh_char_t **argv, const lh_test_entry_t *entries, lh_usize_t count,
             lh_io_writer_t *writer)
{
    lh_str_cptr pattern = argc > 1 ? argv[1] : lh_null;

    if (!lh_null_eq(pattern) && pattern[0] == lh_char_map_minus)
    {
        const lh_test_value_t option = lh_test_value_from_text(pattern);
        const lh_test_value_t list = lh_test_value_from_text("--list");

        if (argc == 2 && lh_test_value_is_equal(&option, &list))
        {
            lh_test_main_list(entries, count, writer);
            return LH_TEST_MAIN_PASSED;
        }
    }
    if (argc > 2 || (!lh_null_eq(pattern) && pattern[0] == lh_char_map_minus))
    {
        (lh_void) lh_test_text_write(writer, "usage: [--list | suite.name | pattern*]\n");
        return LH_TEST_MAIN_USAGE;
    }

    lh_test_report_t report;

    lh_test_report_text_init(&report, writer);

    const lh_test_summary_t summary = lh_test_run(entries, count, pattern, &report);

    return lh_test_summary_is_success(&summary) ? LH_TEST_MAIN_PASSED : LH_TEST_MAIN_FAILED;
}
