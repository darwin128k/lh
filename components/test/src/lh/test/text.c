#include <lh/test/text.h>

#include <lh/core/cast/const.h>
#include <lh/core/null.h>
#include <lh/core/util/str/ptr.h>

lh_bool_t
lh_test_text_write(lh_io_writer_t *writer, lh_str_cptr text)
{
    lh_str_cptr shown = lh_null_eq(text) ? "(null)" : text;

    return lh_io_writer_write_all(writer, lh_cast_const(lh_ptr, shown), lh_str_ptr_len(shown));
}
