/**
 * @file prop.c
 * @brief Implementation of `lh/core/web/js/object/prop.h`.
 */

#include <lh/core/web/js/object/prop.h>

#include <lh/core/assert/runtime.h>

const lh_str_t *
lh_web_js_object_prop_get_key(const lh_web_js_object_prop_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->key);
}

lh_str_t *
lh_web_js_object_prop_get_key_mut(lh_web_js_object_prop_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->key);
}

const lh_web_js_value_t *
lh_web_js_object_prop_get_value(const lh_web_js_object_prop_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->value);
}

lh_web_js_value_t *
lh_web_js_object_prop_get_value_mut(lh_web_js_object_prop_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->value);
}

lh_void
lh_web_js_object_prop_init(lh_web_js_object_prop_t *self, lh_str_view_t key,
                           const lh_web_js_value_t *value)
{
    lh_str_init_by_view(lh_web_js_object_prop_get_key_mut(self), key);
    lh_web_js_value_init(lh_web_js_object_prop_get_value_mut(self));
    lh_web_js_value_assign(lh_web_js_object_prop_get_value_mut(self), value);
}

lh_void
lh_web_js_object_prop_deinit(lh_web_js_object_prop_t *self)
{
    lh_str_deinit(lh_web_js_object_prop_get_key_mut(self));
    lh_web_js_value_deinit(lh_web_js_object_prop_get_value_mut(self));
}
