/**
 * @file reader.c
 * @brief Implementation of `lh/core/csv/reader.h`.
 */

#include <lh/core/csv/reader.h>
#include <lh/core/assert.h>
#include <lh/core/char/map.h>
#include <lh/core/util/str/ptr.h>

/* What ends a field: the comma that separates fields, and the CR and LF that
   end a record. */
static const lh_char_t m_csv_reader_delims[] = {lh_char_map_comma, lh_char_map_cr,
                                                lh_char_map_lf};

/* What ends a record. */
static const lh_char_t m_csv_reader_record_ends[] = {lh_char_map_cr, lh_char_map_lf};

/* ── accessors ───────────────────────────────────────────────────────────── */

const lh_str_cursor_t *
lh_csv_reader_get_cursor(const lh_csv_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->cursor);
}

lh_str_cursor_t *
lh_csv_reader_get_cursor_mut(lh_csv_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->cursor);
}

lh_csv_error_t
lh_csv_reader_get_error(const lh_csv_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->error;
}

lh_void
lh_csv_reader_set_error(lh_csv_reader_t *self, lh_csv_error_t error)
{
    lh_assert_runtime_ref(self);
    self->error = error;
}

lh_bool_t
lh_csv_reader_has_error(const lh_csv_reader_t *self)
{
    return lh_cast_static(lh_bool_t,
                          lh_math_ne(lh_csv_reader_get_error(self), lh_csv_error_none));
}

lh_bool_t
lh_csv_reader_has_pending(const lh_csv_reader_t *self)
{
    lh_assert_runtime_ref(self);
    return self->pending;
}

lh_void
lh_csv_reader_set_pending(lh_csv_reader_t *self, lh_bool_t pending)
{
    lh_assert_runtime_ref(self);
    self->pending = pending;
}

lh_bool_t
lh_csv_reader_fail(lh_csv_reader_t *self, lh_csv_error_t error)
{
    lh_csv_reader_set_error(self, error);
    return lh_bool_false;
}

/* ── init ────────────────────────────────────────────────────────────────── */

lh_void
lh_csv_reader_init(lh_csv_reader_t *self, lh_str_view_t text)
{
    lh_str_cursor_init(lh_csv_reader_get_cursor_mut(self), text);
    lh_csv_reader_set_error(self, lh_csv_error_none);
    lh_csv_reader_set_pending(self, lh_bool_false);
}

/* ── position ────────────────────────────────────────────────────────────── */

lh_bool_t
lh_csv_reader_is_end(const lh_csv_reader_t *self)
{
    return lh_cast_static(lh_bool_t, lh_str_cursor_is_end(lh_csv_reader_get_cursor(self)) &&
                                            !lh_csv_reader_has_pending(self));
}

lh_bool_t
lh_csv_reader_is_record_end(const lh_csv_reader_t *self)
{
    const lh_str_cursor_t *cursor = lh_csv_reader_get_cursor(self);

    return lh_cast_static(
        lh_bool_t, !lh_str_cursor_is_end(cursor) &&
                       lh_str_ptr_contains_char(m_csv_reader_record_ends,
                                                lh_array_ptr_get_size(m_csv_reader_record_ends),
                                                lh_str_cursor_get_char(cursor)));
}

lh_bool_t
lh_csv_reader_skip_record_end(lh_csv_reader_t *self)
{
    lh_str_cursor_t *cursor = lh_csv_reader_get_cursor_mut(self);
    lh_bool_t skipped;

    if (lh_str_cursor_skip_char(cursor, lh_char_map_cr))
    {
        /* CR LF is one record end. */
        lh_str_cursor_skip_char(cursor, lh_char_map_lf);
        skipped = lh_bool_true;
    }
    else
    {
        skipped = lh_str_cursor_skip_char(cursor, lh_char_map_lf);
    }

    if (skipped)
    {
        /* The comma that owed a field belongs to the record that ends here. */
        lh_csv_reader_set_pending(self, lh_bool_false);
    }
    return skipped;
}

/* ── fields ──────────────────────────────────────────────────────────────── */

