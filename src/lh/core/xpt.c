/**
 * @file xpt.c
 * @brief Reading a SAS XPORT v5 dataset out of a byte view.
 */

#include <lh/core/xpt.h>
#include <lh/core/assert.h>
#include <lh/core/char/map.h>
#include <lh/core/math/ops.h>
#include <lh/core/memory/view.h>
#include <lh/core/real.h>
#include <lh/core/xpt/header.h>
#include <lh/core/xpt/ibm.h>
#include <lh/core/xpt/namestr.h>
#include <lh/core/xpt/text.h>

/* ── accessors ───────────────────────────────────────────────────────────── */

const lh_memory_view_t *
lh_xpt_get_view(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->view);
}

lh_void
lh_xpt_set_view(lh_xpt_t *self, lh_memory_view_t view)
{
    lh_assert_runtime_ref(self);
    self->view = view;
}

const lh_xpt_variable_t *
lh_xpt_get_variables(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return self->variables;
}

lh_xpt_variable_t *
lh_xpt_get_variables_mut(lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return self->variables;
}

lh_void
lh_xpt_set_variables(lh_xpt_t *self, lh_xpt_variable_t *variables)
{
    lh_assert_runtime_ref(self);
    self->variables = variables;
}

const lh_memory_allocator_t *
lh_xpt_get_allocator(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->allocator);
}

lh_memory_allocator_t *
lh_xpt_get_allocator_mut(lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->allocator);
}

lh_void
lh_xpt_set_allocator(lh_xpt_t *self, const lh_memory_allocator_t *allocator)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(allocator);
    lh_memory_allocator_assign(lh_xpt_get_allocator_mut(self), allocator);
}

lh_usize_t
lh_xpt_get_variable_count(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return self->variable_count;
}

lh_void
lh_xpt_set_variable_count(lh_xpt_t *self, lh_usize_t variable_count)
{
    lh_assert_runtime_ref(self);
    self->variable_count = variable_count;
}

lh_usize_t
lh_xpt_get_row_size(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return self->row_size;
}

lh_void
lh_xpt_set_row_size(lh_xpt_t *self, lh_usize_t row_size)
{
    lh_assert_runtime_ref(self);
    self->row_size = row_size;
}

lh_usize_t
lh_xpt_get_observation_count(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return self->observation_count;
}

lh_void
lh_xpt_set_observation_count(lh_xpt_t *self, lh_usize_t observation_count)
{
    lh_assert_runtime_ref(self);
    self->observation_count = observation_count;
}

lh_uoffset_t
lh_xpt_get_namestr_offset(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return self->namestr_offset;
}

lh_void
lh_xpt_set_namestr_offset(lh_xpt_t *self, lh_uoffset_t namestr_offset)
{
    lh_assert_runtime_ref(self);
    self->namestr_offset = namestr_offset;
}

lh_uoffset_t
lh_xpt_get_data_offset(const lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data_offset;
}

lh_void
lh_xpt_set_data_offset(lh_xpt_t *self, lh_uoffset_t data_offset)
{
    lh_assert_runtime_ref(self);
    self->data_offset = data_offset;
}

/* ── lifetime ────────────────────────────────────────────────────────────── */

lh_void
lh_xpt_clear(lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);

    lh_memory_view_t empty;
    lh_memory_view_init_empty(lh_addr_of(empty));

    lh_xpt_set_view(self, empty);
    lh_xpt_set_variables(self, lh_null);
    lh_memory_allocator_deinit(lh_xpt_get_allocator_mut(self));
    lh_xpt_set_variable_count(self, 0U);
    lh_xpt_set_row_size(self, 0U);
    lh_xpt_set_observation_count(self, 0U);
    lh_xpt_set_namestr_offset(self, 0U);
    lh_xpt_set_data_offset(self, 0U);
}

lh_void
lh_xpt_deinit(lh_xpt_t *self)
{
    lh_assert_runtime_ref(self);
    lh_memory_allocator_dealloc(lh_xpt_get_allocator_mut(self), lh_xpt_get_variables_mut(self));
    lh_xpt_clear(self);
}

/* ── reading the file ────────────────────────────────────────────────────── */

