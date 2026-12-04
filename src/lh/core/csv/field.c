/**
 * @file field.c
 * @brief Implementation of `lh/core/csv/field.h`.
 */

#include <lh/core/csv/field.h>
#include <lh/core/assert.h>
#include <lh/core/char/map.h>
#include <lh/core/memory/std.h>

/* ── accessors ───────────────────────────────────────────────────────────── */

lh_str_view_t
lh_csv_field_get_text(const lh_csv_field_t *self)
{
    lh_assert_runtime_ref(self);
    return self->text;
}

lh_void
lh_csv_field_set_text(lh_csv_field_t *self, lh_str_view_t text)
{
    lh_assert_runtime_ref(self);
    self->text = text;
}

lh_bool_t
lh_csv_field_is_quoted(const lh_csv_field_t *self)
{
    lh_assert_runtime_ref(self);
    return self->quoted;
}

lh_void
lh_csv_field_set_quoted(lh_csv_field_t *self, lh_bool_t quoted)
{
    lh_assert_runtime_ref(self);
    self->quoted = quoted;
}

/* ── init / make ─────────────────────────────────────────────────────────── */

lh_void
lh_csv_field_set(lh_csv_field_t *self, lh_str_view_t text, lh_bool_t quoted)
{
    lh_csv_field_set_text(self, text);
    lh_csv_field_set_quoted(self, quoted);
}

lh_csv_field_t
lh_csv_field_make(lh_str_view_t text, lh_bool_t quoted)
{
    lh_csv_field_t self;

    lh_csv_field_set(lh_addr_of(self), text, quoted);
    return self;
}

lh_void
lh_csv_field_assign(lh_csv_field_t *self, const lh_csv_field_t *other)
{
    lh_csv_field_set(self, lh_csv_field_get_text(other), lh_csv_field_is_quoted(other));
}

/* ── value ───────────────────────────────────────────────────────────────── */

lh_bool_t
lh_csv_field_is_empty(const lh_csv_field_t *self)
{
    const lh_str_view_t text = lh_csv_field_get_text(self);

    return lh_str_view_is_empty(lh_addr_of(text));
}

lh_bool_t
lh_csv_field_needs_unescape(const lh_csv_field_t *self)
{
    const lh_str_view_t text = lh_csv_field_get_text(self);

    return lh_cast_static(lh_bool_t, lh_csv_field_is_quoted(self) &&
                                            lh_str_view_contains_char(lh_addr_of(text),
                                                                      lh_char_map_dquot));
}

/* The field up to the next doubled quote, and whether one ended it. */
lh_bool_t
lh_csv_field_next_run(const lh_csv_field_t *self, lh_usize_t *pos, lh_str_view_t *run,
                      lh_bool_t *had_quote)
{
    lh_assert_runtime_ref(pos);
    lh_assert_runtime_ref(had_quote);

    const lh_str_view_t text = lh_csv_field_get_text(self);
    const lh_usize_t size = lh_str_view_get_size(lh_addr_of(text));
    const lh_usize_t at = lh_ptr_deref(pos);

    if (lh_math_ge(at, size))
    {
        return lh_bool_false;
    }

    lh_str_view_t rest;
    lh_str_view_tail(lh_addr_of(text), at, lh_addr_of(rest));

    const lh_usize_t quote = lh_str_view_find_char(lh_addr_of(rest), lh_char_map_dquot);
    const lh_bool_t found = lh_cast_static(lh_bool_t, lh_math_ne(quote, LH_STR_VIEW_INVALID));

    lh_str_view_from_offset(lh_addr_of(text), at,
                            found ? quote : lh_str_view_get_size(lh_addr_of(rest)), run);
    lh_ptr_deref(had_quote) = found;
    /* A doubled quote is two characters in the text and one in the value. */
    lh_ptr_deref(pos) = found ? lh_math_add(lh_math_add(at, quote), 2U) : size;
    return lh_bool_true;
}

lh_usize_t
lh_csv_field_get_unescaped_size(const lh_csv_field_t *self)
{
    const lh_str_view_t text = lh_csv_field_get_text(self);

    if (!lh_csv_field_needs_unescape(self))
    {
        return lh_str_view_get_size(lh_addr_of(text));
    }

    lh_usize_t size = 0U;
    lh_usize_t at = 0U;
    lh_str_view_t run;
    lh_bool_t had_quote;

    while (lh_csv_field_next_run(self, lh_addr_of(at), lh_addr_of(run), lh_addr_of(had_quote)))
    {
        size = lh_math_add(size, lh_str_view_get_size(lh_addr_of(run)));
        if (had_quote)
        {
            size = lh_math_add_one(size);
        }
    }
    return size;
}

