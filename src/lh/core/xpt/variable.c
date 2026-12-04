/**
 * @file variable.c
 * @brief The accessors of one XPORT variable.
 */

#include <lh/core/xpt/variable.h>
#include <lh/core/assert.h>
#include <lh/core/math/ops.h>
#include <lh/core/memory/view.h>

/* ── accessors ───────────────────────────────────────────────────────────── */

lh_str_view_t
lh_xpt_variable_get_name(const lh_xpt_variable_t *self)
{
    lh_assert_runtime_ref(self);
    return self->name;
}

lh_void
lh_xpt_variable_set_name(lh_xpt_variable_t *self, lh_str_view_t name)
{
    lh_assert_runtime_ref(self);
    self->name = name;
}

lh_usize_t
lh_xpt_variable_get_length(const lh_xpt_variable_t *self)
{
    lh_assert_runtime_ref(self);
    return self->length;
}

lh_void
lh_xpt_variable_set_length(lh_xpt_variable_t *self, lh_usize_t length)
{
    lh_assert_runtime_ref(self);
    self->length = length;
}

lh_usize_t
lh_xpt_variable_get_offset(const lh_xpt_variable_t *self)
{
    lh_assert_runtime_ref(self);
    return self->offset;
}

lh_void
lh_xpt_variable_set_offset(lh_xpt_variable_t *self, lh_usize_t offset)
{
    lh_assert_runtime_ref(self);
    self->offset = offset;
}

lh_xpt_variable_kind_t
lh_xpt_variable_get_kind(const lh_xpt_variable_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_void
lh_xpt_variable_set_kind(lh_xpt_variable_t *self, lh_xpt_variable_kind_t kind)
{
    lh_assert_runtime_ref(self);
    self->kind = kind;
}

lh_bool_t
lh_xpt_variable_is_character(const lh_xpt_variable_t *self)
{
    return lh_cast_static(lh_bool_t, lh_math_eq(lh_xpt_variable_get_kind(self),
                                                lh_xpt_variable_kind_character));
}

lh_bool_t
lh_xpt_variable_has_name(const lh_xpt_variable_t *self, lh_str_view_t name)
{
    const lh_str_view_t own = lh_xpt_variable_get_name(self);
    const lh_usize_t own_size = lh_str_view_get_size(lh_addr_of(own));
    const lh_usize_t name_size = lh_str_view_get_size(lh_addr_of(name));

    if (lh_math_ne(own_size, name_size))
    {
        return lh_bool_false;
    }

    /* An empty name matches nothing, and a view with nothing to point at has
       no bytes to compare: lh_str_view_equals asserts on a null begin. */
    if (lh_math_is_zero(own_size) || lh_memory_view_is_uninitialized(lh_addr_of(own)) ||
        lh_memory_view_is_uninitialized(lh_addr_of(name)))
    {
        return lh_bool_false;
    }

    return lh_str_view_equals(lh_addr_of(own), lh_addr_of(name), lh_bool_false);
}

/* ── init ────────────────────────────────────────────────────────────────── */

lh_void
lh_xpt_variable_set(lh_xpt_variable_t *self, lh_str_view_t name, lh_usize_t length,
                    lh_usize_t offset, lh_xpt_variable_kind_t kind)
{
    lh_xpt_variable_set_name(self, name);
    lh_xpt_variable_set_length(self, length);
    lh_xpt_variable_set_offset(self, offset);
    lh_xpt_variable_set_kind(self, kind);
}

lh_void
lh_xpt_variable_init(lh_xpt_variable_t *self)
{
    lh_xpt_variable_set(self, lh_str_view_empty(), 0U, 0U, lh_xpt_variable_kind_numeric);
}