lh_bool_t
lh_csv_reader_try_read_plain(lh_csv_reader_t *self, lh_csv_field_t *out)
{
    lh_assert_runtime_ref(out);
    if (lh_csv_reader_has_error(self))
    {
        return lh_bool_false;
    }

    lh_str_cursor_t *cursor = lh_csv_reader_get_cursor_mut(self);
    const lh_usize_t start = lh_str_cursor_get_pos(cursor);

    while (!lh_str_cursor_is_end(cursor) &&
           !lh_str_ptr_contains_char(m_csv_reader_delims,
                                     lh_array_ptr_get_size(m_csv_reader_delims),
                                     lh_str_cursor_get_char(cursor)))
    {
        lh_str_cursor_advance(cursor, 1U);
    }

    lh_str_view_t text;
    lh_str_cursor_get_since(cursor, start, lh_addr_of(text));
    lh_csv_field_set(out, text, lh_bool_false);
    return lh_bool_true;
}

lh_bool_t
lh_csv_reader_try_read_quoted(lh_csv_reader_t *self, lh_csv_field_t *out)
{
    lh_assert_runtime_ref(out);
    if (lh_csv_reader_has_error(self))
    {
        return lh_bool_false;
    }

    lh_str_cursor_t *cursor = lh_csv_reader_get_cursor_mut(self);

    if (!lh_str_cursor_skip_char(cursor, lh_char_map_dquot))
    {
        return lh_csv_reader_fail(self, lh_csv_error_expected_quote);
    }

    const lh_usize_t begin = lh_str_cursor_get_pos(cursor);

    for (;;)
    {
        if (lh_str_cursor_is_end(cursor))
        {
            return lh_csv_reader_fail(self, lh_csv_error_unterminated_quote);
        }
        if (lh_math_ne(lh_str_cursor_get_char(cursor), lh_char_map_dquot))
        {
            lh_str_cursor_advance(cursor, 1U);
            continue;
        }
        /* A quote: the closing one, or half of a doubled pair. */
        if (lh_math_eq(lh_str_cursor_peek(cursor, 1U), lh_char_map_dquot))
        {
            lh_str_cursor_advance(cursor, 2U);
            continue;
        }
        break;
    }

    const lh_usize_t end = lh_str_cursor_get_pos(cursor);

    lh_str_cursor_advance(cursor, 1U);

    if (!lh_str_cursor_is_end(cursor) &&
        !lh_str_ptr_contains_char(m_csv_reader_delims, lh_array_ptr_get_size(m_csv_reader_delims),
                                  lh_str_cursor_get_char(cursor)))
    {
        return lh_csv_reader_fail(self, lh_csv_error_text_after_quote);
    }

    lh_str_view_t text;
    lh_str_view_from_offset(lh_str_cursor_get_text(cursor), begin, lh_math_sub(end, begin),
                            lh_addr_of(text));
    lh_csv_field_set(out, text, lh_bool_true);
    return lh_bool_true;
}

lh_bool_t
lh_csv_reader_try_next_field(lh_csv_reader_t *self, lh_csv_field_t *out)
{
    lh_assert_runtime_ref(out);
    if (lh_csv_reader_has_error(self))
    {
        return lh_bool_false;
    }

    lh_str_cursor_t *cursor = lh_csv_reader_get_cursor_mut(self);

    if (lh_str_cursor_is_end(cursor))
    {
        if (!lh_csv_reader_has_pending(self))
        {
            return lh_bool_false;
        }

        /* A comma ended the last field: the empty one it owes, at the end. */
        lh_str_view_t text;
        lh_str_cursor_get_since(cursor, lh_str_cursor_get_pos(cursor), lh_addr_of(text));
        lh_csv_reader_set_pending(self, lh_bool_false);
        lh_csv_field_set(out, text, lh_bool_false);
        return lh_bool_true;
    }

    const lh_bool_t quoted =
        lh_cast_static(lh_bool_t, lh_math_eq(lh_str_cursor_get_char(cursor), lh_char_map_dquot));

    if (!(quoted ? lh_csv_reader_try_read_quoted(self, out)
                 : lh_csv_reader_try_read_plain(self, out)))
    {
        return lh_bool_false;
    }

    /* The comma that ends a field belongs to no field, and owes one more. */
    lh_csv_reader_set_pending(self, lh_str_cursor_skip_char(cursor, lh_char_map_comma));
    return lh_bool_true;
}

lh_void
lh_csv_reader_next_field(lh_csv_reader_t *self, lh_csv_field_t *out)
{
    lh_runtime_check_ifn(lh_csv_reader_try_next_field(self, out),
                         lh_runtime_error_code_invalid_range, "no field to read");
}
