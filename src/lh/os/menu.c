/**
 * @file menu.c
 * @brief Implementation of `lh/os/menu.h`.
 */

#include <lh/os/menu.h>

#include <lh/core/assert/runtime.h>
#include <lh/core/util/return.h>

const lh_os_menu_backend_t *
lh_os_menu_get_backend(const lh_os_menu_t *self)
{
    lh_assert_runtime_ref(self);
    return self->backend;
}

lh_void
lh_os_menu_set_backend(lh_os_menu_t *self, const lh_os_menu_backend_t *backend)
{
    lh_assert_runtime_ref(self);
    self->backend = backend;
}

lh_ptr
lh_os_menu_get_context(const lh_os_menu_t *self)
{
    lh_assert_runtime_ref(self);
    return self->context;
}

lh_void
lh_os_menu_set_context(lh_os_menu_t *self, lh_ptr context)
{
    lh_assert_runtime_ref(self);
    self->context = context;
}

lh_void
lh_os_menu_init(lh_os_menu_t *self, const lh_os_menu_backend_t *backend, lh_ptr context)
{
    lh_os_menu_set_backend(self, backend);
    lh_os_menu_set_context(self, context);
}

lh_u32_t
lh_os_menu_popup(const lh_os_menu_t *self, struct lh_os_window *owner,
                 const lh_os_menu_item_t *items, lh_usize_t count, int x, int y)
{
    const lh_os_menu_backend_t *backend = lh_os_menu_get_backend(self);

    lh_return_if(lh_null_eq(backend) || lh_null_eq(items) || count == 0U, 0U);

    lh_os_menu_backend_popup_fn *fn = lh_os_menu_backend_get_popup(backend);

    lh_return_if(lh_null_eq(fn), 0U);
    return fn(lh_os_menu_get_context(self), owner, items, count, x, y);
}
