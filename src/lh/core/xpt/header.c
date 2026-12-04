/**
 * @file header.c
 * @brief Finding and reading the `HEADER RECORD*******` lines of an XPORT file.
 */

#include <lh/core/xpt/header.h>
#include <lh/core/math/ops.h>
#include <lh/core/str/parse/uint.h>

lh_bool_t
lh_xpt_header_has_name(const lh_memory_view_t *self, lh_uoffset_t offset, lh_str_view_t name)
{
    const lh_usize_t name_size = lh_str_view_get_size(lh_addr_of(name));
    const lh_usize_t name_offset = lh_math_add(offset, LH_XPT_HEADER_NAME_OFFSET);

    if (lh_math_gt(lh_math_add(name_offset, name_size), lh_memory_view_get_size(self)))
    {
        return lh_bool_false;
    }

    lh_memory_view_t field;
    lh_memory_view_from_offset(self, name_offset, name_size, lh_addr_of(field));

    return lh_str_view_equals(lh_addr_of(field), lh_addr_of(name), lh_bool_false);
}

lh_uoffset_t
lh_xpt_header_find(const lh_memory_view_t *self, lh_str_view_t name)
{
    const lh_memory_view_t marker = lh_str_view_lit("HEADER RECORD*******");
    const lh_usize_t total = lh_memory_view_get_size(self);
    lh_uoffset_t found_offset = LH_XPT_HEADER_INVALID;
    lh_uoffset_t from = 0U;

    while (lh_math_le(from, total))
    {
        lh_memory_view_t rest;
        lh_memory_view_from_offset(self, from, lh_math_sub(total, from), lh_addr_of(rest));

        const lh_ptr found = lh_memory_view_find(lh_addr_of(rest), lh_addr_of(marker));
        if (lh_ptr_is_null(found))
        {
            break;
        }

        const lh_uoffset_t offset =
            lh_math_add(from, lh_memory_view_get_offset_from_begin(lh_addr_of(rest), found));

        if (lh_xpt_header_has_name(self, offset, name))
        {
            found_offset = offset;
        }
        from = lh_math_add_one(offset);
    }
    return found_offset;
}

lh_uint_t
lh_xpt_header_get_nvars(const lh_memory_view_t *self, lh_uoffset_t offset)
{
    const lh_uoffset_t field_offset = lh_math_add(offset, LH_XPT_HEADER_NVARS_OFFSET);

    if (lh_math_gt(lh_math_add(field_offset, LH_XPT_HEADER_NVARS_SIZE),
                   lh_memory_view_get_size(self)))
    {
        return 0U;
    }

    lh_str_view_t field;
    lh_memory_view_from_offset(self, field_offset, LH_XPT_HEADER_NVARS_SIZE, lh_addr_of(field));
    lh_str_view_trim(lh_addr_of(field));

    lh_uint_t nvars = 0U;
    if (lh_str_view_is_empty(lh_addr_of(field)) ||
        !lh_str_ptr_parse_uint_digits(lh_str_view_get_data(lh_addr_of(field)),
                                      lh_str_view_get_size(lh_addr_of(field)),
                                      LH_XPT_HEADER_NVARS_MAX, lh_addr_of(nvars)))
    {
        return 0U;
    }
    return nvars;
}
