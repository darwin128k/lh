/**
 * @file clipboard.c
 * @brief Implementation of `lh/core/clipboard.h`.
 */

#include <lh/core/clipboard.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_clipboard_backend_t *
lh_clipboard_get_backend(const lh_clipboard_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_clipboard_set_backend(lh_clipboard_t *self, const lh_clipboard_backend_t *backend)
{
    lh_assert_runtime_ref(self);
    self->backend = backend;
}

lh_ptr
lh_clipboard_get_context(const lh_clipboard_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_clipboard_set_context(lh_clipboard_t *self, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->context = context;
}

lh_void
lh_clipboard_init(lh_clipboard_t *self, const lh_clipboard_backend_t *backend, lh_ptr context)
{
    lh_clipboard_set_backend(self, backend);
    lh_clipboard_set_context(self, context);
}

lh_bool_t
lh_clipboard_has_text(const lh_clipboard_t *self)
{
    const lh_clipboard_backend_t *backend = lh_clipboard_get_backend(self);

    lh_return_if(lh_null_eq(backend), lh_bool_false);

    lh_clipboard_backend_has_text_fn *fn = lh_clipboard_backend_get_has_text(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_clipboard_get_context(self));
}

lh_bool_t
lh_clipboard_try_get_text(const lh_clipboard_t *self, lh_str_t *out_text)
{
    const lh_clipboard_backend_t *backend = lh_clipboard_get_backend(self);

    lh_assert_runtime_ref(out_text);
    lh_return_if(lh_null_eq(backend), lh_bool_false);

    lh_clipboard_backend_get_text_fn *fn = lh_clipboard_backend_get_get_text(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_clipboard_get_context(self), out_text);
}

lh_bool_t
lh_clipboard_try_set_text(const lh_clipboard_t *self, lh_str_view_t text)
{
    const lh_clipboard_backend_t *backend = lh_clipboard_get_backend(self);

    lh_return_if(lh_null_eq(backend), lh_bool_false);

    lh_clipboard_backend_set_text_fn *fn = lh_clipboard_backend_get_set_text(backend);

    lh_return_if(lh_null_eq(fn), lh_bool_false);
    return fn(lh_clipboard_get_context(self), text);
}
