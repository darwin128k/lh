#include <lh/test/value.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/cast/reinterpret.h>
#include <lh/core/cast/static.h>
#include <lh/core/char/map.h>
#include <lh/core/util/return.h>
#include <lh/test/text.h>

lh_test_value_t
lh_test_value_from_sint(lh_sllong_t number)
{
    lh_test_value_t value;

    value.kind = lh_test_value_kind_sint;
    value.data.sint = number;
    return value;
}

lh_test_value_t
lh_test_value_from_uint(lh_ullong_t number)
{
    lh_test_value_t value;

    value.kind = lh_test_value_kind_uint;
    value.data.uint = number;
    return value;
}

lh_test_value_t
lh_test_value_from_ptr(const lh_void *ptr)
{
    lh_test_value_t value;

    value.kind = lh_test_value_kind_ptr;
    value.data.ptr = ptr;
    return value;
}

lh_test_value_t
lh_test_value_from_text(lh_str_cptr text)
{
    lh_test_value_t value;

    value.kind = lh_test_value_kind_text;
    value.data.text = text;
    return value;
}

lh_test_value_t
lh_test_value_from_bytes(const lh_void *begin, lh_usize_t size)
{
    lh_test_value_t value;

    value.kind = lh_test_value_kind_bytes;
    value.data.bytes.begin = begin;
    value.data.bytes.size = size;
    return value;
}

lh_test_value_t
lh_test_value_from_other(lh_str_cptr text)
{
    lh_test_value_t value;

    value.kind = lh_test_value_kind_other;
    value.data.text = text;
    return value;
}

lh_test_value_kind_t
lh_test_value_get_kind(const lh_test_value_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_bool_t
lh_test_value_is_comparable(const lh_test_value_t *self, const lh_test_value_t *other)
{
    const lh_test_value_kind_t left = lh_test_value_get_kind(self);
    const lh_test_value_kind_t right = lh_test_value_get_kind(other);

    lh_return_if(left == lh_test_value_kind_other, lh_bool_false);
    /* The two integer kinds come first and are comparable with each other. */
    return left == right || (left <= lh_test_value_kind_uint && right <= lh_test_value_kind_uint);
}

lh_bool_t
lh_test_value_is_less(const lh_test_value_t *self, const lh_test_value_t *other)
{
    lh_return_ifn(lh_test_value_is_comparable(self, other), lh_bool_false);
    if (self->kind == lh_test_value_kind_ptr)
    {
        return lh_cast_reinterpret(lh_usize_t, self->data.ptr) <
               lh_cast_reinterpret(lh_usize_t, other->data.ptr);
    }
    if (self->kind == lh_test_value_kind_text)
    {
        lh_str_cptr left = self->data.text;
        lh_str_cptr right = other->data.text;

        if (lh_null_eq(left) || lh_null_eq(right))
        {
            return lh_null_eq(left) && !lh_null_eq(right);
        }
        /* Written out, not lh_str_ptr_compare: that brick is tested with this check. */
        while (*left != lh_char_map_nul && *left == *right)
        {
            ++left;
            ++right;
        }
        return lh_cast_static(lh_byte_t, *left) < lh_cast_static(lh_byte_t, *right);
    }
    if (self->kind == lh_test_value_kind_bytes)
    {
        const lh_usize_t size = self->data.bytes.size;
        const lh_usize_t other_size = other->data.bytes.size;

        for (lh_usize_t i = 0u; i < size && i < other_size; ++i)
        {
            if (self->data.bytes.begin[i] != other->data.bytes.begin[i])
            {
                return self->data.bytes.begin[i] < other->data.bytes.begin[i];
            }
        }
        return size < other_size;
    }
    if (self->kind == other->kind)
    {
        return self->kind == lh_test_value_kind_sint ? self->data.sint < other->data.sint
                                                     : self->data.uint < other->data.uint;
    }
    /* Signs differ: a negative number is less than every unsigned one. */
    if (self->kind == lh_test_value_kind_sint)
    {
        return self->data.sint < 0 ||
               lh_cast_static(lh_ullong_t, self->data.sint) < other->data.uint;
    }
    return other->data.sint >= 0 && self->data.uint < lh_cast_static(lh_ullong_t, other->data.sint);
}

lh_bool_t
lh_test_value_is_equal(const lh_test_value_t *self, const lh_test_value_t *other)
{
    return lh_test_value_is_comparable(self, other) && !lh_test_value_is_less(self, other) &&
           !lh_test_value_is_less(other, self);
}

lh_bool_t
lh_test_value_write(const lh_test_value_t *self, lh_io_writer_t *writer)
{
    switch (lh_test_value_get_kind(self))
    {
    case lh_test_value_kind_sint:
        return lh_io_writer_print(writer, "%lld", self->data.sint) > 0;
    case lh_test_value_kind_uint:
        return lh_io_writer_print(writer, "%llu", self->data.uint) > 0;
    case lh_test_value_kind_ptr:
        return lh_io_writer_print(writer, "%p", self->data.ptr) > 0;
    case lh_test_value_kind_bytes:
        return lh_test_text_write(writer, "\"") &&
               lh_test_text_write_bytes(writer, self->data.bytes.begin, self->data.bytes.size) &&
               lh_test_text_write(writer, "\"");
    default:
        break;
    }
    if (self->kind == lh_test_value_kind_other || lh_null_eq(self->data.text))
    {
        return lh_test_text_write(writer, self->data.text);
    }
    return lh_test_text_write(writer, "\"") && lh_test_text_write(writer, self->data.text) &&
           lh_test_text_write(writer, "\"");
}
