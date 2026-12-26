/**
 * @file value.c
 * @brief Implementation of `lh/core/web/js/value.h`.
 */

#include <lh/core/web/js/value.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/real/bits.h>
#include <lh/core/str/format/real.h>
#include <lh/core/str/parse/real.h>
#include <lh/core/util/return.h>

lh_web_js_value_kind_t
lh_web_js_value_get_kind(const lh_web_js_value_t *self)
{
    lh_assert_runtime_ref(self);
    return self->kind;
}

lh_void
lh_web_js_value_set_kind(lh_web_js_value_t *self, lh_web_js_value_kind_t kind)
{
    lh_assert_runtime_ref(self);
    self->kind = kind;
}

lh_bool_t
lh_web_js_value_get_bool(const lh_web_js_value_t *self)
{
    lh_assert_runtime_ref(self);
    return self->boolean;
}

lh_void
lh_web_js_value_set_bool(lh_web_js_value_t *self, lh_bool_t value)
{
    lh_assert_runtime_ref(self);
    self->boolean = value;
}

lh_real_t
lh_web_js_value_get_number(const lh_web_js_value_t *self)
{
    lh_assert_runtime_ref(self);
    return self->number;
}

lh_void
lh_web_js_value_set_number(lh_web_js_value_t *self, lh_real_t value)
{
    lh_assert_runtime_ref(self);
    self->number = value;
}

const lh_str_t *
lh_web_js_value_get_string(const lh_web_js_value_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->string);
}

lh_str_t *
lh_web_js_value_get_string_mut(lh_web_js_value_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->string);
}

lh_ptr
lh_web_js_value_get_object(const lh_web_js_value_t *self)
{
    lh_assert_runtime_ref(self);
    return self->object;
}

lh_void
lh_web_js_value_set_object(lh_web_js_value_t *self, lh_ptr object)
{
    lh_assert_runtime_ref(self);
    self->object = object;
}

lh_usize_t
lh_web_js_value_get_function(const lh_web_js_value_t *self)
{
    lh_assert_runtime_ref(self);
    return self->func;
}

lh_void
lh_web_js_value_set_function(lh_web_js_value_t *self, lh_usize_t fn_index)
{
    lh_assert_runtime_ref(self);
    self->func = fn_index;
}

lh_void
lh_web_js_value_init(lh_web_js_value_t *self)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_undefined);
    lh_web_js_value_set_bool(self, lh_bool_false);
    lh_web_js_value_set_number(self, 0.0);
    lh_str_init(lh_web_js_value_get_string_mut(self));
    lh_web_js_value_set_object(self, lh_null);
    lh_web_js_value_set_function(self, 0U);
}

lh_void
lh_web_js_value_deinit(lh_web_js_value_t *self)
{
    lh_str_deinit(lh_web_js_value_get_string_mut(self));
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_undefined);
    lh_web_js_value_set_object(self, lh_null);
}

lh_void
lh_web_js_value_set_undefined(lh_web_js_value_t *self)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_undefined);
}

lh_void
lh_web_js_value_set_null(lh_web_js_value_t *self)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_null);
}

lh_void
lh_web_js_value_make_bool(lh_web_js_value_t *self, lh_bool_t value)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_bool);
    lh_web_js_value_set_bool(self, value);
}

lh_void
lh_web_js_value_make_number(lh_web_js_value_t *self, lh_real_t value)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_number);
    lh_web_js_value_set_number(self, value);
}

lh_void
lh_web_js_value_make_string(lh_web_js_value_t *self, lh_str_view_t value)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_string);
    lh_str_assign_view(lh_web_js_value_get_string_mut(self), value);
}

lh_void
lh_web_js_value_make_object(lh_web_js_value_t *self, lh_ptr object)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_object);
    lh_web_js_value_set_object(self, object);
}

lh_void
lh_web_js_value_make_function(lh_web_js_value_t *self, lh_usize_t fn_index)
{
    lh_web_js_value_set_kind(self, lh_web_js_value_kind_function);
    lh_web_js_value_set_function(self, fn_index);
}

