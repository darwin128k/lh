#include <lh/test/text.h>

#include <lh/core/cast/const.h>
#include <lh/core/char/map.h>
#include <lh/core/null.h>
#include <lh/core/util/str/ptr.h>

lh_bool_t
lh_test_text_write(lh_io_writer_t *writer, lh_str_cptr text)
{
    lh_str_cptr shown = lh_null_eq(text) ? "(null)" : text;

    return lh_io_writer_write_all(writer, lh_cast_const(lh_ptr, shown), lh_str_ptr_len(shown));
}

lh_usize_t
lh_test_text_get_size(lh_str_cptr text)
{
    lh_usize_t size = 0u;

    while (!lh_null_eq(text) && text[size] != lh_char_map_nul)
    {
        ++size;
    }
    return size;
}

lh_bool_t
lh_test_text_write_bytes(lh_io_writer_t *writer, const lh_byte_t *bytes, lh_usize_t size)
{
    for (lh_usize_t i = 0u; i < size; ++i)
    {
        const lh_bool_t is_text = bytes[i] >= lh_char_map_space && bytes[i] < lh_char_map_del;

        if (lh_io_writer_print(writer, is_text ? "%c" : "\\x%02x",
                               lh_cast_static(lh_sint_t, bytes[i])) <= 0)
        {
            return lh_bool_false;
        }
    }
    return lh_bool_true;
}
