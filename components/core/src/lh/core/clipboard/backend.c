/**
 * @file backend.c
 * @brief Implementation of `lh/core/clipboard/backend.h`.
 */

#include <lh/core/clipboard/backend.h>

#include <lh/core/assert/runtime.h>

lh_clipboard_backend_has_text_fn *
lh_clipboard_backend_get_has_text(const lh_clipboard_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->has_text;
}

lh_void
lh_clipboard_backend_set_has_text(lh_clipboard_backend_t *self,
                                  lh_clipboard_backend_has_text_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->has_text = fn;
}

lh_clipboard_backend_get_text_fn *
lh_clipboard_backend_get_get_text(const lh_clipboard_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->get_text;
}

lh_void
lh_clipboard_backend_set_get_text(lh_clipboard_backend_t *self,
                                  lh_clipboard_backend_get_text_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->get_text = fn;
}

lh_clipboard_backend_set_text_fn *
lh_clipboard_backend_get_set_text(const lh_clipboard_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->set_text;
}

lh_void
lh_clipboard_backend_set_set_text(lh_clipboard_backend_t *self,
                                  lh_clipboard_backend_set_text_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->set_text = fn;
}

lh_void
lh_clipboard_backend_init(lh_clipboard_backend_t *self)
{
    lh_clipboard_backend_set_has_text(self, lh_null);
    lh_clipboard_backend_set_get_text(self, lh_null);
    lh_clipboard_backend_set_set_text(self, lh_null);
}
