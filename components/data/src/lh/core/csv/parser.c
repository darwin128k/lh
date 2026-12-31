/**
 * @file parser.c
 * @brief Implementation of `lh/core/csv/parser.h`.
 */

#include <lh/core/csv/parser.h>
#include <lh/core/assert.h>

/* ── accessors ───────────────────────────────────────────────────────────── */

const lh_csv_reader_t *
lh_csv_parser_get_reader(const lh_csv_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->reader);
}

lh_csv_reader_t *
lh_csv_parser_get_reader_mut(lh_csv_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->reader);
}

lh_usize_t
lh_csv_parser_get_number(const lh_csv_parser_t *self)
{
    lh_assert_runtime_ref(self);
    return self->number;
}

lh_void
lh_csv_parser_set_number(lh_csv_parser_t *self, lh_usize_t number)
{
    lh_assert_runtime_ref(self);
    self->number = number;
}

lh_bool_t
lh_csv_parser_has_error(const lh_csv_parser_t *self)
{
    return lh_csv_reader_has_error(lh_csv_parser_get_reader(self));
}

/* ── init ────────────────────────────────────────────────────────────────── */

lh_void
lh_csv_parser_init(lh_csv_parser_t *self, lh_str_view_t text)
{
    lh_csv_reader_init(lh_csv_parser_get_reader_mut(self), text);
    lh_csv_parser_set_number(self, 0U);
}

/* ── records ─────────────────────────────────────────────────────────────── */

lh_bool_t
lh_csv_parser_next(lh_csv_parser_t *self, lh_csv_record_t *out)
{
    lh_assert_runtime_ref(out);

    lh_csv_reader_t *reader = lh_csv_parser_get_reader_mut(self);

    while (!lh_csv_reader_is_end(reader))
    {
        const lh_usize_t start = lh_str_cursor_get_pos(lh_csv_reader_get_cursor(reader));
        lh_csv_field_t field;

        while (!lh_csv_reader_is_record_end(reader) && !lh_csv_reader_is_end(reader) &&
               lh_csv_reader_try_next_field(reader, lh_addr_of(field)))
        {
            /* The record's fields; the last one leaves the reader on its end. */
        }

        if (lh_csv_reader_has_error(reader))
        {
            return lh_bool_false;
        }

        const lh_usize_t end = lh_str_cursor_get_pos(lh_csv_reader_get_cursor(reader));

        lh_csv_reader_skip_record_end(reader);

        if (lh_math_eq(start, end))
        {
            /* A line with nothing on it is not a record. */
            continue;
        }

        lh_str_view_t text;
        lh_str_view_from_offset(lh_str_cursor_get_text(lh_csv_reader_get_cursor(reader)), start,
                                lh_math_sub(end, start), lh_addr_of(text));

        lh_csv_record_set_text(out, text);
        lh_csv_parser_set_number(self, lh_math_add_one(lh_csv_parser_get_number(self)));
        return lh_bool_true;
    }
    return lh_bool_false;
}
