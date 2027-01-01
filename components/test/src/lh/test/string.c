#include <lh/test/string.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/cast/static.h>
#include <lh/core/char/map.h>

lh_test_string_t
lh_test_string_from(lh_str_cptr text)
{
    return lh_test_string_from_bytes(text, lh_test_text_get_size(text));
}

lh_test_string_t
lh_test_string_from_bytes(const lh_void *begin, lh_usize_t size)
{
    lh_test_string_t string;

    lh_test_string_clear(&string);
    lh_test_string_append_bytes(&string, begin, size);
    return string;
}

lh_test_string_t
lh_test_string_from_view(lh_str_view_t view)
{
    return lh_test_string_from_bytes(lh_str_view_get_data(&view), lh_str_view_get_size(&view));
}

lh_test_string_t
lh_test_string_from_char(lh_char_t value, lh_usize_t count)
{
    lh_test_string_t string;

    lh_test_string_clear(&string);
    for (lh_usize_t i = 0u; i < count && !string.cut; ++i)
    {
        lh_test_string_append_char(&string, value);
    }
    return string;
}

lh_void
lh_test_string_clear(lh_test_string_t *self)
{
    lh_assert_runtime_ref(self);
    self->size = 0u;
    self->cut = lh_bool_false;
    self->data[0] = lh_char_map_nul;
}

lh_void
lh_test_string_append(lh_test_string_t *self, lh_str_cptr text)
{
    lh_test_string_append_bytes(self, text, lh_test_text_get_size(text));
}

lh_void
lh_test_string_append_bytes(lh_test_string_t *self, const lh_void *begin, lh_usize_t size)
{
    const lh_char_t *bytes = begin;

    for (lh_usize_t i = 0u; i < size; ++i)
    {
        lh_test_string_append_char(self, bytes[i]);
    }
}

lh_void
lh_test_string_append_string(lh_test_string_t *self, lh_test_string_t other)
{
    lh_test_string_append_bytes(self, other.data, other.size);
    self->cut = self->cut || other.cut;
}

lh_void
lh_test_string_append_char(lh_test_string_t *self, lh_char_t value)
{
    lh_assert_runtime_ref(self);
    if (self->size + 1u >= LH_TEST_STRING_CAPACITY)
    {
        self->cut = lh_bool_true;
        return;
    }
    self->data[self->size] = value;
    ++self->size;
    self->data[self->size] = lh_char_map_nul;
}

lh_void
lh_test_string_append_number(lh_test_string_t *self, lh_sllong_t number)
{
    lh_char_t digits[24];
    lh_usize_t count = 0u;
    lh_ullong_t rest =
        number < 0 ? 0u - lh_cast_static(lh_ullong_t, number) : lh_cast_static(lh_ullong_t, number);

    do
    {
        digits[count] = lh_cast_static(lh_char_t, lh_char_map_digit_0 + rest % 10u);
        rest /= 10u;
        ++count;
    } while (rest != 0u);
    if (number < 0)
    {
        lh_test_string_append_char(self, lh_char_map_minus);
    }
    while (count != 0u)
    {
        --count;
        lh_test_string_append_char(self, digits[count]);
    }
}

lh_bool_t
lh_test_string_is_equal(const lh_test_string_t *self, const lh_test_string_t *other)
{
    lh_assert_runtime_ref(self);
    lh_assert_runtime_ref(other);

    const lh_test_value_t left = lh_test_value_from_bytes(self->data, self->size);
    const lh_test_value_t right = lh_test_value_from_bytes(other->data, other->size);

    return !self->cut && !other->cut && lh_test_value_is_equal(&left, &right);
}

lh_bool_t
lh_test_string_check_at(lh_test_t *test, lh_test_string_t left, lh_test_string_t right,
                        lh_str_cptr file, lh_uint_t line, lh_str_cptr expression)
{
    const lh_bool_t whole =
        lh_test_check_at(test, !left.cut && !right.cut ? lh_bool_true : lh_bool_false, file, line,
                         "the strings fit in LH_TEST_STRING_CAPACITY");

    return lh_test_compare_at(
               test, lh_test_relation_eq, lh_test_value_from_bytes(left.data, left.size),
               lh_test_value_from_bytes(right.data, right.size), file, line, expression) &&
           whole;
}