lh_bool_t
lh_csv_field_try_unescape(const lh_csv_field_t *self, lh_str_ptr dst, lh_usize_t dst_size,
                          lh_usize_t *out_size)
{
    lh_assert_runtime_ref(out_size);

    const lh_str_view_t text = lh_csv_field_get_text(self);

    if (lh_str_view_is_empty(lh_addr_of(text)))
    {
        /* Nothing to write, so nothing is touched: an empty field fits any
           buffer, a null one included. */
        lh_ptr_deref(out_size) = 0U;
        return lh_bool_true;
    }

    if (!lh_csv_field_needs_unescape(self))
    {
        const lh_usize_t size = lh_str_view_get_size(lh_addr_of(text));

        if (lh_math_gt(size, dst_size))
        {
            return lh_bool_false;
        }
        lh_memory_std_copy(dst, lh_str_view_get_data(lh_addr_of(text)), size);
        lh_ptr_deref(out_size) = size;
        return lh_bool_true;
    }

    if (lh_math_gt(lh_csv_field_get_unescaped_size(self), dst_size))
    {
        return lh_bool_false;
    }

    lh_usize_t at = 0U;
    lh_usize_t written = 0U;
    lh_str_view_t run;
    lh_bool_t had_quote;

    while (lh_csv_field_next_run(self, lh_addr_of(at), lh_addr_of(run), lh_addr_of(had_quote)))
    {
        const lh_usize_t size = lh_str_view_get_size(lh_addr_of(run));

        lh_memory_std_copy(lh_ptr_add_by_offset(lh_char_t, dst, written),
                           lh_str_view_get_data(lh_addr_of(run)), size);
        written = lh_math_add(written, size);

        if (had_quote)
        {
            lh_memory_std_set(lh_ptr_add_by_offset(lh_char_t, dst, written), lh_char_map_dquot,
                              1U);
            written = lh_math_add_one(written);
        }
    }

    lh_ptr_deref(out_size) = written;
    return lh_bool_true;
}

lh_usize_t
lh_csv_field_unescape(const lh_csv_field_t *self, lh_str_ptr dst, lh_usize_t dst_size)
{
    lh_usize_t size = 0U;

    lh_runtime_check_ifn(lh_csv_field_try_unescape(self, dst, dst_size, lh_addr_of(size)),
                         lh_runtime_error_code_invalid_argument, "buffer too small for the field");
    return size;
}

lh_bool_t
lh_csv_field_equals(const lh_csv_field_t *self, const lh_str_view_t *text, lh_bool_t ignore_case)
{
    const lh_str_view_t raw = lh_csv_field_get_text(self);

    if (!lh_csv_field_needs_unescape(self))
    {
        return lh_str_view_equals(lh_addr_of(raw), text, ignore_case);
    }

    lh_usize_t at = 0U;
    lh_usize_t seen = 0U;
    lh_str_view_t run;
    lh_bool_t had_quote;

    while (lh_csv_field_next_run(self, lh_addr_of(at), lh_addr_of(run), lh_addr_of(had_quote)))
    {
        const lh_usize_t size = lh_str_view_get_size(lh_addr_of(run));

        if (lh_math_gt(lh_math_add(seen, size), lh_str_view_get_size(text)))
        {
            return lh_bool_false;
        }

        lh_str_view_t want;
        lh_str_view_from_offset(text, seen, size, lh_addr_of(want));
        if (!lh_str_view_equals(lh_addr_of(run), lh_addr_of(want), ignore_case))
        {
            return lh_bool_false;
        }
        seen = lh_math_add(seen, size);

        if (had_quote)
        {
            if (lh_math_ge(seen, lh_str_view_get_size(text)) ||
                lh_math_ne(lh_str_view_get_char_from_begin(text, seen), lh_char_map_dquot))
            {
                return lh_bool_false;
            }
            seen = lh_math_add_one(seen);
        }
    }
    return lh_cast_static(lh_bool_t, lh_math_eq(seen, lh_str_view_get_size(text)));
}
