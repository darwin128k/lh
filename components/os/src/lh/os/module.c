#include <lh/os/module.h>
#include <lh/os/module/load.h>
#include <lh/core/assert.h>
#include <lh/core/attribute/static.h>
#include <lh/os.h>
#include <lh/os/error/code.h>
#include <lh/core/runtime/allocator.h>

/* -- accessors ------------------------------------------------------------- */

lh_os_shared_t *
lh_os_module_get_image_mut(lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->image);
}

const lh_os_shared_t *
lh_os_module_get_image(const lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->image);
}

const lh_fs_path_t *
lh_os_module_get_path(const lh_os_module_t *self)
{
    return lh_os_shared_get_path(lh_os_module_get_image(self));
}

lh_os_system_shared_handle_t
lh_os_module_get_handle(const lh_os_module_t *self)
{
    return lh_os_shared_get_handle(lh_os_module_get_image(self));
}

lh_bool_t
lh_os_module_is_loaded(const lh_os_module_t *self)
{
    return lh_os_shared_is_open(lh_os_module_get_image(self));
}

lh_bool_t
lh_os_module_is_started(const lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return self->started;
}

lh_void
lh_os_module_set_started(lh_os_module_t *self, lh_bool_t started)
{
    lh_assert_runtime_ref(self);
    self->started = started;
}

const lh_os_module_api_t *
lh_os_module_get_api(const lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return self->api;
}

lh_void
lh_os_module_set_api(lh_os_module_t *self, const lh_os_module_api_t *api)
{
    lh_assert_runtime_if(lh_os_module_is_started(self), lh_runtime_error_code_invalid_argument);
    self->api = api;
}

lh_ptr
lh_os_module_get_data(const lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return self->data;
}

lh_void
lh_os_module_set_data(lh_os_module_t *self, lh_ptr data)
{
    lh_assert_runtime_ref(self);
    self->data = data;
}

lh_os_loader_t *
lh_os_module_get_owner(const lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return self->owner;
}

lh_void
lh_os_module_set_owner(lh_os_module_t *self, lh_os_loader_t *owner)
{
    lh_assert_runtime_ref(self);
    self->owner = owner;
}

lh_list_node_t *
lh_os_module_get_node(lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return lh_addr_of(self->node);
}

lh_os_module_t *
lh_os_module_get_by_node(lh_list_node_t *node)
{
    return lh_list_entry(lh_os_module_t, node, node);
}

lh_os_module_t *
lh_os_module_get_parent(const lh_os_module_t *self)
{
    lh_os_loader_t *const owner = lh_os_module_get_owner(self);

    return lh_null_eq(owner) ? lh_null : lh_os_loader_get_owner(owner);
}

lh_os_loader_t *
lh_os_module_get_loader(const lh_os_module_t *self)
{
    lh_assert_runtime_ref(self);
    return self->loader;
}

lh_void
lh_os_module_set_loader(lh_os_module_t *self, lh_os_loader_t *loader)
{
    lh_assert_runtime_ref(self);
    self->loader = loader;
}

/* -- init / deinit --------------------------------------------------------- */

lh_void
lh_os_module_init(lh_os_module_t *self)
{
    lh_os_shared_init(lh_os_module_get_image_mut(self));
    lh_os_module_set_started(self, lh_bool_false);
    lh_os_module_set_api(self, lh_null);
    lh_os_module_set_data(self, lh_null);
    lh_os_module_set_owner(self, lh_null);
    lh_os_module_set_loader(self, lh_null);
    lh_list_node_init(lh_os_module_get_node(self));
}

lh_os_module_t *
lh_os_module_create(void)
{
    lh_os_module_t *const self =
        lh_ptr_cast(lh_os_module_t, lh_os_alloc(sizeof(lh_ptr_deref(self))));

    if (lh_null_ne(self))
    {
        lh_os_module_init(self);
    }
    return self;
}