lh_bool_t
lh_xpt_try_read_layout(lh_xpt_t *self, lh_memory_view_t view)
{
    lh_assert_runtime_ref(self);
    lh_xpt_set_view(self, view);

    const lh_memory_view_t *bytes = lh_xpt_get_view(self);
    if (!lh_memory_view_is_valid(bytes) || lh_memory_view_is_empty(bytes))
    {
        return lh_bool_false;
    }

    const lh_uoffset_t namestr = lh_xpt_header_find(bytes, lh_str_view_lit("NAMESTR HEADE"));
    const lh_uoffset_t obs = lh_xpt_header_find(bytes, lh_str_view_lit("OBS     HEAD"));

    if (lh_math_eq(namestr, LH_XPT_HEADER_INVALID) || lh_math_eq(obs, LH_XPT_HEADER_INVALID))
    {
        return lh_bool_false;
    }

    const lh_uoffset_t namestr_offset = lh_math_add(namestr, LH_XPT_HEADER_RECORD_SIZE);
    if (lh_math_le(obs, namestr_offset))
    {
        return lh_bool_false;
    }

    lh_usize_t variable_count = lh_cast_static(lh_usize_t, lh_xpt_header_get_nvars(bytes, namestr));
    const lh_usize_t records_end =
        lh_math_add(namestr_offset, lh_math_mul(variable_count, LH_XPT_NAMESTR_RECORD_SIZE));
    const lh_usize_t aligned = lh_math_mul(lh_math_div_ceil(records_end, LH_XPT_HEADER_RECORD_SIZE),
                                           LH_XPT_HEADER_RECORD_SIZE);

    if (lh_math_ne(aligned, obs))
    {
        const lh_usize_t span = lh_math_sub(obs, namestr_offset);
        if (!lh_math_is_zero(lh_math_mod(span, LH_XPT_NAMESTR_RECORD_SIZE)))
        {
            return lh_bool_false;
        }
        variable_count = lh_math_div(span, LH_XPT_NAMESTR_RECORD_SIZE);
    }

    if (lh_math_is_zero(variable_count))
    {
        return lh_bool_false;
    }

    lh_xpt_set_variable_count(self, variable_count);
    lh_xpt_set_namestr_offset(self, namestr_offset);
    lh_xpt_set_data_offset(self, lh_math_add(obs, LH_XPT_HEADER_RECORD_SIZE));

    return lh_bool_true;
}

lh_bool_t
lh_xpt_try_alloc_variables(lh_xpt_t *self)
{
    const lh_usize_t count = lh_xpt_get_variable_count(self);
    if (lh_math_is_zero(count))
    {
        return lh_bool_false;
    }

    const lh_ptr block = lh_memory_allocator_try_alloc_zero(lh_xpt_get_allocator_mut(self), count,
                                                            sizeof(lh_xpt_variable_t));
    if (lh_ptr_is_null(block))
    {
        return lh_bool_false;
    }

    lh_xpt_set_variables(self, lh_ptr_cast(lh_xpt_variable_t, block));

    return lh_bool_true;
}

lh_bool_t
lh_xpt_try_read_variables(lh_xpt_t *self)
{
    if (lh_ptr_is_null(lh_xpt_get_variables_mut(self)))
    {
        return lh_bool_false;
    }

    const lh_memory_view_t *bytes = lh_xpt_get_view(self);
    const lh_usize_t count = lh_xpt_get_variable_count(self);
    lh_usize_t row_size = 0U;

    for (lh_usize_t index = 0U; lh_math_lt(index, count); index = lh_math_add_one(index))
    {
        const lh_uoffset_t offset = lh_math_add(lh_xpt_get_namestr_offset(self),
                                                lh_math_mul(index, LH_XPT_NAMESTR_RECORD_SIZE));

        lh_str_view_t name;
        lh_usize_t length = 0U;
        if (!lh_xpt_namestr_try_get_name(bytes, offset, lh_addr_of(name)) ||
            !lh_xpt_namestr_try_get_length(bytes, offset, lh_addr_of(length)))
        {
            return lh_bool_false;
        }

        lh_xpt_variable_set(lh_xpt_get_variable_mut(self, index), name, length, row_size,
                            lh_xpt_variable_kind_numeric);
        row_size = lh_math_add(row_size, length);
    }

    const lh_usize_t size = lh_memory_view_get_size(bytes);
    const lh_usize_t data_offset = lh_cast_static(lh_usize_t, lh_xpt_get_data_offset(self));

    if (lh_math_is_zero(row_size) || lh_math_ge(data_offset, size))
    {
        return lh_bool_false;
    }

    lh_xpt_set_row_size(self, row_size);
    lh_xpt_set_observation_count(self, lh_math_div(lh_math_sub(size, data_offset), row_size));

    return lh_bool_true;
}

