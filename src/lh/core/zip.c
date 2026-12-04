/**
 * @file zip.c
 * @brief Walk the members of a ZIP archive held in memory.
 */

#include <lh/core/zip.h>
#include <lh/core/assert.h>
#include <lh/core/zip/central.h>
#include <lh/core/zip/eocd.h>
#include <lh/core/zip/local.h>

/* -- accessors: level 1 ---------------------------------------------------- */

lh_memory_view_t
lh_zip_get_archive(const lh_zip_t *self)
{
    lh_assert_runtime_ref(self);
    return self->archive;
}

lh_void
lh_zip_set_archive(lh_zip_t *self, lh_memory_view_t archive)
{
    lh_assert_runtime_ref(self);
    self->archive = archive;
}

lh_zip_layout_t
lh_zip_get_layout(const lh_zip_t *self)
{
    lh_assert_runtime_ref(self);
    return self->layout;
}

lh_void
lh_zip_set_layout(lh_zip_t *self, lh_zip_layout_t layout)
{
    lh_assert_runtime_ref(self);
    self->layout = layout;
}

lh_usize_t
lh_zip_get_cursor(const lh_zip_t *self)
{
    lh_assert_runtime_ref(self);
    return self->cursor;
}

lh_void
lh_zip_set_cursor(lh_zip_t *self, lh_usize_t cursor)
{
    lh_assert_runtime_ref(self);
    self->cursor = cursor;
}

lh_usize_t
lh_zip_get_remaining(const lh_zip_t *self)
{
    lh_assert_runtime_ref(self);
    return self->remaining;
}

lh_void
lh_zip_set_remaining(lh_zip_t *self, lh_usize_t remaining)
{
    lh_assert_runtime_ref(self);
    self->remaining = remaining;
}

/* -- accessors: level 2 ---------------------------------------------------- */

lh_void
lh_zip_init(lh_zip_t *self, lh_memory_view_t archive)
{
    lh_zip_set_archive(self, archive);
    lh_zip_set_layout(self, lh_zip_layout_none);
    lh_zip_set_cursor(self, 0U);
    lh_zip_set_remaining(self, 0U);
}

lh_bool_t
lh_zip_has_central_directory(const lh_zip_t *self)
{
    return lh_cast_static(lh_bool_t,
                          lh_math_eq(lh_zip_get_layout(self), lh_zip_layout_central_directory));
}

lh_bool_t
lh_zip_has_local_headers(const lh_zip_t *self)
{
    return lh_cast_static(lh_bool_t,
                          lh_math_eq(lh_zip_get_layout(self), lh_zip_layout_local_headers));
}

/* -- opening --------------------------------------------------------------- */

lh_bool_t
lh_zip_try_open_central(lh_zip_t *self)
{
    lh_assert_runtime_ref(self);

    const lh_memory_view_t archive = lh_zip_get_archive(self);
    lh_zip_eocd_t eocd;
    if (!lh_zip_eocd_try_find(lh_addr_of(archive), lh_addr_of(eocd)))
    {
        return lh_bool_false;
    }

    /* The directory has to lie inside the archive, in front of the record that
       names it: anything else is a signature found inside a member's data. */
    const lh_usize_t record = lh_zip_eocd_get_offset(lh_addr_of(eocd));
    const lh_usize_t directory = lh_zip_eocd_get_directory_offset(lh_addr_of(eocd));
    const lh_usize_t directory_size = lh_zip_eocd_get_directory_size(lh_addr_of(eocd));
    if (lh_math_gt(directory, record) || lh_math_gt(directory_size, lh_math_sub(record, directory)))
    {
        return lh_bool_false;
    }

    lh_zip_set_layout(self, lh_zip_layout_central_directory);
    lh_zip_set_cursor(self, directory);
    lh_zip_set_remaining(self, lh_zip_eocd_get_entries(lh_addr_of(eocd)));
    return lh_bool_true;
}

lh_void
lh_zip_open_central(lh_zip_t *self)
{
    lh_runtime_check_ifn(lh_zip_try_open_central(self), lh_runtime_error_code_invalid_range,
                         "no usable central directory");
}

lh_bool_t
lh_zip_try_open_local(lh_zip_t *self)
{
    lh_assert_runtime_ref(self);

    const lh_memory_view_t archive = lh_zip_get_archive(self);
    if (!lh_memory_view_is_valid(lh_addr_of(archive)))
    {
        return lh_bool_false;
    }

    lh_zip_set_layout(self, lh_zip_layout_local_headers);
    lh_zip_set_cursor(self, 0U);
    lh_zip_set_remaining(self, 0U);
    return lh_bool_true;
}

lh_void
lh_zip_open_local(lh_zip_t *self)
{
    lh_runtime_check_ifn(lh_zip_try_open_local(self), lh_runtime_error_code_invalid_range,
                         "archive is not a readable view");
}

lh_bool_t
lh_zip_try_open(lh_zip_t *self)
{
    if (lh_zip_try_open_central(self))
    {
        return lh_bool_true;
    }
    return lh_zip_try_open_local(self);
}

lh_void
lh_zip_open(lh_zip_t *self)
{
    lh_runtime_check_ifn(lh_zip_try_open(self), lh_runtime_error_code_invalid_range,
                         "archive can be walked by neither layout");
}

/* -- walking --------------------------------------------------------------- */

lh_bool_t
lh_zip_next(lh_zip_t *self, lh_zip_entry_t *entry)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(entry);

    const lh_memory_view_t archive = lh_zip_get_archive(self);
    lh_usize_t next = 0U;

    if (lh_zip_has_central_directory(self))
    {
        const lh_usize_t remaining = lh_zip_get_remaining(self);
        if (lh_math_is_zero(remaining))
        {
            return lh_bool_false;
        }
        if (!lh_zip_central_try_read(lh_addr_of(archive), lh_zip_get_cursor(self), entry,
                                     lh_addr_of(next)))
        {
            return lh_bool_false;
        }
        lh_zip_set_remaining(self, lh_math_sub_one(remaining));
    }
    else if (lh_zip_has_local_headers(self))
    {
        lh_usize_t data_offset = 0U;
        if (!lh_zip_local_try_read(lh_addr_of(archive), lh_zip_get_cursor(self), entry,
                                   lh_addr_of(data_offset), lh_addr_of(next)))
        {
            return lh_bool_false;
        }
    }
    else
    {
        return lh_bool_false;
    }

    lh_zip_set_cursor(self, next);
    return lh_bool_true;
}