lh_os_loader_t *
lh_os_module_grant_loader(lh_os_module_t *self, lh_str_cptr entry)
{
    if (lh_null_ne(lh_os_module_get_loader(self)))
    {
        lh_os_set_last_error_lit(lh_os_error_code_already_open, "loader already granted");
        return lh_null;
    }
    lh_os_loader_t *const loader = lh_os_loader_create(self, entry);

    if (lh_null_ne(loader))
    {
        lh_os_module_set_loader(self, loader);
    }
    return loader;
}

/* Children go before their parent: they may still use what it provides. */
lh_void
lh_os_module_revoke_loader(lh_os_module_t *self)
{
    lh_os_loader_t *const loader = lh_os_module_get_loader(self);

    if (lh_null_eq(loader))
    {
        return;
    }
    lh_os_loader_destroy(loader);
    lh_os_module_set_loader(self, lh_null);
}

/* -- privilege ------------------------------------------------------------- */

lh_bool_t
lh_os_module_start(lh_os_module_t *self)
{
    if (lh_os_module_is_started(self))
    {
        return lh_bool_true;
    }
    const lh_os_module_api_t *const api = lh_os_module_get_api(self);
    if (lh_null_ne(api) && lh_null_ne(lh_os_module_api_get_start_fn(api)) &&
        !lh_os_module_api_get_start_fn(api)(self))
    {
        /* A refused start may have been granted a loader before refusing. */
        lh_os_module_revoke_loader(self);
        return lh_bool_false;
    }
    lh_os_module_set_started(self, lh_bool_true);
    return lh_bool_true;
}

lh_void
lh_os_module_stop(lh_os_module_t *self)
{
    lh_os_module_revoke_loader(self);
    if (!lh_os_module_is_started(self))
    {
        return;
    }
    const lh_os_module_api_t *const api = lh_os_module_get_api(self);
    if (lh_null_ne(api) && lh_null_ne(lh_os_module_api_get_stop_fn(api)))
    {
        lh_os_module_api_get_stop_fn(api)(self);
    }
    lh_os_module_set_started(self, lh_bool_false);
}

/* -- lifecycle ------------------------------------------------------------- */

lh_bool_t
lh_os_module_open(lh_os_module_t *self, const lh_fs_path_t *path)
{
    return lh_os_shared_open(lh_os_module_get_image_mut(self), path);
}

lh_bool_t
lh_os_module_bind(lh_os_module_t *self, lh_ptr addr)
{
    return lh_os_shared_bind(lh_os_module_get_image_mut(self), addr);
}

/* -- image ----------------------------------------------------------------- */

lh_bool_t
lh_os_module_bind_executable(lh_os_module_t *self)
{
    return lh_os_shared_bind_executable(lh_os_module_get_image_mut(self));
}

lh_bool_t
lh_os_module_close(lh_os_module_t *self)
{
    lh_loader_t model;
    lh_loader_init(&model, lh_os_module_load_get_backend(), self);
    const lh_loader_result_t result = lh_loader_try_unload(&model);
    if (lh_loader_get_state(&model) == lh_loader_state_empty &&
        lh_null_ne(lh_os_module_get_api(self)))
    {
        lh_os_module_set_api(self, lh_null);
    }
    return result == lh_loader_result_ok;
}

lh_void
lh_os_module_deinit(lh_os_module_t *self)
{
    /* A child still in its owner's list would leave the list pointing at freed memory. */
    lh_assert_runtime_if(
        lh_list_node_is_linked(lh_os_module_get_node(self)), lh_runtime_error_code_invalid_argument,
        "module is still held by its loader: unload it with lh_os_loader_unload_child");
    lh_os_module_close(self);
    lh_os_shared_deinit(lh_os_module_get_image_mut(self));
}

lh_void
lh_os_module_destroy(lh_os_module_t *self)
{
    lh_os_module_deinit(self);
    lh_runtime_allocator_free(self);
}

/* -- symbols --------------------------------------------------------------- */

lh_ptr
lh_os_module_get_sym(const lh_os_module_t *self, lh_str_cptr name)
{
    return lh_os_shared_get_sym(lh_os_module_get_image(self), name);
}

lh_bool_t
lh_os_module_has_sym(const lh_os_module_t *self, lh_str_cptr name)
{
    return lh_os_shared_has_sym(lh_os_module_get_image(self), name);
}
