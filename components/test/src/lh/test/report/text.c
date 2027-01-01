#include <lh/test/report/text.h>

#include <lh/core/null.h>
#include <lh/test/text.h>

lh_void
lh_test_report_text_put_entry(lh_io_writer_t *writer, const lh_test_entry_t *entry)
{
    (lh_void) lh_test_text_write(writer, lh_test_entry_get_suite(entry));
    (lh_void) lh_test_text_write(writer, ".");
    (lh_void) lh_test_text_write(writer, lh_test_entry_get_name(entry));
}

lh_void
lh_test_report_text_begin(lh_self_ptr self, const lh_test_entry_t *entry)
{
    (lh_void) lh_test_text_write(self, "RUN     ");
    lh_test_report_text_put_entry(self, entry);
    (lh_void) lh_test_text_write(self, "\n");
}

lh_void
lh_test_report_text_fail(lh_self_ptr self, const lh_test_entry_t *entry,
                         const lh_test_failure_t *failure)
{
    lh_io_writer_t *writer = self;
    const lh_test_value_t *left = lh_test_failure_get_left(failure);

    (lh_void) lh_test_text_write(writer, lh_test_failure_get_file(failure));
    (lh_void) lh_io_writer_print(writer, ":%u: ", lh_test_failure_get_line(failure));
    lh_test_report_text_put_entry(writer, entry);
    (lh_void) lh_test_text_write(writer, ": ");
    (lh_void) lh_test_text_write(writer, lh_test_failure_get_expression(failure));
    (lh_void) lh_test_text_write(writer, "\n");
    if (!lh_null_eq(left))
    {
        (lh_void) lh_test_text_write(writer, "    left:  ");
        (lh_void) lh_test_value_write(left, writer);
        (lh_void) lh_test_text_write(writer, "\n    right: ");
        (lh_void) lh_test_value_write(lh_test_failure_get_right(failure), writer);
        (lh_void) lh_test_text_write(writer, "\n");
    }
    for (lh_usize_t i = 0u; i < lh_test_failure_get_places_count(failure); ++i)
    {
        const lh_test_place_t *place = lh_test_failure_get_place(failure, i);

        (lh_void) lh_test_text_write(writer, "    at:    ");
        (lh_void) lh_test_text_write(writer, lh_test_place_get_label(place));
        (lh_void) lh_test_text_write(writer, " = ");
        (lh_void) lh_test_value_write(lh_test_place_get_value(place), writer);
        (lh_void) lh_test_text_write(writer, "\n");
    }
    if (!lh_null_eq(lh_test_failure_get_note(failure)))
    {
        (lh_void) lh_test_text_write(writer, "    note:  ");
        (lh_void) lh_test_text_write(writer, lh_test_failure_get_note(failure));
        (lh_void) lh_test_text_write(writer, "\n");
    }
}

lh_void
lh_test_report_text_skip(lh_self_ptr self, const lh_test_entry_t *entry, lh_str_cptr reason)
{
    (lh_void) lh_test_text_write(self, "SKIPPED ");
    lh_test_report_text_put_entry(self, entry);
    if (!lh_null_eq(reason))
    {
        (lh_void) lh_test_text_write(self, ": ");
        (lh_void) lh_test_text_write(self, reason);
    }
    (lh_void) lh_test_text_write(self, "\n");
}

lh_void
lh_test_report_text_end(lh_self_ptr self, const lh_test_entry_t *entry, lh_test_outcome_t outcome)
{
    if (outcome == lh_test_outcome_failed)
    {
        (lh_void) lh_test_text_write(self, "FAILED  ");
        lh_test_report_text_put_entry(self, entry);
        (lh_void) lh_test_text_write(self, "\n");
    }
}

lh_void
lh_test_report_text_finish(lh_self_ptr self, const lh_test_summary_t *summary)
{
    (lh_void) lh_io_writer_print(
        self, "%zu passed, %zu failed, %zu skipped\n", lh_test_summary_get_passed(summary),
        lh_test_summary_get_failed(summary), lh_test_summary_get_skipped(summary));
}

lh_void
lh_test_report_text_init(lh_test_report_t *self, lh_io_writer_t *writer, lh_bool_t traced)
{
    lh_test_report_init(self, traced ? lh_test_report_text_begin : lh_null,
                        lh_test_report_text_fail, lh_test_report_text_skip, lh_test_report_text_end,
                        lh_test_report_text_finish, writer);
}