lh_void
lh_xpt_read_kinds(lh_xpt_t *self)
{
    const lh_usize_t count = lh_xpt_get_variable_count(self);

    for (lh_usize_t index = 0U; lh_math_lt(index, count); index = lh_math_add_one(index))
    {
        lh_xpt_variable_set_kind(lh_xpt_get_variable_mut(self, index),
                                 lh_xpt_scan_variable_kind(self, index));
    }
}

lh_bool_t
lh_xpt_try_init(lh_xpt_t *self, lh_memory_allocator_t *allocator, lh_memory_view_t view)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(allocator);

    lh_xpt_deinit(self);
    lh_xpt_set_allocator(self, allocator);

    if (!lh_xpt_try_read_layout(self, view) || !lh_xpt_try_alloc_variables(self) ||
        !lh_xpt_try_read_variables(self))
    {
        lh_xpt_deinit(self);
        return lh_bool_false;
    }

    lh_xpt_read_kinds(self);

    return lh_bool_true;
}

lh_void
lh_xpt_init(lh_xpt_t *self, lh_memory_allocator_t *allocator, lh_memory_view_t view)
{
    lh_runtime_check_ifn(lh_xpt_try_init(self, allocator, view),
                         lh_runtime_error_code_invalid_argument, "not an XPORT v5 dataset");
}

/* ── variables ───────────────────────────────────────────────────────────── */

const lh_xpt_variable_t *
lh_xpt_try_get_variable(const lh_xpt_t *self, lh_usize_t index)
{
    if (lh_math_ge(index, lh_xpt_get_variable_count(self)))
    {
        return lh_null;
    }

    return lh_ptr_add_by_offset(const lh_xpt_variable_t, lh_xpt_get_variables(self),
                                lh_math_mul(index, sizeof(lh_xpt_variable_t)));
}

const lh_xpt_variable_t *
lh_xpt_get_variable(const lh_xpt_t *self, lh_usize_t index)
{
    const lh_xpt_variable_t *variable = lh_xpt_try_get_variable(self, index);

    lh_runtime_check_if(lh_ptr_is_null(variable), lh_runtime_error_code_out_of_range,
                        "no such variable");

    return variable;
}

lh_xpt_variable_t *
lh_xpt_try_get_variable_mut(lh_xpt_t *self, lh_usize_t index)
{
    if (lh_math_ge(index, lh_xpt_get_variable_count(self)))
    {
        return lh_null;
    }

    return lh_ptr_add_by_offset(lh_xpt_variable_t, lh_xpt_get_variables_mut(self),
                                lh_math_mul(index, sizeof(lh_xpt_variable_t)));
}

lh_xpt_variable_t *
lh_xpt_get_variable_mut(lh_xpt_t *self, lh_usize_t index)
{
    lh_xpt_variable_t *variable = lh_xpt_try_get_variable_mut(self, index);

    lh_runtime_check_if(lh_ptr_is_null(variable), lh_runtime_error_code_out_of_range,
                        "no such variable");

    return variable;
}

lh_usize_t
lh_xpt_find_variable(const lh_xpt_t *self, lh_str_view_t name)
{
    const lh_usize_t count = lh_xpt_get_variable_count(self);

    for (lh_usize_t index = 0U; lh_math_lt(index, count); index = lh_math_add_one(index))
    {
        if (lh_xpt_variable_has_name(lh_xpt_get_variable(self, index), name))
        {
            return index;
        }
    }
    return LH_XPT_INVALID;
}

lh_xpt_variable_kind_t
lh_xpt_scan_variable_kind(const lh_xpt_t *self, lh_usize_t index)
{
    const lh_usize_t rows =
        lh_math_min(lh_xpt_get_observation_count(self), LH_XPT_KIND_SCAN_COUNT);

    for (lh_usize_t row = 0U; lh_math_lt(row, rows); row = lh_math_add_one(row))
    {
        lh_memory_view_t cell;
        lh_xpt_get_cell(self, row, index, lh_addr_of(cell));

        if (!lh_xpt_text_is_printable(lh_addr_of(cell)))
        {
            return lh_xpt_variable_kind_numeric;
        }
    }
    return lh_xpt_variable_kind_character;
}

/* ── observations ────────────────────────────────────────────────────────── */

