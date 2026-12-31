/**
 * @file backend.c
 * @brief Implementation of `lh/os/font/backend.h`.
 */

#include <lh/os/font/backend.h>

#include <lh/core/assert/runtime.h>

lh_os_font_backend_find_fn *
lh_os_font_backend_get_find(const lh_os_font_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->find;
}

lh_void
lh_os_font_backend_set_find(lh_os_font_backend_t *self, lh_os_font_backend_find_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->find = fn;
}

lh_void
lh_os_font_backend_init(lh_os_font_backend_t *self)
{
    lh_os_font_backend_set_find(self, lh_null);
}
