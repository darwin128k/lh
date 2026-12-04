/**
 * @file namestr.c
 * @brief Reading the length and the name out of one NAMESTR record.
 */

#include <lh/core/xpt/namestr.h>
#include <lh/core/assert.h>
#include <lh/core/bit/endian.h>
#include <lh/core/math/ops.h>

lh_bool_t
lh_xpt_namestr_try_get_length(const lh_memory_view_t *self, lh_uoffset_t offset, lh_usize_t *out)
{
    lh_assert_runtime_ref(out);

    const lh_uoffset_t field_offset = lh_math_add(offset, LH_XPT_NAMESTR_LENGTH_OFFSET);
    if (lh_math_gt(lh_math_add(field_offset, LH_XPT_NAMESTR_LENGTH_SIZE),
                   lh_memory_view_get_size(self)))
    {
        return lh_bool_false;
    }

    lh_memory_view_t field;
    lh_memory_view_from_offset(self, field_offset, LH_XPT_NAMESTR_LENGTH_SIZE, lh_addr_of(field));

    const lh_byte_cptr bytes =
        lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(lh_addr_of(field)));
    lh_ptr_deref(out) = lh_cast_static(lh_usize_t, lh_bit_unpack_be16(bytes));

    return lh_bool_true;
}

lh_usize_t
lh_xpt_namestr_get_length(const lh_memory_view_t *self, lh_uoffset_t offset)
{
    lh_usize_t length = 0U;

    lh_runtime_check_ifn(lh_xpt_namestr_try_get_length(self, offset, lh_addr_of(length)),
                         lh_runtime_error_code_out_of_range,
                         "namestr record runs past the end of the view");

    return length;
}

lh_bool_t
lh_xpt_namestr_try_get_name(const lh_memory_view_t *self, lh_uoffset_t offset, lh_str_view_t *out)
{
    lh_assert_runtime_ref(out);

    const lh_uoffset_t field_offset = lh_math_add(offset, LH_XPT_NAMESTR_NAME_OFFSET);
    if (lh_math_gt(lh_math_add(field_offset, LH_XPT_NAMESTR_NAME_SIZE),
                   lh_memory_view_get_size(self)))
    {
        return lh_bool_false;
    }

    lh_str_view_t name;
    lh_memory_view_from_offset(self, field_offset, LH_XPT_NAMESTR_NAME_SIZE, lh_addr_of(name));
    lh_str_view_rtrim(lh_addr_of(name));
    lh_ptr_deref(out) = name;

    return lh_bool_true;
}

lh_str_view_t
lh_xpt_namestr_get_name(const lh_memory_view_t *self, lh_uoffset_t offset)
{
    lh_str_view_t name = lh_str_view_empty();

    lh_runtime_check_ifn(lh_xpt_namestr_try_get_name(self, offset, lh_addr_of(name)),
                         lh_runtime_error_code_out_of_range,
                         "namestr record runs past the end of the view");

    return name;
}