lh_bool_t
lh_xpt_try_get_observation(const lh_xpt_t *self, lh_usize_t index, lh_memory_view_t *out)
{
    lh_assert_runtime_ref(out);

    if (lh_math_ge(index, lh_xpt_get_observation_count(self)))
    {
        return lh_bool_false;
    }

    const lh_uoffset_t offset = lh_math_add(lh_xpt_get_data_offset(self),
                                            lh_math_mul(index, lh_xpt_get_row_size(self)));
    lh_memory_view_from_offset(lh_xpt_get_view(self), offset, lh_xpt_get_row_size(self), out);

    return lh_bool_true;
}

lh_void
lh_xpt_get_observation(const lh_xpt_t *self, lh_usize_t index, lh_memory_view_t *out)
{
    lh_runtime_check_ifn(lh_xpt_try_get_observation(self, index, out),
                         lh_runtime_error_code_out_of_range, "no such observation");
}

lh_bool_t
lh_xpt_try_get_cell(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                    lh_memory_view_t *out)
{
    lh_assert_runtime_ref(out);

    const lh_xpt_variable_t *descriptor = lh_xpt_try_get_variable(self, variable);
    if (lh_ptr_is_null(descriptor))
    {
        return lh_bool_false;
    }

    lh_memory_view_t row;
    if (!lh_xpt_try_get_observation(self, observation, lh_addr_of(row)))
    {
        return lh_bool_false;
    }

    lh_memory_view_from_offset(lh_addr_of(row), lh_xpt_variable_get_offset(descriptor),
                               lh_xpt_variable_get_length(descriptor), out);

    return lh_bool_true;
}

lh_void
lh_xpt_get_cell(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                lh_memory_view_t *out)
{
    lh_runtime_check_ifn(lh_xpt_try_get_cell(self, observation, variable, out),
                         lh_runtime_error_code_out_of_range, "no such cell");
}

#if LH_REAL_ENABLED

lh_bool_t
lh_xpt_try_get_number(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                      lh_real_t *out, lh_bool_t *missing)
{
    lh_assert_runtime_ref(out);
    lh_assert_runtime_ref(missing);

    const lh_xpt_variable_t *descriptor = lh_xpt_try_get_variable(self, variable);
    if (lh_ptr_is_null(descriptor) || lh_xpt_variable_is_character(descriptor))
    {
        return lh_bool_false;
    }

    lh_memory_view_t cell;
    if (!lh_xpt_try_get_cell(self, observation, variable, lh_addr_of(cell)) ||
        lh_math_lt(lh_memory_view_get_size(lh_addr_of(cell)), LH_XPT_IBM_CELL_SIZE))
    {
        return lh_bool_false;
    }

    const lh_byte_cptr bytes =
        lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(lh_addr_of(cell)));
    const lh_bool_t is_missing = lh_xpt_ibm_is_missing(bytes);

    lh_ptr_deref(missing) = is_missing;
    lh_ptr_deref(out) = is_missing ? 0.0f : lh_xpt_ibm_get_value(bytes);

    return lh_bool_true;
}

lh_void
lh_xpt_get_number(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                  lh_real_t *out, lh_bool_t *missing)
{
    lh_runtime_check_ifn(lh_xpt_try_get_number(self, observation, variable, out, missing),
                         lh_runtime_error_code_invalid_argument,
                         "not a numeric cell of this dataset");
}

#endif /* LH_REAL_ENABLED */

lh_bool_t
lh_xpt_try_get_text(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                    lh_str_view_t *out)
{
    lh_assert_runtime_ref(out);

    lh_str_view_t cell;
    if (!lh_xpt_try_get_cell(self, observation, variable, lh_addr_of(cell)))
    {
        return lh_bool_false;
    }

    lh_str_view_t text = cell;
    const lh_usize_t nul = lh_str_view_find_char(lh_addr_of(cell), lh_char_map_nul);

    if (lh_math_ne(nul, LH_STR_VIEW_INVALID))
    {
        lh_str_view_from_offset(lh_addr_of(cell), 0U, nul, lh_addr_of(text));
    }
    lh_str_view_rtrim(lh_addr_of(text));
    lh_ptr_deref(out) = text;

    return lh_bool_true;
}

lh_void
lh_xpt_get_text(const lh_xpt_t *self, lh_usize_t observation, lh_usize_t variable,
                lh_str_view_t *out)
{
    lh_runtime_check_ifn(lh_xpt_try_get_text(self, observation, variable, out),
                         lh_runtime_error_code_out_of_range, "no such cell");
}
