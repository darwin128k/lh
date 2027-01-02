/**
 * @file load.c
 * @brief Compose OS module operations with the format-independent loader.
 */

#include <lh/os/module/load.h>
#include <lh/os/loader.h>

lh_loader_state_t
lh_os_module_load_state(const lh_self_ptr self)
{
    const lh_os_module_t *module = self;
    if (lh_os_module_is_started(module) || lh_null_ne(lh_os_module_get_loader(module)))
    {
        return lh_loader_state_active;
    }
    if (!lh_os_module_is_loaded(module))
    {
        return lh_loader_state_empty;
    }
    return lh_null_ne(lh_os_module_get_owner(module)) && lh_null_eq(lh_os_module_get_api(module))
               ? lh_loader_state_cleanup
               : lh_loader_state_prepared;
}

lh_bool_t
lh_os_module_load_prepare(lh_self_ptr self, const lh_ptr request)
{
    lh_os_module_t *module = self;
    const lh_os_loader_t *owner = lh_os_module_get_owner(module);
    if (lh_null_eq(owner) || lh_null_eq(request) || !lh_os_module_open(module, request))
    {
        return lh_bool_false;
    }
    const lh_os_module_api_t *api = lh_ptr_cast(
        const lh_os_module_api_t, lh_os_module_get_sym(module, lh_os_loader_get_entry(owner)));
    if (lh_null_eq(api))
    {
        return lh_bool_false;
    }
    lh_os_module_set_api(module, api);
    return lh_bool_true;
}

lh_bool_t
lh_os_module_load_activate(lh_self_ptr self)
{
    return lh_os_module_start(self);
}

lh_bool_t
lh_os_module_load_deactivate(lh_self_ptr self)
{
    lh_os_module_stop(self);
    return lh_bool_true;
}

lh_bool_t
lh_os_module_load_release(lh_self_ptr self)
{
    lh_os_module_t *module = self;
    const lh_bool_t ok = lh_os_shared_close(lh_os_module_get_image_mut(module));
    lh_os_module_set_api(module, lh_null);
    return ok;
}

const lh_loader_backend_t *
lh_os_module_load_get_backend(void)
{
    static const lh_loader_backend_t backend = {
        lh_os_module_load_state,      lh_os_module_load_prepare, lh_os_module_load_activate,
        lh_os_module_load_deactivate, lh_os_module_load_release,
    };
    return &backend;
}
