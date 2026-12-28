/**
 * @file backend.c
 * @brief Implementation of `lh/os/menu/backend.h`.
 */

#include <lh/os/menu/backend.h>

#include <lh/core/assert/runtime.h>

lh_os_menu_backend_popup_fn *
lh_os_menu_backend_get_popup(const lh_os_menu_backend_t *self)
{
    lh_assert_runtime_ref(self);
    return self->popup;
}

lh_void
lh_os_menu_backend_set_popup(lh_os_menu_backend_t *self, lh_os_menu_backend_popup_fn *fn)
{
    lh_assert_runtime_ref(self);
    self->popup = fn;
}

lh_void
lh_os_menu_backend_init(lh_os_menu_backend_t *self)
{
    lh_os_menu_backend_set_popup(self, lh_null);
}