lh_void
lh_web_js_value_assign(lh_web_js_value_t *self, const lh_web_js_value_t *other)
{
    lh_return_if(self == other);
    const lh_web_js_value_kind_t kind = lh_web_js_value_get_kind(other);
    lh_web_js_value_set_kind(self, kind);

    switch (kind)
    {
    case lh_web_js_value_kind_bool:
        lh_web_js_value_set_bool(self, lh_web_js_value_get_bool(other));
        break;
    case lh_web_js_value_kind_number:
        lh_web_js_value_set_number(self, lh_web_js_value_get_number(other));
        break;
    case lh_web_js_value_kind_string:
        lh_str_assign(lh_web_js_value_get_string_mut(self), lh_web_js_value_get_string(other));
        break;
    case lh_web_js_value_kind_object:
        lh_web_js_value_set_object(self, lh_web_js_value_get_object(other));
        break;
    case lh_web_js_value_kind_function:
    case lh_web_js_value_kind_native:
        lh_web_js_value_set_function(self, lh_web_js_value_get_function(other));
        break;
    default:
        break;
    }
}

lh_bool_t
lh_web_js_value_has_kind(const lh_web_js_value_t *self, lh_web_js_value_kind_t kind)
{
    return lh_web_js_value_get_kind(self) == kind;
}

lh_real_t
lh_web_js_value_nan(lh_void)
{
    return lh_real_from_bits(lh_real_bits_make(lh_bool_false, LH_REAL_EXPONENT_MAX, 1U));
}

lh_bool_t
lh_web_js_value_to_bool(const lh_web_js_value_t *self)
{
    switch (lh_web_js_value_get_kind(self))
    {
    case lh_web_js_value_kind_undefined:
    case lh_web_js_value_kind_null:
        return lh_bool_false;
    case lh_web_js_value_kind_bool:
        return lh_web_js_value_get_bool(self);
    case lh_web_js_value_kind_number: {
        const lh_real_t n = lh_web_js_value_get_number(self);
        return n != 0.0 && n == n;
    }
    case lh_web_js_value_kind_string:
        return !lh_str_is_empty(lh_web_js_value_get_string(self));
    case lh_web_js_value_kind_object:
    case lh_web_js_value_kind_function:
    case lh_web_js_value_kind_native:
        return lh_bool_true;
    default:
        return lh_bool_false;
    }
}

lh_real_t
lh_web_js_value_to_number(const lh_web_js_value_t *self)
{
    switch (lh_web_js_value_get_kind(self))
    {
    case lh_web_js_value_kind_undefined:
        return lh_web_js_value_nan();
    case lh_web_js_value_kind_null:
        return 0.0;
    case lh_web_js_value_kind_bool:
        return lh_web_js_value_get_bool(self) ? 1.0 : 0.0;
    case lh_web_js_value_kind_number:
        return lh_web_js_value_get_number(self);
    case lh_web_js_value_kind_string: {
        lh_str_view_t view;
        lh_str_as_view(lh_web_js_value_get_string(self), lh_addr_of(view));
        if (lh_str_view_get_size(lh_addr_of(view)) == 0U)
        {
            return 0.0;
        }
        lh_real_t parsed = 0.0;
        if (lh_str_ptr_parse_real(lh_str_view_get_begin(lh_addr_of(view)),
                                  lh_str_view_get_size(lh_addr_of(view)), lh_addr_of(parsed)))
        {
            return parsed;
        }
        return lh_web_js_value_nan();
    }
    default:
        return lh_web_js_value_nan();
    }
}

