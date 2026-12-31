/**
 * @file object.c
 * @brief Implementation of `lh/core/web/js/object.h`.
 */

#include <lh/core/web/js/object.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/runtime/allocator.h>
#include <lh/core/util/return.h>

lh_bool_t
lh_web_js_object_is_array(const lh_web_js_object_t *self)
{
    lh_assert_runtime_ref(self);
    return self->is_array;
}

lh_void
lh_web_js_object_set_is_array(lh_web_js_object_t *self, lh_bool_t is_array)
{
    lh_assert_runtime_ref(self);
    self->is_array = is_array;
}

lh_bool_t
lh_web_js_object_is_marked(const lh_web_js_object_t *self)
{
    lh_assert_runtime_ref(self);
    return self->marked;
}

lh_void
lh_web_js_object_set_marked(lh_web_js_object_t *self, lh_bool_t marked)
{
    lh_assert_runtime_ref(self);
    self->marked = marked;
}

const lh_array_t *
lh_web_js_object_get_props(const lh_web_js_object_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->props);
}

lh_array_t *
lh_web_js_object_get_props_mut(lh_web_js_object_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->props);
}

const lh_array_t *
lh_web_js_object_get_elements(const lh_web_js_object_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->elements);
}

lh_array_t *
lh_web_js_object_get_elements_mut(lh_web_js_object_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->elements);
}

lh_void
lh_web_js_object_init(lh_web_js_object_t *self, lh_bool_t is_array)
{
    lh_web_js_object_set_is_array(self, is_array);
    lh_web_js_object_set_marked(self, lh_bool_false);
    lh_array_init(lh_web_js_object_get_props_mut(self), sizeof(lh_web_js_object_prop_t));
    lh_array_init(lh_web_js_object_get_elements_mut(self), sizeof(lh_web_js_value_t));
}

lh_void
lh_web_js_object_deinit(lh_web_js_object_t *self)
{
    lh_array_t *props = lh_web_js_object_get_props_mut(self);
    lh_web_js_object_prop_t *p_data =
        lh_cast_static(lh_web_js_object_prop_t *, lh_array_get_data(props));
    const lh_usize_t p_count = lh_array_get_size(props);
    for (lh_usize_t i = 0U; i < p_count; ++i)
    {
        lh_web_js_object_prop_deinit(lh_addr_of(p_data[i]));
    }
    lh_array_deinit(props);

    lh_array_t *elems = lh_web_js_object_get_elements_mut(self);
    lh_web_js_value_t *e_data = lh_cast_static(lh_web_js_value_t *, lh_array_get_data(elems));
    const lh_usize_t e_count = lh_array_get_size(elems);
    for (lh_usize_t i = 0U; i < e_count; ++i)
    {
        lh_web_js_value_deinit(lh_addr_of(e_data[i]));
    }
    lh_array_deinit(elems);
}

lh_web_js_object_t *
lh_web_js_object_create(lh_bool_t is_array)
{
    lh_web_js_object_t *self =
        lh_ptr_cast(lh_web_js_object_t, lh_runtime_allocator_alloc(sizeof(lh_web_js_object_t)));
    lh_web_js_object_init(self, is_array);
    return self;
}

lh_void
lh_web_js_object_destroy(lh_web_js_object_t *self)
{
    lh_return_if(lh_null_eq(self));
    lh_web_js_object_deinit(self);
    lh_runtime_allocator_free(self);
}

lh_usize_t
lh_web_js_object_get_length(const lh_web_js_object_t *self)
{
    return lh_array_get_size(lh_web_js_object_get_elements(self));
}

lh_bool_t
lh_web_js_object_try_get_prop(const lh_web_js_object_t *self, lh_str_view_t key,
                              lh_web_js_value_t *out)
{
    if (lh_web_js_object_is_array(self))
    {
        const lh_str_view_t len_key = lh_str_view_lit("length");
        if (lh_str_view_equals(lh_addr_of(key), lh_addr_of(len_key), lh_bool_false))
        {
            lh_web_js_value_make_number(
                out, lh_cast_static(lh_real_t, lh_web_js_object_get_length(self)));
            return lh_bool_true;
        }
    }

    const lh_array_t *props = lh_web_js_object_get_props(self);
    const lh_web_js_object_prop_t *p_data =
        lh_cast_static(const lh_web_js_object_prop_t *, lh_array_get_data(props));
    const lh_usize_t count = lh_array_get_size(props);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_str_view_t k;
        lh_str_as_view(lh_web_js_object_prop_get_key(lh_addr_of(p_data[i])), lh_addr_of(k));
        if (lh_str_view_equals(lh_addr_of(k), lh_addr_of(key), lh_bool_false))
        {
            lh_web_js_value_assign(out, lh_web_js_object_prop_get_value(lh_addr_of(p_data[i])));
            return lh_bool_true;
        }
    }

    lh_web_js_value_set_undefined(out);
    return lh_bool_false;
}

lh_void
lh_web_js_object_set_prop(lh_web_js_object_t *self, lh_str_view_t key,
                          const lh_web_js_value_t *value)
{
    lh_array_t *props = lh_web_js_object_get_props_mut(self);
    lh_web_js_object_prop_t *p_data =
        lh_cast_static(lh_web_js_object_prop_t *, lh_array_get_data(props));
    const lh_usize_t count = lh_array_get_size(props);
    for (lh_usize_t i = 0U; i < count; ++i)
    {
        lh_str_view_t k;
        lh_str_as_view(lh_web_js_object_prop_get_key(lh_addr_of(p_data[i])), lh_addr_of(k));
        if (lh_str_view_equals(lh_addr_of(k), lh_addr_of(key), lh_bool_false))
        {
            lh_web_js_value_assign(lh_web_js_object_prop_get_value_mut(lh_addr_of(p_data[i])),
                                   value);
            return;
        }
    }

    lh_web_js_object_prop_t prop;
    lh_web_js_object_prop_init(lh_addr_of(prop), key, value);
    lh_array_push_back(props, lh_addr_of(prop));
}

lh_void
lh_web_js_object_get_element(const lh_web_js_object_t *self, lh_usize_t index,
                             lh_web_js_value_t *out)
{
    const lh_array_t *elems = lh_web_js_object_get_elements(self);
    if (index >= lh_array_get_size(elems))
    {
        lh_web_js_value_set_undefined(out);
        return;
    }
    lh_web_js_value_assign(
        out, lh_cast_static(const lh_web_js_value_t *, lh_array_get_ptr(elems, index)));
}

lh_void
lh_web_js_object_set_element(lh_web_js_object_t *self, lh_usize_t index,
                             const lh_web_js_value_t *value)
{
    lh_array_t *elems = lh_web_js_object_get_elements_mut(self);
    while (lh_array_get_size(elems) <= index)
    {
        lh_web_js_value_t undef;
        lh_web_js_value_init(lh_addr_of(undef));
        lh_array_push_back(elems, lh_addr_of(undef));
    }
    lh_web_js_value_t *slot = lh_cast_static(lh_web_js_value_t *, lh_array_get_data(elems)) + index;
    lh_web_js_value_assign(slot, value);
}
