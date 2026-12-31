/**
 * @file entry.c
 * @brief One member of a ZIP archive.
 */

#include <lh/core/zip/entry.h>
#include <lh/core/assert.h>
#include <lh/core/hash/crc.h>

/* -- accessors: level 1 ---------------------------------------------------- */

lh_str_view_t
lh_zip_entry_get_name(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->name;
}

lh_void
lh_zip_entry_set_name(lh_zip_entry_t *self, lh_str_view_t name)
{
    lh_assert_runtime_ref(self);
    self->name = name;
}

lh_u16_t
lh_zip_entry_get_method(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->method;
}

lh_void
lh_zip_entry_set_method(lh_zip_entry_t *self, lh_u16_t method)
{
    lh_assert_runtime_ref(self);
    self->method = method;
}

lh_u32_t
lh_zip_entry_get_crc(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->crc;
}

lh_void
lh_zip_entry_set_crc(lh_zip_entry_t *self, lh_u32_t crc)
{
    lh_assert_runtime_ref(self);
    self->crc = crc;
}

lh_usize_t
lh_zip_entry_get_compressed_size(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->compressed_size;
}

lh_void
lh_zip_entry_set_compressed_size(lh_zip_entry_t *self, lh_usize_t compressed_size)
{
    lh_assert_runtime_ref(self);
    self->compressed_size = compressed_size;
}

lh_usize_t
lh_zip_entry_get_uncompressed_size(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->uncompressed_size;
}

lh_void
lh_zip_entry_set_uncompressed_size(lh_zip_entry_t *self, lh_usize_t uncompressed_size)
{
    lh_assert_runtime_ref(self);
    self->uncompressed_size = uncompressed_size;
}

lh_usize_t
lh_zip_entry_get_local_offset(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->local_offset;
}

lh_void
lh_zip_entry_set_local_offset(lh_zip_entry_t *self, lh_usize_t local_offset)
{
    lh_assert_runtime_ref(self);
    self->local_offset = local_offset;
}

lh_memory_view_t
lh_zip_entry_get_data(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_void
lh_zip_entry_set_data(lh_zip_entry_t *self, lh_memory_view_t data)
{
    lh_assert_runtime_ref(self);
    self->data = data;
}

lh_bool_t
lh_zip_entry_needs_descriptor(const lh_zip_entry_t *self)
{
    lh_assert_runtime_ref(self);
    return self->needs_descriptor;
}

lh_void
lh_zip_entry_set_needs_descriptor(lh_zip_entry_t *self, lh_bool_t needs_descriptor)
{
    lh_assert_runtime_ref(self);
    self->needs_descriptor = needs_descriptor;
}

/* -- accessors: level 2 ---------------------------------------------------- */

lh_void
lh_zip_entry_set(lh_zip_entry_t *self, lh_str_view_t name, lh_u16_t method, lh_u32_t crc,
                 lh_usize_t compressed_size, lh_usize_t uncompressed_size, lh_usize_t local_offset,
                 lh_memory_view_t data, lh_bool_t needs_descriptor)
{
    lh_zip_entry_set_name(self, name);
    lh_zip_entry_set_method(self, method);
    lh_zip_entry_set_crc(self, crc);
    lh_zip_entry_set_compressed_size(self, compressed_size);
    lh_zip_entry_set_uncompressed_size(self, uncompressed_size);
    lh_zip_entry_set_local_offset(self, local_offset);
    lh_zip_entry_set_data(self, data);
    lh_zip_entry_set_needs_descriptor(self, needs_descriptor);
}

lh_void
lh_zip_entry_init(lh_zip_entry_t *self)
{
    lh_memory_view_t data;

    lh_memory_view_init_empty(lh_addr_of(data));
    lh_zip_entry_set(self, lh_str_view_empty(), 0U, 0U, 0U, 0U, 0U, data, lh_bool_false);
}

/* -- predicates: level 3 --------------------------------------------------- */

lh_bool_t
lh_zip_entry_has_method(const lh_zip_entry_t *self, lh_zip_method_t method)
{
    const lh_u16_t code = lh_cast_static(lh_u16_t, method);

    return lh_cast_static(lh_bool_t, lh_math_eq(lh_zip_entry_get_method(self), code));
}

lh_bool_t
lh_zip_entry_is_stored(const lh_zip_entry_t *self)
{
    return lh_zip_entry_has_method(self, lh_zip_method_stored);
}

lh_bool_t
lh_zip_entry_is_deflated(const lh_zip_entry_t *self)
{
    return lh_zip_entry_has_method(self, lh_zip_method_deflate);
}

lh_bool_t
lh_zip_entry_is_crc_valid(const lh_zip_entry_t *self)
{
    if (!lh_zip_entry_is_stored(self) || lh_zip_entry_needs_descriptor(self))
    {
        return lh_bool_false;
    }

    const lh_memory_view_t data = lh_zip_entry_get_data(self);
    if (!lh_memory_view_is_valid(lh_addr_of(data)))
    {
        return lh_bool_false;
    }

    return lh_cast_static(
        lh_bool_t, lh_math_eq(lh_hash_crc32(lh_memory_view_get_begin(lh_addr_of(data)),
                                            lh_memory_view_get_size(lh_addr_of(data))),
                              lh_zip_entry_get_crc(self)));
}
