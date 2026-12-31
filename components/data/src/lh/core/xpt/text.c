/**
 * @file text.c
 * @brief The printable-ASCII test over a cell.
 */

#include <lh/core/xpt/text.h>
#include <lh/core/char/map.h>
#include <lh/core/util/str/ptr.h>

lh_bool_t
lh_xpt_text_is_printable(const lh_memory_view_t *self)
{
    const lh_byte_cptr bytes = lh_ptr_rcast(const lh_byte_t, lh_memory_view_get_begin(self));
    const lh_str_ptr outside = lh_str_ptr_find_byte_not_in_range(
        bytes, lh_memory_view_get_size(self), lh_char_map_space, lh_char_map_tilde);

    return lh_cast_static(lh_bool_t, lh_ptr_is_null(outside));
}