lh_bool_t
lh_web_js_value_try_to_string(const lh_web_js_value_t *self, lh_str_t *out)
{
    lh_return_if(lh_null_eq(self) || lh_null_eq(out), lh_bool_false);

    switch (lh_web_js_value_get_kind(self))
    {
    case lh_web_js_value_kind_undefined:
        lh_str_assign_view(out, lh_str_view_lit("undefined"));
        return lh_bool_true;
    case lh_web_js_value_kind_null:
        lh_str_assign_view(out, lh_str_view_lit("null"));
        return lh_bool_true;
    case lh_web_js_value_kind_bool:
        lh_str_assign_view(out, lh_web_js_value_get_bool(self) ? lh_str_view_lit("true")
                                                               : lh_str_view_lit("false"));
        return lh_bool_true;
    case lh_web_js_value_kind_number: {
        lh_char_t buf[64];
        const lh_usize_t written =
            lh_str_ptr_format_real(lh_web_js_value_get_number(self), buf, sizeof(buf));
        lh_return_if(written == 0U, lh_bool_false);
        lh_str_view_t num_view;
        lh_str_view_init_by_size(lh_addr_of(num_view), buf, written);
        lh_str_assign_view(out, num_view);
        return lh_bool_true;
    }
    case lh_web_js_value_kind_string:
        lh_str_assign(out, lh_web_js_value_get_string(self));
        return lh_bool_true;
    case lh_web_js_value_kind_object:
        lh_str_assign_view(out, lh_str_view_lit("[object Object]"));
        return lh_bool_true;
    case lh_web_js_value_kind_function:
    case lh_web_js_value_kind_native:
        lh_str_assign_view(out, lh_str_view_lit("[function]"));
        return lh_bool_true;
    default:
        return lh_bool_false;
    }
}

lh_bool_t
lh_web_js_value_strict_equals(const lh_web_js_value_t *a, const lh_web_js_value_t *b)
{
    const lh_web_js_value_kind_t ka = lh_web_js_value_get_kind(a);
    const lh_web_js_value_kind_t kb = lh_web_js_value_get_kind(b);
    lh_return_if(ka != kb, lh_bool_false);

    switch (ka)
    {
    case lh_web_js_value_kind_undefined:
    case lh_web_js_value_kind_null:
        return lh_bool_true;
    case lh_web_js_value_kind_bool:
        return lh_web_js_value_get_bool(a) == lh_web_js_value_get_bool(b);
    case lh_web_js_value_kind_number:
        return lh_web_js_value_get_number(a) == lh_web_js_value_get_number(b);
    case lh_web_js_value_kind_string: {
        lh_str_view_t va;
        lh_str_view_t vb;
        lh_str_as_view(lh_web_js_value_get_string(a), lh_addr_of(va));
        lh_str_as_view(lh_web_js_value_get_string(b), lh_addr_of(vb));
        return lh_str_view_equals(lh_addr_of(va), lh_addr_of(vb), lh_bool_false);
    }
    case lh_web_js_value_kind_object:
        return lh_web_js_value_get_object(a) == lh_web_js_value_get_object(b);
    case lh_web_js_value_kind_function:
    case lh_web_js_value_kind_native:
        return lh_web_js_value_get_function(a) == lh_web_js_value_get_function(b);
    default:
        return lh_bool_false;
    }
}

lh_bool_t
lh_web_js_value_equals(const lh_web_js_value_t *a, const lh_web_js_value_t *b)
{
    const lh_web_js_value_kind_t ka = lh_web_js_value_get_kind(a);
    const lh_web_js_value_kind_t kb = lh_web_js_value_get_kind(b);

    if (ka == kb)
    {
        return lh_web_js_value_strict_equals(a, b);
    }
    if ((ka == lh_web_js_value_kind_undefined && kb == lh_web_js_value_kind_null) ||
        (ka == lh_web_js_value_kind_null && kb == lh_web_js_value_kind_undefined))
    {
        return lh_bool_true;
    }
    if (ka == lh_web_js_value_kind_bool || kb == lh_web_js_value_kind_bool ||
        (ka == lh_web_js_value_kind_number && kb == lh_web_js_value_kind_string) ||
        (ka == lh_web_js_value_kind_string && kb == lh_web_js_value_kind_number))
    {
        return lh_web_js_value_to_number(a) == lh_web_js_value_to_number(b);
    }
    return lh_bool_false;
}
