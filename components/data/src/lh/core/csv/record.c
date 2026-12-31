/**
 * @file record.c
 * @brief Implementation of `lh/core/csv/record.h`.
 */

#include <lh/core/csv/record.h>
#include <lh/core/assert.h>
#include <lh/core/csv/reader.h>

/* ── accessors ───────────────────────────────────────────────────────────── */

lh_str_view_t
lh_csv_record_get_text(const lh_csv_record_t *self)
{
    lh_assert_runtime_ref(self);
    return self->text;
}

lh_void
lh_csv_record_set_text(lh_csv_record_t *self, lh_str_view_t text)
{
    lh_assert_runtime_ref(self);
    self->text = text;
}

/* ── init / make ─────────────────────────────────────────────────────────── */

lh_csv_record_t
lh_csv_record_make(lh_str_view_t text)
{
    lh_csv_record_t self;

    lh_csv_record_set_text(lh_addr_of(self), text);
    return self;
}

/* ── fields ──────────────────────────────────────────────────────────────── */

lh_usize_t
lh_csv_record_get_field_count(const lh_csv_record_t *self)
{
    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(lh_addr_of(reader), lh_csv_record_get_text(self));

    lh_usize_t count = 0U;
    while (lh_csv_reader_try_next_field(lh_addr_of(reader), lh_addr_of(field)))
    {
        count = lh_math_add_one(count);
    }
    return count;
}

lh_bool_t
lh_csv_record_try_get_field(const lh_csv_record_t *self, lh_usize_t index, lh_csv_field_t *out)
{
    lh_assert_runtime_ref(out);

    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(lh_addr_of(reader), lh_csv_record_get_text(self));

    for (lh_usize_t at = 0U; lh_csv_reader_try_next_field(lh_addr_of(reader), lh_addr_of(field));
         at = lh_math_add_one(at))
    {
        if (lh_math_eq(at, index))
        {
            lh_csv_field_assign(out, lh_addr_of(field));
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_void
lh_csv_record_get_field(const lh_csv_record_t *self, lh_usize_t index, lh_csv_field_t *out)
{
    lh_runtime_check_ifn(lh_csv_record_try_get_field(self, index, out),
                         lh_runtime_error_code_out_of_range, "no field at this index");
}

lh_bool_t
lh_csv_record_try_find_field(const lh_csv_record_t *self, const lh_str_view_t *name,
                             lh_usize_t *out_index)
{
    lh_assert_runtime_ref(out_index);

    lh_csv_reader_t reader;
    lh_csv_field_t field;

    lh_csv_reader_init(lh_addr_of(reader), lh_csv_record_get_text(self));

    for (lh_usize_t at = 0U; lh_csv_reader_try_next_field(lh_addr_of(reader), lh_addr_of(field));
         at = lh_math_add_one(at))
    {
        if (lh_csv_field_equals(lh_addr_of(field), name, lh_bool_false))
        {
            lh_ptr_deref(out_index) = at;
            return lh_bool_true;
        }
    }
    return lh_bool_false;
}

lh_void
lh_csv_record_find_field(const lh_csv_record_t *self, const lh_str_view_t *name,
                         lh_usize_t *out_index)
{
    lh_runtime_check_ifn(lh_csv_record_try_find_field(self, name, out_index),
                         lh_runtime_error_code_invalid_argument, "no field with this name");
}
