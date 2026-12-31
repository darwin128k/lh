/**
 * @file font.c
 * @brief Implementation of `lh/os/font.h`.
 */

#include <lh/os/font.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_os_font_backend_t *
lh_os_font_get_backend(const lh_os_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_os_font_set_backend(lh_os_font_t *self, const lh_os_font_backend_t *backend)
{
    lh_assert_runtime_ref(self);
    self->backend = backend;
}

lh_ptr
lh_os_font_get_context(const lh_os_font_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_os_font_set_context(lh_os_font_t *self, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->context = context;
}

lh_void
lh_os_font_init(lh_os_font_t *self, const lh_os_font_backend_t *backend, lh_ptr context)
{
    lh_os_font_set_backend(self, backend);
    lh_os_font_set_context(self, context);
}

lh_bool_t
lh_os_font_try_find(const lh_os_font_t *self, lh_os_font_family_t family, lh_os_font_style_t style,
                    lh_str_t *out_path)
{
    const lh_os_font_backend_t *backend = lh_os_font_get_backend(self);

    lh_assert_runtime_ref(out_path);
    lh_return_if(lh_null_eq(backend), lh_bool_false);

    lh_os_font_backend_find_fn *fn = lh_os_font_backend_get_find(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_os_font_get_context(self), family, style, out_path);
}
